/**
 * <summary>
 * The notifications bell's source: the desktop's notifications as they
 * arrive, a count of those not yet looked at, and do not disturb. Exposed
 * to QML as NoticeModel.
 * </summary>
 * <remarks>
 * Plasma's notification server keeps a list of watchers and passes each one
 * a copy of every notification as it shows it (its org.kde.NotificationManager
 * RegisterWatcher method). A watcher offers the object /NotificationWatcher
 * with the interface org.kde.NotificationWatcher and two methods, Notify and
 * CloseNotification, with the same arguments as the server's own Notify. The
 * names and the arguments were read from Plasma's own library on this
 * machine (libnotificationmanager 6.6.6) on 30th November 2026, not from a
 * published document, so a later Plasma could change them; the bell then
 * stays at nought and the rest of the dock is unaffected.
 *
 * The dock sees only what arrives while it runs. Plasma's own history is not
 * read. One NoticeHub per program registers and holds the list, so several
 * docks with a bell share one list and one count; each has its own
 * NoticeModel that reads from it.
 *
 * Do not disturb is the server's Inhibit method: the dock holds an
 * inhibition while it is switched on, and the server lets it go if the dock
 * stops. The bell shows the server's own Inhibited property, so do not
 * disturb switched on some other way also shows.
 *
 * Cinnamon's server has neither. There the hub runs `busctl --user monitor`
 * while a dock has a bell and NoticeFeed reads what it prints. The monitor is
 * told to pass on Notify calls, the server's replies and its closing signals
 * and nothing else. What it says is kept in memory only, as on Plasma. Do
 * not disturb is Cinnamon's own "display-notifications" setting, the one its
 * panel's switch uses: the dock shows it and changes it but never holds it,
 * so it stays as it was left when the dock stops. Cinnamon gives no way to
 * take a notification's action from outside, so choosing one starts, or
 * brings forward, the program that sent it, where its launcher entry is
 * known.
 * </remarks>
 */
#pragma once

#include "NoticeFeed.h"

#include <QAbstractListModel>
#include <QDBusContext>
#include <QDateTime>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QProcess>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

class QDBusServiceWatcher;

/** <summary>One notification as the dock keeps it.</summary> */
struct Notice {
    /** <summary>The server's number for it.</summary> */
    uint id = 0;
    /** <summary>The sending program's name.</summary> */
    QString app;
    /** <summary>An icon theme name or an absolute path.</summary> */
    QString icon;
    /** <summary>The heading.</summary> */
    QString summary;
    /** <summary>The text, as plain text.</summary> */
    QString body;
    /** <summary>The actions offered, as pairs of key and label.</summary> */
    QStringList actions;
    /** <summary>When it arrived.</summary> */
    QDateTime when;
    /** <summary>Whether the server still has it open, so that its default action can still be taken.</summary> */
    bool live = true;
    /** <summary>The full path of the sending program's launcher entry, on a desktop where choosing the notification starts that. Empty otherwise.</summary> */
    QString launcher;
};

/** <summary>The program's one notification watcher. Not seen by QML; NoticeModel reads from it.</summary> */
class NoticeHub : public QObject, protected QDBusContext
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.NotificationWatcher")

public:
    /** <summary>The most notifications kept. Older ones are dropped.</summary> */
    static constexpr int keep = 50;

    /** <summary>The hub, made on first use.</summary> <returns>The one hub.</returns> */
    static NoticeHub *instance();

    /** <summary>A model has been put in use. The first registers the watcher.</summary> */
    void addUser();
    /** <summary>A model has been taken out of use. The last withdraws the watcher and lets go of do not disturb.</summary> */
    void removeUser();

    /** <summary>The notifications, newest first.</summary> <returns>The list.</returns> */
    const QList<Notice> &notices() const { return m_notices; }
    /** <summary>How many have arrived since they were last looked at.</summary> <returns>The count.</returns> */
    int unread() const { return m_unread; }
    /** <summary>Whether the server says notifications are held back now, for any reason.</summary> <returns>The server's Inhibited property as last read.</returns> */
    bool quiet() const { return m_quiet; }
    /** <summary>Whether the dock itself holds do not disturb on.</summary> <returns>True while the dock holds an inhibition. On Cinnamon, where there is one switch for all, the same as quiet().</returns> */
    bool quietByDock() const { return m_cinnamon ? m_quiet : m_cookie != 0; }

    /** <summary>Marks everything as looked at.</summary> */
    void markRead();
    /** <summary>Forgets every notification.</summary> */
    void clear();
    /** <summary>Switches the dock's do not disturb on or off.</summary> <param name="on">True to hold notifications back.</param> */
    void setQuiet(bool on);
    /** <summary>Whether choosing a notification does something.</summary> <param name="n">The notification.</param> <returns>True while its default action can be taken, or when its program can be started.</returns> */
    static bool openable(const Notice &n);
    /** <summary>Takes a notification's default action, if it still has one, or on Cinnamon starts its program.</summary> <param name="row">Its place in the list.</param> <returns>True when the action was asked for.</returns> */
    bool open(int row);

