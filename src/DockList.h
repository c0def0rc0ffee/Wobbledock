/**
 * <summary>
 * The rules for having several docks: how each dock's part of the settings
 * file is named, which docks are in use, which one a newly added dock gets,
 * when one may be removed, and which dock reserves space on an edge that
 * several share.
 * </summary>
 * <remarks>
 * PLAN.md section 19.9 is the specification, and tests/tst_docklist.cpp is
 * written from that section alone. Everything here is pure: no file is
 * opened. The first dock's part is "Dock", as it has always been, so a
 * settings file from before several docks is read as it stands; the rest are
 * "Dock2", "Dock3" and so on.
 * </remarks>
 */
#pragma once

#include <QList>
#include <QString>
#include <QStringList>

namespace DockList {

/**
 * <summary>The number of a dock's part.</summary>
 * <param name="name">A part's name.</param>
 * <returns>1 for "Dock", N for "DockN" with N from 2 up and written without leading zeros, and 0 for anything that is not a dock's part.</returns>
 */
int number(const QString &name);

/**
 * <summary>The name of the part with a given number.</summary>
 * <param name="number">A dock's number.</param>
 * <returns>"Dock" for 1, "DockN" for 2 and up, and an empty string for anything below 1.</returns>
 */
QString nameFor(int number);

/**
 * <summary>The docks in use, from what the settings file lists.</summary>
 * <param name="listed">The items of the list as read.</param>
 * <returns>
 * The listed docks' parts in the order listed, with the spaces round each
 * cut, anything that is not a dock's part dropped, and a repeat dropped in
 * favour of its first appearance. "Dock" alone when nothing is left.
 * </returns>
 * <remarks>A listed part need not exist in the file: such a dock simply has the defaults.</remarks>
 */
QStringList inUse(const QStringList &listed);

/**
 * <summary>Which part a newly added dock gets.</summary>
 * <param name="inUse">The docks in use.</param>
 * <param name="partsInFile">The names of every part the settings file holds, docks' or not.</param>
 * <returns>
 * The lowest numbered dock's part that is in the file and not in use, so
 * that a dock removed earlier comes back as it was; or, when there is none,
 * the name for one more than the highest number among the docks in use and
 * the docks' parts in the file.
 * </returns>
 */
QString toAdd(const QStringList &inUse, const QStringList &partsInFile);

/**
 * <summary>Whether a dock may be removed.</summary>
 * <param name="inUse">The docks in use.</param>
 * <param name="name">The dock to remove.</param>
 * <returns>True when it is in use and is not the only one.</returns>
 */
bool mayRemove(const QStringList &inUse, const QString &name);

/**
 * <summary>The docks in use after one is removed.</summary>
 * <param name="inUse">The docks in use.</param>
 * <param name="name">The dock to remove.</param>
 * <returns>The list without it, order kept; the list unchanged when it may not be removed.</returns>
 */
QStringList without(const QStringList &inUse, const QString &name);

/**
 * <summary>The docks in use after one is added.</summary>
 * <param name="inUse">The docks in use.</param>
 * <param name="name">The dock to add.</param>
 * <returns>The list with it at the end; the list unchanged when the name is not a dock's part or is already in use.</returns>
 */
QStringList withAdded(const QStringList &inUse, const QString &name);

/** <summary>Where one dock in use sits and how, for working out the reservations.</summary> */
struct Placement {
    /** <summary>The name of the dock's part.</summary> */
    QString name;
    /** <summary>The dock's screen, as the settings hold it.</summary> */
    QString screen;
    /** <summary>The dock's edge, as the settings hold it.</summary> */
    QString edge;
    /** <summary>How it sits with windows: "reserve", "front", "autohide" or "behind".</summary> */
    QString mode;
    /** <summary>How far it reaches in from its edge, in pixels.</summary> */
    int depth = 0;
};

/** <summary>What one dock's surface is told about reserved space.</summary> */
struct Reservation {
    /** <summary>Above 0 to reserve that many pixels along the edge, 0 for a plain surface, -1 to ignore every reservation.</summary> */
    int zone = 0;
};

/**
 * <summary>Works out, for every dock, what its surface is told about reserved space, so that docks sharing an edge sit side by side.</summary>
 * <param name="docks">The docks in use, in order.</param>
 * <returns>One answer for each dock, in the order given.</returns>
 * <remarks>
 * Docks on the same edge of the same screen form a group. A reservation
 * covers the whole length of an edge, and a plain surface is placed beyond
 * it, which would stack the docks. So in a group where any dock keeps its
 * own space, the first such dock carries one reservation as deep as the
 * deepest of them, and every other dock in the group ignores reservations.
 * In a group where none does, every surface is plain, as it has always been.
 * </remarks>
 */
QList<Reservation> reservations(const QList<Placement> &docks);

/**
 * <summary>Reads the setting for which running applications a dock shows.</summary>
 * <param name="raw">The value as read.</param>
 * <param name="fallback">What to return for an empty or unknown value.</param>
 * <returns>"all" for a word that means yes, "none" for one that means no, "screen" for "screen", in any case and with the spaces round it cut; else the fallback.</returns>
 * <remarks>The yes and no words are the ones the other yes or no settings accept, so a file from before the third choice reads as it always did.</remarks>
 */
QString runningChoice(const QString &raw, const QString &fallback);

/**
 * <summary>Whether the settings file is to be copied aside before it is first written with several docks in mind.</summary>
 * <param name="fileExists">Whether there is a settings file at all.</param>
 * <param name="hasDocksPart">Whether it already lists its docks.</param>
 * <param name="copyExists">Whether a copy was made on an earlier run.</param>
 * <returns>True only for a file that exists, does not yet list its docks, and has no copy yet.</returns>
 */
bool needsCopyAside(bool fileExists, bool hasDocksPart, bool copyExists);

} // namespace DockList
