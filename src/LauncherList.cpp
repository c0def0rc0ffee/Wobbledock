/**
 * <summary>Implementation of the launcher list rules.</summary>
 * <remarks>See LauncherList.h.</remarks>
 */
#include "LauncherList.h"

namespace LauncherList {

QStringList defaults()
{
    return {
        QStringLiteral("preferred://filemanager"),
        QStringLiteral("preferred://browser"),
        QStringLiteral("applications:org.kde.konsole.desktop"),
        QStringLiteral("applications:systemsettings.desktop"),
    };
}

QStringList sanitise(const QStringList &raw)
{
    QStringList clean;
    for (const QString &entry : raw) {
        const QString trimmed = entry.trimmed();
        // A scheme needs at least one character before the colon.
        if (trimmed.indexOf(QLatin1Char(':')) < 1) {
            continue;
        }
        if (!clean.contains(trimmed)) {
            clean.append(trimmed);
        }
    }
    return clean;
}

} // namespace LauncherList
