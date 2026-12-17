#include "mainwindow.h"

#include "core/benchreport.h"
#include "core/framepump.h"
#include "core/scopecsv.h"
#include "core/version.h"
#include "waveview.h"
#include <QAction>
#include <QClipboard>
#include <QDateTime>
#include <QDir>
#include <QFileDialog>
#include <QGuiApplication>
#include <QLocale>
#include <QMessageBox>
#include <QStandardPaths>
#include <QStatusBar>

void MainWindow::copyWaveform()
{
    if (!m_view || !m_copyWaveAct->isEnabled() || !m_view->hasFrame())
        return;
    const QPixmap shot = m_view->grab();
    if (shot.isNull())
        return;
    QGuiApplication::clipboard()->setImage(shot.toImage());
    statusBar()->showMessage(tr("Golfvorm naar het klembord gekopieerd (PNG)"), 5000);
}

void MainWindow::saveBenchReport()
{
    if (!m_view || !m_reportAct->isEnabled() || !m_view->hasFrame())
        return;
    // Capture data and provenance together before the modal file dialog.
    BenchReport report;
    report.plot = m_view->grab().toImage();
    report.model = (m_view->simulated() ? tr("SIMULATIE") + " " : QString()) + m_firmwareModel;
    report.firmware = m_firmwareVersion;
    report.appVersion = QLatin1String(DGSCOPE_VERSION);
    report.mode = m_meterMode;
    report.port = m_port;
    report.madeAt = QLocale().toString(QDateTime::currentDateTime(), QLocale::ShortFormat);
    report.settings = m_view->reportSettings();
    report.measurements = m_view->reportMeasurements();

    const QString folder = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString name = QStringLiteral("dgscope-%1.pdf")
                             .arg(QDateTime::currentDateTime().toString(
                                 QStringLiteral("yyyyMMdd-HHmm")));
    const QString path = QFileDialog::getSaveFileName(
        this, tr("Rapport opslaan"), QDir(folder).filePath(name), tr("PDF (*.pdf)"));
    if (path.isEmpty())
        return;

    QString error;
    if (!writeBenchReport(path, report, &error)) {
        QMessageBox::warning(this, tr("Rapport opslaan"),
                             tr("Het rapport kon niet worden geschreven: %1").arg(error));
        return;
    }
    statusBar()->showMessage(tr("Rapport opgeslagen: %1").arg(path), 8000);
}

void MainWindow::saveCsv(bool whole)
{
    if (whole ? !m_view->canExportRecord() : !m_view->hasFrame()) {
        statusBar()->showMessage(whole ? tr("De volledige opnamebuffer is nog niet opgehaald") : tr("Nog geen opname"),
                                 6000);
        return;
    }
    const WaveFrame f = whole ? m_view->record() : m_view->frame(); // copy: frames keep coming
    const bool simulated = m_view->simulated();
    const QDateTime savedAt = QDateTime::currentDateTime();
    if (whole && !m_view->recordMatchesFrame()) {
        const QString question = tr("De buffer (opname %1) wijkt af van het getoonde beeld (opname %2). "
                                    "Deze buffer toch opslaan?").arg(f.seq).arg(m_view->frame().seq);
        if (QMessageBox::question(this, tr("Opnamebuffer"), question,
                                  QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
            return;
    }
    if (!scopeCsvRows(f)) {
        statusBar()->showMessage(tr("De opname bevat geen kanaalgegevens"), 6000);
        return;
    }
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString def = QDir(dir).filePath(
        QStringLiteral("zoyi_%1_%2.csv")
            .arg(whole ? QStringLiteral("record") : QStringLiteral("frame"),
                 QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss"))));
    const QString path = QFileDialog::getSaveFileName(
        this, whole ? tr("Volledige opnamebuffer opslaan") : tr("Getoonde opname opslaan"), def, tr("CSV (*.csv)"));
    if (path.isEmpty())
        return;
    const int rows = writeScopeCsv(path, f, simulated, whole, savedAt);
    if (!rows) {
        statusBar()->showMessage(tr("Kan %1 niet schrijven").arg(path), 8000);
        return;
    }
    statusBar()->showMessage(tr("%1 rijen opgeslagen in %2").arg(rows).arg(path), 8000);
}

void MainWindow::saveScreenshot(const QByteArray &bmp)
{
    QImage img = QImage::fromData(bmp, "BMP");
    if (img.isNull()) {
        statusBar()->showMessage(tr("Schermopname mislukt: de meter stuurde geen beeld"), 8000);
        return;
    }
    QGuiApplication::clipboard()->setImage(img);
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    const QString def = QDir(dir).filePath(
        QStringLiteral("zoyi_%1.png")
            .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss"))));
    const QString path = QFileDialog::getSaveFileName(this, tr("Schermopname van de meter opslaan"), def,
                                                      tr("PNG-afbeelding (*.png)"));
    if (path.isEmpty()) {
        statusBar()->showMessage(tr("Schermopname naar het klembord gekopieerd"), 5000);
        return;
    }
    if (img.save(path, "PNG"))
        statusBar()->showMessage(tr("Schermopname opgeslagen als %1 en naar het klembord gekopieerd").arg(path), 8000);
    else
        statusBar()->showMessage(tr("Kan %1 niet opslaan").arg(path), 8000);
}