public Q_SLOTS:
    /**
     * <summary>The server passes on a notification. Called over the bus.</summary>
     * <param name="id">The server's number for it.</param>
     * <param name="app">The sending program's name.</param>
     * <param name="replacesId">The number of one it replaces, or 0.</param>
     * <param name="icon">An icon name or path, or empty.</param>
     * <param name="summary">The heading.</param>
     * <param name="body">The text, which may hold simple markup.</param>
     * <param name="actions">The actions, as pairs of key and label.</param>
     * <param name="hints">Extra facts; "desktop-entry" is used for the icon when there is none.</param>
     * <param name="timeout">How long it shows; not used.</param>
     */
    Q_SCRIPTABLE void Notify(uint id, const QString &app, uint replacesId, const QString &icon, const QString &summary, const QString &body,
                             const QStringList &actions, const QVariantMap &hints, int timeout);
    /** <summary>The server has closed a notification. Called over the bus.</summary> <param name="id">Its number.</param> */
    Q_SCRIPTABLE void CloseNotification(uint id);

private Q_SLOTS:
    /**
     * <summary>The server's properties changed; Inhibited is read from them.</summary>
     * <param name="interface">The interface they belong to.</param>
     * <param name="changed">The new values.</param>
     * <param name="invalidated">Names whose values must be asked for.</param>
     */
    void propertiesChanged(const QString &interface, const QVariantMap &changed, const QStringList &invalidated);

Q_SIGNALS:
    /** <summary>The list changed.</summary> */
    void noticesChanged();
    /** <summary>The unread count changed.</summary> */
    void unreadChanged();
    /** <summary>Do not disturb changed.</summary> */
    void quietChanged();

private:
    /** <summary>Makes the hub; only instance() does.</summary> */
    NoticeHub();
    /** <summary>Adds a notification at the top, in place of one it updates, and counts it if it is new.</summary> <param name="n">The notification, its body still as sent.</param> <param name="replacesId">The number of one it replaces, or 0.</param> */
    void take(Notice n, uint replacesId);
    /** <summary>Marks a notification as closed by the server.</summary> <param name="id">Its number.</param> */
    void closed(uint id);
    /** <summary>Starts the two helpers Cinnamon needs: the bus monitor and the watch on its do not disturb setting. One already running is left alone.</summary> */
    void startCinnamon();
    /** <summary>Stops them and forgets what they had half said.</summary> */
    void stopCinnamon();
    /** <summary>Reads what the bus monitor has printed.</summary> */
    void readMonitor();
    /** <summary>Reads what the setting's watcher has printed.</summary> */
    void readSetting();
    /** <summary>Starts one helper, which ends with the dock and is started again, later each time, should it stop.</summary> <param name="program">The program's name.</param> <param name="arguments">Its arguments.</param> <param name="read">Called when it has printed something.</param> <returns>The helper, or null when it is not installed.</returns> */
    QProcess *startHelper(const QString &program, const QStringList &arguments, void (NoticeHub::*read)());
    /** <summary>Asks the server to pass notifications on.</summary> */
    void registerWatcher();
    /** <summary>Asks the server whether notifications are held back.</summary> */
    void readQuiet();
    /** <summary>Whether the call being handled came from the notification server itself.</summary> <returns>False for a call from any other program on the bus, which is then ignored.</returns> */
    bool fromServer() const;

    /** <summary>How many models are in use.</summary> */
    int m_users = 0;
    /** <summary>The notifications, newest first.</summary> */
    QList<Notice> m_notices;
    /** <summary>How many have arrived since last looked at.</summary> */
    int m_unread = 0;
    /** <summary>The server's Inhibited property.</summary> */
    bool m_quiet = false;
    /** <summary>The dock's inhibition, or 0 when it holds none.</summary> */
    uint m_cookie = 0;
    /** <summary>Whether an inhibition has been asked for and not yet answered.</summary> */
    bool m_asking = false;
    /** <summary>Whether do not disturb should be on once the answer comes.</summary> */
    bool m_wantQuiet = false;
    /** <summary>Registers again when the server starts again.</summary> */
    QDBusServiceWatcher *m_serverWatch = nullptr;

    /** <summary>Whether this is Cinnamon, settled when the hub is made.</summary> */
    bool m_cinnamon = false;
    /** <summary>The bus monitor, on Cinnamon.</summary> */
    QPointer<QProcess> m_monitor;
    /** <summary>The watch on Cinnamon's do not disturb setting.</summary> */
    QPointer<QProcess> m_setting;
    /** <summary>What the monitor has printed of a line not yet ended.</summary> */
    QByteArray m_partLine;
    /** <summary>Whether the line being printed is too long, so the rest of it is thrown away.</summary> */
    bool m_skipLine = false;
    /** <summary>Reads the monitor's lines.</summary> */
    Wobbledock::NoticeFeed m_feed;
    /** <summary>Starts the helpers again after one stopped.</summary> */
    QTimer m_again;
    /** <summary>How long to wait before that, in milliseconds.</summary> */
    int m_againWait = 5000;
};

