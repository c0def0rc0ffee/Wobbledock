/**
 * <summary>The system tray host, its per dock model and its menu reader: see TrayHost.h.</summary>
 */
#include "TrayHost.h"

#include "Platform.h"
#include "StatusHub.h"

#include <QCursor>
#include <QGuiApplication>
#include <QScreen>
#include <QtGui/qpa/qplatformscreen.h>

#include "TrayRules.h"

#include <QCoreApplication>
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMetaType>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QDBusVariant>
#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QImage>
#include <QPixmap>
#include <QTimer>

namespace {

/** <summary>The watcher's bus name on Plasma.</summary> */
const QString watcherService = QStringLiteral("org.kde.StatusNotifierWatcher");
/** <summary>The watcher's object.</summary> */
const QString watcherPath = QStringLiteral("/StatusNotifierWatcher");
/** <summary>The watcher's interface.</summary> */
const QString watcherInterface = QStringLiteral("org.kde.StatusNotifierWatcher");
/** <summary>A tray item's interface.</summary> */
const QString itemInterface = QStringLiteral("org.kde.StatusNotifierItem");
/** <summary>The menu protocol's interface.</summary> */
const QString menuInterface = QStringLiteral("com.canonical.dbusmenu");
/** <summary>The standard properties interface.</summary> */
const QString propertiesInterface = QStringLiteral("org.freedesktop.DBus.Properties");

/**
 * <summary>Builds an icon from the pictures an item sends, in every size it sends.</summary>
 * <param name="arg">The a(iiay) value: width, height and pixels, for each size.</param>
 * <returns>The icon, or a null icon when nothing usable came.</returns>
 */
QIcon iconFromPixmaps(const QDBusArgument &arg)
{
    QIcon icon;
    arg.beginArray();
    while (!arg.atEnd()) {
        int width = 0;
        int height = 0;
        QByteArray bytes;
        arg.beginStructure();
        arg >> width >> height >> bytes;
        arg.endStructure();
        const QByteArray pixels = Wobbledock::TrayRules::hostOrderPixels(width, height, bytes);
        if (!pixels.isEmpty()) {
            // Copied, since the image only borrows the bytes.
            const QImage image(reinterpret_cast<const uchar *>(pixels.constData()), width, height, QImage::Format_ARGB32);
            icon.addPixmap(QPixmap::fromImage(image.copy()));
        }
    }
    arg.endArray();
    return icon;
}

/**
 * <summary>The icon a property holding pictures stands for.</summary>
 * <param name="value">The property's value as it came in a GetAll answer.</param>
 * <returns>The icon, or a null icon.</returns>
 */
QIcon iconFromValue(const QVariant &value)
{
    if (!value.canConvert<QDBusArgument>()) {
        return {};
    }
    const QDBusArgument arg = value.value<QDBusArgument>();
    // Any program can offer a tray item, so the shape is checked before a
    // single value is read: reading the wrong shape aborts the program.
    if (arg.currentSignature() != QLatin1String("a(iiay)")) {
        return {};
    }
    return iconFromPixmaps(arg);
}

/**
 * <summary>Finds an icon by name, looking first in the item's own folder of icons if it has one.</summary>
 * <param name="name">The icon's name, or a path to a picture file.</param>
 * <param name="themePath">The item's IconThemePath, or empty.</param>
 * <returns>The icon, or a null icon when nothing by that name is found.</returns>
 * <remarks>The item's folder is searched two levels deep at most, as a theme lays out its sizes and kinds; the item chooses the folder, and a search of a whole tree would hold up the dock.</remarks>
 */
QIcon iconByName(const QString &name, const QString &themePath)
{
    if (name.isEmpty()) {
        return {};
    }
    if (QFileInfo(name).isAbsolute()) {
        return QFileInfo::exists(name) ? QIcon(name) : QIcon();
    }
    if (!themePath.isEmpty() && QFileInfo(themePath).isDir()) {
        // Programs that ship their own tray pictures put them here, often
        // in a theme's folder layout, so the folder is searched through.
        const QStringList files{name + QStringLiteral(".png"), name + QStringLiteral(".svg"), name + QStringLiteral(".svgz")};
        QStringList folders{themePath};
        for (int depth = 0; depth < 3 && !folders.isEmpty(); ++depth) {
            QStringList next;
            for (const QString &folder : std::as_const(folders)) {
                const QDir dir(folder);
                for (const QString &file : files) {
                    if (dir.exists(file)) {
                        return QIcon(dir.filePath(file));
                    }
                }
                if (depth < 2) {
                    for (const QString &sub : dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
                        next.append(dir.filePath(sub));
                    }
                }
            }
            folders = next;
        }
    }
    if (QIcon::hasThemeIcon(name)) {
        return QIcon::fromTheme(name);
    }
    return {};
}

/**
 * <summary>Reads a dbusmenu entry's number and properties from a layout structure.</summary>
 * <param name="arg">The (ia{sv}av) structure.</param>
 * <param name="id">Receives the entry's number.</param>
 * <param name="props">Receives its properties.</param>
 * <param name="children">Receives its children, each still wrapped, or is left alone when null.</param>
 * <returns>False, with nothing read, when the value is not that structure.</returns>
 */
bool readLayout(const QDBusArgument &arg, int &id, QVariantMap &props, QList<QDBusArgument> *children)
{
    // Checked first, for the same reason as the pictures.
    if (arg.currentSignature() != QLatin1String("(ia{sv}av)")) {
        return false;
    }
    arg.beginStructure();
    arg >> id >> props;
    arg.beginArray();
    while (!arg.atEnd()) {
        QDBusVariant child;
        arg >> child;
        if (children) {
            children->append(child.variant().value<QDBusArgument>());
        }
    }
    arg.endArray();
    arg.endStructure();
    return true;
}

} // namespace

