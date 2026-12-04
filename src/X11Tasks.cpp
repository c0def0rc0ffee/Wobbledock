/**
 * <summary>Implementation of the X11 window list: see X11Tasks.h.</summary>
 * <remarks>
 * Rows carry a key so that a change can be told to the view as the rows
 * removed, inserted and moved, never as a reset: a reset in the middle of a
 * drag or an animation would throw the dock's state away.
 * </remarks>
 */
#include "X11Tasks.h"

#include "AppList.h"
#include "LauncherDrop.h"
#include "WindowMatch.h"
#include "X11Atoms.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QImage>
#include <QPixmap>
#include <QProcess>
#include <QProcessEnvironment>
#include <QScreen>
#include <QSet>
#include <QStandardPaths>
#include <QSysInfo>
#include <QTextStream>
#include <QTimer>
#include <QtGui/qpa/qplatformscreen.h>

#include <xcb/xcb.h>

#include <cstdlib>
#include <unistd.h>

namespace {

/** <summary>The prefix of a pinned launcher's row key.</summary> */
const QString kLauncherKey = QStringLiteral("L:");
/** <summary>The prefix of a running, unpinned application's row key.</summary> */
const QString kGroupKey = QStringLiteral("G:");

/** <summary>The folders searched for programs, from PATH.</summary> <returns>The folders, in order.</returns> */
QStringList searchPath()
{
    return qEnvironmentVariable("PATH").split(QLatin1Char(':'), Qt::SkipEmptyParts);
}

/**
 * <summary>Reads the keys this model needs from a launcher entry.</summary>
 * <param name="path">The file.</param>
 * <param name="keys">Filled with every plain key of the group, the first of a repeated key winning; the model uses Icon, StartupWMClass, Exec and Type.</param>
 * <returns>True when the file was read and is an application.</returns>
 * <remarks>Only the first "[Desktop Entry]" group, plain keys only.</remarks>
 */
bool readEntry(const QString &path, QHash<QString, QString> &keys)
{
    QFile file(path);
    if (file.size() > (1 << 20) || !file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return false;
    }
    QTextStream in(&file);
    bool inGroup = false;
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.startsWith(QLatin1Char('['))) {
            if (inGroup) {
                break;
            }
            inGroup = line == QLatin1String("[Desktop Entry]");
            continue;
        }
        if (!inGroup || line.startsWith(QLatin1Char('#'))) {
            continue;
        }
        const qsizetype eq = line.indexOf(QLatin1Char('='));
        if (eq <= 0) {
            continue;
        }
        const QString key = line.left(eq).trimmed();
        if (!keys.contains(key)) {
            keys.insert(key, line.mid(eq + 1).trimmed());
        }
    }
    return keys.value(QStringLiteral("Type")) == QLatin1String("Application");
}

/**
 * <summary>Turns a _NET_WM_ICON property into an icon.</summary>
 * <param name="values">The property: width, height, then that many ARGB pixels, repeated for each size.</param>
 * <returns>The icon with every size the window offers, or a null icon.</returns>
 */
QIcon iconFrom(const QList<uint32_t> &values)
{
    QIcon icon;
    qsizetype i = 0;
    while (i + 2 <= values.size()) {
        const int w = int(values.at(i));
        const int h = int(values.at(i + 1));
        i += 2;
        if (w <= 0 || h <= 0 || w > 1024 || h > 1024 || i + qsizetype(w) * h > values.size()) {
            break;
        }
        QImage image(w, h, QImage::Format_ARGB32);
        for (int y = 0; y < h; ++y) {
            auto *line = reinterpret_cast<uint32_t *>(image.scanLine(y));
            for (int x = 0; x < w; ++x) {
                line[x] = values.at(i + qsizetype(y) * w + x);
            }
        }
        i += qsizetype(w) * h;
        icon.addPixmap(QPixmap::fromImage(image));
    }
    return icon;
}

/** <summary>A screen's native rectangle.</summary> <param name="screen">The screen.</param> <returns>Its geometry in the X server's pixels.</returns> */
QRect nativeRect(QScreen *screen)
{
    return screen->handle() ? screen->handle()->geometry() : screen->geometry();
}

} // namespace

