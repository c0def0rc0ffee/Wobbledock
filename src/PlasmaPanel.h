/**
 * <summary>Moves Plasma's main panel out of the docks' way while the program runs, and puts it back, through Plasma's own desktop scripting on the session bus.</summary>
 * <remarks>
 * The rules, what to move, where, and what to remember, are PanelRules',
 * tested on their own; this class only runs the scripts and follows the
 * store's option. What the panels were is written to the settings file
 * before anything is moved, so a program that is stopped without quitting,
 * as at logging out, leaves the panel out of the way for the next start,
 * which then puts it back if the option has been switched off meanwhile.
 * Quitting the program, or switching the option off, puts it back at once.
 * Only a panel whose state was written down is ever moved, and nothing is
 * moved while the settings file may not be written.
 * The edge the panel hides on is the store's too; changing it while the
 * panel is out of the way moves the panel to the new edge, and the record
 * of what it was before is kept as it is.
 * Plasma may start after the program, or be restarted; the bus is watched
 * for it, and the option is carried out again when it appears.
 * </remarks>
 */
#pragma once

#include <QObject>
#include <QString>

#include <functional>

class DockStore;
class QDBusServiceWatcher;

/** <summary>Carries out the store's "move Plasma's panel out of the way" option, on the edge the store names.</summary> */
class PlasmaPanel : public QObject
{
    Q_OBJECT

public:
    /**
     * <summary>Follows a store's option. Does nothing until start() is called.</summary>
     * <param name="store">The store holding the option and the record of what the panels were. Must outlive this object.</param>
     * <param name="verbose">Whether to log what is done, for testing.</param>
     * <param name="parent">Usual QObject parent.</param>
     */
    explicit PlasmaPanel(DockStore *store, bool verbose, QObject *parent = nullptr);

    /** <summary>Starts watching for Plasma and the option, and carries out the option now.</summary> */
    void start();

    /**
     * <summary>Puts the panels back as they were, waiting for Plasma to answer, and forgets the record if it did.</summary>
     * <remarks>For the program quitting, when there is no later to wait for. Waits at most two seconds. Does nothing when nothing was moved.</remarks>
     */
    void putBackNow();

private:
    /** <summary>Moves the panels out of the way, or puts them back, as the option now says. Runs again afterwards if asked while busy.</summary> */
    void sync();
    /**
     * <summary>Runs a desktop script in Plasma without waiting.</summary>
     * <param name="script">The script.</param>
     * <param name="done">Called with whether Plasma ran it and what the script printed.</param>
     */
    void runScript(const QString &script, const std::function<void(bool, const QString &)> &done);
    /** <summary>A step of sync() has finished: frees it for the next, and runs it again if that was asked for meanwhile.</summary> */
    void finished();

    /** <summary>The store holding the option and the record.</summary> */
    DockStore *m_store;
    /** <summary>Whether to log what is done.</summary> */
    bool m_verbose;
    /** <summary>Watches for Plasma's shell appearing on the bus.</summary> */
    QDBusServiceWatcher *m_watcher = nullptr;
    /** <summary>Whether a step is waiting for Plasma's answer.</summary> */
    bool m_busy = false;
    /** <summary>Whether sync() was asked for while a step was under way.</summary> */
    bool m_again = false;
};