// ----------------------------------------------------------------------
// TrayHub
// ----------------------------------------------------------------------

TrayHub *TrayHub::instance()
{
    // Owned by the application, so it goes when the program does.
    static QPointer<TrayHub> hub;
    if (!hub) {
        hub = new TrayHub();
        if (QCoreApplication::instance()) {
            hub->setParent(QCoreApplication::instance());
        }
    }
    return hub;
}

TrayHub::TrayHub()
    : QObject(nullptr)
    , m_hostName(QStringLiteral("org.kde.StatusNotifierHost-%1").arg(QCoreApplication::applicationPid()))
{
}

void TrayHub::addUser()
{
    if (++m_users != 1) {
        return;
    }
    QDBusConnection bus = QDBusConnection::sessionBus();
    // The watcher only takes a host whose name it can see on the bus.
    bus.registerService(m_hostName);
    bus.connect(watcherService, watcherPath, watcherInterface, QStringLiteral("StatusNotifierItemRegistered"), this,
                SLOT(itemRegistered(QString)));
    bus.connect(watcherService, watcherPath, watcherInterface, QStringLiteral("StatusNotifierItemUnregistered"), this,
                SLOT(itemUnregistered(QString)));
    m_watcherWatch = new QDBusServiceWatcher(watcherService, bus, QDBusServiceWatcher::WatchForRegistration, this);
    connect(m_watcherWatch, &QDBusServiceWatcher::serviceRegistered, this, [this]() { registerHost(); });
    registerHost();
}

void TrayHub::removeUser()
{
    if (m_users <= 0 || --m_users != 0) {
        return;
    }
    QDBusConnection bus = QDBusConnection::sessionBus();
    bus.disconnect(watcherService, watcherPath, watcherInterface, QStringLiteral("StatusNotifierItemRegistered"), this,
                   SLOT(itemRegistered(QString)));
    bus.disconnect(watcherService, watcherPath, watcherInterface, QStringLiteral("StatusNotifierItemUnregistered"), this,
                   SLOT(itemUnregistered(QString)));
    delete m_watcherWatch;
    m_watcherWatch = nullptr;
    const QStringList keys = m_links.keys();
    for (const QString &key : keys) {
        itemUnregistered(key);
    }
    bus.unregisterService(m_hostName);
    Q_EMIT changed();
}

QList<TrayItem> TrayHub::shown() const
{
    QList<TrayItem> out;
    for (const TrayItem &item : m_items) {
        if (item.known && Wobbledock::TrayRules::shows(item.status)) {
            out.append(item);
        }
    }
    return out;
}

