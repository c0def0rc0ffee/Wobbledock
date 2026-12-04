/**
 * <summary>
 * The dock's window list on X11: pinned launchers and running applications,
 * one row each, with the same calls and role names as Plasma's task manager
 * model, so TaskSource.qml uses either without knowing which.
 * </summary>
 * <remarks>
 * PLAN.md sections 25.3 and 25.11 item 4. Made by Platform::newX11Tasks
 * only when the session is X11. It reads the window manager's standard
 * properties (_NET_CLIENT_LIST, _NET_ACTIVE_WINDOW, _NET_WM_STATE and the
 * rest) and hears about their changes through X11Atoms: it never polls.
 *
 * Rows behave as the task manager's do with the settings the dock gives it:
 * grouped by application, in manual order, a launcher keeping its place
 * when its application starts. Rows are, at first, the launchers in their
 * list's order and then running applications that are not pinned, in the
 * order they appeared. A drag reorders rows freely; syncLaunchers then makes
 * the launcher list follow. Pinning a running application turns its row
 * into a launcher row where it stands, and unpinning a running one turns it
 * back. Which launcher a window belongs to is WindowMatch's rule.
 *
 * Left out: windows that ask to stay off task bars, windows that are not
 * normal or dialog windows, and this program's own windows. A group's
 * windows are not offered as child rows: activating a group raises the one
 * most recently active, as the dock's left click asks.
 * </remarks>
 */
#pragma once

#include <QAbstractListModel>
#include <QHash>
#include <QIcon>
#include <QList>
#include <QRect>
#include <QSet>
#include <QString>
#include <QTimer>
#include <QStringList>
#include <QUrl>

#include <cstdint>

class X11Atoms;

/** <summary>The X11 window list model.</summary> */
class X11Tasks : public QAbstractListModel
{
    Q_OBJECT

    /** <summary>Number of rows.</summary> */
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    /** <summary>Pinned launcher addresses in dock order, as the settings hold them.</summary> */
    Q_PROPERTY(QStringList launcherList READ launcherList WRITE setLauncherList NOTIFY launcherListChanged)
    /** <summary>Whether only windows on screenGeometry are listed.</summary> */
    Q_PROPERTY(bool filterByScreen READ filterByScreen WRITE setFilterByScreen NOTIFY filterChanged)
    /** <summary>The dock's screen, in Qt's logical units over the whole desktop, for filterByScreen.</summary> */
    Q_PROPERTY(QRect screenGeometry READ screenGeometry WRITE setScreenGeometry NOTIFY filterChanged)

public:
    /** <summary>The role numbers. Their names are the task manager's, which is what the QML reads.</summary> */
    enum Role {
        IsGroupParent = Qt::UserRole + 1,
        IsWindow,
        IsActive,
        IsLauncher,
        LauncherUrlWithoutIcon,
    };

    /** <summary>Starts listening and reads the windows open now.</summary> <param name="parent">Usual QObject parent.</param> */
    explicit X11Tasks(QObject *parent = nullptr);

