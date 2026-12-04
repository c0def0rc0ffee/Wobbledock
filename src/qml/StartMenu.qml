/**
 * <summary>
 * The menu of applications the start button opens: groups on the left, the
 * chosen group's applications on the right. Worked by pointer.
 * </summary>
 * <remarks>
 * PLAN.md section 17.9. A surface of its own, beside the dock, made when the
 * menu opens and destroyed when it closes. On X11 (section 25.3) it is a
 * utility window that DockSurface places, which takes the keyboard when the
 * window manager gives it focus; the "on demand" and "active surface" wording
 * below holds there too, with focus in place of the layer shell's mode. It is the only surface of the
 * program that takes the keyboard, in the "on demand" mode: that is what lets
 * it notice a click elsewhere, by ceasing to be the active surface, and close.
 * The dock's own surface never takes the keyboard. The "exclusive" mode must
 * never be used here: it would take all typing from every window.
 *
 * The list is AppListModel, read afresh as the menu opens. A click on an
 * application starts it and closes the menu.
 *
 * It can be worked from the keyboard alone (PLAN.md section 17.10). One item
 * at a time has the keyboard: a group or an application, shown by an outline.
 * Arrow keys move, Tab goes round the groups, the applications and the two
 * power buttons in that order, Enter starts, and Escape clears a search and
 * then closes. Typing anywhere goes to
 * the search box, which then lists matches from every group, best first.
 *
 * Along the foot are Restart and Shut Down. Each only asks the desktop to
 * show its own confirmation screen (SessionActions); the row is left out when
 * the desktop's service is not there. By keyboard they are the last stop of
 * Tab, never where the menu opens, and only Enter on an outlined button asks:
 * a typed letter or a space goes to the search from there as from anywhere.
 *
 * Since 3.5.0 the menu can be made wider and taller by pulling the two edges
 * that face away from the dock, or the corner between them; the size is kept
 * in the dock's settings. So that pulling an edge is smooth, the window is
 * as large as the room there is for the menu and neither moves nor changes
 * size with the panel: the panel is drawn against the window's side nearest
 * the dock, level with the start button, and only the panel grows. A panel
 * made too long to stay level with the button slides back along the dock
 * inside the window. The rest of the window is clear and takes no
 * pointer (InputMask), so a click beside the panel still lands on whatever
 * is there and closes the menu as before.
 *
 * An application can be dragged out of the grid, as the desktop's own drag
 * of its launcher file, and dropped on the dock to pin it there; the dock
 * takes it as it takes one dragged from any other program. The menu stays
 * open afterwards, so several can be taken across. Because a press on an
 * application may be the start of a drag, the grid is no longer scrolled by
 * holding the button and pulling on an application: the wheel, the keys, or
 * a pull on the space between them scroll it.
 *
 * The owner may also put a picture of their own behind the menu (the
 * settings' startMenuBackground). It is dimmed so that the white names stay
 * readable on any picture, and the menu's own dark panel shows instead
 * while a picture cannot be read.
 * </remarks>
 */
import QtQuick
import QtQuick.Window
import Wobbledock

