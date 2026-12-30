/**
 * <summary>
 * Which other icons can stand in for the names the dock asks the icon theme
 * for. The dock was written against Plasma's Breeze, and other desktops'
 * themes lack some of its names.
 * </summary>
 * <remarks>
 * Names in and names out, with no theme in it, so it is tested without a
 * display. IconItem tries the name it was given first and these only when
 * the theme has no icon of exactly that name, and never on Plasma, so
 * Plasma draws what it always did (docs/GOTCHAS.md, Cinnamon's icons).
 * </remarks>
 */
#pragma once

#include <QString>
#include <QStringList>

namespace Wobbledock::IconNames {

/**
 * <summary>The icons to try, best first, in place of one the theme does not have.</summary>
 * <param name="name">The icon theme name the dock asked for, compared exactly.</param>
 * <returns>
 * Empty for a name not listed here, which includes an empty name and every
 * application's own icon. The name itself is never in its own list.
 *
 * "start-here-kde": "linuxmint-logo-ring", "linuxmint-logo", "start-here",
 * "start-here-symbolic", "cinnamon-symbolic".
 * "applications-all": "start-here-symbolic", "applications-other".
 * "notifications": "xsi-notifications-symbolic",
 * "preferences-system-notifications-symbolic",
 * "preferences-desktop-notification-bell", "preferences-desktop-notification".
 * "notifications-disabled": "xsi-notifications-disabled-symbolic",
 * "notifications-disabled-symbolic".
 * "network-wired-activated": "network-wired".
 * "network-wired-available": "network-wired".
 * "network-unavailable": "network-offline", "network-wired-disconnected",
 * "network-error".
 * "network-limited": "network-error", "network-offline".
 * "device-notifier": "drive-removable-media-usb", "drive-removable-media",
 * "media-removable".
 * "network-bluetooth": "bluetooth", "bluetooth-symbolic".
 * "network-bluetooth-activated": "bluetooth-active", "bluetooth",
 * "bluetooth-active-symbolic".
 *
 * "network-wireless-N", N being 20, 40, 60, 80 or 100: the word W is weak,
 * ok, good, excellent and excellent in that order, and the list is
 * "network-wireless-signal-W-symbolic", "network-wireless-signal-W",
 * "network-wireless". Any other N is not listed.
 *
 * "battery-NNN" and "battery-NNN-charging", NNN being 000 to 100 in tens
 * with three digits: the word W is caution up to 010, low up to 030, good up
 * to 070 and full above. Without charging the list is
 * "battery-level-N-symbolic" with N written without leading noughts (0 for
 * 000), then "battery-W". With charging it is
 * "battery-level-N-charging-symbolic", except that 100 has
 * "battery-level-100-charged-symbolic", then "battery-W-charging". Any other
 * number, or a number not of three digits, is not listed.
 * </returns>
 */
QStringList alternatives(const QString &name);

} // namespace Wobbledock::IconNames