    /** <summary>Rows in the list.</summary> <param name="parent">Must be invalid: the list is flat.</param> <returns>The number of rows.</returns> */
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    /**
     * <summary>One value of one row.</summary>
     * <param name="index">The row.</param>
     * <param name="role">Qt::DecorationRole for the icon, or one of Role.</param>
     * <returns>The value, or nothing for an unknown row or role.</returns>
     */
    QVariant data(const QModelIndex &index, int role) const override;
    /** <summary>The role names QML reads.</summary> <returns>"decoration" and the Role names.</returns> */
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return rowCount(); }
    QStringList launcherList() const { return m_launchers; }
    /**
     * <summary>Replaces the launcher list.</summary>
     * <param name="list">Launcher addresses in dock order.</param>
     * <remarks>Rows are laid out afresh: launchers first, in this order, then running applications.</remarks>
     */
    void setLauncherList(const QStringList &list);
    bool filterByScreen() const { return m_filterByScreen; }
    /** <summary>Switches the screen filter.</summary> <param name="on">True to list only windows on screenGeometry.</param> */
    void setFilterByScreen(bool on);
    QRect screenGeometry() const { return m_screen; }
    /** <summary>Sets the dock's screen for the filter.</summary> <param name="geometry">The screen in logical units.</param> */
    void setScreenGeometry(const QRect &geometry);

    /**
     * <summary>An index for a row, the way the task manager offers one.</summary>
     * <param name="row">The row.</param>
     * <param name="childRow">Ignored: there are no child rows, and the row itself stands for its first window.</param>
     * <returns>The row's index, invalid when the row does not exist.</returns>
     */
    Q_INVOKABLE QModelIndex makeModelIndex(int row, int childRow = -1) const;
    /** <summary>A row's launcher address.</summary> <param name="row">The row.</param> <returns>The address as text, empty when none.</returns> */
    Q_INVOKABLE QString launcherUrlAt(int row) const;
    /** <summary>Brings the row's window forward, or starts the application when it has none.</summary> <param name="index">The row.</param> */
    Q_INVOKABLE void requestActivate(const QModelIndex &index);
    /** <summary>Minimises the row's windows when one of them is at the front, or brings it forward otherwise.</summary> <param name="index">The row.</param> */
    Q_INVOKABLE void requestToggleMinimized(const QModelIndex &index);
    /** <summary>Starts another instance of the row's application.</summary> <param name="index">The row.</param> */
    Q_INVOKABLE void requestNewInstance(const QModelIndex &index);
    /** <summary>Asks every window of the row to close.</summary> <param name="index">The row.</param> */
    Q_INVOKABLE void requestClose(const QModelIndex &index);
    /** <summary>Where a launcher is in the list.</summary> <param name="url">The address.</param> <returns>Its place, or -1 when not pinned.</returns> */
    Q_INVOKABLE int launcherPosition(const QUrl &url) const;
    /** <summary>Pins a launcher at the end of the list.</summary> <param name="url">The address.</param> <returns>True when it was added; false when it was already pinned or names no installed entry, since such a pin would have no row to show or unpin it by.</returns> */
    Q_INVOKABLE bool requestAddLauncher(const QUrl &url);
    /** <summary>Unpins a launcher.</summary> <param name="url">The address.</param> <returns>True when it was in the list.</returns> */
    Q_INVOKABLE bool requestRemoveLauncher(const QUrl &url);
    /** <summary>Moves a row.</summary> <param name="from">Its row now.</param> <param name="to">The row wanted.</param> <returns>True when it moved.</returns> */
    Q_INVOKABLE bool move(int from, int to);
    /** <summary>Makes the launcher list follow the order the launcher rows are now in.</summary> */
    Q_INVOKABLE void syncLaunchers();

Q_SIGNALS:
    /** <summary>The number of rows changed.</summary> */
    void countChanged();
    /** <summary>The launcher list changed.</summary> */
    void launcherListChanged();
    /** <summary>The screen filter or its screen changed.</summary> */
    void filterChanged();