void TrayHub::registerHost()
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    QDBusMessage reg = QDBusMessage::createMethodCall(watcherService, watcherPath, watcherInterface,
                                                      QStringLiteral("RegisterStatusNotifierHost"));
    reg << m_hostName;
    bus.call(reg, QDBus::NoBlock);

    QDBusMessage list = QDBusMessage::createMethodCall(watcherService, watcherPath, propertiesInterface, QStringLiteral("Get"));
    list << watcherInterface << QStringLiteral("RegisteredStatusNotifierItems");
    auto *watch = new QDBusPendingCallWatcher(bus.asyncCall(list), this);
    connect(watch, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
        const QDBusPendingReply<QDBusVariant> reply = *w;
        if (reply.isValid() && m_users > 0) {
            const QStringList entries = reply.value().variant().toStringList();
            // A watcher started afresh knows nothing of items that went
            // while it was away, and says nothing of them either.
            const QStringList known = m_links.keys();
            for (const QString &key : known) {
                if (!entries.contains(key)) {
                    itemUnregistered(key);
                }
            }
            for (const QString &entry : entries) {
                addItem(entry);
            }
        } else if (!reply.isValid()) {
            qWarning("wobbledock: the system tray could not be read; is Plasma's tray watcher running?");
        }
        w->deleteLater();
    });
}

void TrayHub::itemRegistered(const QString &entry)
{
    if (m_users > 0) {
        addItem(entry);
    }
}

void TrayHub::itemUnregistered(const QString &entry)
{
    TrayItemLink *link = m_links.take(entry);
    if (!link) {
        return;
    }
    const Wobbledock::TrayRules::ItemAddress address = Wobbledock::TrayRules::addressOf(entry);
    QDBusConnection bus = QDBusConnection::sessionBus();
    for (const char *signal : {"NewTitle", "NewIcon", "NewAttentionIcon", "NewOverlayIcon", "NewToolTip", "NewStatus", "NewMenu"}) {
        bus.disconnect(address.service, address.path, itemInterface, QString::fromLatin1(signal), link, SLOT(poke(QDBusMessage)));
    }
    link->deleteLater();
    for (qsizetype i = 0; i < m_items.size(); ++i) {
        if (m_items.at(i).key == entry) {
            m_items.removeAt(i);
            break;
        }
    }
    Q_EMIT changed();
}

void TrayHub::addItem(const QString &entry)
{
    if (m_links.contains(entry)) {
        return;
    }
    const Wobbledock::TrayRules::ItemAddress address = Wobbledock::TrayRules::addressOf(entry);
    if (address.service.isEmpty()) {
        return;
    }
    TrayItem item;
    item.key = entry;
    item.service = address.service;
    item.path = address.path;
    m_items.append(item);

    auto *link = new TrayItemLink(entry, this);
    m_links.insert(entry, link);
    connect(link, &TrayItemLink::poked, this, [this](const QString &key) { readItem(key, false); });
    QDBusConnection bus = QDBusConnection::sessionBus();
    for (const char *signal : {"NewTitle", "NewIcon", "NewAttentionIcon", "NewOverlayIcon", "NewToolTip", "NewStatus", "NewMenu"}) {
        bus.connect(address.service, address.path, itemInterface, QString::fromLatin1(signal), link, SLOT(poke(QDBusMessage)));
    }
    readItem(entry, true);
}

