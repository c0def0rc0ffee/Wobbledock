/**
 * <summary>
 * The rules for a list of pinned launchers: what a fresh install starts
 * with, and how a list read from the settings file is cleaned up.
 * </summary>
 * <remarks>
 * No Qt Quick dependency, so it is unit tested on its own. Pinning,
 * unpinning and reordering are done by the task manager's model while the
 * dock runs; the list it then reports is what gets saved (PLAN.md section
 * 5.4). This file only guards the edges: the first run, a settings file
 * someone has edited by hand, and what may be pinned by dragging it onto the
 * dock (PLAN.md section 16.9).
 * </remarks>
 */
#pragma once

#include <QList>
#include <QString>
#include <QStringList>

namespace LauncherList {

/**
 * <summary>The launchers a fresh install starts with.</summary>
 * <returns>
 * Launcher addresses in dock order. The two "preferred" addresses follow
 * whatever file manager and browser the user has chosen.
 * </returns>
 * <remarks>
 * Since 3.5.0 they depend on the desktop (PLAN.md section 25.11 item 4):
 * DesktopRules::defaultLaunchers, given the names in XDG_CURRENT_DESKTOP (Plasma's when it names none) and,
 * on a desktop other than Plasma, the launcher entries installed in the
 * application folders. On Plasma the list is the same four as always and the
 * disk is not read. The tests run with XDG_CURRENT_DESKTOP set to KDE, which
 * tests/CMakeLists.txt arranges.
 * </remarks>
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

/**
 * <summary>One address from a drag that may name an installed application.</summary>
 * <remarks>
 * Made by <see cref="dropCandidates"/> from the address text alone. It is a
 * candidate and nothing more: no file has been opened and no link followed.
 * </remarks>
 */
struct DropCandidate {
    /** <summary>The launcher file's name, ending in ".desktop", in its own case.</summary> */
    QString fileName;
    /** <summary>The cleaned absolute path the address named; empty for an "applications:" address.</summary> */
    QString localPath;
    /** <summary>True when the path sits directly in the Desktop folder and not in an application folder.</summary> */
    bool fromDesktop = false;

    /**
     * <summary>Compares all three fields.</summary>
     * <param name="other">The candidate to compare with.</param>
     * <returns>True when every field is equal.</returns>
     */
    bool operator==(const DropCandidate &other) const = default;
};

/**
 * <summary>Picks out of a drag's addresses those that may name an installed application.</summary>
 * <param name="addresses">The addresses the drag carries, in order, as text.</param>
 * <param name="applicationFolders">Absolute paths of the application folders, in order of precedence. A trailing slash is ignored.</param>
 * <param name="desktopFolder">Absolute path of the Desktop folder, or empty for none.</param>
 * <returns>
 * One candidate per address that passes, in the order given, repeats kept.
 * Empty when nothing passes, which means the drag is to be declined.
 * </returns>
 * <remarks>
 * Pure: opens no file and follows no link. Only the "applications" and "file"
 * schemes and plain absolute paths pass; a file must sit directly in one of
 * the application folders or directly in the Desktop folder. An application
 * folder wins when a folder is given as both.
 * </remarks>
 */
QList<DropCandidate> dropCandidates(const QStringList &addresses, const QStringList &applicationFolders,
                                    const QString &desktopFolder);

/**
 * <summary>Finds the installed application the first usable candidate stands for.</summary>
 * <param name="candidates">Candidates from <see cref="dropCandidates"/>, in order.</param>
 * <param name="applicationFolders">The same application folders, in order of precedence.</param>
 * <returns>"applications:" followed by the launcher file's name, or an empty string when no candidate survives.</returns>
 * <remarks>
 * Reads the disk. A Desktop candidate that is a symbolic link is followed and
 * must land directly in an application folder; one that is a copy keeps its
 * name and its contents are never read. The name is then looked up in the
 * application folders; the first folder holding it supplies the file, which
 * must be a regular file of at most 1 MiB that passes
 * <see cref="isApplicationEntry"/>. What is pinned is therefore always an
 * installed launcher, never the file that was dragged.
 * </remarks>
 */
QString resolveDrop(const QList<DropCandidate> &candidates, const QStringList &applicationFolders);

/**
 * <summary>Says whether the text of a launcher file describes an application that can be started.</summary>
 * <param name="text">The whole text of the file.</param>
 * <returns>
 * True when the first "[Desktop Entry]" group has "Type=Application", an
 * "Exec" that is not blank, and not "Hidden=true".
 * </returns>
 * <remarks>
 * Keys are matched exactly, spaces round the equals sign are ignored, and
 * later groups are ignored. When a key is repeated the first one counts.
 * </remarks>
 */
bool isApplicationEntry(const QString &text);

} // namespace LauncherList