X11Tasks::X11Tasks(QObject *parent)
    : QAbstractListModel(parent)
    , m_x(X11Atoms::get())
{
    m_hostName = QSysInfo::machineHostName();
    // A burst of changes, such as a window flashing for attention, an icon
    // that animates or a window being dragged, is read and laid out once when
    // the event queue next empties, not once per event.
    m_settle.setSingleShot(true);
    m_settle.setInterval(0);
    connect(&m_settle, &QTimer::timeout, this, [this] {
        if (m_clientsDirty) {
            m_clientsDirty = false;
            readClients();
        }
        for (uint32_t id : std::as_const(m_dirtyWindows)) {
            auto found = m_windows.find(id);
            if (found != m_windows.end()) {
                readWindow(*found);
            }
        }
        for (uint32_t id : std::as_const(m_movedWindows)) {
            auto found = m_windows.find(id);
            if (found != m_windows.end()) {
                readGeometry(*found);
            }
        }
        m_dirtyWindows.clear();
        m_movedWindows.clear();
        rebuild();
    });
    readInstalled();
    if (!m_x) {
        return;
    }
    connect(m_x, &X11Atoms::propertyChanged, this, [this](uint32_t window, uint32_t atom) {
        const QByteArray name = m_x->atomName(atom);
        if (window == m_x->root()) {
            if (name == "_NET_CLIENT_LIST") {
                m_clientsDirty = true;
                m_settle.start();
            } else if (name == "_NET_ACTIVE_WINDOW") {
                const QList<uint32_t> active = m_x->cardinals(m_x->root(), "_NET_ACTIVE_WINDOW");
                m_active = active.isEmpty() ? 0 : active.first();
                if (m_active) {
                    m_recent.removeAll(m_active);
                    m_recent.append(m_active);
                }
                if (!m_rows.isEmpty()) {
                    Q_EMIT dataChanged(index(0), index(int(m_rows.size()) - 1), {IsActive});
                }
            }
            return;
        }
        auto found = m_windows.find(window);
        if (found == m_windows.end()) {
            return;
        }
        if (name == "_NET_WM_STATE" || name == "_NET_WM_WINDOW_TYPE" || name == "WM_CLASS" || name == "_NET_WM_ICON") {
            m_dirtyWindows.insert(window);
            m_settle.start();
        }
    });
    connect(m_x, &X11Atoms::geometryChanged, this, [this](uint32_t window) {
        auto found = m_windows.find(window);
        if (found != m_windows.end() && m_filterByScreen) {
            m_movedWindows.insert(window);
            m_settle.start();
        }
    });
    const QList<uint32_t> active = m_x->cardinals(m_x->root(), "_NET_ACTIVE_WINDOW");
    m_active = active.isEmpty() ? 0 : active.first();
    readClients();
    rebuild(true);
}

int X11Tasks::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_rows.size());
}

QVariant X11Tasks::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_rows.size()) {
        return {};
    }
    const Row &row = m_rows.at(index.row());
    switch (role) {
    case Qt::DecorationRole:
        return row.icon;
    case IsGroupParent:
        return row.windows.size() > 1;
    case IsWindow:
        return row.windows.size() == 1;
    case IsActive:
        return m_active && row.windows.contains(m_active);
    case IsLauncher:
        return row.launcher;
    case LauncherUrlWithoutIcon:
        return row.launcherUrl.isEmpty() ? QVariant() : QVariant(QUrl(row.launcherUrl));
    default:
        return {};
    }
}

QHash<int, QByteArray> X11Tasks::roleNames() const
{
    return {
        {Qt::DecorationRole, QByteArrayLiteral("decoration")},
        {IsGroupParent, QByteArrayLiteral("IsGroupParent")},
        {IsWindow, QByteArrayLiteral("IsWindow")},
        {IsActive, QByteArrayLiteral("IsActive")},
        {IsLauncher, QByteArrayLiteral("IsLauncher")},
        {LauncherUrlWithoutIcon, QByteArrayLiteral("LauncherUrlWithoutIcon")},
    };
}

