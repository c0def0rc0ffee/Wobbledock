/**
 * <summary>Implementation of the bridge between a drag and the drop rule.</summary>
 * <remarks>See LauncherDrop.h. The rule itself is in LauncherList.cpp.</remarks>
 */
#include "LauncherDrop.h"

#include "LauncherList.h"

#include <QDir>
#include <QStandardPaths>

LauncherDrop::LauncherDrop(QObject *parent)
    : QObject(parent)
{
}

QStringList LauncherDrop::applicationFolders()
{
    QStringList folders;
    const QStringList session = QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation);
    for (const QString &folder : session) {
        const QString clean = QDir::cleanPath(folder);
        if (!folders.contains(clean)) {
            folders.append(clean);
        }
    }
    // Where Flatpak and Snap publish launchers for every user. A session
    // normally lists them already; they are added for one that does not.
    const QStringList extra{
        QStringLiteral("/var/lib/flatpak/exports/share/applications"),
        QStringLiteral("/var/lib/snapd/desktop/applications"),
    };
    for (const QString &folder : extra) {
        if (!folders.contains(folder)) {
            folders.append(folder);
        }
    }
    return folders;
}

QString LauncherDrop::launcherFor(const QStringList &addresses) const
{
    const QStringList folders = applicationFolders();
    const QString desktop = QStandardPaths::writableLocation(QStandardPaths::DesktopLocation);
    return LauncherList::resolveDrop(LauncherList::dropCandidates(addresses, folders, desktop), folders);
}
