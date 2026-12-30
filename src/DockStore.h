/**
 * <summary>
 * Owns the settings file when there can be several docks: knows which docks
 * are in use, holds one settings object for each, and adds and removes them.
 * </summary>
 * <remarks>
 * PLAN.md sections 19.8 and 19.9. The rules are DockList's, which is tested
 * by itself; this class reads the file, keeps the objects in step with it,
 * and is the only writer of the two things that belong to the program and not
 * to a dock: the list of docks in use, "start with the session" with its
 * autostart entry, and since 3.3.0 the program's own tray icon, the option
 * to move Plasma's panel out of the way and what that panel was before, and
 * since 3.4.0 whether to look for new versions and which one the user said
 * "Not this version" to. Since 3.6.1 it also carries what each dock in a
 * stack is doing to the others of that stack (PLAN.md section 27), which is
 * never written to the file.
 *
 * A file from before several docks has one part, "Dock", and no list. It is
 * read as it stands and means one dock. Nothing new is written to it until a
 * second dock is added, so a version from before can still read it. The first
 * time such a file is met it is copied aside, once, and if that copy cannot
 * be made nothing at all is written to the file by this run.
 * </remarks>
 */
#pragma once

#include "DockList.h"
#include "DockSettings.h"

#include <QHash>
#include <QList>
#include <QObject>
#include <QRectF>
#include <QVariantList>
#include <QString>
#include <QStringList>
#include <QVariant>

class QFileSystemWatcher;

/**
 * <summary>The docks in use and what belongs to the program as a whole.</summary>
 * <remarks>The settings objects it hands out are its children and are destroyed with it, or when their dock is removed.</remarks>
 */
class DockStore : public QObject
{
    Q_OBJECT

    /** <summary>The settings objects of the docks in use, in order. For QML.</summary> */
    Q_PROPERTY(QList<QObject *> docks READ dockObjects NOTIFY docksChanged)
    /** <summary>Whether the program starts with the session. The program's, not any one dock's.</summary> */
    Q_PROPERTY(bool startWithSession READ startWithSession WRITE setStartWithSession NOTIFY startWithSessionChanged)
    /** <summary>Whether the program shows its own icon in the system tray. On unless switched off. The program's, not any one dock's.</summary> */
    Q_PROPERTY(bool trayIcon READ trayIcon WRITE setTrayIcon NOTIFY trayIconChanged)
    /** <summary>Whether Plasma's main panel is moved out of the docks' way while the program runs. Off unless switched on. The program's, not any one dock's.</summary> */
    Q_PROPERTY(bool hidePlasmaPanel READ hidePlasmaPanel WRITE setHidePlasmaPanel NOTIFY hidePlasmaPanelChanged)
    /** <summary>The edge Plasma's main panel is moved to while it is out of the way: "top", "bottom", "left" or "right". "top" unless set. The program's, not any one dock's.</summary> */
    Q_PROPERTY(QString plasmaPanelEdge READ plasmaPanelEdge WRITE setPlasmaPanelEdge NOTIFY plasmaPanelEdgeChanged)
    /** <summary>Whether the program looks for a new version once a day. On unless switched off. The program's, not any one dock's.</summary> */
    Q_PROPERTY(bool checkForUpdates READ checkForUpdates WRITE setCheckForUpdates NOTIFY checkForUpdatesChanged)
    /** <summary>The version the user said "Not this version" to, or empty. The program's, not any one dock's.</summary> */
    Q_PROPERTY(QString skippedUpdate READ skippedUpdate WRITE setSkippedUpdate NOTIFY skippedUpdateChanged)
    /** <summary>False when the settings file could not be copied aside and so is not written by this run.</summary> */
    Q_PROPERTY(bool writable READ writable CONSTANT)
    /**
     * <summary>A count that goes up whenever anything about stacked docks changes: which docks are stacked, or what one of them is doing.</summary>
     * <remarks>Only there to be read in a binding beside stackOnEdge, stackHeld or stackCovers, so that QML asks those again (PLAN.md section 27).</remarks>
     */
    Q_PROPERTY(int stackRevision READ stackRevision NOTIFY stacksChanged)

public:
    /**
     * <summary>Opens the settings file and makes a settings object for each dock in use.</summary>
     * <param name="filePath">Where the settings file lives. Its folder is created if needed.</param>
     * <param name="autostartPath">Where the autostart entry lives, or empty to leave session start alone entirely.</param>
     * <param name="execPath">Absolute path of the program to start with the session. Only used with autostartPath.</param>
     * <param name="parent">Usual QObject parent.</param>
     * <remarks>A file that does not list its docks yet is copied aside first, as copyAsidePath says where.</remarks>
     */
    explicit DockStore(const QString &filePath, const QString &autostartPath = QString(), const QString &execPath = QString(),
                       QObject *parent = nullptr);