void TrayHub::readItem(const QString &key, bool retry)
{
    const Wobbledock::TrayRules::ItemAddress address = Wobbledock::TrayRules::addressOf(key);
    QDBusMessage get = QDBusMessage::createMethodCall(address.service, address.path, propertiesInterface, QStringLiteral("GetAll"));
    get << itemInterface;
    auto *watch = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(get), this);
    connect(watch, &QDBusPendingCallWatcher::finished, this, [this, key, retry](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        const QDBusPendingReply<QVariantMap> reply = *w;
        if (!reply.isValid()) {
            // Some programs list an item a moment before they offer it, so
            // a first read that fails is tried once more a second later.
            if (retry) {
                QTimer::singleShot(1000, this, [this, key]() {
                    if (m_links.contains(key)) {
                        readItem(key, false);
                    }
                });
            }
            return;
        }
        for (TrayItem &item : m_items) {
            if (item.key != key) {
                continue;
            }
            const QVariantMap props = reply.value();
            item.title = props.value(QStringLiteral("Title")).toString();
            item.status = props.value(QStringLiteral("Status")).toString();
            item.itemIsMenu = props.value(QStringLiteral("ItemIsMenu")).toBool();
            item.menuPath = props.value(QStringLiteral("Menu")).value<QDBusObjectPath>().path();
            // Some programs give "/" or "/NO_DBUSMENU" for no menu at all.
            if (item.menuPath == QLatin1String("/") || item.menuPath == QLatin1String("/NO_DBUSMENU")) {
                item.menuPath.clear();
            }
            const QString themePath = props.value(QStringLiteral("IconThemePath")).toString();
            QIcon normal = iconByName(props.value(QStringLiteral("IconName")).toString(), themePath);
            if (normal.isNull()) {
                normal = iconFromValue(props.value(QStringLiteral("IconPixmap")));
            }
            QIcon attention;
            if (item.status.compare(QLatin1String("NeedsAttention"), Qt::CaseInsensitive) == 0) {
                attention = iconByName(props.value(QStringLiteral("AttentionIconName")).toString(), themePath);
                if (attention.isNull()) {
                    attention = iconFromValue(props.value(QStringLiteral("AttentionIconPixmap")));
                }
            }
            item.icon = attention.isNull() ? normal : attention;
            item.tipTitle.clear();
            item.tipText.clear();
            const QVariant tip = props.value(QStringLiteral("ToolTip"));
            if (tip.canConvert<QDBusArgument>() && tip.value<QDBusArgument>().currentSignature() == QLatin1String("(sa(iiay)ss)")) {
                // (s a(iiay) s s): icon name, pictures, heading, text.
                const QDBusArgument arg = tip.value<QDBusArgument>();
                QString tipIcon;
                arg.beginStructure();
                arg >> tipIcon;
                iconFromPixmaps(arg);
                arg >> item.tipTitle >> item.tipText;
                arg.endStructure();
            }
            item.known = true;
            Q_EMIT changed();
            return;
        }
    });
}

void TrayHub::call(const QString &key, const QString &method, QObject *caller)
{
    for (const TrayItem &item : std::as_const(m_items)) {
        if (item.key != key) {
            continue;
        }
        QDBusMessage call = QDBusMessage::createMethodCall(item.service, item.path, itemInterface, method);
        // Where the click was, for items that put up something of their own
        // there. Only X11 can say; Wayland gives nought, nought.
        QPoint at;
        if (Platform::instance()->x11()) {
            at = QCursor::pos();
            if (QScreen *screen = QGuiApplication::screenAt(at)) {
                // From the screen's logical top left to its native one, which
                // differ on screens of mixed scale.
                const QPoint origin = screen->geometry().topLeft();
                const QPoint nativeOrigin = screen->handle() ? screen->handle()->geometry().topLeft() : origin;
                at = nativeOrigin + (at - origin) * screen->devicePixelRatio();
            }
        }
        call << at.x() << at.y();
        const bool hasMenu = !item.menuPath.isEmpty();
        auto *watch = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(call), this);
        const QPointer<QObject> asker(caller);
        connect(watch, &QDBusPendingCallWatcher::finished, this, [this, key, hasMenu, method, asker](QDBusPendingCallWatcher *w) {
            // Plasma does the same: an item that will not activate gets its
            // menu, on the dock that was clicked and no other.
            if (w->isError() && hasMenu && method == QLatin1String("Activate") && asker) {
                Q_EMIT menuWanted(key, asker.data());
            }
            w->deleteLater();
        });
        return;
    }
}

void TrayHub::scroll(const QString &key, int delta, bool horizontal)
{
    for (const TrayItem &item : std::as_const(m_items)) {
        if (item.key == key) {
            QDBusMessage call = QDBusMessage::createMethodCall(item.service, item.path, itemInterface, QStringLiteral("Scroll"));
            call << delta << (horizontal ? QStringLiteral("horizontal") : QStringLiteral("vertical"));
            QDBusConnection::sessionBus().call(call, QDBus::NoBlock);
            return;
        }
    }
}

// ----------------------------------------------------------------------
// TrayModel
// ----------------------------------------------------------------------

TrayModel::TrayModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

TrayModel::~TrayModel()
{
    // Only let go of the host: nothing is announced from a model being
    // destroyed, since what reads it may be going too.
    if (m_running) {
        disconnect(TrayHub::instance(), nullptr, this, nullptr);
        TrayHub::instance()->removeUser();
    }
    if (m_followingStatus) {
        disconnect(StatusHub::instance(), nullptr, this, nullptr);
        StatusHub::instance()->removeUser();
    }
}

