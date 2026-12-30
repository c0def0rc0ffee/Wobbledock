/**
 * <summary>The notifications watcher and the bell's model: see Notices.h.</summary>
 */
#include "Notices.h"

#include "DesktopRules.h"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusReply>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QDBusVariant>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLocale>
#include <QPointer>
#include <QStandardPaths>
#include <QTextDocumentFragment>
#include <QUrl>

#include <csignal>
#include <sys/prctl.h>
#include <utility>

namespace {

/** <summary>The notification server's bus name.</summary> */
const QString serverService = QStringLiteral("org.freedesktop.Notifications");
/** <summary>The server's object.</summary> */
const QString serverPath = QStringLiteral("/org/freedesktop/Notifications");
/** <summary>The standard notifications interface.</summary> */
const QString serverInterface = QStringLiteral("org.freedesktop.Notifications");
/** <summary>Plasma's own interface on the same object, which has RegisterWatcher and InvokeAction.</summary> */
const QString managerInterface = QStringLiteral("org.kde.NotificationManager");
/** <summary>Where the server calls a watcher.</summary> */
const QString watcherObject = QStringLiteral("/NotificationWatcher");
/** <summary>The standard properties interface.</summary> */
const QString propertiesInterface = QStringLiteral("org.freedesktop.DBus.Properties");
/** <summary>Where Cinnamon keeps its notification settings.</summary> */
const QString cinnamonSchema = QStringLiteral("org.cinnamon.desktop.notifications");
/** <summary>Its do not disturb switch: false holds notifications back.</summary> */
const QString cinnamonKey = QStringLiteral("display-notifications");
/** <summary>The longest wait before the helpers are started again, in milliseconds.</summary> */
constexpr int longestAgain = 60000;

/** <summary>Finds a sending program's launcher entry.</summary> <param name="entry">The notification's "desktop-entry" hint, which is whatever the sender wrote.</param> <returns>The entry's full path among the installed applications, or empty.</returns> */
QString launcherFor(const QString &entry)
{
    if (!Wobbledock::NoticeFeed::validEntry(entry)) {
        return {};
    }
    const QString file = entry.endsWith(QLatin1String(".desktop")) ? entry : entry + QStringLiteral(".desktop");
    const QString path = QStandardPaths::locate(QStandardPaths::ApplicationsLocation, file);
    // Only what a menu would offer: an entry kept out of the menus may do
    // something at once, which nobody expects of choosing a notification.
    QFile entryFile(path);
    if (path.isEmpty() || !QFileInfo(path).isFile() || !entryFile.open(QIODevice::ReadOnly)) {
        return {};
    }
    const QList<QByteArray> lines = entryFile.read(256 * 1024).split('\n');
    bool main = false;
    for (const QByteArray &raw : lines) {
        const QByteArray line = raw.simplified().replace(" ", "");
        if (line.startsWith('[')) {
            main = line == "[DesktopEntry]";
        } else if (main && (line == "NoDisplay=true" || line == "Hidden=true")) {
            return {};
        }
    }
    return path;
}

/** <summary>Makes a notification's icon safe to look up.</summary> <param name="icon">A name, a path or a file address, as the sender wrote it.</param> <returns>A theme name or the path of an ordinary file, or empty.</returns> <remarks>A path to a pipe would hang the dock when it was opened, and a very long name would hold it up, since Qt tries the name again at each hyphen.</remarks> */
QString cleanIcon(const QString &icon)
{
    const QString name = icon.startsWith(QLatin1String("file://")) ? QUrl(icon).toLocalFile() : icon;
    if (!QDir::isAbsolutePath(name)) {
        return name.size() <= 255 ? name : QString();
    }
    const QFileInfo file(name);
    return name.size() <= 4096 && file.isFile() && file.size() <= 10 * 1024 * 1024 ? name : QString();
}

} // namespace

// ----------------------------------------------------------------------
// NoticeHub
// ----------------------------------------------------------------------

NoticeHub *NoticeHub::instance()
{
    static QPointer<NoticeHub> hub;
    if (!hub) {
        hub = new NoticeHub();
        if (QCoreApplication::instance()) {
            hub->setParent(QCoreApplication::instance());
        }
    }
    return hub;
}

