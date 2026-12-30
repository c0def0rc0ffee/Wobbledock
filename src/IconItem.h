/**
 * <summary>
 * Draws one icon in QML from either an icon object handed over by the task
 * manager or an icon theme name, in a way that stays cheap while the icon
 * is being resized every frame.
 * </summary>
 * <remarks>
 * The task manager gives each application's icon as a QIcon, which QML's
 * Image cannot show. This item rasterises the icon once, at the largest size
 * it will ever be shown, into a texture of fixed size; zooming then only
 * stretches that texture and never repaints. It repaints only when the
 * source or the largest size changes. A source that cannot be resolved
 * shows the standard placeholder, so a missing icon never leaves a hole in
 * the dock (PLAN.md section 4).
 *
 * The icon is looked up and rasterised in updatePolish, on the GUI thread,
 * and paint only draws the finished picture. Each window paints on a render
 * thread of its own, and Plasma's icon loader answers "no such icon" at
 * random when it is asked from those, which filled the menu of applications
 * with placeholders (docs/GOTCHAS.md item 90).
 * </remarks>
 */
#pragma once

#include <QIcon>
#include <QImage>
#include <QQuickPaintedItem>
#include <QVariant>
#include <QtQml/qqmlregistration.h>

/**
 * <summary>
 * A painted item whose texture has a fixed size: resizing the item stretches
 * the texture and never repaints it. Exposed to QML as IconItem.
 * </summary>
 */
class IconItem : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT

    /** <summary>A QIcon, an icon theme name, or an absolute path to an image file.</summary> */
    Q_PROPERTY(QVariant source READ source WRITE setSource NOTIFY sourceChanged)
    /** <summary>Largest edge this icon is ever drawn at, in logical pixels. Sets the texture size.</summary> */
    Q_PROPERTY(qreal maxSize READ maxSize WRITE setMaxSize NOTIFY maxSizeChanged)

public:
    /**
     * <summary>Creates an empty icon with smoothing and mipmaps on, so a shrunken icon stays clean.</summary>
     * <param name="parent">Usual QML parent item.</param>
     */
    explicit IconItem(QQuickItem *parent = nullptr);

    QVariant source() const { return m_source; }
    /**
     * <summary>Changes what is drawn and schedules one repaint.</summary>
     * <param name="source">A QIcon, a theme name or an absolute file path.</param>
     */
    void setSource(const QVariant &source);

    qreal maxSize() const { return m_maxSize; }
    /**
     * <summary>Changes the largest size and resizes the texture to match.</summary>
     * <param name="maxSize">Largest edge in logical pixels. Values under 1 are treated as 1.</param>
     * <remarks>The texture is sized in physical pixels for the sharpest screen attached, so it is crisp on a scaled display.</remarks>
     */
    void setMaxSize(qreal maxSize);

    /**
     * <summary>Draws the picture updatePolish made into the fixed size texture.</summary>
     * <param name="painter">Painter already scaled so that the item's own rectangle fills the texture.</param>
     * <remarks>Runs on a render thread while the GUI thread waits, so the picture can be read but the icon theme must not be touched.</remarks>
     */
    void paint(QPainter *painter) override;

    /** <summary>Name of the standard icon used when the source cannot be resolved.</summary> */
    static QString placeholderName();

protected:
    /**
     * <summary>Looks the icon up and rasterises it at the texture's size, then schedules one repaint.</summary>
     * <remarks>Qt Quick calls this on the GUI thread before the next frame, once however many properties changed, and only while the item is in a window.</remarks>
     */
    void updatePolish() override;

Q_SIGNALS:
    /** <summary>The source was replaced.</summary> */
    void sourceChanged();
    /** <summary>The largest size was changed.</summary> */
    void maxSizeChanged();

private:
    /**
     * <summary>Finds a theme icon, trying other themes' names for it when this theme has no icon of that very name.</summary>
     * <param name="name">The name asked for.</param>
     * <returns>The icon, possibly null.</returns>
     * <remarks>The other names are IconNames'. They are never tried on Plasma, whose own theme the names come from.</remarks>
     */
    static QIcon themedIcon(const QString &name);
    /** <summary>Turns the source into an icon, falling back to the placeholder. May still be null if there is no icon theme at all.</summary> */
    QIcon resolvedIcon() const;
    /** <summary>Sets the texture to the largest size in physical pixels.</summary> */
    void updateTextureSize();

    QVariant m_source;
    /** <summary>The icon as it is drawn. Written on the GUI thread only, by updatePolish.</summary> */
    QImage m_picture;
    qreal m_maxSize = 96.0;
};