Window {
    id: menu

    /**
     * <summary>The screen the dock's window is on, as the window reports it. The menu's window is put on the same one.</summary>
     * <remarks>
     * Not enough by itself: with only this the surface appears on the screen
     * Qt calls primary, as was found for the dock itself and again for this
     * menu on 28th November 2026. See dockLayerScreen.
     * </remarks>
     */
    required property var dockScreen
    /**
     * <summary>The screen the layer shell library has the dock's surface on. The menu's surface is given the same one.</summary>
     * <remarks>
     * A different kind of object from dockScreen, although it names the same
     * screen: the library will not take the one a window reports. It may be
     * empty when the dock is on the screen Qt would have chosen anyway, and
     * the window's own screen then decides.
     * </remarks>
     */
    property var dockLayerScreen: null
    /** <summary>Whether the dock is on the top edge; the menu then hangs below it, else it stands above. Not used for a dock on a side edge.</summary> */
    property bool atTop: false
    /**
     * <summary>"left" or "right" when the dock is on that side edge, else empty.</summary>
     * <remarks>
     * The menu then stands beside the dock, towards the middle of the
     * screen, with its top level with the start button where it fits.
     * buttonX is then how far down the dock the button is, since a side
     * dock runs down the screen.
     * </remarks>
     */
    property string sideEdge: ""
    /** <summary>Whether the dock is on a side edge.</summary> */
    readonly property bool beside: sideEdge === "left" || sideEdge === "right"
    /**
     * <summary>How long the dock's own surface is down the screen, in pixels, for a dock on a side edge; 0 when not known.</summary>
     * <remarks>
     * Less than the screen's height where a panel or another dock takes
     * space along the top or the bottom. The menu is kept within this
     * length, not the screen's, so that it is not pushed off the bottom.
     * It is still a near enough answer and not an exact one: this surface's
     * place is measured from the space panels leave, the dock's from its
     * own surface (PLAN.md section 22.7a).
     * </remarks>
     */
    property real dockLength: 0
    /** <summary>The length the menu must stay within down the screen: the dock's own where known, else the screen's.</summary> */
    readonly property real besideLength: dockLength > 0 ? Math.min(dockLength, Screen.height) : Screen.height
    /** <summary>How far the dock reaches in from its screen edge, in pixels. The menu starts just beyond.</summary> */
    property real dockDepth: 70
    /**
     * <summary>Whether the dock has reserved its own space from other windows (the "Keep its own space" mode).</summary>
     * <remarks>
     * This surface stays clear of whatever space panels have reserved, the
     * dock's included. So when the dock has reserved its depth the menu is
     * already placed beyond it and needs only a small gap; when it has not,
     * the menu must step over the dock by itself.
     * </remarks>
     */
    property bool dockReserves: false
    /** <summary>How far in from the screen edge, or from the space reserved along it, the menu starts.</summary> */
    readonly property int edgeGap: Math.round(dockReserves ? 0 : dockDepth) + 8
    /** <summary>Where the start button's first side is along the dock, in pixels: across the screen, or down it for a side dock. The menu lines up with it where it fits.</summary> */
    property real buttonX: 0
    /** <summary>When true, opening, choosing and closing are written to the log, with counts and never names.</summary> */
    property bool verbose: false
    /** <summary>Set once the surface has been the active one, so that it does not close for not being active before it ever was.</summary> */
    property bool wasActive: false
    /** <summary>Set once an application has been chosen, so that a second click arriving before the menu is gone cannot start it twice.</summary> */
    property bool chosen: false
    /** <summary>The full name of the application under the pointer, shown along the foot of the menu because a long name is cut short in the grid. Empty when the pointer is on none.</summary> */
    property string pointedName: ""
    /** <summary>The dock's settings: the menu's size and its background picture are kept there.</summary> */
    required property QtObject settings
    /** <summary>True while an edge or the corner is held. The panel then follows liveWidth and liveHeight in place of the settings.</summary> */
    property bool resizing: false
    /** <summary>The panel's width while resizing. Not used otherwise.</summary> */
    property real liveWidth: 0
    /** <summary>The panel's height while resizing. Not used otherwise.</summary> */
    property real liveHeight: 0
    /** <summary>True while an application is being dragged out of the menu. The menu does not close for losing the keyboard meanwhile.</summary> */
    property bool dragging: false
    /** <summary>Whether the panel grows to the left when made wider: only beside a dock on the right edge, where its right side is the one next to the dock.</summary> */
    readonly property bool growsLeft: sideEdge === "right"
    /** <summary>Whether the panel grows upwards when made taller: only above a dock on the bottom edge.</summary> */
    readonly property bool growsUp: !beside && !atTop
    /** <summary>The widest the panel may be on this screen. Beside a side dock the dock's depth comes off the width, not the height.</summary> */
    readonly property int roomWidth: Screen.width - 16 - (beside ? Math.ceil(dockDepth) + 8 : 0)
    /** <summary>The tallest the panel may be on this screen, and never less than something usable, however short the screen.</summary> */
    readonly property int roomHeight: Math.max(240, (beside ? besideLength : Screen.height - Math.ceil(dockDepth)) - 24)
    /** <summary>The panel's width now: the settings' own, held to the screen, or the width being pulled to.</summary> */
    readonly property int panelWidth: Math.round(resizing ? liveWidth : Math.min(settings.startMenuWidth, roomWidth))
    /** <summary>The panel's height now, by the same rule.</summary> */
    readonly property int panelHeight: Math.round(resizing ? liveHeight : Math.min(settings.startMenuHeight, roomHeight))
    /**
     * <summary>How far along the dock the panel starts inside the window: across for a dock on the top or bottom, down for one on a side.</summary>
     * <remarks>Level with the start button where the panel fits from there, and pulled back where it would leave the window, which is the screen less 8 pixels at each end. Inside the window and not a margin of the surface, so the window never moves when the panel's size changes.</remarks>
     */
    readonly property int panelOffset: Math.round(Math.max(0, Math.min((beside ? menu.height - panelHeight : menu.width - panelWidth), buttonX - 8)))

    /** <summary>Starts a change of size from the panel's size as it is.</summary> */
    function beginResize() {
        if (resizing)
            return;
        liveWidth = panelWidth;
        liveHeight = panelHeight;
        resizing = true;
    }

    /**
     * <summary>Sets the panel's size while resizing.</summary>
     * <param name="wide">The wanted width, or NaN to leave the width alone.</param>
     * <param name="tall">The wanted height, or NaN to leave the height alone.</param>
     * <remarks>Held between the settings' smallest size and the window's own, which is all the room the screen has for the menu.</remarks>
     */
    function resizeTo(wide, tall) {
        if (!resizing)
            return;
        if (!isNaN(wide))
            liveWidth = Math.max(Math.min(settings.startMenuWidthMinimum, menu.width), Math.min(menu.width, Math.round(wide)));
        if (!isNaN(tall))
            liveHeight = Math.max(Math.min(settings.startMenuHeightMinimum, menu.height), Math.min(menu.height, Math.round(tall)));
    }

    /**
     * <summary>Ends a change of size and keeps the result in the settings.</summary>
     * <param name="wide">Whether the width was being changed.</param>
     * <param name="tall">Whether the height was being changed.</param>
     * <remarks>Only what was being changed is written, so a height the screen is holding down is not saved as if it had been chosen.</remarks>
     */
    function endResize(wide, tall) {
        if (!resizing)
            return;
        if (wide)
            settings.startMenuWidth = liveWidth;
        if (tall)
            settings.startMenuHeight = liveHeight;
        resizing = false;
        if (menu.verbose)
            console.info("STARTMENU resized to=" + panelWidth + "x" + panelHeight);
    }

    /** <summary>The menu should close. The window that made it destroys it.</summary> */
    signal closeRequested

    /**
     * <summary>Adds what was typed to the search, wherever the keyboard was.</summary>
     * <param name="typed">The character or characters a key press gave.</param>
     * <remarks>The keyboard then goes to the results, on the first of them, so that Enter starts the best match. White space typed into an empty box is dropped.</remarks>
     */
    function typeIntoSearch(typed) {
        // A space before anything else would be text that searches for
        // nothing and cannot be seen.
        if (searchField.text.length === 0 && typed.trim().length === 0)
            return;
        searchField.text = searchField.text + typed;
        appGrid.currentIndex = 0;
        appGrid.forceActiveFocus();
    }

    /**
     * <summary>Which power button has the keyboard: 0 or 1, or -1 when neither has.</summary>
     * <remarks>Kept by the buttons themselves as the keyboard arrives and leaves, so that Tab knows where it is.</remarks>
     */
    property int powerFocus: -1

    /**
     * <summary>Moves the keyboard to the next stop, or the one before: the groups, the applications, the power buttons, and round again.</summary>
     * <param name="forward">True for Tab, false for Shift and Tab.</param>
     * <remarks>A stop that is not there is passed over: the groups while a search is under way, the power buttons when the desktop offers none. From the search box the keyboard counts as being just before the applications.</remarks>
     */
    function moveStop(forward) {
        const stops = [];
        if (!apps.searching)
            stops.push("groups");
        stops.push("apps");
        if (session.available)
            stops.push("power");
        let here = menu.powerFocus >= 0 ? "power" : groupList.activeFocus ? "groups" : appGrid.activeFocus ? "apps" : "";
        let next;
        if (here === "" || stops.indexOf(here) < 0)
            next = forward ? "apps" : stops[stops.length - 1];
        else
            next = stops[(stops.indexOf(here) + (forward ? 1 : stops.length - 1)) % stops.length];
        if (next === "groups")
            groupList.forceActiveFocus();
        else if (next === "power")
            powerButtons.itemAt(forward ? 0 : powerButtons.count - 1).forceActiveFocus();
        else
            appGrid.forceActiveFocus();
    }

    /** <summary>Empties the search box and puts the keyboard back on the applications of the chosen group.</summary> */
    function clearSearch() {
        searchField.text = "";
        appGrid.currentIndex = 0;
        appGrid.forceActiveFocus();
    }

    /**
     * <summary>Says to a screen reader where a search has got to: the number of results, or that it was cleared.</summary>
     * <param name="count">How many applications match.</param>
     * <remarks>Each wording is a whole string of its own, never a word with an ending added. Does nothing on a Qt too old to announce.</remarks>
     */
    function announceResults(count) {
        if (typeof panel.Accessible.announce !== "function")
            return;
        if (!apps.searching)
            panel.Accessible.announce(qsTr("Search cleared"));
        else if (count === 0)
            panel.Accessible.announce(qsTr("No applications found"));
        else if (count === 1)
            panel.Accessible.announce(qsTr("1 application found"));
        else
            panel.Accessible.announce(qsTr("%1 applications found").arg(count));
    }

    /**
     * <summary>Asks the desktop for one of its confirmation screens and closes the menu.</summary>
     * <param name="action">"restart" or "shutDown".</param>
     * <remarks>The dock does nothing to the machine itself. In a development run the request is not sent at all and one line in the log says so.</remarks>
     */
    function askDesktop(action) {
        // Once only: a second click before the menu is gone must not ask twice.
        if (menu.chosen)
            return;
        menu.chosen = true;
        const sent = session.request(action);
        if (menu.verbose)
            console.info("STARTMENU power action=" + action + " sent=" + sent);
        menu.closeRequested();
    }

    /**
     * <summary>The name shown for a group.</summary>
     * <param name="group">A group name as the model gives it.</param>
     * <returns>The name to show, in the user's language.</returns>
     */
    function groupLabel(group) {
        switch (group) {
        case "All Applications":
            return qsTr("All Applications");
        case "Development":
            return qsTr("Development");
        case "Education":
            return qsTr("Education");
        case "Games":
            return qsTr("Games");
        case "Graphics":
            return qsTr("Graphics");
        case "Help":
            return qsTr("Help");
        case "Internet":
            return qsTr("Internet");
        case "Multimedia":
            return qsTr("Multimedia");
        case "Office":
            return qsTr("Office");
        case "Science and Maths":
            return qsTr("Science & Maths");
        case "System":
            return qsTr("System");
        case "Utilities":
            return qsTr("Utilities");
        default:
            return qsTr("Other");
        }
    }

    /**
     * <summary>The icon for a group.</summary>
     * <param name="group">A group name as the model gives it.</param>
     * <returns>An icon theme name.</returns>
     */
    function groupIcon(group) {
        const icons = {
            "All Applications": "applications-all",
            "Development": "applications-development",
            "Education": "applications-education",
            "Games": "applications-games",
            "Graphics": "applications-graphics",
            "Help": "system-help",
            "Internet": "applications-internet",
            "Multimedia": "applications-multimedia",
            "Office": "applications-office",
            "Science and Maths": "applications-science",
            "System": "applications-system",
            "Utilities": "applications-utilities"
        };
        return icons[group] ?? "applications-other";
    }

    /**
     * <summary>The window's size: all the room the screen has for the menu, never the panel's own.</summary>
     * <remarks>
     * It depends on the screen and the dock alone, not on the panel, so it
     * neither moves nor changes size while an edge is being pulled or when
     * one is let go. Along the dock it runs the length of the screen less
     * 8 pixels at each end; away from the dock it reaches as far as the
     * menu may grow, and no further than the settings' largest size. The
     * panel is drawn against the side nearest the dock; the rest is clear
     * and takes no pointer.
     * </remarks>
     */
    width: menu.beside ? Math.min(settings.startMenuWidthMaximum, menu.roomWidth) : menu.roomWidth
    height: menu.beside ? Math.max(240, menu.besideLength - 16) : Math.min(settings.startMenuHeightMaximum, menu.roomHeight)
    color: "transparent"
    flags: Qt.FramelessWindowHint
    // Shown from Component.onCompleted, once the screen and the layer shell
    // properties are in place.
    visible: false
    title: qsTr("Applications")
    screen: dockScreen

    /**
     * <summary>Where the menu sits: the layer shell on Wayland, placed by hand on X11 (PLAN.md section 25.3).</summary>
     * <remarks>The same values the layer shell's own properties carried before 3.5.0.</remarks>
     */
    DockSurface {
        id: surface
        window: menu
        role: DockSurface.Menu
        /** <summary>Against the dock's edge and the left of the screen, or for a side dock against that side and the top; the margins below then say exactly where.</summary> */
        anchors: menu.beside ? ((menu.sideEdge === "left" ? DockSurface.AnchorLeft : DockSurface.AnchorRight) | DockSurface.AnchorTop)
                             : ((menu.atTop ? DockSurface.AnchorTop : DockSurface.AnchorBottom) | DockSurface.AnchorLeft)
        /** <summary>Beside a side dock, 8 pixels clear of the top of the space the dock runs down; the panel's place level with the start button is inside the window. Otherwise the gap from a top dock.</summary> */
        marginTop: menu.beside ? 8 : (menu.atTop ? menu.edgeGap : 0)
        marginBottom: menu.beside || menu.atTop ? 0 : menu.edgeGap
        /** <summary>8 pixels clear of the left of the screen; the panel's place in line with the start button is inside the window. Or, beside a left dock, the gap from it.</summary> */
        marginLeft: menu.beside ? (menu.sideEdge === "left" ? menu.edgeGap : 0) : 8
        /** <summary>Beside a right dock, the gap from it.</summary> */
        marginRight: menu.sideEdge === "right" ? menu.edgeGap : 0
        layer: DockSurface.LayerTop
        screen: menu.dockLayerScreen
        /** <summary>Reserves nothing itself, and stays clear of what panels have reserved.</summary> */
        exclusiveZone: 0
        /** <summary>Takes the keyboard only when given it, and gives it up when another surface is clicked. Never the "exclusive" mode.</summary> */
        keyboard: true
        scope: "wobbledock-menu"
    }

    /**
     * <summary>Lets the pointer through everywhere but the panel.</summary>
     * <remarks>The window is larger than the panel. While the size is being changed the whole window takes the pointer, so that a pull which outruns the panel's edge is still followed.</remarks>
     */
    InputMask {
        window: menu
        rects: menu.resizing ? [Qt.rect(0, 0, menu.width, menu.height)] : [Qt.rect(panel.x, panel.y, panel.width, panel.height)]
    }

    /** <summary>Reads the list of applications and looks for the desktop's log out service, then shows the surface, asks for the keyboard and puts it on the first application.</summary> */
    Component.onCompleted: {
        const began = Date.now();
        apps.reload();
        const took = Date.now() - began;
        session.refresh();
        visible = true;
        requestActivate();
        appGrid.currentIndex = 0;
        appGrid.forceActiveFocus();
        if (menu.verbose)
            console.info("STARTMENU open groups=" + apps.groups.length + " applications=" + apps.count + " readMs=" + took + " screenGiven="
                + (menu.dockLayerScreen !== null) + " onScreenWidth=" + Screen.width + " left=" + surface.marginLeft + " powerRow="
                + session.available);
    }

    /**
     * <summary>Closes the menu when it stops being the active surface, which is how a click elsewhere is noticed.</summary>
     * <remarks>Not before it has been active once: the surface is made, then shown, then given the keyboard, and must not close in between.</remarks>
     */
    onActiveChanged: {
        if (active) {
            wasActive = true;
        } else if (wasActive && !menu.dragging) {
            // Not while an application is being dragged out: afterDrag
            // looks again once the drag has ended.
            if (menu.verbose)
                console.info("STARTMENU closed: no longer the active surface");
            menu.closeRequested();
        }
    }

    /**
     * <summary>A way out for a menu that was never given the keyboard.</summary>
     * <remarks>
     * Without the keyboard the surface can never cease to be the active one,
     * so a click elsewhere would go unnoticed and the menu would stay for
     * good. In that case, and only in that case, it closes once the pointer
     * has been off it for this long. The wait is long on purpose: someone
     * slow with a pointer must be able to reach the menu after opening it.
     * A menu that did get the keyboard is never closed by this.
     * </remarks>
     */
    Timer {
        interval: 8000
        running: !menu.wasActive && !panelHover.hovered
        onTriggered: {
            if (menu.verbose)
                console.info("STARTMENU closed: it never became the active surface");
            menu.closeRequested();
        }
    }

    /**
     * <summary>Looks, a moment after a drag out has ended, whether the menu still has the keyboard, and closes it if not.</summary>
     * <remarks>A moment after and not at once, in case the desktop hands the keyboard back only after it has said the drag is over; closing at once would then close the menu after every drop.</remarks>
     */
    Timer {
        id: afterDrag
        interval: 300
        onTriggered: {
            if (menu.wasActive && !menu.active && !menu.dragging) {
                if (menu.verbose)
                    console.info("STARTMENU closed: not the active surface after a drag");
                menu.closeRequested();
            }
        }
    }

    /**
     * <summary>A way out for a drag whose end is never reported.</summary>
     * <remarks>While "dragging" is set the menu does not close for losing the keyboard. Should the desktop never say the drag is over, the menu would then stay for good; so a menu that has been without the keyboard for this long with a drag still marked is taken as left behind and closed. A drag that is really still going is not harmed by the menu closing.</remarks>
     */
    Timer {
        interval: 20000
        running: menu.dragging && menu.wasActive && !menu.active
        onTriggered: {
            menu.dragging = false;
            if (menu.verbose)
                console.info("STARTMENU closed: a drag was never reported as over");
            menu.closeRequested();
        }
    }

    /** <summary>The list of applications, read from the disk as the menu opens.</summary> */
    AppListModel {
        id: apps
    }

    /**
     * <summary>Says the state of a search to a screen reader a moment after the typing stops.</summary>
     * <remarks>Started again at every change to the search text, so a burst of typing is spoken once, with the final count, and a change that leaves the count as it was is still spoken.</remarks>
     */
    Timer {
        id: announceLater
        interval: 400
        onTriggered: menu.announceResults(apps.count)
    }

    /**
     * <summary>Escape, for the whole surface: clears a search if there is one, else closes the menu.</summary>
     * <remarks>A shortcut of the window and not a key handler of one item, so it works whatever has the keyboard and even if nothing in the menu does. The keyboard can therefore never be held here.</remarks>
     */
    Shortcut {
        sequence: "Escape"
        context: Qt.WindowShortcut
        onActivated: {
            if (apps.searching || searchField.text.length > 0) {
                menu.clearSearch();
            } else {
                if (menu.verbose)
                    console.info("STARTMENU closed: Escape");
                menu.closeRequested();
            }
        }
    }

    /** <summary>The desktop's log out service, for the two power buttons.</summary> */
    SessionActions {
        id: session
    }

    /** <summary>The panel itself, in the dock's own dark look, in the corner of the window nearest the dock.</summary> */
    Rectangle {
        id: panel
        x: menu.growsLeft ? menu.width - width : (menu.beside ? 0 : menu.panelOffset)
        y: menu.growsUp ? menu.height - height : (menu.beside ? menu.panelOffset : 0)
        width: menu.panelWidth
        height: menu.panelHeight
        radius: 14
        color: "#f2161a20"
        border.width: 1
        border.color: "#30ffffff"
        Accessible.role: Accessible.Pane
        Accessible.name: qsTr("Applications")

        /**
         * <summary>The owner's own picture behind the menu, when one is set and can be read.</summary>
         * <remarks>Inside the panel's edge line, with the panel's own corners. Read at the window's size, which does not follow the panel, so changing the menu's size never reads the file again.</remarks>
         */
        RoundedImage {
            id: backdrop
            anchors.fill: parent
            anchors.margins: 1
            radius: panel.radius - 1
            source: menu.settings.startMenuBackgroundUrl
            decode: Qt.size(Math.ceil(menu.width * Screen.devicePixelRatio), Math.ceil(menu.height * Screen.devicePixelRatio))
        }
        /** <summary>Dims the picture with the panel's own dark colour, so the white names can be read on any picture.</summary> */
        Rectangle {
            anchors.fill: backdrop
            visible: backdrop.ready
            radius: backdrop.radius
            color: "#99161a20"
        }

        /**
         * <summary>Keys that mean the same wherever the keyboard is: Tab, typing and Backspace.</summary>
         * <remarks>
         * Key presses reach here from the item that has the keyboard when
         * that item has no use for them. Escape is not here: it is a
         * shortcut of the whole window, above. A key pressed with Control,
         * Alt or Meta is left alone.
         * </remarks>
         */
        Keys.onPressed: event => {
            if (event.key === Qt.Key_Tab || event.key === Qt.Key_Backtab) {
                menu.moveStop(event.key === Qt.Key_Tab);
                event.accepted = true;
            } else if (event.key === Qt.Key_Backspace) {
                if (searchField.text.length > 0) {
                    // By whole characters: some are two units long, and half
                    // of one must not be left behind.
                    searchField.text = Array.from(searchField.text).slice(0, -1).join("");
                    appGrid.currentIndex = 0;
                    appGrid.forceActiveFocus();
                }
                event.accepted = true;
            } else if (event.text.length > 0 && event.text.charCodeAt(0) >= 32 && event.text.charCodeAt(0) !== 127
                    && !(event.modifiers & (Qt.ControlModifier | Qt.AltModifier | Qt.MetaModifier))) {
                menu.typeIntoSearch(event.text);
                event.accepted = true;
            }
        }

        /** <summary>Whether the pointer is over the menu.</summary> */
        HoverHandler {
            id: panelHover
        }

        /** <summary>The search box along the top. Typing anywhere in the menu ends up here.</summary> */
        Rectangle {
            id: searchBox
            x: 10
            y: 10
            width: parent.width - 20
            height: 34
            radius: 8
            color: "#26ffffff"
            border.width: searchField.activeFocus ? 2 : 1
            border.color: searchField.activeFocus ? "#ffffff" : "#80ffffff"

            /** <summary>What has been typed. It is handed to the list as the search text; clicking in it lets the text be edited in place.</summary> */
            TextInput {
                id: searchField
                x: 12
                width: parent.width - 24
                anchors.verticalCenter: parent.verticalCenter
                color: "white"
                font.pixelSize: 14
                clip: true
                selectByMouse: true
                selectionColor: "#3daee9"
                Accessible.role: Accessible.EditableText
                Accessible.name: qsTr("Search applications")
                Accessible.searchEdit: true
                /** <summary>Every change is a new search, or the end of one.</summary> */
                onTextChanged: {
                    // The groups are switched off while searching. If they
                    // had the keyboard it must be moved first, or nothing
                    // would have it.
                    if (groupList.activeFocus)
                        appGrid.forceActiveFocus();
                    apps.searchText = text;
                    appGrid.positionViewAtBeginning();
                    appGrid.currentIndex = 0;
                    announceLater.restart();
                }
                /** <summary>Down leaves the box for the results; Enter starts the first of them.</summary> */
                Keys.onPressed: event => {
                    if (event.key === Qt.Key_Down) {
                        appGrid.forceActiveFocus();
                        event.accepted = true;
                    } else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
                        if (appGrid.currentItem)
                            appGrid.currentItem.choose();
                        event.accepted = true;
                    }
                }
            }
            /** <summary>Says what the box is for while it is empty. Left out for a screen reader, which is given the box's name.</summary> */
            Text {
                x: 12
                anchors.verticalCenter: parent.verticalCenter
                visible: searchField.text.length === 0
                text: qsTr("Type to search")
                color: "#b3ffffff"
                font.pixelSize: 14
                Accessible.ignored: true
            }
        }

        /** <summary>The groups on offer, one to a row. Not offered while a search is under way.</summary> */
        ListView {
            id: groupList
            x: 10
            y: searchBox.y + searchBox.height + 8
            width: 190
            height: parent.height - y - footer.height - 10
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            model: apps.groups
            enabled: !apps.searching
            opacity: apps.searching ? 0.35 : 1
            keyNavigationEnabled: true
            highlightFollowsCurrentItem: false
            Accessible.role: Accessible.List
            Accessible.name: qsTr("Groups")

            /** <summary>Moving through the groups by keyboard shows each one's applications as it is reached.</summary> */
            onCurrentIndexChanged: {
                if (activeFocus && currentIndex >= 0 && currentIndex < apps.groups.length && apps.group !== apps.groups[currentIndex]) {
                    apps.group = apps.groups[currentIndex];
                    appGrid.positionViewAtBeginning();
                    appGrid.currentIndex = 0;
                }
            }
            /** <summary>Right and Enter go across to the applications; Home and End go to the first and last group.</summary> */
            Keys.onPressed: event => {
                if (event.key === Qt.Key_Right || event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
                    appGrid.forceActiveFocus();
                    event.accepted = true;
                } else if (event.key === Qt.Key_Home) {
                    currentIndex = 0;
                    event.accepted = true;
                } else if (event.key === Qt.Key_End) {
                    currentIndex = count - 1;
                    event.accepted = true;
                }
            }

            /** <summary>One group: its icon and name, tinted and marked with a bar when it is the one being shown, and outlined when it has the keyboard.</summary> */
            delegate: Rectangle {
                id: groupRow
                /** <summary>The group's name as the model gives it.</summary> */
                required property string modelData
                /** <summary>The row's number in the list.</summary> */
                required property int index
                /** <summary>Whether this is the group being shown.</summary> */
                readonly property bool chosen: apps.group === modelData

                /** <summary>Shows this group's applications, from the top of the list, and makes this the row the keyboard is on.</summary> */
                function choose() {
                    groupList.currentIndex = index;
                    apps.group = modelData;
                    appGrid.positionViewAtBeginning();
                    appGrid.currentIndex = 0;
                }

                width: groupList.width
                height: 38
                radius: 8
                color: chosen ? "#4d3daee9" : groupHover.hovered ? "#22ffffff" : "transparent"
                // Wide enough to tell from the pointer's tint and the chosen bar.
                border.width: activeFocus ? 2 : 0
                border.color: "#ffffff"
                Accessible.role: Accessible.ListItem
                Accessible.name: menu.groupLabel(modelData)
                Accessible.focusable: true
                Accessible.selectable: true
                Accessible.selected: chosen
                /** <summary>A screen reader's "press" does what a click does.</summary> */
                Accessible.onPressAction: choose()

                /** <summary>A bright bar down the chosen group's left side. The tint alone is too faint to tell the chosen group by.</summary> */
                Rectangle {
                    visible: groupRow.chosen
                    x: 3
                    y: 7
                    width: 3
                    height: parent.height - 14
                    radius: 1.5
                    color: "#3daee9"
                }
                /** <summary>The group's icon. Left out for a screen reader, which is given the row's name.</summary> */
                IconItem {
                    x: 11
                    anchors.verticalCenter: parent.verticalCenter
                    width: 22
                    height: 22
                    source: menu.groupIcon(groupRow.modelData)
                    maxSize: 22
                    Accessible.ignored: true
                }
                /** <summary>The group's name, in bold when chosen. Left out for a screen reader, or the name would be spoken twice.</summary> */
                Text {
                    x: 43
                    width: parent.width - 51
                    anchors.verticalCenter: parent.verticalCenter
                    text: menu.groupLabel(groupRow.modelData)
                    color: "white"
                    font.pixelSize: 14
                    font.bold: groupRow.chosen
                    elide: Text.ElideRight
                    Accessible.ignored: true
                }
                /** <summary>Whether the pointer is over this group, for the lighter tint.</summary> */
                HoverHandler {
                    id: groupHover
                }
                /** <summary>A click chooses the group and gives the groups the keyboard.</summary> */
                TapHandler {
                    onTapped: {
                        groupRow.choose();
                        groupList.forceActiveFocus();
                    }
                }
            }
        }

        /** <summary>A thin line between the groups and the applications.</summary> */
        Rectangle {
            x: 206
            y: groupList.y + 2
            width: 1
            height: groupList.height - 4
            color: "#22ffffff"
        }

        /** <summary>The applications of the chosen group, or the matches of a search, as a grid of icons with their names.</summary> */
        GridView {
            id: appGrid
            /** <summary>How many applications fit across.</summary> */
            readonly property int columns: Math.max(1, Math.floor(width / 100))

            x: 214
            y: groupList.y
            width: parent.width - 224
            height: groupList.height
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            cellWidth: Math.floor(width / columns)
            cellHeight: 104
            model: apps
            keyNavigationEnabled: true
            highlightFollowsCurrentItem: false
            Accessible.role: Accessible.List
            Accessible.name: apps.searching ? qsTr("Search results") : menu.groupLabel(apps.group)

            /** <summary>Enter starts the application the keyboard is on; Left from the first column goes across to the groups; Home and End go to the first and last application.</summary> */
            Keys.onPressed: event => {
                if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
                    if (currentItem)
                        currentItem.choose();
                    event.accepted = true;
                } else if (event.key === Qt.Key_Left && currentIndex % columns === 0) {
                    // Without this the first column would wrap to the end of
                    // the row above.
                    if (!apps.searching)
                        groupList.forceActiveFocus();
                    event.accepted = true;
                } else if (event.key === Qt.Key_Right && (currentIndex % columns === columns - 1 || currentIndex === count - 1)) {
                    // And the last column would wrap to the start of the row below.
                    event.accepted = true;
                } else if (event.key === Qt.Key_Home) {
                    currentIndex = 0;
                    event.accepted = true;
                } else if (event.key === Qt.Key_End) {
                    currentIndex = count - 1;
                    event.accepted = true;
                }
            }

            /** <summary>One application: its icon with its name below, cut short after two lines, and outlined when it has the keyboard.</summary> */
            delegate: Item {
                id: appCell
                /** <summary>The row's number in the list.</summary> */
                required property int index
                /** <summary>The application's name.</summary> */
                required property string name
                /** <summary>The application's icon: a theme name or a path.</summary> */
                required property string icon
                /** <summary>The application's launcher file as a "file:" address, which is what a drag of it carries.</summary> */
                required property string url
                /** <summary>The picture of the icon that follows the pointer during a drag. Kept here so that it lasts as long as the drag does.</summary> */
                property var dragPicture: null

                /** <summary>Starts the application and closes the menu. Does nothing once one has been chosen.</summary> */
                function choose() {
                    if (menu.chosen)
                        return;
                    menu.chosen = true;
                    const started = apps.start(index);
                    if (menu.verbose)
                        console.info("STARTMENU chose row=" + index + " started=" + started + " searching=" + apps.searching);
                    menu.closeRequested();
                }

                width: appGrid.cellWidth
                height: appGrid.cellHeight
                Accessible.role: Accessible.Button
                Accessible.name: name
                Accessible.focusable: true
                /** <summary>A screen reader's "press" does what a click does.</summary> */
                Accessible.onPressAction: choose()
                /** <summary>The application the keyboard is on has its full name shown along the foot, as the one under the pointer has.</summary> */
                onActiveFocusChanged: {
                    if (activeFocus)
                        menu.pointedName = name;
                }

                /** <summary>The lighter tint under the pointer, and the outline when this application has the keyboard.</summary> */
                Rectangle {
                    anchors.fill: parent
                    anchors.margins: 3
                    radius: 8
                    color: cellHover.hovered ? "#22ffffff" : "transparent"
                    border.width: appCell.activeFocus ? 2 : 0
                    border.color: "#ffffff"
                }
                /** <summary>The application's icon. Left out for a screen reader, which is given the cell's name.</summary> */
                IconItem {
                    id: cellIcon
                    y: 10
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 48
                    height: 48
                    source: appCell.icon
                    maxSize: 48
                    Accessible.ignored: true
                }
                /** <summary>The application's name, on at most two lines. Left out for a screen reader, or the name would be spoken twice.</summary> */
                Text {
                    x: 6
                    y: 62
                    width: parent.width - 12
                    height: parent.height - 66
                    text: appCell.name
                    color: "white"
                    font.pixelSize: 12
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.Wrap
                    maximumLineCount: 2
                    elide: Text.ElideRight
                    Accessible.ignored: true
                }
                /** <summary>Whether the pointer is over this application; its full name then shows along the foot of the menu.</summary> */
                HoverHandler {
                    id: cellHover
                    onHoveredChanged: {
                        if (hovered)
                            menu.pointedName = appCell.name;
                        else if (menu.pointedName === appCell.name)
                            menu.pointedName = "";
                    }
                }
                /**
                 * <summary>What a drag of this application carries: its launcher file's address, as the desktop's own drag would.</summary>
                 * <remarks>
                 * Never drawn. The desktop runs the drag once the pointer has
                 * moved far enough with the button held, so it can be dropped
                 * on the dock, which pins it, or on anything else that takes a
                 * launcher file. Only ever a copy: nothing is moved.
                 * </remarks>
                 */
                Item {
                    id: dragProxy
                    Drag.dragType: Drag.Automatic
                    Drag.active: cellMouse.drag.active
                    Drag.supportedActions: Qt.CopyAction
                    Drag.proposedAction: Qt.CopyAction
                    // One address and no line ending after it. A carriage
                    // return written here as an escape is not carried into
                    // the compiled QML correctly by Qt 6.10 (found by the
                    // build, 4th December 2026), and one address needs none.
                    Drag.mimeData: ({
                            "text/uri-list": appCell.url
                        })
                    Drag.hotSpot.x: 24
                    Drag.hotSpot.y: 24
                    /** <summary>The drag began: the menu must not close for losing the keyboard while it lasts.</summary> */
                    Drag.onDragStarted: {
                        menu.dragging = true;
                        if (menu.verbose)
                            console.info("STARTMENU drag start row=" + appCell.index);
                    }
                    /** <summary>The drag ended, dropped or not. The menu stays open, unless something else took the keyboard meanwhile.</summary> */
                    Drag.onDragFinished: dropAction => {
                        menu.dragging = false;
                        dragProxy.x = 0;
                        dragProxy.y = 0;
                        if (menu.verbose)
                            console.info("STARTMENU drag end row=" + appCell.index + " taken=" + (dropAction !== Qt.IgnoreAction));
                        afterDrag.restart();
                    }
                }
                /**
                 * <summary>A click starts the application; holding the button and moving drags it out.</summary>
                 * <remarks>The grid may not take the press over to scroll with, or no drag could ever leave it.</remarks>
                 */
                MouseArea {
                    id: cellMouse
                    anchors.fill: parent
                    acceptedButtons: Qt.LeftButton
                    preventStealing: true
                    drag.target: dragProxy
                    /** <summary>Takes a picture of the icon, to follow the pointer if this press turns into a drag. A press here also means no drag is under way any longer, whatever was last heard of one.</summary> */
                    onPressed: {
                        menu.dragging = false;
                        cellIcon.grabToImage(result => {
                            appCell.dragPicture = result;
                            dragProxy.Drag.imageSource = result.url;
                        });
                    }
                    /** <summary>A press and release without a drag starts the application. Not sent when the press turned into a drag, so dragging one out never also starts it.</summary> */
                    onClicked: appCell.choose()
                    /** <summary>Puts the unseen drag item back where it began, for the next press.</summary> */
                    onReleased: {
                        dragProxy.x = 0;
                        dragProxy.y = 0;
                    }
                }
            }

            /** <summary>Says so when a search finds nothing. Left out for a screen reader, which is told the number of results.</summary> */
            Text {
                anchors.centerIn: parent
                visible: apps.searching && apps.count === 0
                text: qsTr("No applications found")
                color: "#b3ffffff"
                font.pixelSize: 14
                Accessible.ignored: true
            }
        }

        /** <summary>The foot of the menu: the full name of the application pointed at or reached by keyboard, and the two power buttons when the desktop offers them.</summary> */
        Item {
            id: footer
            x: 10
            y: parent.height - height - 8
            width: parent.width - 20
            height: 34

            /**
             * <summary>The full name of the application under the pointer or the keyboard.</summary>
             * <remarks>A long name is cut short in the grid; this is where it can be read whole. Left out for a screen reader, which already hears each name in full.</remarks>
             */
            Text {
                x: 6
                width: parent.width - 12 - powerRow.width
                anchors.verticalCenter: parent.verticalCenter
                text: menu.pointedName
                color: "white"
                font.pixelSize: 13
                elide: Text.ElideRight
                Accessible.ignored: true
            }

            /** <summary>Restart and Shut Down. Shown only when the desktop's log out service is there.</summary> */
            Row {
                id: powerRow
                visible: session.available
                width: visible ? implicitWidth : 0
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                spacing: 6

                /** <summary>One power button for each of the two things the desktop can be asked to confirm.</summary> */
                Repeater {
                    id: powerButtons
                    model: [{
                            "action": "restart",
                            "label": qsTr("Restart"),
                            "icon": "system-reboot"
                        }, {
                            "action": "shutDown",
                            "label": qsTr("Shut Down"),
                            "icon": "system-shutdown"
                        }]

                    /**
                     * <summary>A power button: an icon and a word. A click, or Enter while it is outlined, asks the desktop for its own confirmation screen and closes the menu.</summary>
                     * <remarks>It never has the keyboard unless Tab has been pressed to reach it, and it answers to Enter alone; every other key is passed on, so a letter or a space typed here goes to the search and takes the keyboard away.</remarks>
                     */
                    delegate: Rectangle {
                        id: powerButton
                        /** <summary>The action, its label and its icon.</summary> */
                        required property var modelData
                        /** <summary>Which of the two this is.</summary> */
                        required property int index

                        width: powerLabel.implicitWidth + 44
                        height: 30
                        radius: 8
                        color: powerHover.hovered ? "#22ffffff" : "transparent"
                        // The same white outline as any other item with the keyboard.
                        border.width: activeFocus ? 2 : 1
                        border.color: activeFocus ? "#ffffff" : "#30ffffff"
                        Accessible.role: Accessible.Button
                        Accessible.name: modelData.label
                        Accessible.focusable: true
                        /** <summary>Tells the menu which power button has the keyboard, and that none has when it leaves.</summary> */
                        onActiveFocusChanged: {
                            if (activeFocus)
                                menu.powerFocus = index;
                            else if (menu.powerFocus === index)
                                menu.powerFocus = -1;
                        }
                        /** <summary>Enter asks the desktop; Left and Right move between the two buttons. Nothing else is handled here.</summary> */
                        Keys.onPressed: event => {
                            if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
                                menu.askDesktop(modelData.action);
                                event.accepted = true;
                            } else if (event.key === Qt.Key_Left || event.key === Qt.Key_Right) {
                                const other = index + (event.key === Qt.Key_Right ? 1 : -1);
                                if (other >= 0 && other < powerButtons.count)
                                    powerButtons.itemAt(other).forceActiveFocus();
                                event.accepted = true;
                            }
                        }
                        Accessible.description: qsTr("Asks the desktop to show its own confirmation screen.")
                        /** <summary>A screen reader's "press" does what a click does.</summary> */
                        Accessible.onPressAction: menu.askDesktop(modelData.action)

                        /** <summary>The button's icon. Left out for a screen reader, which is given the button's name.</summary> */
                        IconItem {
                            x: 8
                            anchors.verticalCenter: parent.verticalCenter
                            width: 20
                            height: 20
                            source: powerButton.modelData.icon
                            maxSize: 20
                            Accessible.ignored: true
                        }
                        /** <summary>The button's word. Left out for a screen reader, or it would be spoken twice.</summary> */
                        Text {
                            id: powerLabel
                            x: 34
                            anchors.verticalCenter: parent.verticalCenter
                            text: powerButton.modelData.label
                            color: "white"
                            font.pixelSize: 13
                            Accessible.ignored: true
                        }
                        /** <summary>Whether the pointer is over the button, for the lighter tint.</summary> */
                        HoverHandler {
                            id: powerHover
                        }
                        /** <summary>A click asks the desktop for its confirmation screen.</summary> */
                        TapHandler {
                            onTapped: menu.askDesktop(powerButton.modelData.action)
                        }
                    }
                }
            }
        }

        /**
         * <summary>The two edges that face away from the dock, and the corner between them: holding one and moving changes the menu's size.</summary>
         * <remarks>
         * Three thin areas over the panel's own margin, so they cover nothing
         * that can be clicked. Positions are read in the window's own
         * coordinates, which stay still because the window does, and the
         * size follows how far the pointer has moved since the press.
         * </remarks>
         */
        Repeater {
            model: [{
                    "wide": true,
                    "tall": false
                }, {
                    "wide": false,
                    "tall": true
                }, {
                    "wide": true,
                    "tall": true
                }]

            /** <summary>One edge, or the corner.</summary> */
            delegate: MouseArea {
                id: grip
                /** <summary>Which of width and height this one changes.</summary> */
                required property var modelData
                /** <summary>Whether this one changes the width.</summary> */
                readonly property bool wide: modelData.wide
                /** <summary>Whether this one changes the height.</summary> */
                readonly property bool tall: modelData.tall
                /** <summary>Where the pointer was pressed, in the window's coordinates.</summary> */
                property point pressAt: Qt.point(0, 0)
                /** <summary>The panel's width when the press began.</summary> */
                property real startWidth: 0
                /** <summary>The panel's height when the press began.</summary> */
                property real startHeight: 0

                // The corner is 16 pixels square; an edge is 8 deep and stops short of it.
                x: wide ? (menu.growsLeft ? 0 : panel.width - width) : (menu.growsLeft ? 16 : 0)
                y: tall ? (menu.growsUp ? 0 : panel.height - height) : (menu.growsUp ? 16 : 0)
                width: wide ? (tall ? 16 : 8) : panel.width - 16
                height: tall ? (wide ? 16 : 8) : panel.height - 16
                z: 10
                hoverEnabled: true
                preventStealing: true
                cursorShape: wide && tall ? (menu.growsLeft !== menu.growsUp ? Qt.SizeBDiagCursor : Qt.SizeFDiagCursor)
                                          : wide ? Qt.SizeHorCursor : Qt.SizeVerCursor

                /** <summary>Notes where the press was, in the window's coordinates, and the panel's size then; holds the window still.</summary> */
                onPressed: mouse => {
                    pressAt = mapToItem(null, mouse.x, mouse.y);
                    menu.beginResize();
                    startWidth = menu.liveWidth;
                    startHeight = menu.liveHeight;
                }
                /** <summary>Sets the size from how far the pointer has moved since the press, in the window's coordinates and not this area's own, which move with the edge being pulled. Moving away from the dock's corner makes the panel larger.</summary> */
                onPositionChanged: mouse => {
                    if (!pressed)
                        return;
                    const at = mapToItem(null, mouse.x, mouse.y);
                    menu.resizeTo(wide ? startWidth + (menu.growsLeft ? pressAt.x - at.x : at.x - pressAt.x) : NaN,
                                  tall ? startHeight + (menu.growsUp ? pressAt.y - at.y : at.y - pressAt.y) : NaN);
                }
                /** <summary>Let go: the size reached is kept in the settings.</summary> */
                onReleased: menu.endResize(wide, tall)
                /** <summary>The press was taken away without a release: ended as a release is, so the menu is never left holding its window still.</summary> */
                onCanceled: menu.endResize(wide, tall)
            }
        }
    }
}
