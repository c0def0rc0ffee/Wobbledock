/**
 * <summary>
 * Where and how a dock or start menu window sits on the screen: the edges it
 * holds to, its margins, whether it is in front of or behind windows, the
 * space it keeps for itself, and whether it takes the keyboard. Used from
 * QML in place of the layer shell's own attached properties.
 * </summary>
 * <remarks>
 * PLAN.md sections 25.3 and 25.11. On Wayland every value is handed to the
 * layer shell library's C++ interface, exactly as the QML did before 3.5.0,
 * so the Plasma dock behaves as it did. On X11 there is no layer shell, and
 * this element does the layer shell's work itself:
 * - the window is marked as a dock, or as a utility window for the menu,
 *   through Qt's X11 interface, so the window manager draws no frame;
 * - it is placed and sized from the screen, the edges and the margins, inside
 *   the work area left by other panels when it keeps no space of its own
 *   (exclusiveZone 0), as the layer shell does;
 * - a positive exclusiveZone becomes _NET_WM_STRUT_PARTIAL, set only on an
 *   edge of the whole screen area, since a strut on an edge another monitor
 *   touches would take that monitor's space as well;
 * - the layer becomes Qt's stays on top or stays on bottom hint, and a dock
 *   that is behind windows is an ordinary frameless window kept below, off
 *   the task bar and pager, while it is, because Muffin keeps every dock type
 *   window above normal ones (docs/GOTCHAS.md, 79).
 * Every X11 value is set again whenever the window is shown, resized or moved
 * to another screen, whenever a value changes, and whenever Qt makes the
 * native window afresh, noticed by its id changing at an expose
 * (docs/GOTCHAS.md, 77), because the window manager reads some of them only
 * when a window is mapped.
 *
 * Must be declared inside the window it manages and given that window before
 * the window is first shown: on Wayland the layer shell has to know about a
 * window before its surface exists.
 * </remarks>
 */
#pragma once

#include <QMargins>
#include <QObject>
#include <QPointer>
#include <QQmlParserStatus>
#include <QQuickWindow>
#include <QRect>
#include <QtQml/qqmlregistration.h>

class QScreen;

/** <summary>QML element that places one window as a dock or a dock's menu.</summary> */
class DockSurface : public QObject, public QQmlParserStatus
{
    Q_OBJECT
    QML_ELEMENT
    Q_INTERFACES(QQmlParserStatus)

    /** <summary>The window placed. Set once, before it is shown.</summary> */
    Q_PROPERTY(QQuickWindow *window READ window WRITE setWindow NOTIFY windowChanged)
    /** <summary>Edges held to, a combination of the Anchor values.</summary> */
    Q_PROPERTY(int anchors READ anchors WRITE setAnchors NOTIFY changed)
    /** <summary>Gaps from the edges held to, in the window's own units.</summary> */
    Q_PROPERTY(int marginLeft READ marginLeft WRITE setMarginLeft NOTIFY changed)
    /** <summary>See marginLeft.</summary> */
    Q_PROPERTY(int marginTop READ marginTop WRITE setMarginTop NOTIFY changed)
    /** <summary>See marginLeft.</summary> */
    Q_PROPERTY(int marginRight READ marginRight WRITE setMarginRight NOTIFY changed)
    /** <summary>See marginLeft.</summary> */
    Q_PROPERTY(int marginBottom READ marginBottom WRITE setMarginBottom NOTIFY changed)
    /** <summary>In front of windows (Top) or behind them (Bottom).</summary> */
    Q_PROPERTY(Layer layer READ layer WRITE setLayer NOTIFY changed)
    /** <summary>Space kept for the window: positive keeps that much, 0 keeps clear of others' space, -1 ignores everyone's.</summary> */
    Q_PROPERTY(int exclusiveZone READ exclusiveZone WRITE setExclusiveZone NOTIFY changed)
    /** <summary>Whether the window takes the keyboard when it is given it.</summary> */
    Q_PROPERTY(bool keyboard READ keyboard WRITE setKeyboard NOTIFY changed)
    /** <summary>The layer shell's scope name, which tells the compositor what the surface is. Not used on X11.</summary> */
    Q_PROPERTY(QString scope READ scope WRITE setScope NOTIFY changed)
    /** <summary>Dock for the dock itself, Menu for the start menu: on X11 this decides the window's type.</summary> */
    Q_PROPERTY(Role role READ role WRITE setRole NOTIFY changed)
    /**
     * <summary>The screen the surface is on as the layer shell records it, or the window's screen on X11.</summary>
     * <remarks>Stands in for the layer shell's own "screen" property, which the start menu reads off the dock.</remarks>
     */
    Q_PROPERTY(QScreen *screen READ screen WRITE setScreen NOTIFY screenChanged)

public:
    /** <summary>Edges, to be combined.</summary> */
    enum Anchor { AnchorTop = 1, AnchorBottom = 2, AnchorLeft = 4, AnchorRight = 8 };
    Q_ENUM(Anchor)
    /** <summary>In front of or behind windows.</summary> */
    enum Layer { LayerTop, LayerBottom };
    Q_ENUM(Layer)
    /** <summary>What the window is.</summary> */
    enum Role { Dock, Menu };
    Q_ENUM(Role)

    /** <summary>Creates the element with nothing to place yet.</summary> <param name="parent">Usual QObject parent.</param> */
    explicit DockSurface(QObject *parent = nullptr);

