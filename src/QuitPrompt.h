/**
 * <summary>Asks "are you sure?" before the program quits from one of its own Quit entries.</summary>
 * <remarks>
 * Both "Quit Wobbledock" entries, the dock's right click menu and the tray
 * icon's menu, come here instead of quitting at once. A dock may be the only
 * thing on the desktop that starts programs, Plasma's panel having been moved
 * out of the way or removed, so a slip of the pointer on Quit would leave no
 * way back but a terminal. The question is a window of its own, never
 * attached to the dock: on Wayland the dock is a layer shell surface that an
 * ordinary window cannot belong to, and the same is done on X11 so that the
 * question behaves alike on both. It does not block: ask() returns at once
 * and the program quits later, or not at all.
 *
 * Only a quit a person asked for from a menu is questioned. The updater's
 * restart after an install, the timed quit of a demonstration run and a
 * stop from outside (a signal, the session ending) never come here.
 * </remarks>
 */
#pragma once

#include <QObject>
#include <QPointer>

class QMessageBox;

/**
 * <summary>The question shown before quitting, for QML as the root's "quitPrompt".</summary>
 * <remarks>One question at a time: asking again while it is open brings that one forward.</remarks>
 */
class QuitPrompt : public QObject
{
    Q_OBJECT

public:
    /**
     * <summary>Makes the prompt. Nothing is shown until ask().</summary>
     * <param name="parent">Usual QObject parent.</param>
     */
    explicit QuitPrompt(QObject *parent = nullptr);
    /** <summary>Closes the question if it is still open, without quitting on its account.</summary> */
    ~QuitPrompt() override;

    /**
     * <summary>Shows the question, or brings it forward if it is already open.</summary>
     * <remarks>Returns at once. Choosing Quit ends the program through Qt's ordinary quit, so everything that follows a quit, such as putting the desktop's panel back, still happens. Cancel, Escape and closing the window all leave the program running; Cancel is the button Enter presses unless the person has moved to the other.</remarks>
     */
    Q_INVOKABLE void ask();

private:
    /** <summary>The question while it is open; null otherwise. It removes itself when closed.</summary> */
    QPointer<QMessageBox> m_box;
};