    /**
     * <summary>Where a settings file is copied to before it is first written with several docks in mind.</summary>
     * <param name="filePath">The settings file.</param>
     * <returns>The same path with ".before-3.0.0" added.</returns>
     */
    static QString copyAsidePath(const QString &filePath);

    /** <summary>The settings objects of the docks in use, in order.</summary> */
    QList<DockSettings *> docks() const { return m_docks; }
    /** <summary>The same objects, as QML takes them.</summary> */
    QList<QObject *> dockObjects() const;
    /** <summary>The names of the parts of the docks in use, in order.</summary> */
    QStringList inUse() const;

    bool startWithSession() const { return m_startWithSession; }
    /**
     * <summary>Turns starting with the session on or off, saves, and updates the autostart entry.</summary>
     * <param name="start">True to start at login.</param>
     */
    void setStartWithSession(bool start);

    /** <summary>The trayIcon property's value.</summary> */
    bool trayIcon() const { return m_trayIcon; }
    /**
     * <summary>Shows or hides the program's tray icon, and saves.</summary>
     * <param name="shown">True to show it.</param>
     */
    void setTrayIcon(bool shown);

    /** <summary>The hidePlasmaPanel property's value.</summary> */
    bool hidePlasmaPanel() const { return m_hidePlasmaPanel; }
    /**
     * <summary>Switches moving Plasma's panel out of the way on or off, and saves. PlasmaPanel carries it out.</summary>
     * <param name="hide">True to move it out of the way.</param>
     */
    void setHidePlasmaPanel(bool hide);

    /** <summary>The plasmaPanelEdge property's value.</summary> */
    QString plasmaPanelEdge() const { return m_plasmaPanelEdge; }
    /**
     * <summary>Chooses the edge Plasma's panel hides on while it is out of the way, and saves. PlasmaPanel carries it out, moving a panel already out of the way to the new edge.</summary>
     * <param name="edge">"top", "bottom", "left" or "right"; anything else is taken as "top", by PanelRules::cleanHideEdge.</param>
     */
    void setPlasmaPanelEdge(const QString &edge);

    /** <summary>The checkForUpdates property's value.</summary> */
    bool checkForUpdates() const { return m_checkForUpdates; }
    /**
     * <summary>Switches the daily look for a new version on or off, and saves. Updater carries it out.</summary>
     * <param name="check">True to look.</param>
     */
    void setCheckForUpdates(bool check);

    /** <summary>The skippedUpdate property's value.</summary> */
    QString skippedUpdate() const { return m_skippedUpdate; }
    /**
     * <summary>Remembers the version the user does not want offered again, and saves at once.</summary>
     * <param name="version">Such as "3.4.0"; empty to forget, which takes the key out of the file.</param>
     * <remarks>Only that one version is passed over: UpdateRules::shouldOffer offers any newer one.</remarks>
     */
    void setSkippedUpdate(const QString &version);

    /**
     * <summary>What Plasma's panels were before they were moved out of the way, as PanelRules::encodeSaved wrote it.</summary>
     * <returns>Empty when nothing has been moved, or everything has been put back.</returns>
     * <remarks>Kept in the file, so that it outlives a program that was stopped without quitting.</remarks>
     */
    QString plasmaPanelSaved() const { return m_plasmaPanelSaved; }
    /**
     * <summary>Remembers, or forgets, what Plasma's panels were before they were moved, and saves at once.</summary>
     * <param name="saved">The text to keep; empty to forget.</param>
     * <remarks>Kept in memory only when the file may not be written.</remarks>
     */
    void setPlasmaPanelSaved(const QString &saved);
    /** <summary>What Cinnamon's panels were before they were moved out of the way, as CinnamonPanelRules::encodeSaved wrote it.</summary> <returns>The record, empty when nothing is moved. Apart from Plasma's, whose panels have other numbers.</returns> */
    QString cinnamonPanelSaved() const { return m_cinnamonPanelSaved; }
    /** <summary>Remembers, or forgets, what Cinnamon's panels were, and saves at once.</summary> <param name="saved">The record, or empty to forget it.</param> */
    void setCinnamonPanelSaved(const QString &saved);