    QQuickWindow *window() const { return m_window; }
    /** <summary>Sets the window to place and applies everything to it.</summary> <param name="window">The window, not yet shown.</param> */
    void setWindow(QQuickWindow *window);
    int anchors() const { return m_anchors; }
    /** <summary>Sets the edges held to.</summary> <param name="anchors">A combination of Anchor values.</param> */
    void setAnchors(int anchors);
    /** <summary>Sets the gap from the left edge, used when the left edge is held to.</summary> <param name="value">The gap, in the window's own units.</param> */
    void setMarginLeft(int value);
    int marginLeft() const { return m_marginLeft; }
    /** <summary>Sets the gap from the top edge, used when the top edge is held to.</summary> <param name="value">The gap, in the window's own units.</param> */
    void setMarginTop(int value);
    int marginTop() const { return m_marginTop; }
    /** <summary>Sets the gap from the right edge, used when the right edge is held to.</summary> <param name="value">The gap, in the window's own units.</param> */
    void setMarginRight(int value);
    int marginRight() const { return m_marginRight; }
    /** <summary>Sets the gap from the bottom edge, used when the bottom edge is held to.</summary> <param name="value">The gap, in the window's own units.</param> */
    void setMarginBottom(int value);
    int marginBottom() const { return m_marginBottom; }
    Layer layer() const { return m_layer; }
    /** <summary>Sets the layer.</summary> <param name="layer">LayerTop, in front of windows, or LayerBottom, behind them; on X11 behind also changes the window's type (docs/GOTCHAS.md, 79).</param> */
    void setLayer(Layer layer);
    int exclusiveZone() const { return m_zone; }
    /** <summary>Sets the space kept.</summary> <param name="zone">As the exclusiveZone property says.</param> */
    void setExclusiveZone(int zone);
    bool keyboard() const { return m_keyboard; }
    /** <summary>Sets whether the keyboard may be given to the window.</summary> <param name="keyboard">True for on demand, false for never.</param> */
    void setKeyboard(bool keyboard);
    QString scope() const { return m_scope; }
    /** <summary>Sets the layer shell scope name.</summary> <param name="scope">Such as "wobbledock".</param> */
    void setScope(const QString &scope);
    Role role() const { return m_role; }
    /** <summary>Sets what the window is.</summary> <param name="role">Dock or Menu.</param> */
    void setRole(Role role);
    /** <summary>The surface's screen.</summary> <returns>See the screen property.</returns> */
    QScreen *screen() const;
    /**
     * <summary>Puts the surface on a screen.</summary>
     * <param name="screen">The screen, or null for the compositor's choice.</param>
     * <remarks>For the start menu, which must be on its dock's screen. The dock's own screen is ScreenFollower's to set.</remarks>
     */
    void setScreen(QScreen *screen);

    /** <summary>Nothing to do until the whole element is read.</summary> */
    void classBegin() override {}
    /** <summary>Applies everything once QML has set every property.</summary> */
    void componentComplete() override;

Q_SIGNALS:
    /** <summary>The window was set.</summary> */
    void windowChanged();
    /** <summary>A placement value changed.</summary> */
    void changed();
    /** <summary>The surface's screen changed.</summary> */
    void screenChanged();

protected:
    /**
     * <summary>Watches the window for a new native window, which on X11 starts with none of what was set on the old one.</summary>
     * <param name="watched">The window.</param>
     * <param name="event">The event.</param>
     * <returns>Always false: the window still gets every event.</returns>
     * <remarks>Measured on 2nd December 2026 (PLAN.md section 25.11 item 6): Qt 6.4 makes the dock's native window afresh when it is first shown on some edges, without a surface event, so each expose compares the native window's id with the one last placed.</remarks>
     */
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    /** <summary>Hands every value to the layer shell, or places the window on X11.</summary> */
    void apply();
#ifdef WOBBLEDOCK_HAVE_X11
    /** <summary>The X11 half of apply(): type, flags, geometry and strut.</summary> */
    void applyX11();
    /**
     * <summary>The area the window is placed in, in the window's own units.</summary>
     * <param name="screen">The window's screen.</param>
     * <returns>The screen, or for exclusiveZone 0 the part of it the window manager's work area leaves.</returns>
     */
    QRect area(QScreen *screen) const;
    /**
     * <summary>Sets the strut for a positive exclusiveZone, or removes it.</summary>
     * <param name="screen">The window's screen.</param>
     * <remarks>Removed for a zone of 0 or less, for the menu, for anchors with no single edge, and where another screen lies beyond the edge, which is logged once per edge (docs/GOTCHAS.md, 80).</remarks>
     */
    void applyStrut(QScreen *screen);
#endif

    QPointer<QQuickWindow> m_window;
    int m_anchors = 0;
    int m_marginLeft = 0;
    int m_marginTop = 0;
    int m_marginRight = 0;
    int m_marginBottom = 0;
    Layer m_layer = LayerTop;
    /** <summary>The exclusiveZone property's value.</summary> */
    int m_zone = 0;
    bool m_keyboard = false;
    QString m_scope;
    Role m_role = Dock;
    QPointer<QScreen> m_screen;
    /** <summary>Whether QML has finished setting the properties; nothing is applied before.</summary> */
    bool m_complete = false;
    /** <summary>While apply() is moving the window, so its own geometry change does not start another round.</summary> */
    bool m_applying = false;
    /** <summary>Edges a strut was refused on, so the log says so once per edge.</summary> */
    int m_warnedStrut = 0;
    /** <summary>The native window last placed, so a new one is noticed. X11 only.</summary> */
    WId m_lastNative = 0;
    /** <summary>The strut last written, empty for none, so an unchanged one is not written again. X11 only.</summary> */
    QList<uint32_t> m_lastStrut;
    /** <summary>The native window m_lastStrut was written to; a new window gets its strut afresh.</summary> */
    uint32_t m_strutWindow = 0;
};