void TrayModel::setRunning(bool running)
{
    if (running == m_running) {
        return;
    }
    m_running = running;
    TrayHub *hub = TrayHub::instance();
    if (m_running) {
        connect(hub, &TrayHub::changed, this, [this]() { refresh(); });
        connect(hub, &TrayHub::menuWanted, this, [this](const QString &key, QObject *asker) {
            if (asker != this) {
                return;
            }
            const int row = rowOf(key);
            if (row >= 0) {
                Q_EMIT menuWanted(row);
            }
        });
        hub->addUser();
    } else {
        disconnect(hub, nullptr, this, nullptr);
        hub->removeUser();
    }
    followStatus();
    refresh();
    Q_EMIT runningChanged();
}

void TrayModel::setStatus(bool status)
{
    if (status == m_status) {
        return;
    }
    m_status = status;
    followStatus();
    refresh();
    Q_EMIT statusChanged();
}

void TrayModel::followStatus()
{
    const bool follow = m_running && m_status;
    if (follow == m_followingStatus) {
        return;
    }
    m_followingStatus = follow;
    StatusHub *hub = StatusHub::instance();
    if (follow) {
        connect(hub, &StatusHub::changed, this, [this]() { refresh(true); });
        hub->addUser();
    } else {
        disconnect(hub, nullptr, this, nullptr);
        hub->removeUser();
    }
}

void TrayModel::refresh(bool ownOnly)
{
    QList<TrayItem> next = m_running ? TrayHub::instance()->shown() : QList<TrayItem>();
    const int firstOwn = static_cast<int>(next.size());
    if (m_followingStatus) {
        const QList<StatusHub::Entry> entries = StatusHub::instance()->shown();
        for (const StatusHub::Entry &entry : entries) {
            TrayItem item;
            item.key = Wobbledock::StatusRules::keyFor(entry.first);
            item.own = entry.first;
            item.title = entry.second.title;
            item.tipText = entry.second.tip;
            item.status = entry.second.attention ? QStringLiteral("NeedsAttention") : QStringLiteral("Active");
            item.icon = QIcon::fromTheme(entry.second.icon);
            item.known = true;
            next.append(item);
        }
    }
    bool same = next.size() == m_rows.size();
    for (qsizetype i = 0; same && i < next.size(); ++i) {
        same = next.at(i).key == m_rows.at(i).key;
    }
    if (same) {
        m_rows = next;
        const int first = ownOnly ? firstOwn : 0;
        if (first < count()) {
            Q_EMIT dataChanged(index(first), index(count() - 1));
        }
        return;
    }
    const int before = count();
    beginResetModel();
    m_rows = next;
    endResetModel();
    if (count() != before) {
        Q_EMIT countChanged();
    }
}

int TrayModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : count();
}

QVariant TrayModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= count()) {
        return {};
    }
    const TrayItem &item = m_rows.at(index.row());
    switch (role) {
    case IconRole:
        return QVariant::fromValue(item.icon);
    case TitleRole:
        return item.tipTitle.isEmpty() ? item.title : item.tipTitle;
    case TipRole:
        return item.tipText;
    case AttentionRole:
        return item.status.compare(QLatin1String("NeedsAttention"), Qt::CaseInsensitive) == 0;
    case KeyRole:
        return item.key;
    default:
        return {};
    }
}

QHash<int, QByteArray> TrayModel::roleNames() const
{
    return {{IconRole, "trayIcon"}, {TitleRole, "title"}, {TipRole, "tip"}, {AttentionRole, "attention"}, {KeyRole, "key"}};
}

bool TrayModel::activate(int row)
{
    if (row < 0 || row >= count()) {
        return false;
    }
    const TrayItem item = m_rows.at(row);
    if (item.own) {
        StatusHub::instance()->open(*item.own);
        return false;
    }
    if (item.itemIsMenu && !item.menuPath.isEmpty()) {
        return true;
    }
    TrayHub::instance()->call(item.key, QStringLiteral("Activate"), this);
    return false;
}

