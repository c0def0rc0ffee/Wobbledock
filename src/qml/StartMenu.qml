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
 * application starts it and closes the menu. Escape closes it too. Arrow
 * keys, Enter and search belong to a later phase.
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
    /** <summary>Whether the dock is on the top edge; the menu then hangs below it, else it stands above.</summary> */
    property bool atTop: false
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
    /** <summary>Where the start button's left side is across the screen, in pixels. The menu lines up with it where it fits.</summary> */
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

    width: Math.min(640, Screen.width - 16)
    // Never less than something usable, however short the screen.
    height: Math.max(240, Math.min(480, Screen.height - Math.ceil(dockDepth) - 24))
    color: "transparent"
    flags: Qt.FramelessWindowHint
    // Shown from Component.onCompleted, once the screen and the layer shell
    // properties are in place.
    visible: false
    title: qsTr("Applications")
    screen: dockScreen

    /** <summary>Against the dock's edge and the left of the screen; the margins below then say exactly where.</summary> */
    LayerShell.Window.anchors: (menu.atTop ? LayerShell.Window.AnchorTop : LayerShell.Window.AnchorBottom) | LayerShell.Window.AnchorLeft
    LayerShell.Window.margins.top: menu.atTop ? menu.edgeGap : 0
    LayerShell.Window.margins.bottom: menu.atTop ? 0 : menu.edgeGap
    /** <summary>Lined up with the start button, pulled in where it would leave the screen.</summary> */
    LayerShell.Window.margins.left: Math.round(Math.max(8, Math.min(Screen.width - menu.width - 8, menu.buttonX)))
    LayerShell.Window.layer: LayerShell.Window.LayerTop
    LayerShell.Window.screen: menu.dockLayerScreen
    /** <summary>Reserves nothing itself, and stays clear of what panels have reserved.</summary> */
    LayerShell.Window.exclusionZone: 0
    /** <summary>Takes the keyboard only when given it, and gives it up when another surface is clicked. Never the "exclusive" mode.</summary> */
    LayerShell.Window.keyboardInteractivity: LayerShell.Window.KeyboardInteractivityOnDemand
    LayerShell.Window.scope: "wobbledock-menu"

    /** <summary>Reads the list of applications, then shows the surface and asks for the keyboard.</summary> */
    Component.onCompleted: {
        const began = Date.now();
        apps.reload();
        const took = Date.now() - began;
        visible = true;
        requestActivate();
        if (menu.verbose)
            console.info("STARTMENU open groups=" + apps.groups.length + " applications=" + apps.count + " readMs=" + took + " screenGiven="
                + (menu.dockLayerScreen !== null) + " onScreenWidth=" + Screen.width + " left=" + LayerShell.Window.margins.left);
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

    /** <summary>The panel itself, in the dock's own dark look.</summary> */
    Rectangle {
        id: panel
        anchors.fill: parent
        radius: 14
        color: "#f2161a20"
        border.width: 1
        border.color: "#30ffffff"
        focus: true
        Accessible.role: Accessible.Pane
        Accessible.name: qsTr("Applications")

        /** <summary>Escape closes the menu, wherever the pointer is.</summary> */
        Keys.onEscapePressed: {
            if (menu.verbose)
                console.info("STARTMENU closed: Escape");
            menu.closeRequested();
        }

        /** <summary>Whether the pointer is over the menu.</summary> */
        HoverHandler {
            id: panelHover
        }

        /** <summary>The groups on offer, one to a row. A click chooses one.</summary> */
        ListView {
            id: groupList
            x: 10
            y: 10
            width: 190
            height: parent.height - 20
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            model: apps.groups
            Accessible.role: Accessible.List
            Accessible.name: qsTr("Groups")

            /** <summary>One group: its icon and name, tinted and marked with a bar when it is the one being shown.</summary> */
            delegate: Rectangle {
                id: groupRow
                /** <summary>The group's name as the model gives it.</summary> */
                required property string modelData
                /** <summary>Whether this is the group being shown.</summary> */
                readonly property bool chosen: apps.group === modelData

                /** <summary>Shows this group's applications, from the top of the list.</summary> */
                function choose() {
                    apps.group = modelData;
                    appGrid.positionViewAtBeginning();
                }

                width: groupList.width
                height: 38
                radius: 8
                color: chosen ? "#4d3daee9" : groupHover.hovered ? "#22ffffff" : "transparent"
                Accessible.role: Accessible.ListItem
                Accessible.name: menu.groupLabel(modelData)
                Accessible.selectable: true
                Accessible.selected: chosen
                /** <summary>A screen reader's "press" does what a click does.</summary> */
                Accessible.onPressAction: choose()

                /** <summary>A bright bar down the chosen group's left side. The tint alone is too faint to tell the chosen group by.</summary> */
                Rectangle {
                    visible: groupRow.chosen
                    x: 2
                    y: 7
                    width: 3
                    height: parent.height - 14
                    radius: 1.5
                    color: "#3daee9"
                }
                /** <summary>The group's icon. Left out for a screen reader, which is given the row's name.</summary> */
                IconItem {
                    x: 10
                    anchors.verticalCenter: parent.verticalCenter
                    width: 22
                    height: 22
                    source: menu.groupIcon(groupRow.modelData)
                    maxSize: 22
                    Accessible.ignored: true
                }
                /** <summary>The group's name, in bold when chosen. Left out for a screen reader, or the name would be spoken twice.</summary> */
                Text {
                    x: 42
                    width: parent.width - 50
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
                /** <summary>A click chooses the group.</summary> */
                TapHandler {
                    onTapped: groupRow.choose()
                }
            }
        }

        /** <summary>A thin line between the groups and the applications.</summary> */
        Rectangle {
            x: 206
            y: 12
            width: 1
            height: parent.height - 24
            color: "#22ffffff"
        }

        /** <summary>The chosen group's applications, as a grid of icons with their names. A click starts one and closes the menu.</summary> */
        GridView {
            id: appGrid
            x: 214
            y: 10
            width: parent.width - 224
            height: parent.height - 20 - nameLine.height
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            cellWidth: Math.floor(width / Math.max(1, Math.floor(width / 100)))
            cellHeight: 104
            model: apps
            Accessible.role: Accessible.List
            Accessible.name: menu.groupLabel(apps.group)

            /** <summary>One application: its icon with its name below, cut short after two lines.</summary> */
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
                        console.info("STARTMENU chose row=" + index + " started=" + started);
                    menu.closeRequested();
                }

                width: appGrid.cellWidth
                height: appGrid.cellHeight
                Accessible.role: Accessible.Button
                Accessible.name: name
                /** <summary>A screen reader's "press" does what a click does.</summary> */
                Accessible.onPressAction: choose()

                /** <summary>The lighter tint under the pointer.</summary> */
                Rectangle {
                    anchors.fill: parent
                    anchors.margins: 3
                    radius: 8
                    color: cellHover.hovered ? "#22ffffff" : "transparent"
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
        }

        /**
         * <summary>The full name of the application under the pointer, along the foot of the menu.</summary>
         * <remarks>A long name is cut short in the grid; this is where it can be read whole. Left out for a screen reader, which already hears each name in full.</remarks>
         */
        Text {
            id: nameLine
            x: appGrid.x + 6
            y: parent.height - height - 8
            width: appGrid.width - 12
            height: 22
            text: menu.pointedName
            color: "white"
            font.pixelSize: 13
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
            Accessible.ignored: true
        }
    }
}