    bool writable() const { return m_writable; }

    /**
     * <summary>Adds a dock.</summary>
     * <returns>The new dock's settings object, or null when the file may not be written.</returns>
     * <remarks>
     * A dock removed earlier comes back as it was, the lowest numbered
     * first. Otherwise the dock is new: the defaults, nothing pinned, on the
     * bottom edge of the desktop's first screen, or the top edge if a dock
     * is already on that bottom edge.
     * </remarks>
     */
    Q_INVOKABLE QObject *addDock();

    /**
     * <summary>Whether a dock may be removed: it is in use, it is not the only one, and the file may be written.</summary>
     * <param name="dock">A settings object this store handed out.</param>
     */
    Q_INVOKABLE bool mayRemove(QObject *dock) const;

    /**
     * <summary>Takes a dock out of use.</summary>
     * <param name="dock">A settings object this store handed out.</param>
     * <returns>True when it was removed.</returns>
     * <remarks>Its part of the file is left as it is, so that adding a dock later brings it back. The settings object is kept, out of use, for as long as the store lives, so that nothing holding it is left with a dead object; it is the same object that comes back if the dock is added again.</remarks>
     */
    Q_INVOKABLE bool removeDock(QObject *dock);

    /**
     * <summary>Records where a dock's surface really is and how deep the dock reaches, for working out reserved space.</summary>
     * <param name="dock">A settings object this store handed out.</param>
     * <param name="screenName">The name of the screen the surface is on, as the desktop gives it.</param>
     * <param name="depth">How far the dock reaches in from its edge, in pixels.</param>
     * <remarks>Each dock's window calls this when it appears and whenever either value changes. The screen is the real one, so that a dock set to "the desktop's first screen" and a dock set to that screen by name count as sharing it.</remarks>
     */
    Q_INVOKABLE void setPlacement(QObject *dock, const QString &screenName, int depth);

    /**
     * <summary>Records how deep a dock reaches, without yet saying which screen its surface is on.</summary>
     * <param name="dock">A settings object this store handed out.</param>
     * <param name="depth">How far the dock reaches in from its edge, in pixels.</param>
     * <remarks>For a window that has been made but not yet put on its screen: until it reports from there, the screen its settings name stands in, which is right far more often than whatever screen the window happens to be made on.</remarks>
     */
    Q_INVOKABLE void setDepth(QObject *dock, int depth);

    /**
     * <summary>What a dock's surface is to be told about reserved space.</summary>
     * <param name="dock">A settings object this store handed out.</param>
     * <returns>
     * Above 0 to reserve that many pixels along its edge, 0 for a plain
     * surface, -1 to ignore every reservation. Worked out for all the docks
     * in use together (DockList::reservations), so that docks sharing an
     * edge sit side by side. 0 for an object that is not a dock in use.
     * </returns>
     */
    Q_INVOKABLE int zoneFor(QObject *dock) const;

    /**
     * <summary>Records where a dock's strip at rest lies along its edge, for working out which docks are stacked.</summary>
     * <param name="dock">A settings object this store handed out.</param>
     * <param name="start">Where the strip begins along the edge, in surface pixels.</param>
     * <param name="length">How long it is.</param>
     */
    Q_INVOKABLE void setSpan(QObject *dock, qreal start, qreal length);

    /**
     * <summary>Records what a dock is doing, for the other docks of its stack.</summary>
     * <param name="dock">A settings object this store handed out.</param>
     * <param name="onEdge">The pointer, or a drag, is on this dock's own edge strip.</param>
     * <param name="held">This dock is in use: the pointer over it while it shows, a menu or the settings window open on it, or a drag.</param>
     * <param name="area">
     * The rectangle this dock takes the pointer on while showing, in edge
     * coordinates: x along the edge as on the surface, y the distance from
     * the screen edge to the rectangle's side nearest it. Empty while hidden.
     * </param>
     * <remarks>Announces only a real change, and only when the dock is in a stack, so a dock alone costs nothing.</remarks>
     */
    Q_INVOKABLE void setActivity(QObject *dock, bool onEdge, bool held, const QRectF &area);

