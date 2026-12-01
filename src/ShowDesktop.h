/**
 * <summary>The show desktop button's link to the window manager, exposed to QML as DesktopToggle.</summary>
 * <remarks>
 * KWin offers, on the session bus at org.kde.KWin /KWin, a method
 * showDesktop(bool) and a property showingDesktop with a signal when it
 * changes. Those are all this uses. The dock asks; KWin does the work and
 * says when it is done, so the button shows the true state even when the
 * desktop was shown some other way. While not in use it holds no
 * connection and sends nothing, so a dock without the button costs
 * nothing. Only KWin is spoken to: on another window manager the button
 * does nothing and says so once in the log.
 * </remarks>
 */
#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

/** <summary>Shows and hides the desktop through KWin.</summary> */
class DesktopToggle : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    /** <summary>Whether the button is in use. Switching it on reads KWin's state and starts listening; switching it off stops.</summary> */
    Q_PROPERTY(bool running READ running WRITE setRunning NOTIFY runningChanged)
    /** <summary>Whether KWin is showing the desktop now, as it last said.</summary> */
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
     * <summary>Starts or stops using KWin.</summary>
     * <param name="running">True to read the state and listen; false to stop listening.</param>
     */
    void setRunning(bool running);
    /** <summary>The showing property's value.</summary> */
    bool showing() const { return m_showing; }

    /**
     * <summary>Asks KWin to show the desktop if it is not, or to bring the windows back if it is.</summary>
     * <remarks>Does not wait for an answer. The showing property changes when KWin says it has.</remarks>
     */
    Q_INVOKABLE void toggle();

Q_SIGNALS:
    /** <summary>The toggle was put in use or taken out of it.</summary> */
    void runningChanged();
    /** <summary>KWin started or stopped showing the desktop.</summary> */
    void showingChanged();

private Q_SLOTS:
    /**
     * <summary>Takes KWin's word that the desktop is showing or not.</summary>
     * <param name="showing">What KWin said.</param>
     */
    void takeShowing(bool showing);

private:
    /** <summary>Asks KWin for its present state, without waiting.</summary> */
    void readState();

    /** <summary>Whether the toggle is in use.</summary> */
    bool m_running = false;
    /** <summary>What KWin last said.</summary> */
    bool m_showing = false;
    /** <summary>Set once a failure has been logged, so it is said once.</summary> */
    bool m_warned = false;
};
