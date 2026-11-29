/**
 * <summary>
 * One dock's window: a layer shell surface along one edge of the screen,
 * bottom, top, left or right, as that dock's settings say, holding one Dock. Root.qml
 * makes one of these for each dock in use.
 * </summary>
 * <remarks>
 * The surface spans the screen along its edge and is deep enough for the
 * largest zoomed icon and for the right click menu, which is drawn inside
 * it. On the left and right edges the dock is drawn turned a quarter turn
 * clockwise: the Dock goes on believing it is a bottom or a top dock, as
 * wide as the surface is tall, and this file turns it, and turns the
 * rectangles it hands to the desktop the same way (PLAN.md sections 22.2
 * and 22.11). On the bottom and top edges nothing is turned. Only
 * the strip's resting height is reserved from other windows, and that only
 * in the "reserve" mode. When several docks share an edge, the settings
 * store says which of them carries the reservation and tells the rest to
 * ignore reserved space, so that they sit side by side (PLAN.md section
 * 19.9); this window tells the store where it really is and how deep its
 * dock reaches, and is told its answer back. What takes pointer input (InputMask) is one of
 * three things: the whole surface while the menu is open; only a strip 2
 * pixels deep along the screen edge while an autohiding dock is hidden;
 * and otherwise the dock's own rectangle, moved with the dock as it slides,
 * together with that strip. The strip is how a hidden dock is brought back
 * and it belongs to this file because it does not slide with the dock.
 * The window takes no keyboard focus. The properties set from the command
 * line (demoSweepSeconds, quitAfterSeconds, reportCounts, verbose, demoMenu,
 * demoReveal and demoSettings) exist for measuring and testing only. This
 * file also owns the settings window, which is a separate ordinary window
 * created only while it is open, and the menu of applications the start
 * button opens, which is a second layer shell surface of its own, also made
 * only while it is open; that one does take the keyboard, so this one never
 * has to.
 * </remarks>
 */
import QtQuick
import QtQuick.Window
import org.kde.layershell as LayerShell
import Wobbledock

