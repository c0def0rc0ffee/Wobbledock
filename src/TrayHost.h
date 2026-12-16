/**
 * <summary>
 * The system tray: the items other programs put in it, exposed to QML as
 * TrayModel, and their menus, exposed as TrayMenuModel.
 * </summary>
 * <remarks>
 * Programs offer tray items over the session bus by the StatusNotifierItem
 * specification. On Plasma a watcher, org.kde.StatusNotifierWatcher, keeps
 * the list of items and tells any host that registers with it when one
 * comes or goes. The dock registers as one more host beside Plasma's own
 * panel, so the same items show in both. One TrayHub per program does the
 * talking; each dock with a tray has its own TrayModel that reads from it,
 * so that two docks never register twice. The hub registers when the first
 * model is put in use and withdraws when the last is taken out of it.
 *
 * Each item's title, status, icon and tool tip are read when it arrives and
 * again whenever it says one of them has changed. Items whose status is
 * Passive are left out, as Plasma tucks them away (TrayRules::shows). Menus
 * are read by the dbusmenu protocol, one level at a time as it is opened,
 * because many programs only fill a submenu when asked for it.
 *
 * The network, USB devices, volume, Bluetooth and battery icons of Plasma's
 * panel are widgets of its own that never register with the watcher. The dock
 * draws its own for those (StatusHub.h), and TrayModel adds them after the
 * programs' items.
 *
 * Not done: the XDG activation token some programs ask for before they will
 * bring a window to the front on Wayland, and the older
 * org.freedesktop.StatusNotifierWatcher name used outside Plasma. Both are
 * written in BACKLOG.md.
 * </remarks>
 */
#pragma once

#include "StatusRules.h"

#include <QAbstractListModel>
#include <QDBusMessage>
#include <QHash>
#include <QIcon>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

#include <optional>

class QDBusServiceWatcher;

/** <summary>What the dock knows of one tray item.</summary> */
struct TrayItem {
    /** <summary>The entry as the watcher lists it; the item's identity.</summary> */
    QString key;
    /** <summary>The bus name to call.</summary> */
    QString service;
    /** <summary>The object path to call.</summary> */
    QString path;
    /** <summary>The item's own name for itself.</summary> */
    QString title;
    /** <summary>"Passive", "Active" or "NeedsAttention".</summary> */
    QString status;
    /** <summary>The tool tip's heading, or empty.</summary> */
    QString tipTitle;
    /** <summary>The tool tip's text, or empty.</summary> */
    QString tipText;
    /** <summary>The object path of the item's dbusmenu, or empty when it has none.</summary> */
    QString menuPath;
    /** <summary>Whether the item wants its menu on a left click rather than being activated.</summary> */
    bool itemIsMenu = false;
    /** <summary>The picture to show now: the attention picture while it needs attention and has one, its usual picture otherwise.</summary> */
    QIcon icon;
    /** <summary>Whether the item has been read at least once. An item is not shown before then.</summary> */
    bool known = false;
    /** <summary>Which of the dock's own status icons this is, or empty for an item a program offers. The dock answers clicks on its own icons itself (StatusHub).</summary> */
    std::optional<Wobbledock::StatusRules::Kind> own;
};

/** <summary>Forwards one tray item's change signals with the item's key.</summary> */
class TrayItemLink : public QObject
{
    Q_OBJECT

public:
    /**
     * <summary>Makes a link for one item.</summary>
     * <param name="key">The item's key, given back with every signal.</param>
     * <param name="parent">The hub.</param>
     */
    TrayItemLink(const QString &key, QObject *parent)
        : QObject(parent)
        , m_key(key)
    {
    }

Q_SIGNALS:
    /** <summary>The item said something about itself changed.</summary> <param name="key">The item's key.</param> */
    void poked(const QString &key);

public Q_SLOTS:
    /** <summary>Receives any of the item's change signals.</summary> <param name="message">The signal, whatever its arguments; only its arrival matters.</param> */
    void poke(const QDBusMessage &message)
    {
        Q_UNUSED(message)
        Q_EMIT poked(m_key);
    }

private:
    /** <summary>The item's key.</summary> */
    QString m_key;
};

/** <summary>The program's one tray host. Not seen by QML; TrayModel reads from it.</summary> */
class TrayHub : public QObject
{
    Q_OBJECT

public:
    /** <summary>The hub, made on first use.</summary> <returns>The one hub.</returns> */
    static TrayHub *instance();

    /** <summary>A model has been put in use. The first registers the host.</summary> */
    void addUser();
    /** <summary>A model has been taken out of use. The last withdraws the host and forgets every item.</summary> */
    void removeUser();
    /** <summary>The items that show, in the order they registered.</summary> <returns>Known items whose status is not Passive.</returns> */
    QList<TrayItem> shown() const;