void X11Tasks::setLauncherList(const QStringList &list)
{
    if (list == m_launchers) {
        return;
    }
    m_launchers = list;
    rebuild(true);
    Q_EMIT launcherListChanged();
}

void X11Tasks::setFilterByScreen(bool on)
{
    if (m_filterByScreen == on) {
        return;
    }
    m_filterByScreen = on;
    if (on) {
        for (Win &win : m_windows) {
            readGeometry(win);
        }
    }
    rebuild();
    Q_EMIT filterChanged();
}

void X11Tasks::setScreenGeometry(const QRect &geometry)
{
    if (m_screen == geometry) {
        return;
    }
    m_screen = geometry;
    rebuild();
    Q_EMIT filterChanged();
}

QModelIndex X11Tasks::makeModelIndex(int row, int childRow) const
{
    Q_UNUSED(childRow)
    return row >= 0 && row < m_rows.size() ? index(row) : QModelIndex();
}

QString X11Tasks::launcherUrlAt(int row) const
{
    return row >= 0 && row < m_rows.size() ? m_rows.at(row).launcherUrl : QString();
}

void X11Tasks::requestActivate(const QModelIndex &index)
{
    if (qEnvironmentVariableIsSet("WOBBLEDOCK_FRAMELOG")) {
        qInfo("TASKACTIVATE row=%d valid=%d", index.row(), int(index.isValid()));
    }
    if (!index.isValid() || index.row() >= m_rows.size()) {
        return;
    }
    const Row &row = m_rows.at(index.row());
    if (row.windows.isEmpty()) {
        launch(row.entryId);
        return;
    }
    // The window of the group used most recently, else its first.
    uint32_t chosen = row.windows.first();
    for (qsizetype i = m_recent.size() - 1; i >= 0; --i) {
        if (row.windows.contains(m_recent.at(i))) {
            chosen = m_recent.at(i);
            break;
        }
    }
    activateWindow(chosen);
}

void X11Tasks::requestToggleMinimized(const QModelIndex &index)
{
    if (!index.isValid() || index.row() >= m_rows.size() || !m_x) {
        return;
    }
    const Row &row = m_rows.at(index.row());
    if (!row.windows.contains(m_active)) {
        requestActivate(index);
        return;
    }
    // ICCCM's request to iconify: WM_CHANGE_STATE with IconicState (3).
    for (uint32_t id : row.windows) {
        m_x->sendToRoot(id, "WM_CHANGE_STATE", {3});
    }
}

void X11Tasks::requestNewInstance(const QModelIndex &index)
{
    if (index.isValid() && index.row() < m_rows.size()) {
        launch(m_rows.at(index.row()).entryId);
    }
}

void X11Tasks::requestClose(const QModelIndex &index)
{
    if (!index.isValid() || index.row() >= m_rows.size() || !m_x) {
        return;
    }
    // Source indication 2: a pager or task bar, which the window manager
    // obeys without second guessing it.
    for (uint32_t id : m_rows.at(index.row()).windows) {
        m_x->sendToRoot(id, "_NET_CLOSE_WINDOW", {0, 2});
    }
}

int X11Tasks::launcherPosition(const QUrl &url) const
{
    return int(m_launchers.indexOf(url.toString()));
}

bool X11Tasks::requestAddLauncher(const QUrl &url)
{
    const QString text = url.toString();
    // A launcher whose entry is not installed would never get a row, so it
    // could not be seen or unpinned: it is not pinned at all.
    if (text.isEmpty() || m_launchers.contains(text) || !m_installedById.contains(entryFor(text))) {
        return false;
    }
    m_launchers.append(text);
    rebuild();
    Q_EMIT launcherListChanged();
    return true;
}

bool X11Tasks::requestRemoveLauncher(const QUrl &url)
{
    if (!m_launchers.removeOne(url.toString())) {
        return false;
    }
    rebuild();
    Q_EMIT launcherListChanged();
    return true;
}