Window {
    id: root

    /** <summary>When above zero, a pretend pointer sweeps the dock for this long and the program quits.</summary> */
    property int demoSweepSeconds: 0
    /** <summary>When above zero, the program quits after this many seconds.</summary> */
    property int quitAfterSeconds: 0
    /** <summary>When true, prints one line of row counts shortly after start. For measuring.</summary> */
    property bool reportCounts: false
    /** <summary>This dock's settings object, from the settings store. Handed down to the dock.</summary> */
    required property QtObject settings
    /** <summary>The settings store, which works out what each dock's surface is told about reserved space.</summary> */
    required property QtObject store
    /** <summary>Hands this window to a screen follower of its own.</summary> */
    required property QtObject surfaces

    /** <summary>"Add a dock" was chosen in this dock's settings window. Root, which makes the docks' windows, adds one.</summary> */
    signal addDockRequested
    /** <summary>"Remove this dock" was chosen in this dock's settings window. Root takes this dock out of use.</summary> */
    signal removeDockRequested
    /**
     * <summary>Another dock was chosen in this dock's settings window. Root shows that dock's settings in place of these.</summary>
     * <param name="index">The chosen dock's place in the store's list, from 0.</param>
     */
    signal otherDockRequested(int index)

    /** <summary>Closes this dock's settings window, if it is open.</summary> */
    function closeSettings() {
        settingsLoader.active = false;
    }
    /**
     * <summary>What this surface is told about reserved space: above 0 to reserve that many pixels, 0 for a plain surface, -1 to ignore every reservation.</summary>
     * <remarks>Asked of the store, again whenever the store says some dock's answer has changed. With one dock it is what it always was: the dock's resting height in the "reserve" mode and 0 otherwise.</remarks>
     */
    property int zone: 0

    /**
     * <summary>Tells the store how deep this dock reaches and, once the surface is showing, which screen it is really on; then takes the store's answer.</summary>
     * <remarks>A window that has not yet been put on its screen reports whatever screen it was made on, which may be another dock's. Until it is showing, only the depth is given and the screen its settings name stands in.</remarks>
     */
    function reportPlacement() {
        if (root.visible)
            root.store.setPlacement(root.settings, Screen.name, Math.round(dock.restingHeight));
        else
            root.store.setDepth(root.settings, Math.round(dock.restingHeight));
        root.zone = root.store.zoneFor(root.settings);
    }

    /** <summary>Tells the store the dock's depth, so that the surface is made with its right answer, then hands the window to its screen follower, which shows it.</summary> */
    Component.onCompleted: {
        root.reportPlacement();
        root.surfaces.attach(root, root.settings);
    }
    /** <summary>Shown, and so on its screen: the store is told which.</summary> */
    onVisibleChanged: {
        if (visible)
            root.reportPlacement();
    }
    /** <summary>Tells the store again when this dock's screen setting changes, even if the surface did not have to move.</summary> */
    Connections {
        target: root.settings
        /** <summary>The dock was set to another screen, or to the desktop's first.</summary> */
        function onScreenChanged() {
            root.reportPlacement();
        }
    }
    /** <summary>Takes the store's answer again whenever any dock's answer may have changed.</summary> */
    Connections {
        target: root.store
        /** <summary>Some dock moved, changed how it sits with windows, came or went.</summary> */
        function onZonesChanged() {
            root.zone = root.store.zoneFor(root.settings);
        }
    }
    /** <summary>Tells the store when the dock's depth changes, as it does with the icon size.</summary> */
    Connections {
        target: dock
        /** <summary>The dock's resting height changed.</summary> */
        function onRestingHeightChanged() {
            root.reportPlacement();
        }
    }
    /** <summary>The desktop's "animations off" state, created in main. Read again each time the settings window opens.</summary> */
    required property QtObject motion
    /** <summary>When true, menu and drag events are logged with positions. For testing.</summary> */
    property bool verbose: false
    /** <summary>When true, the menu opens by itself on the first icon shortly after start, so it can be checked in a screenshot.</summary> */
    property bool demoMenu: false
    /**
     * <summary>When not empty, the settings window opens at start and saves a picture of itself to this file. For testing.</summary>
     * <remarks>The window draws the picture itself, so nothing else on the desktop is captured.</remarks>
     */
    property string demoSettings: ""
    /** <summary>When true, a pretend pointer rests on the edge strip from 4 to 6 seconds after start, to show an autohidden dock coming back. For testing.</summary> */
    property bool demoReveal: false
    /**
     * <summary>The strip along the screen edge where a hidden dock waits for the pointer, in surface coordinates.</summary>
     * <remarks>2 pixels deep and as wide as the dock at rest (PLAN.md section 11.4). It does not move when the dock slides.</remarks>
     */
    readonly property rect edgeStrip: root.toSurface(Qt.rect(dock.originX - dock.pad, dock.atTop ? 0 : dock.height - 2, dock.layout.restingWidth + 2 * dock.pad, 2))
    /** <summary>Whether the dock is on the left or the right edge and so drawn turned a quarter turn.</summary> */
    readonly property bool turned: dock.turned

    /**
     * <summary>Turns a rectangle from the dock's own frame to this surface's.</summary>
     * <param name="r">A rectangle as the dock sees it, before any hiding slide.</param>
     * <returns>The same rectangle on the surface. Unchanged for a dock that is not turned.</returns>
     * <remarks>Qt does the turning, through the item that holds the dock, which does not slide with it. The surface's size is read here so that a binding which calls this is worked out again when the surface changes size.</remarks>
     */
    function toSurface(r) {
        if (!root.turned)
            return r;
        const along = root.height + root.width;
        return along > 0 ? turner.mapToItem(root.contentItem, r.x, r.y, r.width, r.height) : r;
    }

    // Along the edge, the screen's length; across it, the dock's depth.
    width: root.turned ? Math.ceil(dock.surfaceHeight) : Screen.width
    height: root.turned ? Screen.height : Math.ceil(dock.surfaceHeight)
    color: "transparent"
    flags: Qt.FramelessWindowHint
    // Starts hidden on purpose: ScreenFollower picks the screen and then
    // shows the window. Do not set this to true here.
    visible: false

    LayerShell.Window.anchors: root.turned ? ((root.settings.edge === "left" ? LayerShell.Window.AnchorLeft : LayerShell.Window.AnchorRight) | LayerShell.Window.AnchorTop
                                              | LayerShell.Window.AnchorBottom)
                                           : ((dock.atTop ? LayerShell.Window.AnchorTop : LayerShell.Window.AnchorBottom) | LayerShell.Window.AnchorLeft
                                              | LayerShell.Window.AnchorRight)
    LayerShell.Window.layer: LayerShell.Window.LayerTop
    /** <summary>What the store worked out for this dock: its own reservation, none, or to ignore reservations and sit beside the dock that carries one.</summary> */
    LayerShell.Window.exclusionZone: root.zone
    LayerShell.Window.keyboardInteractivity: LayerShell.Window.KeyboardInteractivityNone
    LayerShell.Window.scope: "wobbledock"

    /**
     * <summary>Holds the dock, and turns it a quarter turn clockwise for a side edge.</summary>
     * <remarks>
     * As long as the surface and as deep, in the dock's own frame. Turned
     * about its top left corner and then moved across by the surface's
     * width, the bottom of the frame lands on the surface's left side and
     * its top on the right, with the frame's left end at the top. For the
     * bottom and top edges it is simply the size of the surface, turned by
     * nought degrees and moved by nought. It does not slide when the dock hides, which is why the
     * rectangles handed to the desktop are turned through this item.
     * </remarks>
     */
    Item {
        id: turner
        width: root.turned ? root.height : root.width
        height: root.turned ? root.width : root.height
        // The quarter turn, and the move that brings the turned frame back
        // onto the surface. For the bottom and top edges both are nought,
        // which changes nothing.
        transform: [
            Rotation {
                origin.x: 0
                origin.y: 0
                angle: root.turned ? 90 : 0
            },
            Translate {
                x: root.turned ? root.width : 0
            }
        ]
    }

    Dock {
        id: dock
        // Found by name from main.cpp for the drag self test.
        objectName: "dock"
        parent: turner
        anchors.fill: parent
        // For a turned dock the menu and the clock's panel belong to the
        // surface itself, which is never turned. Otherwise to the dock, as
        // they always did.
        popupHost: root.turned ? root.contentItem : dock
        settings: root.settings
        animationsOff: root.motion.animationsOff
        verbose: root.verbose
        pointerOnEdge: edgeHover.hovered
        holdMenu: root.demoMenu
        onQuitRequested: Qt.quit()
        onSettingsRequested: root.openSettings()
        settingsOpen: settingsLoader.active
        /** <summary>A click on the start button opens the menu of applications, or closes it.</summary> */
        onStartRequested: root.toggleStartMenu()
        /** <summary>The dock is held showing only while the menu really exists, not merely while it has been asked for.</summary> */
        startMenuOpen: startMenuLoader.status === Loader.Ready
    }

    /** <summary>The surface has been put on another screen: the store is told where it now is, and a menu left open, which would be beside where the dock used to be, is closed.</summary> */
    onScreenChanged: {
        root.reportPlacement();
        root.closeStartMenu();
    }

    /** <summary>When the menu of applications last began to close, in milliseconds since the epoch.</summary> */
    property double startMenuClosedAt: 0
    /** <summary>True from the moment the menu of applications is told to close until it is gone.</summary> */
    property bool startMenuClosing: false

    /**
     * <summary>Opens the menu of applications, or closes it if it is open.</summary>
     * <remarks>
     * A click on the start button while the menu is open can reach here just
     * after the menu has closed itself for no longer being the active
     * surface. Without the short wait that same click would open it again.
     * </remarks>
     */
    function toggleStartMenu() {
        if (startMenuLoader.active) {
            closeStartMenu();
            return;
        }
        if (Date.now() - startMenuClosedAt < 400)
            return;
        startMenuLoader.active = true;
    }

    /**
     * <summary>Closes the menu of applications.</summary>
     * <remarks>Unloaded a moment later, not now: the request usually comes from inside the menu, which must not be destroyed from within its own handler.</remarks>
     */
    function closeStartMenu() {
        if (!startMenuLoader.active || startMenuClosing)
            return;
        startMenuClosing = true;
        startMenuClosedAt = Date.now();
        Qt.callLater(() => {
            startMenuLoader.active = false;
            root.startMenuClosing = false;
        });
    }

    /** <summary>The menu of applications: a surface of its own, made only while it is open (PLAN.md section 17.9).</summary> */
    Loader {
        id: startMenuLoader
        active: false
        /** <summary>A menu that could not be made is given up at once, so that nothing waits on it.</summary> */
        onStatusChanged: {
            if (status === Loader.Error)
                active = false;
        }
        /**
         * <summary>The menu, placed beside the dock on the dock's screen.</summary>
         * <remarks>
         * It is given no parent window: a window declared inside another is
         * made its child by default, and the dock is a layer shell surface
         * and cannot have one. The screen is given twice, as the window
         * reports it and as the layer shell library records it on the dock's
         * own surface, where the screen follower put it.
         * </remarks>
         */
        sourceComponent: StartMenu {
            transientParent: null
            dockScreen: root.screen
            dockLayerScreen: root.LayerShell.Window.screen
            atTop: dock.atTop
            sideEdge: root.turned ? root.settings.edge : ""
            dockLength: root.turned ? root.height : 0
            dockDepth: dock.restingHeight
            // Any answer but "plain" puts this dock inside a reserved strip
            // that the menu is then placed beyond.
            dockReserves: root.zone !== 0
            buttonX: dock.startMenuX
            verbose: root.verbose
            /** <summary>The menu asked to close: chosen, clicked away from, or Escape.</summary> */
            onCloseRequested: root.closeStartMenu()
        }
    }

    /**
     * <summary>Closes the menu of applications when a setting changes that moves or removes what it is lined up with.</summary>
     * <remarks>The dock's surface is made again, somewhere else, for a change of edge or screen; and with the start button switched off there is nothing for the menu to belong to.</remarks>
     */
    Connections {
        target: root.settings
        /** <summary>The dock moved to the other edge.</summary> */
        function onEdgeChanged() {
            root.closeStartMenu();
        }
        /** <summary>The dock was put on another screen.</summary> */
        function onScreenChanged() {
            root.closeStartMenu();
        }
        /** <summary>The start button was switched on or off.</summary> */
        function onShowStartButtonChanged() {
            root.closeStartMenu();
        }
    }

    Item {
        // Invisible. Only here to know when the pointer is on the edge strip.
        x: root.edgeStrip.x
        y: root.edgeStrip.y
        width: root.edgeStrip.width
        height: root.edgeStrip.height

        HoverHandler {
            id: edgeHover
        }
    }

    Timer {
        interval: 4000
        running: root.demoReveal
        onTriggered: dock.demoEdge = true
    }

    Timer {
        interval: 6000
        running: root.demoReveal
        onTriggered: dock.demoEdge = false
    }

    Timer {
        interval: 1500
        running: root.demoMenu
        onTriggered: dock.openMenuAt(dock.rowCentre(0).x, dock.rowCentre(0).y)
    }

    /**
     * <summary>Opens the settings window, or brings it forward if it is already open.</summary>
     * <remarks>There is never more than one.</remarks>
     */
    function openSettings() {
        // The user may have changed the desktop's animation setting since the
        // dock started; this is the moment it matters.
        root.motion.refresh();
        if (settingsLoader.item) {
            settingsLoader.item.raise();
            settingsLoader.item.requestActivate();
        } else {
            settingsLoader.active = true;
        }
    }

    Loader {
        id: settingsLoader
        // Created only while open, so a closed settings window costs nothing.
        active: root.demoSettings !== ""
        sourceComponent: SettingsWindow {
            settings: root.settings
            store: root.store
            animationsOff: root.motion.animationsOff
            /** <summary>Asks the desktop for the keyboard, as bringing an open settings window forward does. Whether it is given is the desktop's to decide.</summary> */
            Component.onCompleted: requestActivate()
            /** <summary>Passed up to Root, which owns the docks.</summary> */
            onAddDockRequested: root.addDockRequested()
            /** <summary>Passed up to Root, which owns the docks.</summary> */
            onRemoveDockRequested: root.removeDockRequested()
            /** <summary>Passed up to Root, which owns the docks.</summary> */
            onOtherDockRequested: index => root.otherDockRequested(index)
            // A window declared inside another is made its child by default.
            // The dock is a layer shell surface and cannot have one.
            transientParent: null
            // Unloaded a moment later, not now: this handler is running
            // inside the window, which must not be destroyed from within
            // its own closing.
            onClosing: Qt.callLater(() => settingsLoader.active = false)
        }
    }

    Timer {
        // Long enough for the settings window to have laid itself out.
        interval: 1800
        running: root.demoSettings !== ""
        onTriggered: {
            const item = settingsLoader.item;
            if (!item)
                return;
            console.info("SETTINGS window active=" + item.active + " size=" + item.width + "x" + item.height);
            const asked = item.pictureTarget.grabToImage(result => {
                console.info("SETTINGS picture saved=" + result.saveToFile(root.demoSettings));
            });
            if (!asked)
                console.info("SETTINGS picture could not be taken");
        }
    }

    Timer {
        // Long enough for the window list to have arrived from the compositor.
        interval: 2500
        running: root.reportCounts
        onTriggered: console.info("TASKS " + dock.describeCounts())
    }

    InputMask {
        window: root
        // While the menu is up the whole surface takes input, so the menu
        // itself can be clicked and a press beside it closes it.
        //
        // A hidden dock takes the pointer only on the thin strip at the
        // screen edge, so the rest of that edge still belongs to whatever
        // window is there. A showing dock takes it on its own rectangle,
        // moved by however far it is slid, and on the strip as well.
        rects: dock.menuOpen ? [Qt.rect(0, 0, root.width, root.height)]
             : !dock.shown ? [root.edgeStrip]
             : [root.toSurface(Qt.rect(dock.activeRect.x, dock.activeRect.y + dock.slideY, dock.activeRect.width, dock.activeRect.height)), root.edgeStrip]
    }

    SequentialAnimation {
        running: root.demoSweepSeconds > 0
        loops: Animation.Infinite
        NumberAnimation {
            target: dock
            property: "demoPointer"
            from: -60
            to: dock.layout.restingWidth + 60
            duration: 1800
        }
        NumberAnimation {
            target: dock
            property: "demoPointer"
            from: dock.layout.restingWidth + 60
            to: -60
            duration: 1800
        }
    }

    Timer {
        interval: Math.max(root.demoSweepSeconds, root.quitAfterSeconds, 1) * 1000
        running: root.demoSweepSeconds > 0 || root.quitAfterSeconds > 0
        onTriggered: Qt.quit()
    }
}