    /**
     * <summary>Calls one of the item's own methods that take a place on the screen.</summary>
     * <param name="key">The item.</param>
     * <param name="method">"Activate", "SecondaryActivate" or "ContextMenu".</param>
     * <param name="caller">The model that asked, which alone is told if the item wants its menu shown instead.</param>
     * <remarks>The place is given as 0, 0 on Wayland, where a client does not know where it is on the screen; on X11 it is the pointer's place in the X server's pixels, since every call follows a click there (PLAN.md section 25.11 item 10). If the item refuses to activate and has a menu, menuWanted is sent for the caller.</remarks>
     */
    void call(const QString &key, const QString &method, QObject *caller);
    /**
     * <summary>Passes a turn of the mouse wheel to an item.</summary>
     * <param name="key">The item.</param>
     * <param name="delta">The turn, in the usual 120ths of a notch.</param>
     * <param name="horizontal">True for a sideways turn.</param>
     */
    void scroll(const QString &key, int delta, bool horizontal);

Q_SIGNALS:
    /** <summary>An item came, went or changed.</summary> */
    void changed();
    /** <summary>An item that refused to be activated has a menu to show instead.</summary> <param name="key">The item.</param> <param name="caller">The model whose click it was.</param> */
    void menuWanted(const QString &key, QObject *caller);

private Q_SLOTS:
    /** <summary>The watcher says an item registered.</summary> <param name="entry">The item's entry.</param> */
    void itemRegistered(const QString &entry);
    /** <summary>The watcher says an item went away.</summary> <param name="entry">The item's entry.</param> */
    void itemUnregistered(const QString &entry);

private:
    /** <summary>Makes the hub; only instance() does.</summary> */
    TrayHub();
    /** <summary>Registers the host with the watcher and reads its list of items.</summary> */
    void registerHost();
    /** <summary>Starts to follow an item and reads it.</summary> <param name="entry">The item's entry.</param> */
    void addItem(const QString &entry);
    /** <summary>Reads all of an item's properties again, without waiting.</summary> <param name="key">The item.</param> <param name="retry">True on the first read, which is tried once more after a second if it fails.</param> */
    void readItem(const QString &key, bool retry);

    /** <summary>How many models are in use.</summary> */
    int m_users = 0;
    /** <summary>The bus name this host goes by.</summary> */
    QString m_hostName;
    /** <summary>The items, in the order they registered.</summary> */
    QList<TrayItem> m_items;
    /** <summary>Each item's signal link, by key.</summary> */
    QHash<QString, TrayItemLink *> m_links;
    /** <summary>Brings the host back when the watcher is started again.</summary> */
    QDBusServiceWatcher *m_watcherWatch = nullptr;
};

/**
 * <summary>One dock's view of the tray, exposed to QML as TrayModel.</summary>
 * <remarks>
 * A list with one row for each item that shows. When the items are the
 * same as before and only their pictures or words have changed, the rows
 * are told so in place, so the icons on the dock are not made again and a
 * swing in progress carries on.
 * </remarks>
 */
class TrayModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT

    /** <summary>Whether this dock shows the tray. Switching it on starts the host if no other dock has.</summary> */
    Q_PROPERTY(bool running READ running WRITE setRunning NOTIFY runningChanged)
    /** <summary>Whether the dock's own status icons stand after the programs' items, while running.</summary> */
    Q_PROPERTY(bool status READ status WRITE setStatus NOTIFY statusChanged)
    /** <summary>How many rows there are.</summary> */
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    /** <summary>The roles each row offers.</summary> */
    enum Role {
        /** <summary>The picture, as a QIcon.</summary> */
        IconRole = Qt::UserRole + 1,
        /** <summary>The name to give the item: its tool tip's heading, or its own title.</summary> */
        TitleRole,
        /** <summary>The tool tip's text.</summary> */
        TipRole,
        /** <summary>Whether the item asks for attention.</summary> */
        AttentionRole,
        /** <summary>The item's key.</summary> */
        KeyRole
    };

    /** <summary>Makes a model that is not in use.</summary> <param name="parent">Usual QObject parent.</param> */
    explicit TrayModel(QObject *parent = nullptr);
    /** <summary>Takes the model out of use, so the host may withdraw.</summary> */
    ~TrayModel() override;

    /** <summary>The running property's value.</summary> */
    bool running() const { return m_running; }
    /** <summary>Puts the model in use or takes it out.</summary> <param name="running">True to show the tray.</param> */
    void setRunning(bool running);
    /** <summary>The status property's value.</summary> */
    bool status() const { return m_status; }
    /** <summary>Adds the status icons or takes them out.</summary> <param name="status">True to show them.</param> */
    void setStatus(bool status);
    /** <summary>The count property's value.</summary> */
    int count() const { return static_cast<int>(m_rows.size()); }

    /** <summary>See QAbstractItemModel.</summary> <param name="parent">Unused; the list is flat.</param> <returns>The number of rows.</returns> */
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    /** <summary>See QAbstractItemModel.</summary> <param name="index">The row.</param> <param name="role">One of Role.</param> <returns>The value, or an empty variant.</returns> */
    QVariant data(const QModelIndex &index, int role) const override;
    /** <summary>See QAbstractItemModel.</summary> <returns>The role names QML reads: trayIcon, title, tip, attention, key.</returns> */
    QHash<int, QByteArray> roleNames() const override;

    /**
     * <summary>What a left click on a row should do.</summary>
     * <param name="row">The row.</param>
     * <returns>True when the dock should open the item's menu; false when the item has been asked to activate itself.</returns>
     */
    Q_INVOKABLE bool activate(int row);
    /** <summary>A middle click on a row: the item's secondary action.</summary> <param name="row">The row.</param> */
    Q_INVOKABLE void secondaryActivate(int row);
    /** <summary>Asks an item with no menu of its own to show its menu itself.</summary> <param name="row">The row.</param> */
    Q_INVOKABLE void contextMenu(int row);
    /** <summary>Passes a turn of the wheel to a row's item.</summary> <param name="row">The row.</param> <param name="delta">The turn.</param> <param name="horizontal">True for sideways.</param> */
    Q_INVOKABLE void scroll(int row, int delta, bool horizontal);
    /** <summary>The bus name of a row's menu.</summary> <param name="row">The row.</param> <returns>The bus name, or empty when the row has no menu.</returns> */
    Q_INVOKABLE QString menuService(int row) const;
    /** <summary>The object path of a row's menu.</summary> <param name="row">The row.</param> <returns>The path, or empty when the row has no menu.</returns> */
    Q_INVOKABLE QString menuPath(int row) const;
    /** <summary>Which row an item is.</summary> <param name="key">The item's key.</param> <returns>The row, or -1 when it does not show.</returns> */
    Q_INVOKABLE int rowOf(const QString &key) const;

Q_SIGNALS:
    /** <summary>The model was put in use or taken out.</summary> */
    void runningChanged();
    /** <summary>The status icons were added or taken out.</summary> */
    void statusChanged();
    /** <summary>The number of rows changed.</summary> */
    void countChanged();
    /** <summary>A row's item refused to activate and has a menu to show instead.</summary> <param name="row">The row.</param> */
    void menuWanted(int row);

private:
    /** <summary>Reads both hubs again: in place if the same items show, as a new list if not.</summary> <param name="ownOnly">True when only the status icons can have changed, so that the programs' pictures are not drawn again for every step of the volume.</param> */
    void refresh(bool ownOnly = false);
    /** <summary>Starts or stops using the status hub, to match running and status.</summary> */
    void followStatus();

    /** <summary>Whether the model is in use.</summary> */
    bool m_running = false;
    /** <summary>See the status property.</summary> */
    bool m_status = false;
    /** <summary>Whether the model counts as a user of the status hub.</summary> */
    bool m_followingStatus = false;
    /** <summary>The rows.</summary> */
    QList<TrayItem> m_rows;
};

/**
 * <summary>One level of a tray item's menu, exposed to QML as TrayMenuModel.</summary>
 * <remarks>
 * Set the bus name and the path, then open(). Each row is an entry of the
 * level showing; entering a submenu reads that level and back() returns.
 * Labels are cleaned of their keyboard marks (TrayRules::cleanLabel), and
 * entries the item marks as not visible are left out.
 * </remarks>
 */
class TrayMenuModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT

    /** <summary>The bus name of the menu.</summary> */
    Q_PROPERTY(QString service MEMBER m_service NOTIFY sourceChanged)
    /** <summary>The object path of the menu.</summary> */
    Q_PROPERTY(QString path MEMBER m_path NOTIFY sourceChanged)
    /** <summary>How many submenus deep the level showing is: 0 for the top.</summary> */
    Q_PROPERTY(int depth READ depth NOTIFY levelChanged)
    /** <summary>Whether the level showing has been read. False while waiting for the item.</summary> */
    Q_PROPERTY(bool ready READ ready NOTIFY levelChanged)