bool X11Tasks::move(int from, int to)
{
    if (from < 0 || to < 0 || from >= m_rows.size() || to >= m_rows.size() || from == to) {
        return false;
    }
    // beginMoveRows names the place before which the row lands, counted
    // before the move.
    beginMoveRows(QModelIndex(), from, from, QModelIndex(), to > from ? to + 1 : to);
    m_rows.move(from, to);
    endMoveRows();
    return true;
}

void X11Tasks::syncLaunchers()
{
    QStringList ordered;
    for (const Row &row : std::as_const(m_rows)) {
        if (row.launcher) {
            ordered << row.launcherUrl;
        }
    }
    // Launchers with no row now (a filter can hide nothing that is pinned,
    // but be safe) keep their place at the end.
    for (const QString &url : std::as_const(m_launchers)) {
        if (!ordered.contains(url)) {
            ordered << url;
        }
    }
    if (ordered != m_launchers) {
        m_launchers = ordered;
        Q_EMIT launcherListChanged();
    }
}

void X11Tasks::readInstalled()
{
    m_installed.clear();
    m_installedById.clear();
    // The first folder holding a file name decides it, as for the menu.
    const QStringList folders = LauncherDrop::applicationFolders();
    for (const QString &folder : folders) {
        const QDir dir(folder);
        const QFileInfoList files = dir.entryInfoList({QStringLiteral("*.desktop")}, QDir::Files | QDir::Readable, QDir::Name);
        for (const QFileInfo &info : files) {
            const QString id = info.fileName();
            if (m_installedById.contains(id)) {
                continue;
            }
            QHash<QString, QString> keys;
            if (!readEntry(info.absoluteFilePath(), keys)) {
                continue;
            }
            m_installedById.insert(id, int(m_installed.size()));
            m_installed.append({id, info.absoluteFilePath(), keys.value(QStringLiteral("Icon")), keys.value(QStringLiteral("StartupWMClass")),
                                keys.value(QStringLiteral("Exec"))});
        }
    }
}

void X11Tasks::readClients()
{
    if (!m_x) {
        return;
    }
    const QList<uint32_t> clients = m_x->cardinals(m_x->root(), "_NET_CLIENT_LIST");
    QHash<uint32_t, Win> next;
    for (uint32_t id : clients) {
        auto known = m_windows.find(id);
        if (known != m_windows.end()) {
            next.insert(id, *known);
            continue;
        }
        Win win;
        win.id = id;
        m_x->watch(id);
        readWindow(win);
        next.insert(id, win);
    }
    m_windows = next;
    m_recent.removeIf([this](uint32_t id) { return !m_windows.contains(id); });
}

