/**
 * <summary>The show desktop button's link to the window manager, exposed to QML as DesktopToggle.</summary>
 * <remarks>
 * KWin offers, on the session bus at org.kde.KWin /KWin, a method
 * showDesktop(bool) and a property showingDesktop with a signal when it
 * changes. Those are all the KWin route uses. The dock asks; KWin does the work and
 * says when it is done, so the button shows the true state even when the
 * desktop was shown some other way. While not in use it holds no
 * connection and sends nothing, so a dock without the button costs
 * nothing. Since 3.5.0 (PLAN.md section 25.3), on X11 without KWin, such as
 * Cinnamon, the button uses the EWMH's _NET_SHOWING_DESKTOP instead: it asks
 * the window manager through the root window and reads the state back from
 * it, so it tells the truth there too. On any other window manager the
 * button does nothing and says so once in the log.
 * </remarks>
 */
#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

/** <summary>Shows and hides the desktop through KWin, or on X11 without KWin through _NET_SHOWING_DESKTOP.</summary> */
class DesktopToggle : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    /** <summary>Whether the button is in use. Switching it on picks the route, reads the window manager's state and starts listening; switching it off stops.</summary> */
    Q_PROPERTY(bool running READ running WRITE setRunning NOTIFY runningChanged)
    /** <summary>Whether the desktop is showing now, as the window manager last said.</summary> */
    Q_PROPERTY(bool showing READ showing NOTIFY showingChanged)

public:
    /**
     * <summary>Creates a toggle that is not in use.</summary>
     * <param name="parent">Usual QObject parent.</param>
     */
    explicit DesktopToggle(QObject *parent = nullptr);

    /** <summary>The running property's value.</summary> */
    bool running() const { return m_running; }
    /**
     * <summary>Starts or stops using the window manager.</summary>
     * <param name="running">True to read the state and listen; false to stop listening.</param>
     * <remarks>Starting picks the route once: KWin when org.kde.KWin is on the bus, the X11 standard on X11 without it. A KWin started later is not noticed until the button is switched off and on.</remarks>
     */
    void setRunning(bool running);
    /** <summary>The showing property's value.</summary> */
    bool showing() const { return m_showing; }

    /**
     * <summary>Asks the window manager to show the desktop if it is not, or to bring the windows back if it is.</summary>
     * <remarks>Does not wait for an answer. The showing property changes when the window manager says it has, by KWin's signal or by the root window's property.</remarks>
     */
    Q_INVOKABLE void toggle();

Q_SIGNALS:
    /** <summary>The toggle was put in use or taken out of it.</summary> */
    void runningChanged();
    /** <summary>The window manager started or stopped showing the desktop.</summary> */
    void showingChanged();

private Q_SLOTS:
    /**
     * <summary>Takes the window manager's word that the desktop is showing or not.</summary>
     * <param name="showing">What KWin, or the root window's property, said.</param>
     */
    void takeShowing(bool showing);

private:
    /** <summary>Asks KWin for its present state, without waiting. KWin route only.</summary> */
    void readState();

    /** <summary>Whether the toggle is in use.</summary> */
    bool m_running = false;
    /** <summary>What the window manager last said.</summary> */
    bool m_showing = false;
    /** <summary>Set once a failure has been logged, so it is said once.</summary> */
    bool m_warned = false;
    /** <summary>True while the X11 route is in use instead of KWin's bus interface. Decided when the button starts running.</summary> */
    bool m_ewmh = false;
    /** <summary>Reads _NET_SHOWING_DESKTOP from the root window. X11 route only.</summary> */
    void readEwmh();
};
