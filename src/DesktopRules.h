/**
 * <summary>
 * Rules about which desktop the dock is running on, and what that changes:
 * which launcher entries the start menu shows and which launchers a new dock
 * starts with.
 * </summary>
 * <remarks>
 * PLAN.md sections 25.3 and 25.11 item 4 are the specification, and
 * tests/tst_spec_desktoprules.cpp is written from them alone. Text in and
 * text out only, so it is tested without a display. Which session this is,
 * Wayland or X11, is not decided here: that is Qt's platform name, read by
 * Platform.
 * </remarks>
 */
#pragma once

#include <QString>
#include <QStringList>

namespace Wobbledock {
namespace DesktopRules {

/**
 * <summary>The desktop's names, as XDG_CURRENT_DESKTOP gives them.</summary>
 * <param name="xdgCurrentDesktop">The variable's value, such as "KDE" or "X-Cinnamon" or "ubuntu:GNOME".</param>
 * <returns>The names split at ":", with spaces round each taken off and empty ones left out, in order. Empty for an empty value.</returns>
 */
QStringList desktopNames(const QString &xdgCurrentDesktop);

/**
 * <summary>Whether the desktop is Plasma.</summary>
 * <param name="names">From desktopNames.</param>
 * <returns>True when any name is "KDE", compared exactly as the specification asks.</returns>
 */
bool isKde(const QStringList &names);

/**
 * <summary>Whether the desktop is Cinnamon.</summary>
 * <param name="names">From desktopNames.</param>
 * <returns>True when any name is "X-Cinnamon", compared exactly as the specification asks.</returns>
 */
bool isCinnamon(const QStringList &names);

/**
 * <summary>Whether a launcher entry is meant to be shown on this desktop.</summary>
 * <param name="onlyShowIn">The entry's OnlyShowIn list, or empty when the key is absent.</param>
 * <param name="hasOnlyShowIn">Whether the entry has an OnlyShowIn key at all, even an empty one.</param>
 * <param name="notShowIn">The entry's NotShowIn list, or empty.</param>
 * <param name="names">The desktop's names, from desktopNames.</param>
 * <returns>
 * False when the entry has OnlyShowIn and none of its items equals any of
 * names; false when any NotShowIn item equals any of names; true otherwise.
 * Names are compared exactly, as the desktop entry specification says.
 * With no desktop names at all, an entry with an OnlyShowIn key is never
 * shown and NotShowIn excludes nothing.
 * </returns>
 */
bool shownOn(const QStringList &onlyShowIn, bool hasOnlyShowIn, const QStringList &notShowIn, const QStringList &names);

/**
 * <summary>The launchers a new dock starts with.</summary>
 * <param name="names">The desktop's names, from desktopNames.</param>
 * <param name="installedIds">The ids of every installed launcher entry, such as "org.gnome.Terminal.desktop".</param>
 * <returns>
 * On KDE, exactly "preferred://filemanager", "preferred://browser",
 * "applications:org.kde.konsole.desktop" and
 * "applications:systemsettings.desktop", whatever is installed, as before
 * version 3.5.0. Anywhere else, "preferred://filemanager" and
 * "preferred://browser", then the first installed of these terminals:
 * "org.gnome.Terminal.desktop", "org.kde.konsole.desktop",
 * "xfce4-terminal.desktop", "xterm.desktop"; then the first installed of
 * these settings tools: "cinnamon-settings.desktop",
 * "org.gnome.Settings.desktop", "systemsettings.desktop"; each as
 * "applications:" and the id. A group with none installed adds nothing.
 * </returns>
 */
QStringList defaultLaunchers(const QStringList &names, const QStringList &installedIds);

} // namespace DesktopRules
} // namespace Wobbledock