void X11Tasks::readWindow(Win &win)
{
    // Type: normal and dialog windows only; no type at all means normal.
    const QList<uint32_t> types = m_x->cardinals(win.id, "_NET_WM_WINDOW_TYPE");
    bool normal = types.isEmpty();
    for (uint32_t type : types) {
        const QByteArray name = m_x->atomName(type);
        if (name == "_NET_WM_WINDOW_TYPE_NORMAL" || name == "_NET_WM_WINDOW_TYPE_DIALOG") {
            normal = true;
            break;
        }
    }
    bool skip = false;
    const QList<uint32_t> states = m_x->cardinals(win.id, "_NET_WM_STATE");
    for (uint32_t state : states) {
        if (m_x->atomName(state) == "_NET_WM_STATE_SKIP_TASKBAR") {
            skip = true;
        }
    }
    const QList<uint32_t> pids = m_x->cardinals(win.id, "_NET_WM_PID");
    const qint64 pid = pids.isEmpty() ? 0 : qint64(pids.first());
    const QString machine = QString::fromUtf8(m_x->bytes(win.id, "WM_CLIENT_MACHINE")).remove(QChar(0));
    const bool trusted = Wobbledock::WindowMatch::pidTrusted(pid, machine, m_hostName);
    // Never this program's own windows, such as its settings window.
    const bool own = trusted && pid == qint64(::getpid());
    win.listed = normal && !skip && !own;

    const QList<QByteArray> wmClass = m_x->bytes(win.id, "WM_CLASS").split('\0');
    Wobbledock::WindowMatch::Window facts;
    facts.instance = wmClass.size() > 0 ? QString::fromLocal8Bit(wmClass.at(0)) : QString();
    facts.wmClass = wmClass.size() > 1 ? QString::fromLocal8Bit(wmClass.at(1)) : QString();
    if (trusted) {
        QFile cmdline(QStringLiteral("/proc/%1/cmdline").arg(pid));
        if (cmdline.open(QIODevice::ReadOnly)) {
            const QList<QByteArray> args = cmdline.readAll().split('\0');
            for (const QByteArray &arg : args) {
                if (!arg.isEmpty()) {
                    facts.commandLine << QString::fromLocal8Bit(arg);
                }
            }
        }
    }
    QList<Wobbledock::WindowMatch::Entry> entries;
    entries.reserve(m_installed.size());
    for (const Installed &entry : std::as_const(m_installed)) {
        entries.append({entry.id, entry.startupWMClass, entry.exec});
    }
    QStringList pinned;
    for (const QString &url : std::as_const(m_launchers)) {
        pinned << entryFor(url);
    }
    win.entryId = Wobbledock::WindowMatch::match(facts, entries, pinned);
    win.group = win.entryId.isEmpty() ? QStringLiteral("class:") + (facts.wmClass.isEmpty() ? QString::number(win.id) : facts.wmClass)
                                      : QStringLiteral("entry:") + win.entryId;
    if (win.entryId.isEmpty()) {
        win.icon = iconFrom(m_x->cardinals(win.id, "_NET_WM_ICON"));
    }
    if (m_filterByScreen) {
        readGeometry(win);
    }
}

void X11Tasks::readGeometry(Win &win)
{
    xcb_connection_t *c = m_x->connection();
    xcb_get_geometry_reply_t *geo = xcb_get_geometry_reply(c, xcb_get_geometry(c, win.id), nullptr);
    if (!geo) {
        return;
    }
    xcb_translate_coordinates_reply_t *at =
        xcb_translate_coordinates_reply(c, xcb_translate_coordinates(c, win.id, m_x->root(), 0, 0), nullptr);
    if (at) {
        win.geometry = QRect(at->dst_x, at->dst_y, geo->width, geo->height);
    }
    std::free(at);
    std::free(geo);
}

bool X11Tasks::shown(const Win &win) const
{
    if (!win.listed) {
        return false;
    }
    if (!m_filterByScreen || m_screen.isEmpty()) {
        return true;
    }
    // The dock's screen is given in logical units; windows are in the X
    // server's. A window belongs to the screen holding its centre.
    QRect native = m_screen;
    const QList<QScreen *> screens = QGuiApplication::screens();
    for (QScreen *screen : screens) {
        if (screen->geometry() == m_screen) {
            native = nativeRect(screen);
            break;
        }
    }
    return native.contains(win.geometry.center());
}

QString X11Tasks::defaultFor(const QString &mimeType) const
{
    auto found = m_preferred.constFind(mimeType);
    if (found != m_preferred.constEnd()) {
        return *found;
    }
    // The desktop's own choice, through the freedesktop tool every desktop
    // ships. Asked once per run.
    QProcess query;
    query.start(QStringLiteral("xdg-mime"), {QStringLiteral("query"), QStringLiteral("default"), mimeType});
    QString id;
    if (query.waitForFinished(2000) && query.exitStatus() == QProcess::NormalExit) {
        id = QString::fromUtf8(query.readAllStandardOutput()).trimmed();
    }
    // An answer is kept for the run; no answer, a slow tool for instance, is
    // asked again next time rather than leaving the launcher hidden.
    if (!id.isEmpty()) {
        m_preferred.insert(mimeType, id);
    }
    return id;
}

