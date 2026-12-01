/**
 * <summary>
 * The rules for moving Plasma's own panel out of the dock's way while the
 * program runs, and for putting it back: which panels, where to, what to
 * remember, and the desktop scripts that do it. Text in and text out only,
 * with no bus in it, so it is tested without a desktop.
 * </summary>
 * <remarks>
 * Plasma has no setting that hides a panel outright: a panel can be always
 * shown, hide itself, dodge windows or let windows go below. So "out of the
 * way" means the main panel, the one holding a task manager, moved to the
 * top edge of its screen, set to hide itself and made as thin as Plasma
 * allows, 20 pixels, where it cannot pop up over a dock on the bottom edge
 * and takes as little room as it can when it does show. What it was before is remembered in the
 * settings file, so it can be put back when the program quits, when the
 * option is switched off, or at the next start after the program was
 * stopped without quitting. Everything read back from that file is checked
 * against fixed lists before it goes into a script, since the file can be
 * edited by hand.
 * </remarks>
 */
#pragma once

#include <QList>
#include <QString>

namespace Wobbledock {
namespace PanelRules {

/** <summary>One of Plasma's panels, as the listing script reports it.</summary> */
struct Panel {
    /** <summary>Plasma's own number for the panel. -1 for none.</summary> */
    int id = -1;
    /** <summary>Which edge it is on: "top", "bottom", "left", "right" or "floating".</summary> */
    QString location;
    /** <summary>How it sits with windows: "none", "autohide", "dodgewindows", "windowsgobelow", "windowsbelow" or "windowscover". Plasma's versions have not all used the same word for windows going below, so both are taken.</summary> */
    QString hiding;
    /** <summary>Plasma's number for its screen. -1 when unknown.</summary> */
    int screen = -1;
    /** <summary>How thick it is, in pixels. -1 when unknown.</summary> */
    int height = -1;
    /** <summary>Whether it holds a task manager, which is what makes it the main panel.</summary> */
    bool hasTasks = false;
};

/** <summary>Where one panel is to be put and how it is to hide.</summary> */
struct Move {
    /** <summary>Plasma's number for the panel.</summary> */
    int id = -1;
    /** <summary>The edge to put it on.</summary> */
    QString location;
    /** <summary>How it is to sit with windows.</summary> */
    QString hiding;
    /** <summary>How thick it is to be, in pixels, or -1 to leave its thickness alone.</summary> */
    int height = -1;
};

/** <summary>The thinnest panel Plasma allows, in pixels: how thin a panel moved out of the way is made.</summary> */
constexpr int kThinnest = 20;

/**
 * <summary>Whether a thickness is one a script may set.</summary>
 * <param name="height">The thickness in pixels.</param>
 * <returns>True from kThinnest to 500, the range Plasma's own panel settings offer and some room over.</returns>
 */
bool validHeight(int height);

/**
 * <summary>Whether a word is one of the edges a panel can be on.</summary>
 * <param name="location">The word.</param>
 * <returns>True for top, bottom, left, right and floating, exactly as written.</returns>
 */
bool validLocation(const QString &location);

/**
 * <summary>Whether a word is one of the ways a panel can sit with windows.</summary>
 * <param name="hiding">The word.</param>
 * <returns>True for none, autohide, dodgewindows, windowsgobelow, windowsbelow and windowscover, exactly as written.</returns>
 */
bool validHiding(const QString &hiding);

/**
 * <summary>The desktop script that lists every panel, one line each.</summary>
 * <returns>A script for Plasma's evaluateScript, printing "id|location|hiding|screen|tasks|height" for each panel, tasks being 1 or 0.</returns>
 */
QString listScript();

/**
 * <summary>Reads what the listing script printed.</summary>
 * <param name="output">The printed text.</param>
 * <returns>The panels, in the order printed. A line that is not six fields, or whose number is not a number, is left out. A thickness that is not a number is -1.</returns>
 */
QList<Panel> parseList(const QString &output);

/**
 * <summary>The main panels: those holding a task manager.</summary>
 * <param name="all">Every panel.</param>
 * <returns>Those panels, in order. Empty when there is none, in which case nothing is moved.</returns>
 */
QList<Panel> mainPanels(const QList<Panel> &all);

/**
 * <summary>Where each chosen panel goes to be out of the way.</summary>
 * <param name="chosen">The panels to move.</param>
 * <param name="all">Every panel, to see which edges are already taken.</param>
 * <returns>
 * One move for each chosen panel: the top edge, hiding itself, kThinnest
 * pixels thick. A panel whose screen already has another panel on its top
 * edge stays on its own edge, so that two panels are never put on one edge.
 * A panel already thinner than kThinnest, or of unknown thickness, keeps
 * its thickness.
 * </returns>
 */
QList<Move> outOfTheWay(const QList<Panel> &chosen, const QList<Panel> &all);

/**
 * <summary>What to remember so the panels can be put back.</summary>
 * <param name="panels">The panels as they were before being moved.</param>
 * <returns>"id,location,hiding,height" for each, joined with ";", the height being -1 when unknown. Panels with a word that is not valid are left out.</returns>
 */
QString encodeSaved(const QList<Panel> &panels);

/**
 * <summary>Reads what encodeSaved wrote, as the moves that put the panels back.</summary>
 * <param name="saved">The remembered text, possibly edited by hand.</param>
 * <returns>One move for each well formed entry. An entry with a number that is not a number, or a word that is not valid, is left out. An entry of three fields, or with a thickness that is not valid, puts back the edge and hiding and leaves the thickness alone.</returns>
 */
QList<Move> decodeSaved(const QString &saved);

/**
 * <summary>The desktop script that makes some moves.</summary>
 * <param name="moves">The moves. Any with an invalid word or a negative number are left out.</param>
 * <returns>A script for Plasma's evaluateScript that moves each panel that still exists and leaves any other alone. Empty when there is nothing to do.</returns>
 * <remarks>The edge is set first, then the thickness when there is one, then the hiding.</remarks>
 */
QString applyScript(const QList<Move> &moves);

} // namespace PanelRules
} // namespace Wobbledock
