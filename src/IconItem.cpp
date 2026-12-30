/**
 * <summary>Implementation of the zoom friendly icon item.</summary>
 * <remarks>See IconItem.h for why the texture has a fixed size and why the icon is looked up before painting.</remarks>
 */
#include "IconItem.h"

#include "DesktopRules.h"
#include "IconNames.h"

#include <QColor>
#include <QDir>
#include <QGuiApplication>
#include <QIcon>
#include <QPainter>

#include <cmath>

IconItem::IconItem(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    setAntialiasing(true);
    setSmooth(true);
    setMipmap(true);
    updateTextureSize();
}

QString IconItem::placeholderName()
{
    return QStringLiteral("application-x-executable");
}

void IconItem::setSource(const QVariant &source)
{
    if (m_source == source) {
        return;
    }
    m_source = source;
    Q_EMIT sourceChanged();
    polish();
}

void IconItem::setMaxSize(qreal maxSize)
{
    const qreal clamped = std::max<qreal>(1.0, maxSize);
    if (qFuzzyCompare(m_maxSize, clamped)) {
        return;
    }
    m_maxSize = clamped;
    updateTextureSize();
    Q_EMIT maxSizeChanged();
    polish();
}

void IconItem::updateTextureSize()
{
    // The application wide ratio is the highest of all screens, so the
    // texture is sharp wherever the dock ends up.
    const int edge = static_cast<int>(std::ceil(m_maxSize * qGuiApp->devicePixelRatio()));
    setTextureSize(QSize(edge, edge));
}

QIcon IconItem::themedIcon(const QString &name)
{
    const QIcon icon = QIcon::fromTheme(name);
    // Qt cuts a name short at its hyphens until something fits, so the icon
    // that comes back may be a vaguer one than another theme's own word.
    // No desktop named is taken as Plasma, as Platform::kde does.
    const QStringList desktop = Wobbledock::DesktopRules::desktopNames(qEnvironmentVariable("XDG_CURRENT_DESKTOP"));
    if (icon.name() == name || desktop.isEmpty() || Wobbledock::DesktopRules::isKde(desktop)) {
        return icon;
    }
    const QStringList others = Wobbledock::IconNames::alternatives(name);
    for (const QString &other : others) {
        const QIcon found = QIcon::fromTheme(other);
        // Again only the very name: a cut short one is no better than before.
        if (!found.isNull() && found.name() == other) {
            return found;
        }
    }
    return icon;
}

QIcon IconItem::resolvedIcon() const
{
    QIcon icon;
    if (m_source.canConvert<QIcon>()) {
        icon = m_source.value<QIcon>();
    }
    if (icon.isNull() && m_source.typeId() == QMetaType::QString) {
        const QString name = m_source.toString();
        if (!name.isEmpty()) {
            icon = QDir::isAbsolutePath(name) ? QIcon(name) : themedIcon(name);
        }
    }
    // A themed icon can be non null and still have nothing to draw.
    if (icon.isNull() || icon.pixmap(textureSize()).isNull()) {
        icon = QIcon::fromTheme(placeholderName());
    }
    return icon;
}

void IconItem::updatePolish()
{
    // Asked for at texture resolution. Asking at the item's current size
    // would rasterise small and then stretch, which is blurry once zoomed.
    const QIcon icon = resolvedIcon();
    m_picture = icon.pixmap(textureSize()).toImage();
    // A symbolic icon is a shape for the program to colour, and is black in
    // some themes, which cannot be seen on the dock. Only one that stands in
    // for the name asked for: an application's own icon is never recoloured.
    if (icon.name().endsWith(QLatin1String("-symbolic")) && m_source.typeId() == QMetaType::QString
        && Wobbledock::IconNames::alternatives(m_source.toString()).contains(icon.name())) {
        m_picture = m_picture.convertToFormat(QImage::Format_ARGB32_Premultiplied);
        QPainter tint(&m_picture);
        tint.setCompositionMode(QPainter::CompositionMode_SourceIn);
        tint.fillRect(m_picture.rect(), QColor(0xe6, 0xe6, 0xe6));
    }
    update();
}

void IconItem::paint(QPainter *painter)
{
    // No icon lookup here, nor anything else that reaches the icon theme:
    // this runs on the window's render thread (docs/GOTCHAS.md item 90).
    if (m_picture.isNull()) {
        return;
    }
    painter->setRenderHint(QPainter::SmoothPixmapTransform, true);
    painter->drawImage(QRectF(0, 0, width(), height()), m_picture, QRectF(m_picture.rect()));
}
