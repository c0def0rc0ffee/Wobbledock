/**
 * <summary>
 * The menu of applications the start button opens: groups on the left, the
 * chosen group's applications on the right. Worked by pointer.
 * </summary>
 * <remarks>
 * PLAN.md section 17.9. A surface of its own, beside the dock, made when the
 * menu opens and destroyed when it closes. It is the only surface of the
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
 * </remarks>
 */
import QtQuick
import QtQuick.Window
import org.kde.layershell as LayerShell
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

    // Beside a side dock the dock's depth comes off the width, not the height.
    width: Math.min(640, Screen.width - 16 - (menu.beside ? Math.ceil(dockDepth) + 8 : 0))
    // Never less than something usable, however short the screen.
    height: Math.max(240, Math.min(480, (menu.beside ? menu.besideLength : Screen.height - Math.ceil(dockDepth)) - 24))
    color: "transparent"
    flags: Qt.FramelessWindowHint
    // Shown from Component.onCompleted, once the screen and the layer shell
    // properties are in place.
    visible: false
    title: qsTr("Applications")
    screen: dockScreen

    /** <summary>Against the dock's edge and the left of the screen, or for a side dock against that side and the top; the margins below then say exactly where.</summary> */
    LayerShell.Window.anchors: menu.beside ? ((menu.sideEdge === "left" ? LayerShell.Window.AnchorLeft : LayerShell.Window.AnchorRight) | LayerShell.Window.AnchorTop)
                                           : ((menu.atTop ? LayerShell.Window.AnchorTop : LayerShell.Window.AnchorBottom) | LayerShell.Window.AnchorLeft)
    /** <summary>Beside a side dock, level with the start button, pulled up where it would leave the screen. Otherwise the gap from a top dock.</summary> */
    LayerShell.Window.margins.top: menu.beside ? Math.round(Math.max(8, Math.min(menu.besideLength - menu.height - 8, menu.buttonX))) : (menu.atTop ? menu.edgeGap : 0)
    LayerShell.Window.margins.bottom: menu.beside || menu.atTop ? 0 : menu.edgeGap
    /** <summary>Lined up with the start button, pulled in where it would leave the screen; or, beside a left dock, the gap from it.</summary> */
    LayerShell.Window.margins.left: menu.beside ? (menu.sideEdge === "left" ? menu.edgeGap : 0) : Math.round(Math.max(8, Math.min(Screen.width - menu.width - 8, menu.buttonX)))
    /** <summary>Beside a right dock, the gap from it.</summary> */
    LayerShell.Window.margins.right: menu.sideEdge === "right" ? menu.edgeGap : 0
    LayerShell.Window.layer: LayerShell.Window.LayerTop
    LayerShell.Window.screen: menu.dockLayerScreen
    /** <summary>Reserves nothing itself, and stays clear of what panels have reserved.</summary> */
    LayerShell.Window.exclusionZone: 0
    /** <summary>Takes the keyboard only when given it, and gives it up when another surface is clicked. Never the "exclusive" mode.</summary> */
    LayerShell.Window.keyboardInteractivity: LayerShell.Window.KeyboardInteractivityOnDemand
    LayerShell.Window.scope: "wobbledock-menu"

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
                + (menu.dockLayerScreen !== null) + " onScreenWidth=" + Screen.width + " left=" + LayerShell.Window.margins.left + " powerRow="
                + session.available);
    }

    /**
     * <summary>Closes the menu when it stops being the active surface, which is how a click elsewhere is noticed.</summary>
     * <remarks>Not before it has been active once: the surface is made, then shown, then given the keyboard, and must not close in between.</remarks>
     */
    onActiveChanged: {
        if (active) {
            wasActive = true;
        } else if (wasActive) {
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

    /** <summary>The panel itself, in the dock's own dark look.</summary> */
    Rectangle {
        id: panel
        anchors.fill: parent
        radius: 14
        color: "#f2161a20"
        border.width: 1
        border.color: "#30ffffff"
        Accessible.role: Accessible.Pane
        Accessible.name: qsTr("Applications")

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
                /** <summary>A click starts the application.</summary> */
                TapHandler {
                    onTapped: appCell.choose()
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
    }
}
