/**
 * <summary>
 * Puts the dock window on the right screen and keeps it there as screens
 * are reordered, added or removed.
 * </summary>
 * <remarks>
 * The right screen is the one the user has named in the settings, when it
 * is connected, and otherwise the first one in Plasma's own order
 * (OutputOrder).
 * Where that order is not available, because the program was built without
 * the protocol or the compositor does not offer it, the dock falls back to
 * Qt's primary screen and says so once on the log. The window must start
 * hidden: a layer shell surface is tied to its screen when it is created,
 * so the screen is chosen first and the window shown afterwards, and a
 * later move is done by hiding, moving and showing again. On X11 (PLAN.md
 * section 25.3) there is no layer shell: the window is simply given the
 * screen, and DockSurface places it there, without hiding it.
 * </remarks>
 */
#pragma once

#include <QObject>
#include <QPointer>
#include <QString>
#include <QTimer>

class QQuickWindow;
class QScreen;
class OutputOrder;

/** <summary>Owns the decision of which screen one window lives on.</summary> */
class ScreenFollower : public QObject
{
    Q_OBJECT

public:
    /**
     * <summary>Starts following. The window is shown as soon as the screen is known.</summary>
     * <param name="window">The dock window, created hidden. Must outlive this object.</param>
     * <param name="parent">Usual QObject parent.</param>
     * <remarks>
     * Waits a short time for the compositor's screen order before falling
     * back, so the dock does not flash up on one screen and jump to another.
     * </remarks>
     */
    explicit ScreenFollower(QQuickWindow *window, QObject *parent = nullptr);
    /** <summary>Deletes the screen order listener, which has no QObject parent.</summary> */
    ~ScreenFollower() override;

    /**
     * <summary>Names the screen the user has chosen, and moves the dock there if it is connected.</summary>
     * <param name="name">A screen's name as the desktop reports it, or empty for the first screen in the desktop's own order.</param>
     * <remarks>
     * A name that matches no connected screen is remembered, not rejected:
     * the dock uses the desktop's first screen for now and moves when a
     * screen of that name is added. Does nothing to the surface when the
     * screen wanted is the one the dock is already on.
     * </remarks>
     */
    void setPreferredScreen(const QString &name);

    /**
     * <summary>Hides the window and shows it again in place.</summary>
     * <remarks>For changes a layer shell surface cannot take while it exists, such as moving to the other edge. Does nothing if the window is gone or not yet showing, since the next show will pick the change up anyway.</remarks>
     */
    void recreate();

    /** <summary>Whether this build can read Plasma's screen order at all.</summary> */
    static bool builtWithOutputOrder();

private:
    /** <summary>The screen the dock should be on right now. Never null while any screen exists.</summary> */
    QScreen *wantedScreen() const;
    /** <summary>Moves the window to the wanted screen if it is elsewhere, and makes sure it is shown.</summary> */
    void place();

    QPointer<QQuickWindow> m_window;
    /** <summary>The user's chosen screen name. Empty means follow the desktop's order.</summary> */
    QString m_preferred;
    /** <summary>Owned here and deleted in the destructor. Null when built without the protocol.</summary> */
    OutputOrder *m_order = nullptr;
    QTimer m_fallbackTimer;
    bool m_warned = false;
};