QString X11Tasks::entryFor(const QString &url) const
{
    if (url.startsWith(QLatin1String("applications:"))) {
        return url.mid(int(qstrlen("applications:")));
    }
    if (url == QLatin1String("preferred://filemanager")) {
        return defaultFor(QStringLiteral("inode/directory"));
    }
    if (url == QLatin1String("preferred://browser")) {
        return defaultFor(QStringLiteral("x-scheme-handler/https"));
    }
    const QUrl parsed(url);
    if (parsed.isLocalFile() && parsed.toLocalFile().endsWith(QLatin1String(".desktop"))) {
        return QFileInfo(parsed.toLocalFile()).fileName();
    }
    return {};
}

bool X11Tasks::launch(const QString &entryId) const
{
    const auto found = m_installedById.constFind(entryId);
    if (entryId.isEmpty() || found == m_installedById.constEnd()) {
        return false;
    }
    const Installed &entry = m_installed.at(*found);
    const QStringList path = searchPath();
    const QStringList command = AppList::startCommand(entry.path, entry.id, [&path](const QString &program) {
        return AppList::programInstalled(program, path);
    });
    if (command.isEmpty()) {
        qWarning("wobbledock: no tool to start an application with was found");
        return false;
    }
    const QString program = QStandardPaths::findExecutable(command.first(), path);
    if (program.isEmpty()) {
        return false;
    }
    // The dock's own switches are no business of the applications it starts.
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    const QStringList names = environment.keys();
    for (const QString &name : names) {
        if (name.startsWith(QLatin1String("WOBBLEDOCK_"))) {
            environment.remove(name);
        }
    }
    QProcess tool;
    tool.setProgram(program);
    tool.setArguments(command.mid(1));
    tool.setProcessEnvironment(environment);
    return tool.startDetached();
}

void X11Tasks::activateWindow(uint32_t id)
{
    if (!m_x) {
        return;
    }
    // Source indication 2, a pager or task bar: the window manager brings the
    // window forward, from minimised if need be, without focus stealing rules.
    if (qEnvironmentVariableIsSet("WOBBLEDOCK_FRAMELOG")) {
        qInfo("TASKRAISE window=0x%x", id);
    }
    m_x->sendToRoot(id, "_NET_ACTIVE_WINDOW", {2, 0, 0});
}

