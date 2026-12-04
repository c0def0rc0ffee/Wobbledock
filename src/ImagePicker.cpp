/**
 * <summary>Implementation of the picture chooser.</summary>
 * <remarks>See ImagePicker.h.</remarks>
 */
#include "ImagePicker.h"

#include <QFileDialog>
#include <QImageReader>
#include <QStandardPaths>
#include <QStringList>

ImagePicker::ImagePicker(QObject *parent)
    : QObject(parent)
{
}

ImagePicker::~ImagePicker()
{
    if (m_dialog) {
        // Closing it is enough: it is set to remove itself when closed.
        m_dialog->close();
    }
}

bool ImagePicker::isOpen() const
{
    return !m_dialog.isNull();
}

void ImagePicker::pick(const QString &title)
{
    if (m_dialog) {
        m_dialog->setWindowTitle(title);
        m_dialog->show();
        m_dialog->raise();
        m_dialog->activateWindow();
        return;
    }
    // No parent window: the dock's own surface cannot have a child window.
    auto *dialog = new QFileDialog(nullptr, title);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setFileMode(QFileDialog::ExistingFile);
    dialog->setAcceptMode(QFileDialog::AcceptOpen);
    // Every kind of picture this Qt can read, as one choice, then every file.
    QStringList patterns;
    const QList<QByteArray> formats = QImageReader::supportedImageFormats();
    for (const QByteArray &format : formats) {
        patterns.append(QStringLiteral("*.") + QString::fromLatin1(format).toLower());
    }
    dialog->setNameFilters({tr("Pictures (%1)").arg(patterns.join(QLatin1Char(' '))), tr("All files (*)")});
    const QString pictures = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    if (!pictures.isEmpty()) {
        dialog->setDirectory(pictures);
    }
    connect(dialog, &QFileDialog::fileSelected, this, [this](const QString &path) {
        if (!path.isEmpty()) {
            Q_EMIT picked(path);
        }
    });
    connect(dialog, &QObject::destroyed, this, &ImagePicker::openChanged);
    m_dialog = dialog;
    Q_EMIT openChanged();
    // Shown, not opened as a dialog of a window: it blocks nothing, so the
    // dock and the settings window stay usable while it is up.
    dialog->setModal(false);
    dialog->show();
}