void TrayModel::secondaryActivate(int row)
{
    if (row < 0 || row >= count()) {
        return;
    }
    if (const auto own = m_rows.at(row).own) {
        StatusHub::instance()->secondary(*own);
        return;
    }
    TrayHub::instance()->call(m_rows.at(row).key, QStringLiteral("SecondaryActivate"), this);
}

void TrayModel::contextMenu(int row)
{
    if (row < 0 || row >= count()) {
        return;
    }
    if (const auto own = m_rows.at(row).own) {
        StatusHub::instance()->openSettings(*own);
        return;
    }
    TrayHub::instance()->call(m_rows.at(row).key, QStringLiteral("ContextMenu"), this);
}

void TrayModel::scroll(int row, int delta, bool horizontal)
{
    if (row < 0 || row >= count()) {
        return;
    }
    if (const auto own = m_rows.at(row).own) {
        if (!horizontal) {
            StatusHub::instance()->scroll(*own, delta);
        }
        return;
    }
    TrayHub::instance()->scroll(m_rows.at(row).key, delta, horizontal);
}

QString TrayModel::menuService(int row) const
{
    return row >= 0 && row < count() && !m_rows.at(row).menuPath.isEmpty() ? m_rows.at(row).service : QString();
}

QString TrayModel::menuPath(int row) const
{
    return row >= 0 && row < count() ? m_rows.at(row).menuPath : QString();
}

int TrayModel::rowOf(const QString &key) const
{
    for (qsizetype i = 0; i < m_rows.size(); ++i) {
        if (m_rows.at(i).key == key) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

// ----------------------------------------------------------------------
// TrayMenuModel
// ----------------------------------------------------------------------

TrayMenuModel::TrayMenuModel(QObject *parent)
    : QAbstractListModel(parent)
{
    m_reread.setSingleShot(true);
    m_reread.setInterval(150);
    connect(&m_reread, &QTimer::timeout, this, [this]() { readLevel(false); });
}

int TrayMenuModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_rows.size());
}

QVariant TrayMenuModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_rows.size()) {
        return {};
    }
    const Entry &e = m_rows.at(index.row());
    switch (role) {
    case LabelRole:
        return e.label;
    case EnabledRole:
        return e.enabled;
    case SeparatorRole:
        return e.separator;
    case ToggleRole:
        return e.toggle;
    case CheckedRole:
        return e.checked;
    case SubmenuRole:
        return e.submenu;
    case IconRole:
        return e.icon;
    default:
        return {};
    }
}

QHash<int, QByteArray> TrayMenuModel::roleNames() const
{
    return {{LabelRole, "label"},   {EnabledRole, "enabled"}, {SeparatorRole, "separator"}, {ToggleRole, "toggle"},
            {CheckedRole, "checked"}, {SubmenuRole, "submenu"}, {IconRole, "iconName"}};
}

void TrayMenuModel::open()
{
    if (m_service.isEmpty() || m_path.isEmpty()) {
        return;
    }
    listen(true);
    m_stack = {0};
    sendEvent(0, QStringLiteral("opened"));
    readLevel();
}

void TrayMenuModel::close()
{
    if (!m_stack.isEmpty()) {
        sendEvent(0, QStringLiteral("closed"));
    }
    listen(false);
    m_reread.stop();
    ++m_readNumber;
    beginResetModel();
    m_rows.clear();
    m_stack.clear();
    m_ready = false;
    endResetModel();
    Q_EMIT levelChanged();
}

bool TrayMenuModel::choose(int row)
{
    // The rows of a level still being read may be the level before's.
    if (!m_ready || row < 0 || row >= m_rows.size()) {
        return false;
    }
    const Entry e = m_rows.at(row);
    if (!e.enabled || e.separator) {
        return false;
    }
    if (e.submenu) {
        m_stack.append(e.id);
        readLevel();
        return false;
    }
    sendEvent(e.id, QStringLiteral("clicked"));
    return true;
}

void TrayMenuModel::back()
{
    if (m_stack.size() > 1) {
        m_stack.removeLast();
        readLevel();
    }
}

void TrayMenuModel::remoteChanged(const QDBusMessage &message)
{
    Q_UNUSED(message)
    // Gathered up and read once, quietly: a program that says its menu
    // changed every time it is asked must not set off a loop, and one that
    // updates a label every second must not make the list flicker.
    if (!m_stack.isEmpty()) {
        m_reread.start();
    }
}