private:
    /** <summary>What is known about one client window.</summary> */
    struct Win {
        /** <summary>Its id.</summary> */
        uint32_t id = 0;
        /** <summary>The launcher entry it belongs to, or empty.</summary> */
        QString entryId;
        /** <summary>Which group it is in: "entry:" and the entry id, or "class:" and its WM_CLASS class.</summary> */
        QString group;
        /** <summary>Its own icon from _NET_WM_ICON, used when it has no entry.</summary> */
        QIcon icon;
        /** <summary>Whether it is listed at all.</summary> */
        bool listed = false;
        /** <summary>The client window's place, from the root's top left, in the X server's pixels, for the screen filter. Not the frame the window manager draws round it.</summary> */
        QRect geometry;
    };
    /** <summary>One row.</summary> */
    struct Row {
        /** <summary>"L:" and the launcher address, or "G:" and the group.</summary> */
        QString key;
        /** <summary>The launcher address, as pinned or as worked out for a running application with an entry.</summary> */
        QString launcherUrl;
        /** <summary>The launcher entry's id, or empty.</summary> */
        QString entryId;
        /** <summary>Whether the row is pinned.</summary> */
        bool launcher = false;
        /** <summary>The row's listed windows.</summary> */
        QList<uint32_t> windows;
        /** <summary>The icon to show.</summary> */
        QIcon icon;
    };
    /** <summary>One installed launcher entry, as this model needs it.</summary> */
    struct Installed {
        /** <summary>The file's name.</summary> */
        QString id;
        /** <summary>The file's path.</summary> */
        QString path;
        /** <summary>The Icon key.</summary> */
        QString icon;
        /** <summary>The StartupWMClass key.</summary> */
        QString startupWMClass;
        /** <summary>The Exec key.</summary> */
        QString exec;
    };

    /** <summary>Reads every launcher entry in the application folders.</summary> */
    void readInstalled();
    /** <summary>Reads _NET_CLIENT_LIST and every window not yet known, and forgets windows that have gone.</summary> */
    void readClients();
    /** <summary>Reads one window's facts afresh.</summary> <param name="win">The window, its id set.</param> */
    void readWindow(Win &win);
    /** <summary>Reads a window's frame geometry.</summary> <param name="win">The window.</param> */
    void readGeometry(Win &win);
    /** <summary>Works out the rows from the launchers and windows, and tells the view only what changed.</summary> <param name="fresh">True to lay rows out afresh in launcher order, after the launcher list was replaced.</param> */
    void rebuild(bool fresh = false);
    /** <summary>The launcher entry a launcher address names.</summary> <param name="url">The address.</param> <returns>The entry's id, or empty.</returns> */
    QString entryFor(const QString &url) const;
    /**
     * <summary>The entry the desktop starts for a kind of file.</summary>
     * <param name="mimeType">Such as "inode/directory".</param>
     * <returns>The entry's id, or empty.</returns>
     * <remarks>Asks xdg-mime and waits for it on the calling thread, at most two seconds, the first time for each kind of file; an answer is kept for the rest of the run, so a changed default is noticed only at the next start, while no answer is asked for again next time.</remarks>
     */
    QString defaultFor(const QString &mimeType) const;
    /**
     * <summary>Starts an application by its entry.</summary>
     * <param name="entryId">The entry's id.</param>
     * <returns>True when a tool was started.</returns>
     * <remarks>Through AppList::startCommand, as the start menu does, and with every WOBBLEDOCK_ variable taken out of the application's environment.</remarks>
     */
    bool launch(const QString &entryId) const;
    /** <summary>Brings one window to the front.</summary> <param name="id">The window.</param> */
    void activateWindow(uint32_t id);
    /** <summary>Whether a window is listed now, the screen filter applied.</summary> <param name="win">The window.</param> <returns>True when it belongs on the dock.</returns> */
    bool shown(const Win &win) const;

    /** <summary>The X11 helper. Null off X11, which every member tolerates by doing nothing.</summary> */
    X11Atoms *m_x = nullptr;
    QStringList m_launchers;
    bool m_filterByScreen = false;
    QRect m_screen;
    QList<Row> m_rows;
    QHash<uint32_t, Win> m_windows;
    /** <summary>Windows in the order they were last active, most recent last.</summary> */
    QList<uint32_t> m_recent;
    uint32_t m_active = 0;
    QList<Installed> m_installed;
    /** <summary>Each installed entry's place in m_installed, by its id.</summary> */
    QHash<QString, int> m_installedById;
    /** <summary>The preferred file manager and browser, worked out once, as entry ids.</summary> */
    mutable QHash<QString, QString> m_preferred;
    QString m_hostName;
    /** <summary>Lays out the changes of one burst of events once, when the event queue next empties.</summary> */
    QTimer m_settle;
    /** <summary>Whether _NET_CLIENT_LIST changed since the last layout.</summary> */
    bool m_clientsDirty = false;
    /** <summary>Windows whose properties changed since the last layout.</summary> */
    QSet<uint32_t> m_dirtyWindows;
    /** <summary>Windows that moved since the last layout, for the screen filter.</summary> */
    QSet<uint32_t> m_movedWindows;
};