public:
    /** <summary>The roles each row offers.</summary> */
    enum Role {
        /** <summary>The label, cleaned.</summary> */
        LabelRole = Qt::UserRole + 1,
        /** <summary>Whether the entry can be chosen.</summary> */
        EnabledRole,
        /** <summary>Whether the entry is a separator line.</summary> */
        SeparatorRole,
        /** <summary>"checkmark", "radio" or empty.</summary> */
        ToggleRole,
        /** <summary>Whether a toggle is on.</summary> */
        CheckedRole,
        /** <summary>Whether choosing the entry opens a submenu.</summary> */
        SubmenuRole,
        /** <summary>An icon theme name, or empty.</summary> */
        IconRole
    };

    /** <summary>Makes an empty model.</summary> <param name="parent">Usual QObject parent.</param> */
    explicit TrayMenuModel(QObject *parent = nullptr);

    /** <summary>The depth property's value.</summary> */
    int depth() const { return static_cast<int>(m_stack.size()) - 1; }
    /** <summary>The ready property's value.</summary> */
    bool ready() const { return m_ready; }

    /** <summary>See QAbstractItemModel.</summary> <param name="parent">Unused.</param> <returns>The number of rows.</returns> */
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    /** <summary>See QAbstractItemModel.</summary> <param name="index">The row.</param> <param name="role">One of Role.</param> <returns>The value.</returns> */
    QVariant data(const QModelIndex &index, int role) const override;
    /** <summary>See QAbstractItemModel.</summary> <returns>label, enabled, separator, toggle, checked, submenu, iconName.</returns> */
    QHash<int, QByteArray> roleNames() const override;

    /** <summary>Reads the top level of the menu and tells the item it is open.</summary> */
    Q_INVOKABLE void open();
    /** <summary>Tells the item its menu has closed and empties the model.</summary> */
    Q_INVOKABLE void close();
    /**
     * <summary>Chooses a row.</summary>
     * <param name="row">The row.</param>
     * <returns>True when the menu should close because an action was taken; false when a submenu was entered, or nothing could be done.</returns>
     */
    Q_INVOKABLE bool choose(int row);
    /** <summary>Goes back up one level.</summary> */
    Q_INVOKABLE void back();

Q_SIGNALS:
    /** <summary>The bus name or the path changed.</summary> */
    void sourceChanged();
    /** <summary>The level showing changed, or was read.</summary> */
    void levelChanged();

private Q_SLOTS:
    /** <summary>The item says its menu changed: the level showing is read again.</summary> <param name="message">The signal; only its arrival matters.</param> */
    void remoteChanged(const QDBusMessage &message);

private:
    /** <summary>One entry of a level.</summary> */
    struct Entry {
        /** <summary>The item's own number for the entry.</summary> */
        int id = 0;
        /** <summary>The label, cleaned.</summary> */
        QString label;
        /** <summary>Whether it can be chosen.</summary> */
        bool enabled = true;
        /** <summary>Whether it is a separator.</summary> */
        bool separator = false;
        /** <summary>"checkmark", "radio" or empty.</summary> */
        QString toggle;
        /** <summary>Whether a toggle is on.</summary> */
        bool checked = false;
        /** <summary>Whether it opens a submenu.</summary> */
        bool submenu = false;
        /** <summary>An icon theme name.</summary> */
        QString icon;
    };

    /**
     * <summary>Reads the level at the top of the stack, without waiting.</summary>
     * <param name="entering">True when the level is being opened: its rows are held back until read, and the item is told it is about to show. False for a quiet re-read after the item said it changed, which keeps the rows showing meanwhile.</param>
     */
    void readLevel(bool entering = true);
    /**
     * <summary>Sends the item one of the protocol's events.</summary>
     * <param name="id">The entry, or 0 for the menu itself.</param>
     * <param name="event">"clicked", "opened" or "closed".</param>
     */
    void sendEvent(int id, const QString &event);
    /** <summary>Starts or stops listening to the menu's change signals.</summary> <param name="on">True to listen.</param> */
    void listen(bool on);

    /** <summary>See the service property.</summary> */
    QString m_service;
    /** <summary>See the path property.</summary> */
    QString m_path;
    /** <summary>The entries of each level entered, the top first: the item's numbers for them.</summary> */
    QList<int> m_stack;
    /** <summary>The rows of the level showing.</summary> */
    QList<Entry> m_rows;
    /** <summary>See the ready property.</summary> */
    bool m_ready = false;
    /** <summary>Whether the change signals are connected.</summary> */
    bool m_listening = false;
    /** <summary>Counts reads, so that a late answer to an older read is dropped.</summary> */
    int m_readNumber = 0;
    /** <summary>Gathers the item's change signals into one quiet re-read.</summary> */
    QTimer m_reread;
};
