/**
 * <summary>
 * The rules for the pictures a person may choose for the dock: an item's own
 * icon, an item's own background, and the background of the menu of
 * applications. What a chosen picture's path may be, and how the list that
 * says which item has which picture is kept clean.
 * </summary>
 * <remarks>
 * Rules only: nothing here reads the disk, so a picture on a drive that is
 * not plugged in keeps its place in the settings, and whoever draws it falls
 * back to the ordinary look while the file cannot be read. Qt Core only, so
 * it is unit tested without a display.
 *
 * A list holds one entry for each item that has a picture, written
 * "key=/path/to/picture". The key says which item: a launcher address such
 * as "applications:org.kde.dolphin.desktop" for an application, or
 * startButtonKey() for the start button. An entry is split at the first
 * "=/" in it, which is why a key may not hold those two characters together
 * and why a path must be absolute.
 * </remarks>
 */
#pragma once

#include <QString>
#include <QStringList>

namespace ItemImages {

/** <summary>The most entries a list may hold. Entries beyond it are dropped, so a damaged settings file cannot grow the list without end.</summary> */
inline constexpr int maximumEntries = 500;
/** <summary>The longest path kept, in characters.</summary> */
inline constexpr int maximumPathLength = 4096;
/** <summary>The longest key kept, in characters.</summary> */
inline constexpr int maximumKeyLength = 1024;

/**
 * <summary>The key the start button's pictures are kept under.</summary>
 * <returns>"wobbledock:start". Never a launcher address, since no launcher address begins that way.</returns>
 */
QString startButtonKey();

/**
 * <summary>Cleans a path chosen for a picture.</summary>
 * <param name="raw">A path, or a "file:" address as a file chooser gives it.</param>
 * <returns>
 * The absolute path with the ends trimmed and any "." or ".." steps and
 * doubled slashes worked out, or an empty string when the text is empty, is
 * not absolute, is any other kind of address, is a "file:" address that
 * names a machine, is longer than maximumPathLength, or holds a control
 * character such as a new line.
 * </returns>
 * <remarks>Only ever a file on this machine: an address on the network is refused, so choosing a picture can never make the dock fetch anything.</remarks>
 */
QString cleanPath(const QString &raw);

/**
 * <summary>Cleans a key.</summary>
 * <param name="raw">The key as read or as handed in.</param>
 * <returns>The key with the ends trimmed, or an empty string when it is empty, longer than maximumKeyLength, holds a control character, or holds "=/".</returns>
 */
QString cleanKey(const QString &raw);

/**
 * <summary>Cleans a whole list.</summary>
 * <param name="entries">Entries as read from the settings file.</param>
 * <returns>
 * The entries that are a clean key, "=", and a clean path, each written in
 * that clean form, in their first order. An entry that is not is dropped,
 * as is a second entry for a key already seen and anything beyond
 * maximumEntries.
 * </returns>
 */
QStringList sanitise(const QStringList &entries);

/**
 * <summary>Finds an item's picture.</summary>
 * <param name="entries">A list, clean or not.</param>
 * <param name="key">The item's key.</param>
 * <returns>The path of the first clean entry for that key, or an empty string when there is none.</returns>
 */
QString pathFor(const QStringList &entries, const QString &key);

/**
 * <summary>Sets, replaces or clears one item's picture.</summary>
 * <param name="entries">The list as it is.</param>
 * <param name="key">The item's key.</param>
 * <param name="path">The picture, as cleanPath takes it. Empty, or anything cleanPath refuses, clears the item's picture.</param>
 * <returns>
 * The cleaned list with the change made. A picture for a key already in the
 * list takes that entry's place; a new one goes at the end, unless the list
 * is full. A key cleanKey refuses changes nothing.
 * </returns>
 */
QStringList with(const QStringList &entries, const QString &key, const QString &path);

} // namespace ItemImages
