/**
 * <summary>
 * Cuts a window's input region down to a list of rectangles, so the
 * transparent part of the dock surface lets clicks through to whatever is
 * behind it.
 * </summary>
 * <remarks>
 * On Wayland a window's mask becomes the surface's input region. On X11 the
 * same rectangles are set as the window's input shape through xcb-shape
 * instead, because Qt's mask there is the bounding shape and would cut off
 * zoomed icons (docs/GOTCHAS.md, 76), and are sent again whenever Qt makes the
 * native window afresh (77). The dock
 * surface is much larger than the visible dock (PLAN.md section 5.2), and
 * without this every click in the transparent headroom would be swallowed.
 * The region is only sent to the compositor or X server when it really changes,
 * and the number of times that happened is counted so its cost can be
 * measured, not assumed.
 * </remarks>
 */
#pragma once

#include <QObject>
#include <QPointer>
#include <QQuickWindow>
#include <QRegion>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

/**
 * <summary>QML element that keeps one window's input region equal to a list of rectangles.</summary>
 * <remarks>
 * Rectangles are in window coordinates and are rounded outwards to whole
 * pixels. An empty list is treated as "not ready yet" and changes nothing:
 * an empty mask would mean the whole window takes input, the opposite of
 * what an empty list suggests.
 * </remarks>
 */
class InputMask : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    /** <summary>The window whose input region is managed.</summary> */
    Q_PROPERTY(QQuickWindow *window READ window WRITE setWindow NOTIFY windowChanged)
    /** <summary>Rectangles, in window coordinates, that should take pointer input.</summary> */
    Q_PROPERTY(QVariantList rects READ rects WRITE setRects NOTIFY rectsChanged)

public:
    /**
     * <summary>Creates a mask that does nothing until it has a window and at least one rectangle.</summary>
     * <param name="parent">Usual QObject parent.</param>
     */
    explicit InputMask(QObject *parent = nullptr);

    QQuickWindow *window() const { return m_window; }
    /**
     * <summary>Changes the managed window and applies the current rectangles to it at once.</summary>
     * <param name="window">The new window, or null to stop managing one.</param>
     * <remarks>Forgets the last region sent, so the new window always gets a mask even if the rectangles are unchanged.</remarks>
     */
    void setWindow(QQuickWindow *window);

    QVariantList rects() const { return m_rects; }
    /**
     * <summary>Replaces the rectangles and applies them at once.</summary>
     * <param name="rects">QRectF values in window coordinates. Anything else in the list is ignored.</param>
     */
    void setRects(const QVariantList &rects);

    /**
     * <summary>How many times any region has been sent to the compositor or X server since start.</summary>
     * <returns>A running total across every InputMask in the program.</returns>
     */
    static int applyCount();

Q_SIGNALS:
    /** <summary>The managed window was replaced.</summary> */
    void windowChanged();
    /** <summary>The list of rectangles was replaced. Not a sign that the compositor or X server was told; see applyCount.</summary> */
    void rectsChanged();

protected:
    /**
     * <summary>Watches the window for a new native window, which on X11 starts with none of what was set on the old one.</summary>
     * <param name="watched">The window.</param>
     * <param name="event">The event.</param>
     * <returns>Always false: the window still gets every event.</returns>
     * <remarks>Measured on 2nd December 2026 (PLAN.md section 25.11 item 6): Qt 6.4 makes the dock's native window afresh when it is first shown on some edges, without a surface event, so each expose compares the native window's id with the one last shaped.</remarks>
     */
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    /** <summary>Builds the region and sets it on the window if it differs from the last one sent.</summary> */
    void apply();

    QPointer<QQuickWindow> m_window;
    QVariantList m_rects;
    QRegion m_lastRegion;
    /** <summary>The native window the last region went to, so a new one is noticed. X11 only.</summary> */
    WId m_lastNative = 0;
};