NoticeHub::NoticeHub()
    : QObject(nullptr)
    , m_cinnamon(Wobbledock::DesktopRules::isCinnamon(Wobbledock::DesktopRules::desktopNames(qEnvironmentVariable("XDG_CURRENT_DESKTOP"))))
{
    m_again.setSingleShot(true);
    connect(&m_again, &QTimer::timeout, this, &NoticeHub::startCinnamon);
    // The helpers are stopped before the program's objects are taken apart.
    connect(QCoreApplication::instance(), &QCoreApplication::aboutToQuit, this, &NoticeHub::stopCinnamon);
}

void NoticeHub::startCinnamon()
{
    if (m_users <= 0) {
        return;
    }
    if (!m_monitor) {
        // Nothing carries over from an earlier monitor: its half line and
        // the calls whose answers it never printed.
        m_partLine.clear();
        m_skipLine = false;
        m_feed.reset();
        // Three rules, so that the bus passes on nothing else.
        m_monitor = startHelper(QStringLiteral("busctl"),
                                {QStringLiteral("--user"), QStringLiteral("--json=short"),
                                 QStringLiteral("--match=type='method_call',interface='org.freedesktop.Notifications',member='Notify'"),
                                 QStringLiteral("--match=type='method_return',sender='org.freedesktop.Notifications'"),
                                 QStringLiteral("--match=type='signal',sender='org.freedesktop.Notifications',"
                                                "interface='org.freedesktop.Notifications',member='NotificationClosed'"),
                                 QStringLiteral("monitor")},
                                &NoticeHub::readMonitor);
    }
    if (!m_setting) {
        m_setting = startHelper(QStringLiteral("gsettings"), {QStringLiteral("monitor"), cinnamonSchema, cinnamonKey}, &NoticeHub::readSetting);
    }
    readQuiet();
}

QProcess *NoticeHub::startHelper(const QString &program, const QStringList &arguments, void (NoticeHub::*read)())
{
    const QString path = QStandardPaths::findExecutable(program);
    if (path.isEmpty()) {
        qWarning("wobbledock: %s is not installed, so the notifications bell cannot do all it should", qPrintable(program));
        return nullptr;
    }
    auto *process = new QProcess(this);
    process->setStandardErrorFile(QProcess::nullDevice());
    // Ends with the dock even when the dock is stopped without quitting.
    process->setChildProcessModifier([]() { ::prctl(PR_SET_PDEATHSIG, SIGTERM); });
    connect(process, &QProcess::readyReadStandardOutput, this, read);
    const auto ended = [this, process]() {
        process->disconnect(this);
        process->deleteLater();
        if (m_monitor == process) {
            m_monitor = nullptr;
        }
        if (m_setting == process) {
            m_setting = nullptr;
        }
        if (m_users > 0) {
            m_again.start(m_againWait);
            m_againWait = qMin(m_againWait * 2, longestAgain);
        }
    };
    connect(process, &QProcess::finished, this, ended);
    connect(process, &QProcess::errorOccurred, this, [ended](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            ended();
        }
    });
    process->start(path, arguments);
    return process;
}

void NoticeHub::stopCinnamon()
{
    m_again.stop();
    m_againWait = 5000;
    for (QProcess *process : {m_monitor.data(), m_setting.data()}) {
        if (process) {
            process->disconnect(this);
            process->kill();
            process->waitForFinished(500);
            process->deleteLater();
        }
    }
    m_monitor = nullptr;
    m_setting = nullptr;
    m_partLine.clear();
    m_skipLine = false;
    m_feed.reset();
}

void NoticeHub::readMonitor()
{
    if (!m_monitor) {
        return;
    }
    const QByteArray more = m_monitor->readAllStandardOutput();
    qsizetype from = 0;
    while (from < more.size()) {
        const qsizetype end = more.indexOf('\n', from);
        const qsizetype upTo = end < 0 ? more.size() : end;
        if (!m_skipLine) {
            m_partLine.append(more.constData() + from, upTo - from);
            if (m_partLine.size() > Wobbledock::NoticeFeed::longestLine) {
                m_partLine.clear();
                m_skipLine = true;
            }
        }
        if (end < 0) {
            return;
        }
        from = end + 1;
        const QByteArray line = std::exchange(m_partLine, {});
        if (std::exchange(m_skipLine, false)) {
            continue;
        }
        const Wobbledock::NoticeFeed::Event event = m_feed.read(line);
        if (event.kind == Wobbledock::NoticeFeed::Kind::Closed) {
            closed(event.id);
        } else if (event.kind == Wobbledock::NoticeFeed::Kind::Arrived) {
            Notice n;
            n.id = event.id;
            n.app = event.app;
            n.icon = event.icon.isEmpty() ? event.desktopEntry : event.icon;
            n.summary = event.summary;
            n.body = event.body;
            n.launcher = launcherFor(event.desktopEntry);
            take(n, event.replacesId);
        }
        // It works, so a later stop is waited out from the start again.
        m_againWait = 5000;
    }
}

