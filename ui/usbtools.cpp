#include "usbtools.h"
#include "backgroundtask.h"
#include "instrumentchrome.h"
#include "instrumentled.h"
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QLineEdit>
#include <QPainter>
#include <QProcess>
#include <QSettings>
#include <QStandardPaths>
#include <QMessageBox>
#include <vector>
#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <cfgmgr32.h>
#include <tlhelp32.h>
#endif

namespace {
constexpr auto pathKey = "external/xgecu";
QString validProgram(QString path)
{
    QFileInfo file(QDir::fromNativeSeparators(path.trimmed()));
    return file.isAbsolute() && file.isFile() && file.isExecutable()
        && file.suffix().compare("exe", Qt::CaseInsensitive) == 0 ? file.absoluteFilePath() : QString();
}

QString discover()
{
#ifdef Q_OS_WIN
    QSettings registry(QStringLiteral("HKEY_CURRENT_USER\\Software\\WinRAR SFX"), QSettings::NativeFormat);
    const auto folder = registry.value("D%%Xgpro").toString();
    if (!folder.isEmpty()) {
        auto path = validProgram(QDir(folder).filePath("Xgpro.exe"));
        if (!path.isEmpty()) return path;
    }
    for (auto base : QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation)) {
        const auto link = QDir(base).filePath("Xgpro/Xgpro.lnk");
        auto path = validProgram(QFileInfo(link).symLinkTarget());
        if (QFileInfo(path).fileName().compare("Xgpro.exe", Qt::CaseInsensitive)==0) return path;
    }
    const QStringList candidates{QDir::homePath()+"/ProgrammerT48/Xgpro.exe",
        "C:/Xgpro/Xgpro.exe","D:/Xgpro/Xgpro.exe"};
    for (auto path : candidates)
        if (!validProgram(path).isEmpty()) return path;
#endif
    return {};
}

UsbTools::Result programmer()
{
#ifdef Q_OS_WIN
    // Enumerate present USB nodes, not cached instances or COM ports.
    ULONG size = 0;
    constexpr ULONG flags = CM_GETIDLIST_FILTER_ENUMERATOR | CM_GETIDLIST_FILTER_PRESENT;
    if (CM_Get_Device_ID_List_SizeW(&size, L"USB", flags) != CR_SUCCESS)
        return UsbTools::Failed;
    std::vector<wchar_t> ids(size+1);
    if (CM_Get_Device_ID_ListW(L"USB", ids.data(), size, flags) != CR_SUCCESS)
        return UsbTools::Failed;
    auto result = UsbTools::Missing;
    for (auto id=ids.data(); *id; id+=wcslen(id)+1) {
        const auto name=QString::fromWCharArray(id).section('\\',1,1);
        if (name.compare("VID_A466&PID_0A53",Qt::CaseInsensitive)!=0) continue;
        DEVINST node;
        ULONG state=0, problem=0;
        if (CM_Locate_DevNodeW(&node,id,CM_LOCATE_DEVNODE_NORMAL)!=CR_SUCCESS ||
            CM_Get_DevNode_Status(&state,&problem,node,0)!=CR_SUCCESS) return UsbTools::Failed;
        if (!problem && (state & DN_STARTED)) return UsbTools::Ready;
        result=UsbTools::Driver;
    }
    return result;
#else
    return UsbTools::Failed;
#endif
}

#ifdef Q_OS_WIN
BOOL CALLBACK raiseProgram(HWND handle, LPARAM pid)
{
    DWORD owner=0;
    GetWindowThreadProcessId(handle,&owner);
    if (owner!=DWORD(pid) || !IsWindowVisible(handle) || GetWindow(handle,GW_OWNER)) return TRUE;
    if (IsIconic(handle)) ShowWindowAsync(handle,SW_RESTORE);
    SetForegroundWindow(handle);
    return FALSE;
}

bool alreadyRunning(const QString &path)
{
    HANDLE snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);
    if (snapshot==INVALID_HANDLE_VALUE) return false;
    PROCESSENTRY32W entry{};
    entry.dwSize=sizeof(entry);
    DWORD pid=0;
    for (BOOL ok=Process32FirstW(snapshot,&entry); ok; ok=Process32NextW(snapshot,&entry)) {
        if (QString::fromWCharArray(entry.szExeFile).compare(QFileInfo(path).fileName(),Qt::CaseInsensitive)) continue;
        HANDLE proc=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,entry.th32ProcessID);
        if (!proc) continue;
        wchar_t full[32768];
        DWORD length=32768;
        const bool same=QueryFullProcessImageNameW(proc,0,full,&length)
            && QFileInfo(QString::fromWCharArray(full))==QFileInfo(path);
        CloseHandle(proc);
        if (same) { pid=entry.th32ProcessID; break; }
    }
    CloseHandle(snapshot);
    if (pid) EnumWindows(raiseProgram,LPARAM(pid));
    return pid!=0;
}
#endif

