/**
 * <summary>
 * The rules for a list of pinned launchers: what a fresh install starts
 * with, and how a list read from the settings file is cleaned up.
 * </summary>
 * <remarks>
 * No Qt Quick dependency, so it is unit tested on its own. Pinning,
 * unpinning and reordering are done by the task manager's model while the
 * dock runs; the list it then reports is what gets saved (PLAN.md section
 * 5.4). This file only guards the edges: the first run, and a settings file
 * someone has edited by hand.
 * </remarks>
 */
#pragma once

#include <QStringList>

namespace LauncherList {

/**
 * <summary>The launchers a fresh install starts with.</summary>
 * <returns>
 * Launcher addresses in dock order. The two "preferred" addresses follow
 * whatever file manager and browser the user has chosen.
 * </returns>
 */
QStringList defaults();

/**
 * <summary>Cleans a launcher list read from outside.</summary>
 * <param name="raw">The list as read, possibly edited by hand.</param>
 * <returns>
 * The same entries in the same order with surrounding spaces removed, and
 * without blanks, repeats (the first one wins) or anything that is not an
 * address with a scheme, such as "applications:" or "file:".
 * </returns>
 * <remarks>
 * An empty result is valid and means the user has unpinned everything; it is
 * not replaced by the defaults.
 * </remarks>
 */
QStringList sanitise(const QStringList &raw);

} // namespace LauncherList