    /**
     * <summary>Whether the pointer is on the edge strip of any other dock in this dock's stack.</summary>
     * <param name="dock">A settings object this store handed out.</param>
     * <returns>False for a dock in no stack.</returns>
     * <remarks>Only one surface gets the pointer where several strips lie on top of one another, so this is how every dock of a stack hears of it.</remarks>
     */
    Q_INVOKABLE bool stackOnEdge(QObject *dock) const;

    /**
     * <summary>Whether any other dock in this dock's stack is in use.</summary>
     * <param name="dock">A settings object this store handed out.</param>
     * <returns>False for a dock in no stack.</returns>
     */
    Q_INVOKABLE bool stackHeld(QObject *dock) const;

    /**
     * <summary>The areas of the showing docks in this dock's stack that lie nearer the screen edge than it does, in edge coordinates.</summary>
     * <param name="dock">A settings object this store handed out.</param>
     * <returns>Rectangles, for cutting out of this dock's own input region. Empty for a dock in no stack.</returns>
     * <remarks>Nearer means a smaller edgeDistance, or the same distance and earlier in the list of docks, so that of any two docks exactly one gives way. The nearer dock never gives way to the farther, even where its zoomed icons reach into it.</remarks>
     */
    Q_INVOKABLE QVariantList stackCovers(QObject *dock) const;

    /**
     * <summary>DockList::subtract, for QML.</summary>
     * <param name="area">The rectangle to cut from.</param>
     * <param name="holes">Rectangles to take away; anything in the list that is not a rectangle is passed over.</param>
     * <returns>The rectangles left.</returns>
     */
    Q_INVOKABLE QVariantList subtract(const QRectF &area, const QVariantList &holes) const;

    /**
     * <summary>DockList::edgeFlip, for QML.</summary>
     * <param name="r">The rectangle, in either frame.</param>
     * <param name="atTop">Whether the dock is drawn with its screen edge at y = 0.</param>
     * <param name="depth">How deep the dock's frame is.</param>
     * <returns>The rectangle in the other frame.</returns>
     */
    Q_INVOKABLE QRectF edgeFlip(const QRectF &r, bool atTop, qreal depth) const { return DockList::edgeFlip(r, atTop, depth); }

    /** <summary>The stackRevision property's value.</summary> */
    int stackRevision() const { return m_stackRevision; }

    /**
     * <summary>Reads the file again: the list of docks, every dock in use, "start with the session", the tray icon, the panel option and the two update keys.</summary>
     * <remarks>Used when the file is edited while the program runs. Reading back the program's own write changes nothing and announces nothing. If the file has gone, it is written again in full from what the program holds, so that a later change to one dock cannot leave the others out.</remarks>
     */
    void reload();

    /**
     * <summary>Starts watching the file so that edits made in an editor take effect at once.</summary>
     * <remarks>Needs a running application object, which is why it is not done in the constructor.</remarks>
     */
    void watchFile();

Q_SIGNALS:
    /** <summary>A dock was added or removed.</summary> */
    void docksChanged();
    /** <summary>"Start with the session" changed.</summary> */
    void startWithSessionChanged();
    /** <summary>The tray icon was switched on or off, by a setter or by a reload.</summary> */
    void trayIconChanged();
    /** <summary>Moving Plasma's panel out of the way was switched on or off, by a setter or by a reload.</summary> */
    void hidePlasmaPanelChanged();
    /** <summary>The edge Plasma's panel hides on changed, by a setter or by a reload.</summary> */
    void plasmaPanelEdgeChanged();
    /** <summary>Looking for new versions was switched on or off, by a setter or by a reload.</summary> */
    void checkForUpdatesChanged();
    /** <summary>The version passed over changed, by a setter or by a reload.</summary> */
    void skippedUpdateChanged();
    /** <summary>What some dock's surface is to be told about reserved space changed. Every surface asks again.</summary> */
    void zonesChanged();
    /** <summary>Which docks are stacked, or what one of them is doing, changed. Every dock asks again.</summary> */
    void stacksChanged();

private:
    /**
     * <summary>Gives the settings object for one part: the one kept from before if the dock was in use earlier in this run, else a new one.</summary>
     * <param name="part">The dock's part of the file.</param>
     * <returns>The object, which is this store's child. It is not put in the list of docks in use; the caller does that.</returns>
     */
    DockSettings *make(const QString &part);
    /**
     * <summary>Writes the list of docks in use.</summary>
     * <returns>False when the file could not be written.</returns>
     * <remarks>Not written when it is the one dock a file without a list already means and the file has no list: such a file stays as an older version wrote it.</remarks>
     */
    bool writeList();
    /** <summary>The names of every part the file holds.</summary> */
    QStringList partsInFile() const;
    /** <summary>Writes every dock in use, the list, "start with the session" and the program's own keys to a file that has gone missing.</summary> */
    void writeEverything();
    /** <summary>Works the reserved space out again for every dock in use, and announces it if any answer changed.</summary> */
    void workOutZones();
    /** <summary>Works out again which docks are stacked, and announces it if that changed.</summary> */
    void workOutStacks();
    /** <summary>The stack a dock is in, by its part: the part of the first dock of the stack, or empty for none.</summary> */
    QString stackOf(const QString &part) const;
    /** <summary>Counts up and announces a change to stacked docks.</summary> */
    void bumpStacks();

