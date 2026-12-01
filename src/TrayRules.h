/**
 * <summary>
 * The rules of the system tray that need no desktop to check: how a tray
 * item's address is read, which items show, how an item's picture arrives
 * and how a menu entry's label is cleaned.
 * </summary>
 * <remarks>
 * The tray (TrayHost.h) talks to the desktop over the session bus, which a
 * unit test cannot. Everything it decides from what comes back is here,
 * with Qt Core only, so it is tested on its own. The protocol is the
 * StatusNotifierItem specification as KDE's watcher speaks it, and the
 * menus are the dbusmenu protocol.
 * </remarks>
 */
#pragma once

#include <QByteArray>
#include <QString>

namespace Wobbledock::TrayRules {

/** <summary>Where a tray item lives on the session bus.</summary> */
struct ItemAddress {
    /** <summary>The bus name to call, such as ":1.95" or "org.kde.StatusNotifierItem-1234-1". Empty when the entry could not be read.</summary> */
    QString service;
    /** <summary>The object path to call, such as "/StatusNotifierItem".</summary> */
    QString path;
};

/**
 * <summary>Reads an entry of the watcher's list of registered items.</summary>
 * <param name="entry">The entry as the watcher gives it: a bus name and an object path run together, such as ":1.95/org/ayatana/NotificationItem/x", or a bus name alone.</param>
 * <returns>The bus name and the path. A bus name alone gets the specification's usual path, "/StatusNotifierItem". An empty or blank entry gives an empty service.</returns>
 */
ItemAddress addressOf(const QString &entry);

/**
 * <summary>Whether a tray item with this status gets a slot on the dock.</summary>
 * <param name="status">The item's Status property: "Passive", "Active" or "NeedsAttention".</param>
 * <returns>False for "Passive" only, in any letter case. An empty or unknown status shows, so that an item which never says is not lost.</returns>
 * <remarks>Passive is the specification's word for an item with nothing to say just now; Plasma tucks such items away, and so does the dock.</remarks>
 */
bool shows(const QString &status);

/**
 * <summary>Turns one picture of an item's icon from the wire's byte order into the machine's.</summary>
 * <param name="width">Width in pixels.</param>
 * <param name="height">Height in pixels.</param>
 * <param name="bytes">The pixels as the item sent them: four bytes each, alpha, red, green, blue, in that order.</param>
 * <returns>The same pixels as 32 bit values in the machine's own order, ready to be a 32 bit ARGB picture. Empty when the size is not positive or the bytes are fewer than the size needs. Bytes beyond the size are ignored.</returns>
 */
QByteArray hostOrderPixels(int width, int height, const QByteArray &bytes);

/**
 * <summary>Cleans a menu entry's label for showing.</summary>
 * <param name="label">The label as dbusmenu sends it, where an underscore marks the next letter as the keyboard shortcut and two underscores stand for one.</param>
 * <returns>The label with the shortcut marks taken out and each double underscore made single.</returns>
 */
QString cleanLabel(const QString &label);

} // namespace Wobbledock::TrayRules
