/**
 * <summary>Implementation of the rules about which desktop the dock runs on: see DesktopRules.h.</summary>
 */
#include "DesktopRules.h"

namespace Wobbledock {
namespace DesktopRules {

QStringList desktopNames(const QString &xdgCurrentDesktop)
{
    QStringList out;
    const QStringList parts = xdgCurrentDesktop.split(QLatin1Char(':'));
    for (const QString &part : parts) {
        const QString name = part.trimmed();
        if (!name.isEmpty()) {
            out << name;
        }
    }
    return out;
}

bool isKde(const QStringList &names)
{
    return names.contains(QStringLiteral("KDE"));
}

bool isCinnamon(const QStringList &names)
{
    return names.contains(QStringLiteral("X-Cinnamon"));
}

bool shownOn(const QStringList &onlyShowIn, bool hasOnlyShowIn, const QStringList &notShowIn, const QStringList &names)
{
    const auto any = [&names](const QStringList &list) {
        for (const QString &item : list) {
            if (names.contains(item)) {
                return true;
            }
        }
        return false;
    };
    if (hasOnlyShowIn && !any(onlyShowIn)) {
        return false;
    }
    return !any(notShowIn);
}

QStringList defaultLaunchers(const QStringList &names, const QStringList &installedIds)
{
    if (isKde(names)) {
        return {
            QStringLiteral("preferred://filemanager"),
            QStringLiteral("preferred://browser"),
            QStringLiteral("applications:org.kde.konsole.desktop"),
            QStringLiteral("applications:systemsettings.desktop"),
        };
    }
    QStringList out = {QStringLiteral("preferred://filemanager"), QStringLiteral("preferred://browser")};
    const auto firstInstalled = [&](const QStringList &choices) {
        for (const QString &id : choices) {
            if (installedIds.contains(id)) {
                out << QStringLiteral("applications:") + id;
                return;
            }
        }
    };
    firstInstalled({QStringLiteral("org.gnome.Terminal.desktop"), QStringLiteral("org.kde.konsole.desktop"),
                    QStringLiteral("xfce4-terminal.desktop"), QStringLiteral("xterm.desktop")});
    firstInstalled({QStringLiteral("cinnamon-settings.desktop"), QStringLiteral("org.gnome.Settings.desktop"),
                    QStringLiteral("systemsettings.desktop")});
    return out;
}

} // namespace DesktopRules
} // namespace Wobbledock
