/**
 * <summary>The notifications watcher and the bell's model: see Notices.h.</summary>
 */
#include "Notices.h"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusReply>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QDBusVariant>
#include <QLocale>
#include <QPointer>
#include <QTextDocumentFragment>
#include <QUrl>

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
{
}

void NoticeHub::addUser()
{
    if (++m_users != 1) {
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
    // An icon may come as a file address; the icon drawing takes a path.
    n.icon = icon.startsWith(QLatin1String("file://")) ? QUrl(icon).toLocalFile() : icon;
    if (n.icon.isEmpty()) {
        n.icon = hints.value(QStringLiteral("desktop-entry")).toString();
    }
    n.summary = summary;
    // The text may carry simple markup; it is shown as plain text.
    // Only the start is ever shown, and a very long text would hold up the
    // dock while it is read as markup.
    n.body = QTextDocumentFragment::fromHtml(body.left(4000)).toPlainText();
    n.actions = actions;
    n.when = QDateTime::currentDateTime();

    // An update to one already kept takes its place at the top and is not
    // counted again.
    bool update = false;
    for (qsizetype i = 0; i < m_notices.size(); ++i) {
        const uint kept = m_notices.at(i).id;
        if (kept == id || (replacesId != 0 && kept == replacesId)) {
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
    if (!fromServer()) {
        return;
    }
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

bool NoticeHub::open(int row)
{
    if (row < 0 || row >= m_notices.size()) {
        return false;
    }
    const Notice &n = m_notices.at(row);
    if (!n.live || !n.actions.contains(QStringLiteral("default"))) {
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
            const int before = rowCount();
            beginResetModel();
            endResetModel();
            if (rowCount() != before) {
                Q_EMIT countChanged();
            }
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
        return n.live && n.actions.contains(QStringLiteral("default"));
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
