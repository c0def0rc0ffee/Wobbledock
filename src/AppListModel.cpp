/**
 * <summary>Implementation of the menu's list of applications.</summary>
 * <remarks>See AppListModel.h. What counts as an application is decided in AppList.cpp.</remarks>
 */
#include "AppListModel.h"

#include "DesktopRules.h"

#include "LauncherDrop.h"

#include <QLocale>
#include <QProcess>
#include <QProcessEnvironment>
#include <QStandardPaths>
#include <QUrl>

QString AppListModel::allGroup()
{
    return QStringLiteral("All Applications");
}

AppListModel::AppListModel(QObject *parent)
    : QAbstractListModel(parent)
    , m_group(allGroup())
{
}

void AppListModel::setGroup(const QString &group)
{
    if (group == m_group) {
        return;
    }
    m_group = group;
    Q_EMIT groupChanged();
    applyGroup();
}

void AppListModel::setSearchText(const QString &text)
{
    if (text == m_searchText) {
        return;
    }
    const bool was = searching();
    m_searchText = text;
    Q_EMIT searchTextChanged();
    if (was != searching()) {
        Q_EMIT searchingChanged();
    }
    applyGroup();
}

int AppListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : count();
}

QVariant AppListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_shown.size()) {
        return {};
    }
    const AppList::Entry &entry = m_shown.at(index.row());
    switch (role) {
    case Qt::DisplayRole:
    case NameRole:
        return entry.name;
    case IconRole:
        return entry.icon;
    case PathRole:
        return entry.path;
    case IdRole:
        return entry.id;
    case UrlRole:
        return QUrl::fromLocalFile(entry.path).toString(QUrl::FullyEncoded);
    default:
        return {};
    }
}

QHash<int, QByteArray> AppListModel::roleNames() const
{
    return {{NameRole, "name"}, {IconRole, "icon"}, {PathRole, "path"}, {IdRole, "id"}, {UrlRole, "url"}};
}

QStringList AppListModel::searchPathInUse() const
{
    return m_searchPath.isEmpty() ? qEnvironmentVariable("PATH").split(QLatin1Char(':'), Qt::SkipEmptyParts) : m_searchPath;
}

void AppListModel::reload()
{
    const QStringList folders = m_folders.isEmpty() ? LauncherDrop::applicationFolders() : m_folders;
    // "C" is what a session with no language set reports; it names no
    // translation, so the plain names are used.
    QString language = m_language.isEmpty() ? QLocale().name() : m_language;
    if (language == QLatin1String("C")) {
        language.clear();
    }
    const QStringList path = searchPathInUse();
    // Entries are read against the desktop actually running and the session
    // Qt is in (PLAN.md section 25.3), so Cinnamon's menu holds Cinnamon's
    // applications. No desktop names at all is taken as Plasma's, as before.
    QStringList desktops = Wobbledock::DesktopRules::desktopNames(qEnvironmentVariable("XDG_CURRENT_DESKTOP"));
    if (desktops.isEmpty()) {
        desktops = {QStringLiteral("KDE")};
    }
    // The session type, from which Qt itself picks its platform; read here
    // rather than from Qt Gui, which the model does not need otherwise.
    const QString platform = qEnvironmentVariable("XDG_SESSION_TYPE") == QLatin1String("x11") ? QStringLiteral("xcb") : QStringLiteral("wayland");
    m_all = AppList::entriesInFolders(
        folders, language, [&path](const QString &program) { return AppList::programInstalled(program, path); }, desktops, platform);

    QStringList groups{allGroup()};
    const QStringList order = AppList::groupOrder();
    for (const QString &name : order) {
        for (const AppList::Entry &entry : std::as_const(m_all)) {
            if (entry.groups.contains(name)) {
                groups.append(name);
                break;
            }
        }
    }
    if (groups != m_groups) {
        m_groups = groups;
        Q_EMIT groupsChanged();
    }
    applyGroup();
}

void AppListModel::applyGroup()
{
    QList<AppList::Entry> shown;
    if (searching()) {
        shown = AppList::search(m_all, m_searchText);
    } else if (m_group == allGroup()) {
        shown = m_all;
    } else {
        for (const AppList::Entry &entry : std::as_const(m_all)) {
            if (entry.groups.contains(m_group)) {
                shown.append(entry);
            }
        }
    }
    const qsizetype before = m_shown.size();
    beginResetModel();
    m_shown = shown;
    endResetModel();
    if (m_shown.size() != before) {
        Q_EMIT countChanged();
    }
}

bool AppListModel::start(int row)
{
    if (row < 0 || row >= m_shown.size()) {
        return false;
    }
    const AppList::Entry &entry = m_shown.at(row);
    const QStringList path = searchPathInUse();
    const QStringList command = AppList::startCommand(entry.path, entry.id, [&path](const QString &program) {
        return AppList::programInstalled(program, path);
    });
    if (command.isEmpty()) {
        qWarning("wobbledock: no tool to start an application with was found");
        return false;
    }
    // The tool is run from the same folders it was looked for in.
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
    // Detached: the tool hands the start to the session and exits, and the
    // application must outlive the dock.
    return tool.startDetached();
}
