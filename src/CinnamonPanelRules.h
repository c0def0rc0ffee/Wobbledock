/**
 * <summary>
 * The rules for moving Cinnamon's own panel out of the dock's way and back:
 * which panels, where to, what to remember, and the settings that do it.
 * </summary>
 * <remarks>
 * The same option as Plasma's (PanelRules.h), carried out through two lists
 * in Cinnamon's settings (org.cinnamon): panels-enabled, each entry
 * "id:monitor:edge", and panels-autohide, each entry "id:how", how being
 * true, false or intel (hide when a window needs the room). Cinnamon follows
 * both as they change. Text in and text out, so it is tested without a
 * desktop.
 *
 * The lists are the user's own. Entries for panels that are not being moved
 * are always kept exactly as they are and in their order, and a list that
 * cannot be read in full is never written.
 * </remarks>
 */
#pragma once

#include <QList>
#include <QString>
#include <QStringList>

#include <optional>

namespace Wobbledock::CinnamonPanelRules {

/** <summary>One of Cinnamon's panels.</summary> */
struct Panel {
    /** <summary>Cinnamon's number for it.</summary> */
    int id = -1;
    /** <summary>Cinnamon's number for its monitor.</summary> */
    int monitor = -1;
    /** <summary>Its edge: "top", "bottom", "left" or "right".</summary> */
    QString edge;
    /** <summary>How it hides: "true", "false" or "intel".</summary> */
    QString hiding;
};

/**
 * <summary>Reads a list of text as gsettings prints it.</summary>
 * <param name="text">Such as "['1:0:left', '2:1:top']" or "@as []", with or without a line ending.</param>
 * <returns>The items. Nothing when the text is not such a list, or an item holds anything but ASCII letters and digits, ":", ".", "@", "_", "-" and space; so what is read can be written back without any escaping. Items may be in single or double quotes.</returns>
 */
std::optional<QStringList> parseList(const QString &text);
/**
 * <summary>Writes a list as gsettings takes it.</summary>
 * <param name="items">Items that parseList would accept.</param>
 * <returns>Such as "['1:0:left', '2:1:top']", and "[]" for none.</returns>
 */
QString formatList(const QStringList &items);

/**
 * <summary>The panels described by Cinnamon's two lists.</summary>
 * <param name="enabled">The items of panels-enabled.</param>
 * <param name="autohide">The items of panels-autohide.</param>
 * <returns>One for each well formed item of enabled, in order. An item that is not two whole numbers of 0 or more and one of the four edges is left out. A panel with no well formed item in autohide has "false".</returns>
 */
QList<Panel> panels(const QStringList &enabled, const QStringList &autohide);

/**
 * <summary>The main panels: those holding a list of windows.</summary>
 * <param name="all">Every panel.</param>
 * <param name="applets">The items of enabled-applets, each "panelN:zone:order:applet:instance", such as "panel1:left:2:grouped-window-list@cinnamon.org:2".</param>
 * <returns>The panels, in order, for whose number N there is an applet whose name, ignoring case, contains "window-list", "windowlist" or "icingtaskmanager". Empty when there is none, and then nothing is moved.</returns>
 */
QList<Panel> mainPanels(const QList<Panel> &all, const QStringList &applets);

/**
 * <summary>Where each chosen panel goes to be out of the way.</summary>
 * <param name="chosen">The panels to move.</param>
 * <param name="all">Every panel, to see which edges are taken.</param>
 * <param name="edge">The edge to hide on, as PanelRules::cleanHideEdge reads it, so anything unknown is top.</param>
 * <returns>The chosen panels, in order, each on that edge with hiding "true". One whose monitor has another panel on that edge, or an earlier chosen one put there, keeps its own edge, since Cinnamon allows one panel to an edge.</returns>
 */
QList<Panel> outOfTheWay(const QList<Panel> &chosen, const QList<Panel> &all, const QString &edge);

/**
 * <summary>panels-enabled with some panels on new edges.</summary>
 * <param name="enabled">The list now.</param>
 * <param name="wanted">The panels and their edges. Their monitor is not used: a panel stays on the monitor it is on now.</param>
 * <returns>The list with only the edges of those panels changed. A panel no longer in the list is not added. A panel is left on its edge when another entry of the list being made already has the wanted edge on the same monitor.</returns>
 */
QStringList withEdges(const QStringList &enabled, const QList<Panel> &wanted);
/**
 * <summary>panels-autohide with some panels hiding another way.</summary>
 * <param name="autohide">The list now.</param>
 * <param name="wanted">The panels and how they are to hide.</param>
 * <returns>The list with only those panels' items changed, and an item added at the end for one that had none. A panel whose hiding is not one of the three words is left alone.</returns>
 */
QStringList withHiding(const QStringList &autohide, const QList<Panel> &wanted);

/**
 * <summary>What to remember so the panels can be put back.</summary>
 * <param name="panels">The panels as they were.</param>
 * <returns>"id,edge,hiding" for each, joined with ";". One that is not valid is left out.</returns>
 */
QString encodeSaved(const QList<Panel> &panels);
/**
 * <summary>Reads what encodeSaved wrote.</summary>
 * <param name="saved">The text, possibly edited by hand; spaces round a field are allowed.</param>
 * <returns>The panels, with monitor -1. An entry without exactly three fields, or with a number below 0 or a word not known, is left out.</returns>
 */
QList<Panel> decodeSaved(const QString &saved);

} // namespace Wobbledock::CinnamonPanelRules