void TrayMenuModel::listen(bool on)
{
    if (on == m_listening) {
        return;
    }
    m_listening = on;
    QDBusConnection bus = QDBusConnection::sessionBus();
    for (const char *signal : {"LayoutUpdated", "ItemsPropertiesUpdated"}) {
        if (on) {
            bus.connect(m_service, m_path, menuInterface, QString::fromLatin1(signal), this, SLOT(remoteChanged(QDBusMessage)));
        } else {
            bus.disconnect(m_service, m_path, menuInterface, QString::fromLatin1(signal), this, SLOT(remoteChanged(QDBusMessage)));
        }
    }
}

void TrayMenuModel::sendEvent(int id, const QString &event)
{
    QDBusMessage call = QDBusMessage::createMethodCall(m_service, m_path, menuInterface, QStringLiteral("Event"));
    call << id << event << QVariant::fromValue(QDBusVariant(QString()))
         << static_cast<uint>(QDateTime::currentSecsSinceEpoch() & 0xffffffffu);
    QDBusConnection::sessionBus().call(call, QDBus::NoBlock);
}

void TrayMenuModel::readLevel(bool entering)
{
    if (m_stack.isEmpty()) {
        return;
    }
    const int parentId = m_stack.constLast();
    const int number = ++m_readNumber;
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (entering) {
        // A new level: its rows cannot be chosen until it has been read.
        m_ready = false;
        Q_EMIT levelChanged();
        // Many programs fill a submenu only when told it is about to show. The
        // answer is not waited for: the layout is asked for straight after, and
        // a program that changes it then says so with LayoutUpdated.
        QDBusMessage about = QDBusMessage::createMethodCall(m_service, m_path, menuInterface, QStringLiteral("AboutToShow"));
        about << parentId;
        bus.call(about, QDBus::NoBlock);
    }

    QDBusMessage get = QDBusMessage::createMethodCall(m_service, m_path, menuInterface, QStringLiteral("GetLayout"));
    get << parentId << 1 << QStringList();
    auto *watch = new QDBusPendingCallWatcher(bus.asyncCall(get), this);
    connect(watch, &QDBusPendingCallWatcher::finished, this, [this, number](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        if (number != m_readNumber) {
            return;
        }
        const QDBusMessage reply = w->reply();
        QList<Entry> rows;
        if (reply.type() == QDBusMessage::ReplyMessage && reply.arguments().size() >= 2) {
            int rootId = 0;
            QVariantMap rootProps;
            QList<QDBusArgument> children;
            if (reply.arguments().at(1).canConvert<QDBusArgument>()) {
                readLayout(reply.arguments().at(1).value<QDBusArgument>(), rootId, rootProps, &children);
            }
            for (const QDBusArgument &child : std::as_const(children)) {
                Entry e;
                QVariantMap p;
                if (!readLayout(child, e.id, p, nullptr)) {
                    continue;
                }
                if (p.contains(QStringLiteral("visible")) && !p.value(QStringLiteral("visible")).toBool()) {
                    continue;
                }
                e.separator = p.value(QStringLiteral("type")).toString() == QLatin1String("separator");
                e.label = Wobbledock::TrayRules::cleanLabel(p.value(QStringLiteral("label")).toString());
                e.enabled = p.value(QStringLiteral("enabled"), true).toBool();
                e.toggle = p.value(QStringLiteral("toggle-type")).toString();
                e.checked = p.value(QStringLiteral("toggle-state")).toInt() == 1;
                e.submenu = p.value(QStringLiteral("children-display")).toString() == QLatin1String("submenu");
                e.icon = p.value(QStringLiteral("icon-name")).toString();
                rows.append(e);
            }
        }
        // A separator at either end, or two together, says nothing.
        while (!rows.isEmpty() && rows.constFirst().separator) {
            rows.removeFirst();
        }
        while (!rows.isEmpty() && rows.constLast().separator) {
            rows.removeLast();
        }
        for (qsizetype i = rows.size() - 1; i > 0; --i) {
            if (rows.at(i).separator && rows.at(i - 1).separator) {
                rows.removeAt(i);
            }
        }
        beginResetModel();
        m_rows = rows;
        m_ready = true;
        endResetModel();
        Q_EMIT levelChanged();
    });
}
