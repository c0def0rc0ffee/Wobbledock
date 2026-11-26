/**
 * <summary>Implementation of the icon theme image provider.</summary>
 * <remarks>See ThemeIconProvider.h.</remarks>
 */
#include "ThemeIconProvider.h"

#include <QDir>
#include <QIcon>

namespace {
/** <summary>Edge length used when QML does not say how big it wants the icon.</summary> */
constexpr int defaultEdge = 128;
}

ThemeIconProvider::ThemeIconProvider()
    : QQuickImageProvider(QQuickImageProvider::Pixmap)
{
}

QString ThemeIconProvider::placeholderName()
{
    return QStringLiteral("application-x-executable");
}

QPixmap ThemeIconProvider::requestPixmap(const QString &id, QSize *size, const QSize &requestedSize)
{
    const QSize wanted = requestedSize.isValid() && !requestedSize.isEmpty() ? requestedSize : QSize(defaultEdge, defaultEdge);

    QIcon icon;
    if (QDir::isAbsolutePath(id)) {
        icon = QIcon(id);
    } else {
        icon = QIcon::fromTheme(id);
    }
    // A themed icon can be non null and still have nothing to draw, so both are checked.
    if (icon.isNull() || (icon.availableSizes().isEmpty() && icon.pixmap(wanted).isNull())) {
        icon = QIcon::fromTheme(placeholderName());
    }

    QPixmap pixmap = icon.pixmap(wanted);
    if (pixmap.isNull()) {
        // No theme at all. Return a transparent square so the row keeps its shape.
        pixmap = QPixmap(wanted);
        pixmap.fill(Qt::transparent);
    }
    if (size) {
        *size = pixmap.size();
    }
    return pixmap;
}