    /** <summary>The settings file.</summary> */
    QString m_filePath;
    /** <summary>Where the autostart entry lives; empty to leave session start alone.</summary> */
    QString m_autostartPath;
    /** <summary>The program the autostart entry starts.</summary> */
    QString m_execPath;
    /** <summary>Watches the file and its folder once watchFile() has been called.</summary> */
    QFileSystemWatcher *m_watcher = nullptr;
    /** <summary>The docks in use, in the order the file lists them. Children of this store.</summary> */
    QList<DockSettings *> m_docks;
    /** <summary>Every settings object made in this run, in use or not. None is destroyed before the store is, so a pointer to one never goes dead.</summary> */
    QList<DockSettings *> m_made;
    /** <summary>The screen each dock's surface is really on, by the dock's part, as its window last reported.</summary> */
    QHash<QString, QString> m_screens;
    /** <summary>How deep each dock reaches in from its edge, by the dock's part, as its window last reported.</summary> */
    QHash<QString, int> m_depths;
    /** <summary>What each dock's surface is told about reserved space, by the dock's part.</summary> */
    QHash<QString, int> m_zones;
    /** <summary>Where each dock's strip lies along its edge, by the dock's part: start and length.</summary> */
    QHash<QString, QPair<qreal, qreal>> m_spans;
    /** <summary>What one dock last said it was doing.</summary> */
    struct Activity {
        bool onEdge = false;
        bool held = false;
        QRectF area;
        /** <summary>Field by field, so that an unchanged report is told apart.</summary> */
        bool operator==(const Activity &o) const { return onEdge == o.onEdge && held == o.held && area == o.area; }
    };
    /** <summary>What each dock is doing, by its part.</summary> */
    QHash<QString, Activity> m_activity;
    /** <summary>The stack each dock in use is in, by its part: the first dock's part, or nothing for a dock in no stack.</summary> */
    QHash<QString, QString> m_stacks;
    /** <summary>See the stackRevision property.</summary> */
    int m_stackRevision = 0;
    /** <summary>Whether the program starts with the session.</summary> */
    bool m_startWithSession = true;
    /** <summary>False when the file could not be copied aside; nothing is then ever written by this run.</summary> */
    bool m_writable = true;
    /** <summary>Whether the program shows its tray icon.</summary> */
    bool m_trayIcon = true;
    /** <summary>Whether Plasma's main panel is moved out of the way.</summary> */
    bool m_hidePlasmaPanel = false;
    /** <summary>The edge Plasma's main panel is moved to: always one of top, bottom, left and right.</summary> */
    QString m_plasmaPanelEdge = QStringLiteral("top");
    /** <summary>Whether the program looks for new versions.</summary> */
    bool m_checkForUpdates = true;
    /** <summary>The version passed over, or empty.</summary> */
    QString m_skippedUpdate;
    /** <summary>What Plasma's panels were before being moved; empty when nothing is moved.</summary> */
    QString m_plasmaPanelSaved;
    /** <summary>What Cinnamon's panels were before being moved; empty when nothing is moved.</summary> */
    QString m_cinnamonPanelSaved;
    /**
     * <summary>Writes one of the program's own keys at once, when the file may be written.</summary>
     * <param name="key">The key, in the program's part.</param>
     * <param name="value">The value.</param>
     */
    void writeProgramKey(const QString &key, const QVariant &value);
};
