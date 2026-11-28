/**
 * <summary>
 * The rules for the list of applications the start button's menu shows:
 * which launcher files count, what each is called, and which groups it
 * belongs to.
 * </summary>
 * <remarks>
 * PLAN.md section 17.7 is the specification, and tests/tst_applist.cpp is
 * written from that section alone. No Qt Quick dependency. The groups and
 * the reasons for leaving an entry out follow what the desktop's own menu
 * does, so the dock's menu holds the same applications in the same groups
 * without borrowing the desktop's private parts.
 * </remarks>
 */
#pragma once

#include <functional>
#include <optional>

#include <QList>
#include <QString>
#include <QStringList>

namespace AppList {

/** <summary>One application as the menu shows it.</summary> */
struct Entry {
    /** <summary>The launcher file's name, which is the application's identity.</summary> */
    QString id;
    /** <summary>The launcher file's path, which is what starts the application.</summary> */
    QString path;
    /** <summary>The name to show, in the session's language where the file offers one.</summary> */
    QString name;
    /** <summary>The icon as the file gives it: a theme name or an absolute path. Empty when it gives none.</summary> */
    QString icon;
    /** <summary>The groups it belongs to, by the names of <see cref="groupOrder"/> and in that order. Never empty.</summary> */
    QStringList groups;

    /**
     * <summary>Compares all five fields.</summary>
     * <param name="other">The entry to compare with.</param>
     * <returns>True when every field is equal.</returns>
     */
    bool operator==(const Entry &other) const = default;
};

/** <summary>Says whether a program named by a launcher file's "TryExec" is installed.</summary> */
using InstalledTest = std::function<bool(const QString &program)>;

/**
 * <summary>The group names, in the order the menu shows them.</summary>
 * <returns>Twelve names in English, ending in "Other". They are identifiers; what is shown is the menu's business.</returns>
 */
QStringList groupOrder();

/**
 * <summary>Turns the text of one launcher file into a menu entry, or into nothing.</summary>
 * <param name="text">The whole text of the file.</param>
 * <param name="id">The file's name, copied into the entry.</param>
 * <param name="path">The file's path, copied into the entry.</param>
 * <param name="language">The session's language, such as "en_GB" or "en", or empty to use the plain keys only.</param>
 * <param name="isInstalled">Asked only when the file has a "TryExec" that is not blank.</param>
 * <returns>
 * The entry, or nothing when the file is not an application for this menu:
 * not an application at all, marked not to be shown or hidden, meant for
 * another desktop or for the X11 display system only, naming a program that
 * is not installed, with nothing to run, or with no name.
 * </returns>
 * <remarks>
 * Pure apart from the call to isInstalled. Only the first "[Desktop Entry]"
 * group is read; keys are matched exactly, and a repeated key counts once,
 * the first time.
 * </remarks>
 */
std::optional<Entry> entryFromText(const QString &text, const QString &id, const QString &path, const QString &language,
                                   const InstalledTest &isInstalled);

/**
 * <summary>Says whether a program is installed, the way a launcher file's "TryExec" means it.</summary>
 * <param name="program">An absolute path, or a bare program name.</param>
 * <param name="searchPath">The folders a bare name is looked for in, in order.</param>
 * <returns>
 * True for an absolute path to a file that can be run, and for a bare name
 * that one of the folders holds as a file that can be run. False for
 * anything else, a relative path with a slash and an empty name included.
 * </returns>
 * <remarks>Reads the disk.</remarks>
 */
bool programInstalled(const QString &program, const QStringList &searchPath);

/**
 * <summary>Lists the applications in a set of folders, ready for the menu.</summary>
 * <param name="folders">The application folders, in order of precedence. A trailing slash is ignored; a folder that does not exist is skipped.</param>
 * <param name="language">The session's language, passed on to <see cref="entryFromText"/>.</param>
 * <param name="isInstalled">Passed on to <see cref="entryFromText"/>.</param>
 * <returns>The entries, sorted by name without regard to case and then by file name.</returns>
 * <remarks>
 * Reads the disk. Only regular files directly in a folder whose names end
 * in exactly ".desktop" are looked at. The first folder holding a file name
 * decides it: that file is the entry, or, when it is left out, unreadable or
 * larger than 1 MiB, there is none, and later folders are not asked.
 * </remarks>
 */
QList<Entry> entriesInFolders(const QStringList &folders, const QString &language, const InstalledTest &isInstalled);

/**
 * <summary>Works out the command that starts an application the way the desktop itself would.</summary>
 * <param name="path">The launcher file's path.</param>
 * <param name="id">The launcher file's name, ending in ".desktop".</param>
 * <param name="hasProgram">Says whether a helper program, given by its bare name, is installed.</param>
 * <returns>
 * The program followed by its arguments: "kioclient", "exec" and the path
 * when that tool is installed; else "kstart" and "--application=" joined
 * to the id without its ".desktop" when that one is; else an empty list,
 * which means nothing can be started.
 * </returns>
 * <remarks>
 * Pure apart from the calls to hasProgram. Both tools hand the start to the
 * session, so the application gets a unit of its own and is not tied to the
 * dock (PLAN.md section 17.9). The path is one argument, whatever it holds.
 * A path that is not absolute, an empty one included, gives an empty list.
 * </remarks>
 */
QStringList startCommand(const QString &path, const QString &id, const InstalledTest &hasProgram);

} // namespace AppList
