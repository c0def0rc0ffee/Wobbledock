/**
 * <summary>
 * The rules for which installed launcher entry an X11 window belongs to, so
 * that the dock can put a running window under its pinned launcher and give
 * it the right icon.
 * </summary>
 * <remarks>
 * PLAN.md sections 25.3 and 25.11 item 7 are the specification, and
 * tests/tst_spec_windowmatch.cpp is written from them alone. Text in and text
 * out only: no display, no files and no processes are read here. X11Tasks
 * gathers the facts and hands them over. On Plasma the task manager does this
 * job itself and these rules are not used.
 *
 * Matching is guesswork by nature. The order is fixed so that the same window
 * always lands on the same entry, and a window that matches nothing is not an
 * error: it stands for itself.
 * </remarks>
 */
#pragma once

#include <QList>
#include <QString>
#include <QStringList>

namespace Wobbledock {
namespace WindowMatch {

/** <summary>One installed launcher entry, as far as matching needs it.</summary> */
struct Entry {
    /** <summary>The entry's id: its file name with ".desktop", such as "org.gnome.Terminal.desktop".</summary> */
    QString id;
    /** <summary>The entry's StartupWMClass key, or empty when it has none.</summary> */
    QString startupWMClass;
    /** <summary>The entry's Exec key exactly as written in the file.</summary> */
    QString exec;
};

/** <summary>What is known about one window.</summary> */
struct Window {
    /** <summary>The first part of WM_CLASS, the instance name. May be empty.</summary> */
    QString instance;
    /** <summary>The second part of WM_CLASS, the class name. May be empty.</summary> */
    QString wmClass;
    /**
     * <summary>The window's process command line, one argument per item, or empty.</summary>
     * <remarks>Filled only when pidTrusted() said yes; otherwise left empty and never guessed.</remarks>
     */
    QStringList commandLine;
};

/**
 * <summary>Whether a window's _NET_WM_PID may be used to read its process's command line.</summary>
 * <param name="pid">The window's _NET_WM_PID, or 0 when the window has none.</param>
 * <param name="clientMachine">The window's WM_CLIENT_MACHINE, or empty when it has none.</param>
 * <param name="thisMachine">This machine's host name.</param>
 * <returns>
 * True only when pid is above 2 and clientMachine equals thisMachine,
 * ignoring case. An empty clientMachine is false: a window that does not say
 * where it runs is not trusted. Programs in sandboxes and some browsers report
 * 2 or another process's number, which is why both checks are needed.
 * </returns>
 */
bool pidTrusted(qint64 pid, const QString &clientMachine, const QString &thisMachine);

/**
 * <summary>Whether a program name is an interpreter, which never identifies an application by itself.</summary>
 * <param name="name">A program's base name, such as "python3".</param>
 * <returns>
 * True for sh, bash, dash, zsh, env, python, python2, python3 and any
 * "python3.N", perl, ruby, node, nodejs, java, mono, gjs, wine and
 * flatpak; compared without regard to case. False for anything else,
 * an empty name included.
 * </returns>
 */
bool isInterpreter(const QString &name);

/**
 * <summary>The name of the program an Exec line really starts.</summary>
 * <param name="exec">An Exec key as written in a launcher entry.</param>
 * <returns>
 * The base name, without any folder, of the first argument that is the
 * program itself, after these are taken away in order: quoting by the
 * launcher entry rules (double quotes, with backslash escapes inside them);
 * a leading "env" with any following options and NAME=value assignments; a
 * "sh -c", "bash -c" or "dash -c" wrapper, whose single quoted script is then
 * read the same way, a leading "exec" in that script taken away too; and field codes such as %U, %f or %%. When the program
 * found is an interpreter (isInterpreter), the base name of its first
 * argument that does not start with "-" is returned instead, without a file
 * extension such as ".py" or ".jar"; when there is no such argument, empty.
 * Empty for an empty or unreadable line.
 * </returns>
 */
QString execProgram(const QString &exec);

/**
 * <summary>The same idea as execProgram, for a running process's command line.</summary>
 * <param name="commandLine">The process's arguments, the program first.</param>
 * <returns>
 * The base name of the first argument, or, when that is an interpreter,
 * the base name of the first later argument that does not start with "-",
 * without its file extension. Empty for an empty list.
 * </returns>
 */
QString commandProgram(const QStringList &commandLine);

/**
 * <summary>Which launcher entry a window belongs to.</summary>
 * <param name="window">The window's facts.</param>
 * <param name="entries">Every installed entry, in the order the XDG data folders were searched, earlier folders first. Within a folder, any order.</param>
 * <param name="pinnedIds">Entry ids that are pinned on this dock, which win a tie.</param>
 * <returns>
 * An entry's id, or empty when nothing matches. Rules are tried in this
 * order, and the first rule that matches any entry decides:
 * 1. StartupWMClass equals the window's class or instance, ignoring case.
 * 2. The id without ".desktop" equals the class or instance, ignoring case;
 *    or the last dotted part of the id without ".desktop" does
 *    ("org.gnome.Nautilus.desktop" for class "Nautilus").
 * 3. execProgram of the entry equals, ignoring case, the instance, or
 *    commandProgram of the window's command line when that is not empty.
 *    An empty execProgram never matches, and an instance that is itself an
 *    interpreter name never matches by this rule.
 * When one rule matches several entries, a pinned one wins; among several
 * pinned or several not pinned, the one earliest in entries wins.
 * </returns>
 */
QString match(const Window &window, const QList<Entry> &entries, const QStringList &pinnedIds);

} // namespace WindowMatch
} // namespace Wobbledock
