#include "imageconverterdialog.h"

#include "core/openoscimage.h"

#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QImageReader>
#include <QListWidget>
#include <QPixmap>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>

namespace {

QString label(const char *text) { return QCoreApplication::translate("ImageConverterDialog", text); }

} // namespace

ImageConverterDialog::ImageConverterDialog(QWidget *parent)
    : InstrumentDialog(label("Afbeeldingen converteren"), QStringLiteral("imageConverter"), parent),
      m_images(new QListWidget(this)), m_preview(new QLabel(this)), m_status(new QLabel(this)),
      m_save(new QPushButton(label("OpenOSC-PNG opslaan"), this))
{
    setMinimumSize(615, 490);
    resize(650, 490);
    auto *open = new QPushButton(label("Afbeeldingen kiezen"), this);
    open->setObjectName(QStringLiteral("imageConverterOpen"));
    m_save->setObjectName(QStringLiteral("imageConverterSave"));
    m_save->setProperty("mainAction", true);
    m_save->setEnabled(false);
    auto *actions = new QHBoxLayout;
    actions->addWidget(open);
    actions->addStretch();
    actions->addWidget(m_save);
    contentLayout()->addLayout(actions);

    m_images->setObjectName(QStringLiteral("imageConverterFiles"));
    m_images->setAccessibleName(label("Gekozen afbeeldingen"));
    m_images->setTextElideMode(Qt::ElideMiddle);
    auto *previewColumn = new QVBoxLayout;
    auto *caption = new QLabel(label("Metervoorbeeld · 320 × 240"), this);
    previewColumn->addWidget(caption);
    m_preview->setObjectName(QStringLiteral("imageConverterPreview"));
    m_preview->setAccessibleName(caption->text());
    m_preview->setFixedSize(openoscImage::Width, openoscImage::Height);
    m_preview->setAlignment(Qt::AlignCenter);
    m_preview->setProperty("instrumentCard", true);
    m_preview->setAttribute(Qt::WA_StyledBackground);
    previewColumn->addWidget(m_preview);
    previewColumn->addStretch();
    auto *body = new QHBoxLayout;
    body->setSpacing(12);
    body->addWidget(m_images, 1);
    body->addLayout(previewColumn);
    contentLayout()->addLayout(body, 1);

    auto *hint = new QLabel(label("Sla de PNG op in openosc/SCREENSHOTS op de Recovery-schijf. "
                                  "Open hem daarna op de meter via Bestanden en USB → Schermopnamen."), this);
    hint->setObjectName(QStringLiteral("imageConverterHint"));
    hint->setWordWrap(true);
    contentLayout()->addWidget(hint);
    m_status->setTextFormat(Qt::PlainText);
    m_status->setWordWrap(true);
    m_status->setText(label("Kies een afbeelding om het voorbeeld te zien."));
    contentLayout()->addWidget(m_status);
    connect(open, &QPushButton::clicked, this, &ImageConverterDialog::chooseImages);
    connect(m_images, &QListWidget::currentRowChanged, this, &ImageConverterDialog::showImage);
    connect(m_save, &QPushButton::clicked, this, &ImageConverterDialog::saveImage);
}

void ImageConverterDialog::chooseImages()
{
    QStringList patterns;
    for (const auto &format : QImageReader::supportedImageFormats())
        patterns.append(QStringLiteral("*.%1").arg(QString::fromLatin1(format)));
    QSettings preferences;
    const auto directory = preferences.value(QStringLiteral("imageConverter/openDirectory"),
        QStandardPaths::writableLocation(QStandardPaths::PicturesLocation)).toString();
    const auto paths = QFileDialog::getOpenFileNames(this, label("Afbeeldingen kiezen"), directory,
        label("Afbeeldingen (%1)").arg(patterns.join(QLatin1Char(' '))));
    if (paths.isEmpty())
        return;
    preferences.setValue(QStringLiteral("imageConverter/openDirectory"), QFileInfo(paths.first()).absolutePath());
    m_images->clear();
    for (const auto &path : paths) {
        auto *item = new QListWidgetItem(QFileInfo(path).fileName(), m_images);
        item->setData(Qt::UserRole, path);
        item->setToolTip(QDir::toNativeSeparators(path));
    }
    m_images->setCurrentRow(0);
}

void ImageConverterDialog::showImage(int row)
{
    const auto *item = m_images->item(row);
    m_canvas = item ? openoscImage::load(item->data(Qt::UserRole).toString()) : QImage{};
    m_preview->setPixmap(QPixmap::fromImage(m_canvas));
    m_save->setEnabled(!m_canvas.isNull());
    m_status->setText(!item ? label("Kies een afbeelding om het voorbeeld te zien.")
        : m_canvas.isNull() ? label("Deze afbeelding kan niet worden geopend.") : QString());
}

void ImageConverterDialog::saveImage()
{
    const auto *item = m_images->currentItem();
    if (!item || m_canvas.isNull())
        return;
    const QFileInfo original(item->data(Qt::UserRole).toString());
    QSettings preferences;
    const QDir output(preferences.value(QStringLiteral("imageConverter/saveDirectory"),
                                        original.absolutePath()).toString());
    QFileDialog dialog(this, label("OpenOSC-PNG opslaan"),
        output.filePath(original.completeBaseName() + QStringLiteral("-openosc.png")), label("PNG (*.png)"));
    dialog.setAcceptMode(QFileDialog::AcceptSave);
    dialog.setDefaultSuffix(QStringLiteral("png"));
    if (dialog.exec() != QDialog::Accepted)
        return;
    const auto path = dialog.selectedFiles().first();
    if (QFileInfo(path).suffix().compare(QStringLiteral("png"), Qt::CaseInsensitive) != 0) {
        m_status->setText(label("Kies een bestandsnaam die eindigt op .png."));
        return;
    }
    const auto png = openoscImage::encodePng(m_canvas);
    QSaveFile file(path);
    if (png.isEmpty() || !file.open(QIODevice::WriteOnly) || file.write(png) != png.size() || !file.commit()) {
        m_status->setText(label("De OpenOSC-PNG kon niet worden opgeslagen."));
        return;
    }
    preferences.setValue(QStringLiteral("imageConverter/saveDirectory"), QFileInfo(path).absolutePath());
    m_status->setText(label("OpenOSC-PNG opgeslagen als %1.").arg(QFileInfo(path).fileName()));
}