/** <summary>One dock's bell, exposed to QML as NoticeModel.</summary> */
class NoticeModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT

    /** <summary>Whether this dock shows the bell. Switching it on starts the watcher if no other dock has.</summary> */
    Q_PROPERTY(bool running READ running WRITE setRunning NOTIFY runningChanged)
    /** <summary>How many notifications have arrived since they were last looked at.</summary> */
    Q_PROPERTY(int unread READ unread NOTIFY unreadChanged)
    /** <summary>How many are kept.</summary> */
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    /** <summary>Whether notifications are held back now, for any reason.</summary> */
    Q_PROPERTY(bool quiet READ quiet NOTIFY quietChanged)
    /** <summary>Whether the dock itself holds do not disturb on. Writing it switches the dock's do not disturb.</summary> */
    Q_PROPERTY(bool quietByDock READ quietByDock WRITE setQuietByDock NOTIFY quietChanged)

public:
    /** <summary>The roles each row offers.</summary> */
    enum Role {
        /** <summary>The program's name.</summary> */
        AppRole = Qt::UserRole + 1,
        /** <summary>An icon name or path.</summary> */
        IconRole,
        /** <summary>The heading.</summary> */
        SummaryRole,
        /** <summary>The text.</summary> */
        BodyRole,
        /** <summary>When it arrived, in the desktop's short time form.</summary> */
        TimeRole,
        /** <summary>Whether choosing it does something.</summary> */
        OpenableRole
    };

    /** <summary>Makes a model that is not in use.</summary> <param name="parent">Usual QObject parent.</param> */
    explicit NoticeModel(QObject *parent = nullptr);
    /** <summary>Takes the model out of use.</summary> */
    ~NoticeModel() override;

    /** <summary>The running property's value.</summary> */
    bool running() const { return m_running; }
    /** <summary>Puts the model in use or takes it out.</summary> <param name="running">True to show the bell.</param> */
    void setRunning(bool running);
    /** <summary>The unread property's value.</summary> */
    int unread() const;
    /** <summary>The count property's value.</summary> */
    int count() const;
    /** <summary>The quiet property's value.</summary> */
    bool quiet() const;
    /** <summary>The quietByDock property's value.</summary> */
    bool quietByDock() const;
    /** <summary>Switches the dock's do not disturb.</summary> <param name="on">True to hold notifications back.</param> */
    void setQuietByDock(bool on);

    /** <summary>See QAbstractItemModel.</summary> <param name="parent">Unused.</param> <returns>The number of rows.</returns> */
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    /** <summary>See QAbstractItemModel.</summary> <param name="index">The row.</param> <param name="role">One of Role.</param> <returns>The value.</returns> */
    QVariant data(const QModelIndex &index, int role) const override;
    /** <summary>See QAbstractItemModel.</summary> <returns>app, iconName, summary, body, time, openable.</returns> */
    QHash<int, QByteArray> roleNames() const override;

    /** <summary>Marks everything as looked at.</summary> */
    Q_INVOKABLE void markRead();
    /** <summary>Forgets every notification.</summary> */
    Q_INVOKABLE void clear();
    /** <summary>Takes a row's default action.</summary> <param name="row">The row.</param> <returns>True when it was asked for.</returns> */
    Q_INVOKABLE bool open(int row);

Q_SIGNALS:
    /** <summary>The model was put in use or taken out.</summary> */
    void runningChanged();
    /** <summary>The unread count changed.</summary> */
    void unreadChanged();
    /** <summary>The number kept changed.</summary> */
    void countChanged();
    /** <summary>Do not disturb changed.</summary> */
    void quietChanged();

private:
    /** <summary>Whether the model is in use.</summary> */
    bool m_running = false;
};