void NoticeHub::readSetting()
{
    if (m_setting) {
        m_setting->readAllStandardOutput();
        readQuiet();
    }
}

void NoticeHub::addUser()
{
    if (++m_users != 1) {
        return;
    }
    if (m_cinnamon) {
        startCinnamon();
        return;
    }
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.registerObject(watcherObject, this, QDBusConnection::ExportScriptableSlots)) {
        qWarning("wobbledock: could not offer the notification watcher on the session bus");
    }
    bus.connect(serverService, serverPath, propertiesInterface, QStringLiteral("PropertiesChanged"), this,
                SLOT(propertiesChanged(QString, QVariantMap, QStringList)));
    m_serverWatch = new QDBusServiceWatcher(serverService, bus, QDBusServiceWatcher::WatchForRegistration, this);
    connect(m_serverWatch, &QDBusServiceWatcher::serviceRegistered, this, [this]() {
        // A server started again has forgotten the watcher and any
        // inhibition the dock held.
        if (m_cookie != 0) {
            m_cookie = 0;
            m_wantQuiet = false;
            Q_EMIT quietChanged();
        }
        registerWatcher();
        readQuiet();
    });
    registerWatcher();
    readQuiet();
}

void NoticeHub::removeUser()
{
    if (m_users <= 0 || --m_users != 0) {
        return;
    }
    if (m_cinnamon) {
        // Do not disturb is the desktop's own switch here and stays as it is.
        // What was read off the bus is kept only while a dock has a bell.
        stopCinnamon();
        clear();
        return;
    }
    setQuiet(false);
    QDBusConnection bus = QDBusConnection::sessionBus();
    QDBusMessage call = QDBusMessage::createMethodCall(serverService, serverPath, managerInterface, QStringLiteral("UnRegisterWatcher"));
    bus.call(call, QDBus::NoBlock);
    bus.disconnect(serverService, serverPath, propertiesInterface, QStringLiteral("PropertiesChanged"), this,
                   SLOT(propertiesChanged(QString, QVariantMap, QStringList)));
    bus.unregisterObject(watcherObject);
    delete m_serverWatch;
    m_serverWatch = nullptr;
}

void NoticeHub::registerWatcher()
{
    QDBusMessage call = QDBusMessage::createMethodCall(serverService, serverPath, managerInterface, QStringLiteral("RegisterWatcher"));
    auto *watch = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(call), this);
    connect(watch, &QDBusPendingCallWatcher::finished, this, [](QDBusPendingCallWatcher *w) {
        if (w->isError()) {
            qWarning("wobbledock: the notification server did not take the dock as a watcher; the bell will stay at nought");
        }
        w->deleteLater();
    });
}

void NoticeHub::readQuiet()
{
    if (m_cinnamon) {
        auto *process = new QProcess(this);
        connect(process, &QProcess::finished, this, [this, process](int code) {
            process->deleteLater();
            const bool quiet = process->readAllStandardOutput().trimmed() == "false";
            if (code == 0 && quiet != m_quiet) {
                m_quiet = quiet;
                Q_EMIT quietChanged();
            }
        });
        connect(process, &QProcess::errorOccurred, process, &QObject::deleteLater);
        process->start(QStringLiteral("gsettings"), {QStringLiteral("get"), cinnamonSchema, cinnamonKey});
        return;
    }
    QDBusMessage call = QDBusMessage::createMethodCall(serverService, serverPath, propertiesInterface, QStringLiteral("Get"));
    call << serverInterface << QStringLiteral("Inhibited");
    auto *watch = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(call), this);
    connect(watch, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
        const QDBusPendingReply<QDBusVariant> reply = *w;
        if (reply.isValid()) {
            const bool quiet = reply.value().variant().toBool();
            if (quiet != m_quiet) {
                m_quiet = quiet;
                Q_EMIT quietChanged();
            }
        }
        w->deleteLater();
    });
}