class UsbIcon final : public QWidget {
public:
    explicit UsbIcon(QWidget *parent) : QWidget(parent) { setFixedSize(72,62); }
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QPen(QColor("#8195a3"),1));
        QLinearGradient g(17,0,52,0);
        g.setColorAt(0,QColor("#647686")); g.setColorAt(.38,QColor("#f0f5f8")); g.setColorAt(1,QColor("#8394a0"));
        p.setBrush(g); p.drawRoundedRect(20,3,32,24,2,2);
        p.setBrush(QColor("#192b36"));
        for (int x : {26,40}) p.drawRect(x,10,6,6);
        p.drawRoundedRect(14,24,44,31,5,5);
        p.drawRect(31,55,10,7);
        InstrumentLed::paintLamp(p,QPointF(36,39),QColor("#ffac24"),6,true);
    }
};
}

QString UsbTools::sigrok()
{
    const QString selected = QSettings().value("logic/cli").toString();
    if (!selected.isEmpty() && QFileInfo(selected).isFile() && QFileInfo(selected).isExecutable())
        return selected;
#ifdef Q_OS_WIN
    for (const auto &path : {qEnvironmentVariable("LOCALAPPDATA") + "/DGscope/sigrok-cli/sigrok-cli.exe",
                             qEnvironmentVariable("ProgramFiles") + "/sigrok/sigrok-cli/sigrok-cli.exe",
                             qEnvironmentVariable("ProgramFiles(x86)") + "/sigrok/sigrok-cli/sigrok-cli.exe"}) {
        if (QFileInfo(path).isExecutable()) return path;
    }
#endif
    return QStandardPaths::findExecutable("sigrok-cli");
}

QString UsbTools::chooseSigrok(QWidget *parent)
{
    const QString file=QFileDialog::getOpenFileName(parent,tr("Kies sigrok-cli"),sigrok(),
#ifdef Q_OS_WIN
        "sigrok-cli (sigrok-cli.exe)"
#else
        "sigrok-cli (sigrok-cli)"
#endif
    );
    if (!file.isEmpty()) QSettings().setValue("logic/cli",file);
    return file;
}

UsbTools::Result UsbTools::scanResult(const QByteArray &output,const QByteArray &error,bool success)
{
    const auto info=error.toLower();
    if (info.contains("busy") || info.contains("in use")) return Busy;
    if (info.contains("libusb_error_access") || info.contains("winusb") || info.contains("libusb_error_not_supported"))
        return Driver;
    if (!success) return Failed;
    for (const auto &line : output.split('\n'))
        if (line.trimmed().startsWith("fx2lafw:")) return Ready;
    return Missing;
}

UsbTools::Services UsbTools::systemServices()
{
    return {discover, [](Device device) {
        if (device==Programmer) return programmer();
        const auto cli=sigrok();
        if (cli.isEmpty()) return NoCli;
        QProcess process;
        process.start(cli,{"--driver","fx2lafw","--scan"});
        if (!process.waitForStarted(3000)) return Failed;
        if (!process.waitForFinished(15000)) {
            process.kill();
            process.waitForFinished(1000);
            return Timeout;
        }
        return scanResult(process.readAllStandardOutput(),process.readAllStandardError(),
                          process.exitStatus()==QProcess::NormalExit && process.exitCode()==0);
    }, [](const QString &path) {
#ifdef Q_OS_WIN
        if (alreadyRunning(path)) return true;
#endif
        return QProcess::startDetached(path,{},QFileInfo(path).absolutePath());
    }};
}

UsbTools::UsbTools(QWidget *parent,Services hooks)
    : QObject(parent),window(parent),services(std::move(hooks)) {}

void UsbTools::finish()
{
    pending=false;
    if (idle) idle();
}

void UsbTools::settings()
{
    if (pending) return;
    pending=true;
    resolveProgram();
    configure(false);
}

void UsbTools::resolveProgram()
{
    QSettings prefs;
    // An empty value records an unsuccessful first search. Retry only on request.
    if (!prefs.contains(pathKey))
        prefs.setValue(pathKey,validProgram(services.discover()));
    program=validProgram(prefs.value(pathKey).toString());
}

void UsbTools::open(Device device)
{
    if (pending) return;
    pending=true;
    if (device==Programmer) {
        resolveProgram();
        if (program.isEmpty()) { configure(true); return; }
    }
    scan(device);
}