void X11Tasks::rebuild(bool fresh)
{
    // The windows listed now, by group, in the order the window manager lists them.
    QHash<QString, QList<uint32_t>> groups;
    QStringList groupOrder;
    QHash<QString, QString> groupEntry;
    QHash<QString, QIcon> groupIcon;
    const QList<uint32_t> clients = m_x ? m_x->cardinals(m_x->root(), "_NET_CLIENT_LIST") : QList<uint32_t>();
    for (uint32_t id : clients) {
        const auto found = m_windows.constFind(id);
        if (found == m_windows.constEnd() || !shown(*found)) {
            continue;
        }
        if (!groups.contains(found->group)) {
            groupOrder << found->group;
            groupEntry.insert(found->group, found->entryId);
            groupIcon.insert(found->group, found->icon);
        }
        groups[found->group] << id;
    }

    const auto entryIcon = [this](const QString &entryId) {
        const auto found = m_installedById.constFind(entryId);
        if (found == m_installedById.constEnd()) {
            return QIcon();
        }
        const QString name = m_installed.at(*found).icon;
        return QDir::isAbsolutePath(name) ? QIcon(name) : QIcon::fromTheme(name);
    };

    // The rows wanted, by key.
    QHash<QString, Row> wanted;
    QStringList launcherKeys;
    QSet<QString> claimed;
    for (const QString &url : std::as_const(m_launchers)) {
        Row row;
        row.key = kLauncherKey + url;
        row.launcherUrl = url;
        row.launcher = true;
        row.entryId = entryFor(url);
        const QString group = QStringLiteral("entry:") + row.entryId;
        if (!row.entryId.isEmpty() && groups.contains(group) && !claimed.contains(group)) {
            row.windows = groups.value(group);
            claimed.insert(group);
        }
        row.icon = entryIcon(row.entryId);
        // A pinned application whose entry is gone is left out, not shown broken.
        if (row.entryId.isEmpty() || !m_installedById.contains(row.entryId)) {
            continue;
        }
        wanted.insert(row.key, row);
        launcherKeys << row.key;
    }
    QStringList groupKeys;
    for (const QString &group : std::as_const(groupOrder)) {
        if (claimed.contains(group)) {
            continue;
        }
        Row row;
        row.key = kGroupKey + group;
        row.windows = groups.value(group);
        row.entryId = groupEntry.value(group);
        row.launcherUrl = row.entryId.isEmpty() ? QString() : QStringLiteral("applications:") + row.entryId;
        row.icon = row.entryId.isEmpty() ? groupIcon.value(group) : entryIcon(row.entryId);
        if (row.icon.isNull() && !row.entryId.isEmpty()) {
            row.icon = groupIcon.value(group);
        }
        wanted.insert(row.key, row);
        groupKeys << row.key;
    }

    // The new order: on a fresh list, launchers then applications; otherwise
    // every row keeps its place, a row that changed between pinned and
    // running takes the place of the one it was, launchers new to the list
    // go after the launcher before them, and new applications go at the end.
    QStringList order;
    if (fresh) {
        order = launcherKeys + groupKeys;
    } else {
        for (const Row &old : std::as_const(m_rows)) {
            if (wanted.contains(old.key)) {
                order << old.key;
                continue;
            }
            // Pinned and unpinned forms of the same application.
            const QString group = QStringLiteral("entry:") + old.entryId;
            if (old.launcher && !old.entryId.isEmpty() && wanted.contains(kGroupKey + group) && !order.contains(kGroupKey + group)) {
                order << kGroupKey + group;
            } else if (!old.launcher && !old.entryId.isEmpty()) {
                for (const QString &key : std::as_const(launcherKeys)) {
                    if (wanted.value(key).entryId == old.entryId && !order.contains(key)) {
                        order << key;
                        break;
                    }
                }
            }
        }
        for (qsizetype i = 0; i < launcherKeys.size(); ++i) {
            const QString &key = launcherKeys.at(i);
            if (order.contains(key)) {
                continue;
            }
            qsizetype at = 0;
            for (qsizetype j = i - 1; j >= 0; --j) {
                const qsizetype before = order.indexOf(launcherKeys.at(j));
                if (before >= 0) {
                    at = before + 1;
                    break;
                }
            }
            order.insert(at, key);
        }
        for (const QString &key : std::as_const(groupKeys)) {
            if (!order.contains(key)) {
                order << key;
            }
        }
    }

    // Tell the view: rows gone, then rows moved or added, then data.
    const int before = int(m_rows.size());
    for (int i = int(m_rows.size()) - 1; i >= 0; --i) {
        if (!order.contains(m_rows.at(i).key)) {
            beginRemoveRows(QModelIndex(), i, i);
            m_rows.removeAt(i);
            endRemoveRows();
        }
    }
    for (int i = 0; i < order.size(); ++i) {
        const QString &key = order.at(i);
        if (i < m_rows.size() && m_rows.at(i).key == key) {
            m_rows[i] = wanted.value(key);
            continue;
        }
        int from = -1;
        for (int j = i + 1; j < m_rows.size(); ++j) {
            if (m_rows.at(j).key == key) {
                from = j;
                break;
            }
        }
        if (from >= 0) {
            beginMoveRows(QModelIndex(), from, from, QModelIndex(), i);
            m_rows.move(from, i);
            endMoveRows();
            m_rows[i] = wanted.value(key);
        } else {
            beginInsertRows(QModelIndex(), i, i);
            m_rows.insert(i, wanted.value(key));
            endInsertRows();
        }
    }
    if (!m_rows.isEmpty()) {
        Q_EMIT dataChanged(index(0), index(int(m_rows.size()) - 1));
    }
    if (qEnvironmentVariableIsSet("WOBBLEDOCK_FRAMELOG")) {
        // Names of applications and window counts only: no titles.
        for (const Row &row : std::as_const(m_rows)) {
            qInfo("TASKROW %s entry=%s windows=%d", qPrintable(row.key), qPrintable(row.entryId), int(row.windows.size()));
        }
    }
    if (before != m_rows.size()) {
        Q_EMIT countChanged();
    }
}