void NoticeHub::propertiesChanged(const QString &interface, const QVariantMap &changed, const QStringList &invalidated)
{
    if (interface != serverInterface) {
        return;
    }
    if (changed.contains(QStringLiteral("Inhibited"))) {
        const bool quiet = changed.value(QStringLiteral("Inhibited")).toBool();
        if (quiet != m_quiet) {
            m_quiet = quiet;
            Q_EMIT quietChanged();
        }
    } else if (invalidated.contains(QStringLiteral("Inhibited"))) {
        readQuiet();
    }
}

bool NoticeHub::fromServer() const
{
    if (!calledFromDBus()) {
        return true;
    }
    const QDBusReply<QString> owner = connection().interface()->serviceOwner(serverService);
    return owner.isValid() && owner.value() == message().service();
}

void NoticeHub::Notify(uint id, const QString &app, uint replacesId, const QString &icon, const QString &summary, const QString &body,
                       const QStringList &actions, const QVariantMap &hints, int timeout)
{
    Q_UNUSED(timeout)
    if (!fromServer()) {
        return;
    }
    Notice n;
    n.id = id;
    n.app = app;
    n.icon = icon.isEmpty() ? hints.value(QStringLiteral("desktop-entry")).toString() : icon;
    n.summary = summary;
    n.body = body;
    n.actions = actions;
    take(n, replacesId);
}

void NoticeHub::take(Notice n, uint replacesId)
{
    n.icon = cleanIcon(n.icon);
    // The text may carry simple markup; it is shown as plain text.
    // Only the start is ever shown, and a very long text would hold up the
    // dock while it is read as markup.
    n.body = QTextDocumentFragment::fromHtml(n.body.left(4000)).toPlainText();
    n.when = QDateTime::currentDateTime();

    // An update to one already kept takes its place at the top and is not
    // counted again.
    bool update = false;
    for (qsizetype i = 0; i < m_notices.size(); ++i) {
        const uint kept = m_notices.at(i).id;
        if (kept == n.id || (replacesId != 0 && kept == replacesId)) {
            m_notices.removeAt(i);
            update = true;
            break;
        }
    }
    m_notices.prepend(n);
    while (m_notices.size() > keep) {
        m_notices.removeLast();
    }
    Q_EMIT noticesChanged();
    if (!update) {
        ++m_unread;
        Q_EMIT unreadChanged();
    }
}

void NoticeHub::CloseNotification(uint id)
{
    if (fromServer()) {
        closed(id);
    }
}

void NoticeHub::closed(uint id)
{
    for (Notice &n : m_notices) {
        if (n.id == id && n.live) {
            n.live = false;
            Q_EMIT noticesChanged();
            return;
        }
    }
}

void NoticeHub::markRead()
{
    if (m_unread != 0) {
        m_unread = 0;
        Q_EMIT unreadChanged();
    }
}

void NoticeHub::clear()
{
    m_notices.clear();
    Q_EMIT noticesChanged();
    markRead();
}

void NoticeHub::setQuiet(bool on)
{
    if (m_cinnamon) {
        if (on != m_quiet
            && !QProcess::startDetached(QStringLiteral("gsettings"), {QStringLiteral("set"), cinnamonSchema, cinnamonKey, on ? QStringLiteral("false") : QStringLiteral("true")})) {
            qWarning("wobbledock: do not disturb could not be changed");
        }
        // The setting's watcher brings the answer.
        return;
    }
    m_wantQuiet = on;
    if (m_asking) {
        // The answer to the request in flight will look at m_wantQuiet.
        return;
    }
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (on && m_cookie == 0) {
        m_asking = true;
        QDBusMessage call = QDBusMessage::createMethodCall(serverService, serverPath, serverInterface, QStringLiteral("Inhibit"));
        call << QStringLiteral("wobbledock") << tr("Do not disturb, switched on from the dock") << QVariantMap();
        auto *watch = new QDBusPendingCallWatcher(bus.asyncCall(call), this);
        connect(watch, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
            m_asking = false;
            const QDBusPendingReply<uint> reply = *w;
            if (reply.isValid()) {
                m_cookie = reply.value();
            } else {
                qWarning("wobbledock: the notification server did not take the request for do not disturb");
            }
            Q_EMIT quietChanged();
            readQuiet();
            // Switched off again while the server was answering.
            if (!m_wantQuiet) {
                setQuiet(false);
            }
            w->deleteLater();
        });
    } else if (!on && m_cookie != 0) {
        QDBusMessage call = QDBusMessage::createMethodCall(serverService, serverPath, serverInterface, QStringLiteral("UnInhibit"));
        call << m_cookie;
        bus.call(call, QDBus::NoBlock);
        m_cookie = 0;
        Q_EMIT quietChanged();
        readQuiet();
    }
}