void UsbTools::configure(bool resume)
{
    auto *dialog=new InstrumentDialog(tr("Xgecu-instellingen"),"xgecuSettings",window);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setMinimumWidth(510);
    auto *layout=dialog->contentLayout();
    layout->addWidget(new QLabel(tr("Programmapad van Xgpro")));
    auto *row=new QHBoxLayout;
    layout->addLayout(row);
    auto *path=new QLineEdit(QDir::toNativeSeparators(QSettings().value(pathKey).toString()));
    path->setObjectName("xgecuPath");
    row->addWidget(path,1);
    auto *browse=new QPushButton(tr("Bladeren…"));
    row->addWidget(browse);
    auto *status=new QLabel;
    layout->addWidget(status);
    auto *actions=new QHBoxLayout;
    layout->addLayout(actions);
    auto *search=new QPushButton(tr("Automatisch zoeken"));
    auto *cancel=new QPushButton(tr("Annuleren"));
    auto *save=new QPushButton(tr("Opslaan"));
    save->setObjectName("xgecuSave");
    search->setObjectName("xgecuFind");
    actions->addWidget(search);
    actions->addStretch();
    actions->addWidget(cancel);
    actions->addWidget(save);
    save->setDefault(true);
    auto validate=[=] {
        const bool ok=!validProgram(path->text()).isEmpty();
        save->setEnabled(ok);
        status->setText(ok ? tr("Programma gevonden") : tr("Xgpro niet gevonden. Kies het programmabestand."));
    };
    connect(path,&QLineEdit::textChanged,dialog,validate);
    connect(browse,&QPushButton::clicked,dialog,[=] {
        auto file=QFileDialog::getOpenFileName(dialog,tr("Kies Xgpro"),path->text(),"Xgpro (*.exe)");
        if (!file.isEmpty()) path->setText(QDir::toNativeSeparators(file));
    });
    connect(search,&QPushButton::clicked,dialog,[=] {
        const auto found=validProgram(services.discover());
        if (!found.isEmpty()) path->setText(QDir::toNativeSeparators(found));
        else status->setText(tr("Xgpro niet gevonden. Kies het programmabestand."));
    });
    connect(cancel,&QPushButton::clicked,dialog,&QDialog::reject);
    connect(save,&QPushButton::clicked,dialog,[=] {
        program=validProgram(path->text());
        if (program.isEmpty()) { validate(); return; }
        QSettings().setValue(pathKey,program);
        dialog->accept();
    });
    connect(dialog,&QDialog::finished,this,[=](int result) {
        if (resume && result==QDialog::Accepted) scan(Programmer);
        else finish();
    });
    validate();
    dialog->open();
}

void UsbTools::scan(Device device)
{
    runBackgroundTask<Result>(this,[probe=services.probe,device](auto &) { return probe(device); },
        [this,device](auto *job) {
            const auto result=job->result();
            if (result==Ready) proceed(device,false);
            else prompt(device,result);
        });
}

void UsbTools::proceed(Device device,bool demo)
{
    if (device==Analyzer) {
        if (showAnalyzer) showAnalyzer(demo);
    } else {
        if (validProgram(program).isEmpty()) { configure(true); return; }
        if (!services.launch(program)) {
            QMessageBox::warning(window,"Xgecu",tr("Xgpro kon niet starten. Controleer het programmapad."));
            configure(true);
            return;
        }
    }
    finish();
}

void UsbTools::prompt(Device device,Result result)
{
    const bool xg=device==Programmer;
    auto *dialog=new InstrumentDialog("Connect USB Device","usbConnect",window);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    auto *layout=dialog->contentLayout();
    layout->addWidget(new UsbIcon(dialog),0,Qt::AlignCenter);
    auto *name=new QLabel(xg ? tr("Xgecu-programmer") : QStringLiteral("Ulegqin Logic Analyzer"));
    name->setAlignment(Qt::AlignCenter);
    layout->addWidget(name);
    QString text;
    switch (result) {
    case NoCli: text=tr("sigrok-cli ontbreekt. Kies het programma of gebruik de demo."); break;
    case Busy: text=tr("De analyzer is bezet. Sluit PulseView en probeer opnieuw."); break;
    case Driver: text=tr("Controleer het USB-stuurprogramma en de toegangsrechten."); break;
    case Timeout: text=tr("De USB-controle duurde te lang. Probeer opnieuw."); break;
    case Failed: text=xg ? tr("Windows kon de USB-apparaten niet controleren.")
                         : tr("USB-controle mislukt. Controleer sigrok-cli en WinUSB."); break;
    default: text=xg ? tr("Sluit de programmer aan op een USB-poort.")
                     : tr("Sluit de analyzer aan op een USB-poort."); break;
    }
    auto *hint=new QLabel(text);
    hint->setAlignment(Qt::AlignCenter);
    layout->addWidget(hint);
    auto *row=new QHBoxLayout;
    layout->addLayout(row);
    auto button=[&](QString caption,QString id,int action) {
        auto *key=new QPushButton(caption);
        key->setObjectName(id);
        row->addWidget(key);
        connect(key,&QPushButton::clicked,dialog,[dialog,action] { dialog->done(action); });
    };
    button(tr("Opnieuw proberen"),"usbRetry",1);
    button(xg ? tr("Offline") : tr("Demo"),"usbOffline",2);
    if (!xg && (result==NoCli || result==Failed)) button("sigrok-cli…","usbCli",3);
    button(tr("Annuleren"),"usbCancel",0);
    connect(dialog,&QDialog::finished,this,[=](int action) {
        if (action==1) scan(device);
        else if (action==2) proceed(device,true);
        else if (action==3) {
            if (chooseSigrok(window).isEmpty()) prompt(device,result);
            else scan(device);
        } else finish();
    });
    dialog->open();
}