bool NoticeHub::openable(const Notice &n)
{
    return !n.launcher.isEmpty() || (n.live && n.actions.contains(QStringLiteral("default")));
}

bool NoticeHub::open(int row)
{
    if (row < 0 || row >= m_notices.size()) {
        return false;
    }
    const Notice &n = m_notices.at(row);
    if (m_cinnamon) {
        // A path found among the installed entries, so never an option.
        return !n.launcher.isEmpty() && QProcess::startDetached(QStringLiteral("gio"), {QStringLiteral("launch"), n.launcher});
    }
    if (!openable(n)) {
        return false;
    }
    QDBusMessage call = QDBusMessage::createMethodCall(serverService, serverPath, managerInterface, QStringLiteral("InvokeAction"));
    call << n.id << QStringLiteral("default");
    QDBusConnection::sessionBus().call(call, QDBus::NoBlock);
    return true;
}

// ----------------------------------------------------------------------
// NoticeModel
// ----------------------------------------------------------------------

NoticeModel::NoticeModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

NoticeModel::~NoticeModel()
{
    // Only let go of the watcher: nothing is announced from a model being
    // destroyed, since what reads it may be going too.
    if (m_running) {
        disconnect(NoticeHub::instance(), nullptr, this, nullptr);
        NoticeHub::instance()->removeUser();
    }
}

void NoticeModel::setRunning(bool running)
{
    if (running == m_running) {
        return;
    }
    NoticeHub *hub = NoticeHub::instance();
    beginResetModel();
    m_running = running;
    if (m_running) {
        connect(hub, &NoticeHub::noticesChanged, this, [this]() {
            // The list is short and changes rarely, so it is read afresh.
            beginResetModel();
            endResetModel();
            // Said every time: the hub has changed its list already, so the
            // number there was before can no longer be asked for.
            Q_EMIT countChanged();
        });
        connect(hub, &NoticeHub::unreadChanged, this, &NoticeModel::unreadChanged);
        connect(hub, &NoticeHub::quietChanged, this, &NoticeModel::quietChanged);
        hub->addUser();
    } else {
        disconnect(hub, nullptr, this, nullptr);
        hub->removeUser();
    }
    endResetModel();
    Q_EMIT runningChanged();
    Q_EMIT countChanged();
    Q_EMIT unreadChanged();
    Q_EMIT quietChanged();
}

int NoticeModel::unread() const
{
    return m_running ? NoticeHub::instance()->unread() : 0;
}

int NoticeModel::count() const
{
    return rowCount();
}

bool NoticeModel::quiet() const
{
    return m_running && NoticeHub::instance()->quiet();
}

bool NoticeModel::quietByDock() const
{
    return m_running && NoticeHub::instance()->quietByDock();
}

void NoticeModel::setQuietByDock(bool on)
{
    if (m_running) {
        NoticeHub::instance()->setQuiet(on);
    }
}

int NoticeModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid() || !m_running) {
        return 0;
    }
    return static_cast<int>(NoticeHub::instance()->notices().size());
}

QVariant NoticeModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= rowCount()) {
        return {};
    }
    const Notice &n = NoticeHub::instance()->notices().at(index.row());
    switch (role) {
    case AppRole:
        return n.app;
    case IconRole:
        return n.icon.isEmpty() ? QStringLiteral("preferences-desktop-notification") : n.icon;
    case SummaryRole:
        return n.summary;
    case BodyRole:
        return n.body;
    case TimeRole:
        return QLocale::system().toString(n.when.time(), QLocale::ShortFormat);
    case OpenableRole:
        return NoticeHub::openable(n);
    default:
        return {};
    }
}

QHash<int, QByteArray> NoticeModel::roleNames() const
{
    return {{AppRole, "app"},   {IconRole, "iconName"}, {SummaryRole, "summary"},
            {BodyRole, "body"}, {TimeRole, "time"},     {OpenableRole, "openable"}};
}

void NoticeModel::markRead()
{
    if (m_running) {
        NoticeHub::instance()->markRead();
    }
}

void NoticeModel::clear()
{
    if (m_running) {
        NoticeHub::instance()->clear();
    }
}

bool NoticeModel::open(int row)
{
    return m_running && NoticeHub::instance()->open(row);
}
