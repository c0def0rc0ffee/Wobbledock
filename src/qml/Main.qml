/**
 * <summary>
 * One dock's window: a layer shell surface along one edge of the screen,
 * bottom, top, left or right, as that dock's settings say, holding one Dock. Root.qml
 * makes one of these for each dock in use. On X11 (since 3.5.0, PLAN.md
 * section 25.3) it is an ordinary window that DockSurface marks as a dock
 * and places at that edge; "layer shell surface" below means either.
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
 * Since 3.6.1 docks stacked on one edge move as one (PLAN.md section 27):
 * this file tells the settings store what its dock is doing, passes on what
 * the others of its stack are doing, and cuts the nearer showing docks out
 * of its input region.
 * The window takes no keyboard focus. The properties set from the command
 * line (demoSweepSeconds, quitAfterSeconds, reportCounts, verbose, demoMenu,
 * and demoReveal) exist for measuring and testing only. The settings
 * window is Root's since 3.3.0, one for every dock; this file only asks for
 * it. This file owns the menu of applications the start
 * button opens, which is a second layer shell surface of its own, also made
 * only while it is open; that one does take the keyboard, so this one never
 * has to.
 * </remarks>
 */
import QtQuick
import QtQuick.Window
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

    /** <summary>This dock's settings were asked for, from its right click menu. Root, which owns the one settings window, shows them.</summary> */
    signal settingsWanted
    /** <summary>Whether the settings window is open on this dock's settings. An autohiding dock stays showing while it is, so changes can be seen. Set by Root.</summary> */
    property bool settingsShowing: false
    /** <summary>How many docks there are. Set by Root. The dock flashes to say which it is only while there is more than one to tell apart.</summary> */
    property int dockCount: 1

    /** <summary>Settings came to this dock, on opening or on a switch from another dock: it flashes so the person can see which dock it is.</summary> */
    onSettingsShowingChanged: flashIfShowing()

    /**
     * <summary>Flashes the dock when the settings window is on it and there is another dock it could be mistaken for. Waits a moment, so a dock made just now has been laid out first.</summary>
     * <remarks>Asks again when the moment comes: adding a dock remakes every dock window with the settings still on the old dock, then moves them to the new one, and only the new one should flash.</remarks>
     */
    function flashIfShowing() {
        if (settingsShowing && dockCount > 1)
            Qt.callLater(() => {
                if (root.settingsShowing && root.dockCount > 1 && dock)
                    dock.flashMark();
            });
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

    /** <summary>Tells the store the dock's depth, so that the surface is made with its right answer, then hands the window to its screen follower, which shows it. A dock that is added has its settings shown as it is made, which is no change to watch for, so it is checked for the flash here too.</summary> */
    Component.onCompleted: {
        root.reportPlacement();
        root.reportSpan();
        root.reportActivity();
        root.surfaces.attach(root, root.settings);
        root.flashIfShowing();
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
    /** <summary>The question asked before quitting, created in main and shared by every dock. Null when run without one.</summary> */
    property QtObject quitPrompt: null
    /** <summary>When true, menu and drag events are logged with positions. For testing.</summary> */
    property bool verbose: false
    /** <summary>When true, the menu opens by itself on the first icon shortly after start, so it can be checked in a screenshot.</summary> */
    property bool demoMenu: false
    /** <summary>When true, a pretend pointer rests on the edge strip from 4 to 6 seconds after start, to show an autohidden dock coming back. For testing.</summary> */
    property bool demoReveal: false
    /**
     * <summary>The strip along the screen edge where a hidden dock waits for the pointer, in surface coordinates.</summary>
     * <remarks>2 pixels deep and as wide as the dock at rest (PLAN.md section 11.4). It does not move when the dock slides.</remarks>
     */
    readonly property rect edgeStrip: root.toSurface(root.edgeStripLocal)
    /** <summary>The same strip in the dock's own frame, for cutting out what a nearer stacked dock covers before it is turned.</summary> */
    readonly property rect edgeStripLocal: Qt.rect(dock.originX - dock.pad, dock.atTop ? 0 : dock.height - 2, dock.layout.restingWidth + 2 * dock.pad, 2)

    // ------------------------------------------------------------------
    // Stacked docks (PLAN.md section 27): docks that overlap along one edge
    // of one screen move as one. Each tells the settings store what it is
    // doing and hears from it what the others are, and takes the pointer
    // only where no nearer dock of its stack is showing.
    // ------------------------------------------------------------------

    /**
     * <summary>Moves a rectangle between the dock's own frame and the edge frame the store uses, in which y is the distance from the screen edge to the rectangle's side nearest it.</summary>
     * <param name="r">The rectangle, in either frame.</param>
     * <returns>The rectangle in the other frame. The move is its own reverse, so one function serves both ways.</returns>
     * <remarks>Along the edge nothing changes: every surface on one edge of one screen counts from the same place, turned or not.</remarks>
     */
    function edgeFlip(r) {
        return root.store.edgeFlip(r, dock.atTop, dock.height);
    }
    /**
     * <summary>What this dock takes the pointer on while showing, in the edge frame, for the farther docks of its stack to give way to. Empty while hidden.</summary>
     * <remarks>
     * Moved by the slide, so that while it slides in a farther dock gives way
     * only where this one already is and no band is left that neither takes.
     * While a menu or panel is open this dock takes its whole surface, so it
     * asks the same of the stack, or the farther dock would lie over the menu.
     * </remarks>
     */
    readonly property rect stackArea: !dock.shown ? Qt.rect(0, 0, 0, 0)
        : dock.menuOpen ? root.edgeFlip(Qt.rect(0, 0, dock.width, dock.height))
        : root.edgeFlip(Qt.rect(dock.activeRect.x, dock.activeRect.y + dock.slideY, dock.activeRect.width, dock.activeRect.height))
    /** <summary>The areas of the nearer docks of this dock's stack that are showing, in the dock's own frame. Asked again whenever the store says something about the stack changed.</summary> */
    readonly property var stackCovers: root.store.stackRevision >= 0 ? root.store.stackCovers(root.settings).map(r => root.edgeFlip(r)) : []

    /** <summary>Tells the store what this dock is doing. Called on every change of any part of it.</summary> */
    function reportActivity() {
        root.store.setActivity(root.settings, dock.edgeHere, dock.heldHere, root.stackArea);
    }
    /** <summary>Tells the store where this dock lies along its edge.</summary> */
    function reportSpan() {
        root.store.setSpan(root.settings, root.edgeStripLocal.x, root.edgeStripLocal.width);
    }
    onStackAreaChanged: root.reportActivity()
    /** <summary>A window that goes, as all do when the docks are hidden from the tray, leaves nothing behind that could hold its stack open.</summary> */
    Component.onDestruction: root.store.setActivity(root.settings, false, false, Qt.rect(0, 0, 0, 0))
    onEdgeStripLocalChanged: root.reportSpan()
    /** <summary>The dock's own edge touch and hold, passed on.</summary> */
    Connections {
        target: dock
        function onEdgeHereChanged() {
            root.reportActivity();
        }
        function onHeldHereChanged() {
            root.reportActivity();
        }
    }

    /**
     * <summary>Takes the nearer stacked docks' areas out of some rectangles and turns what is left onto the surface.</summary>
     * <param name="rects">Rectangles in the dock's own frame.</param>
     * <returns>The input region's rectangles on the surface. Unchanged but turned for a dock in no stack.</returns>
     */
    function cutForStack(rects) {
        let out = [];
        for (const r of rects) {
            const left = root.stackCovers.length > 0 ? root.store.subtract(r, root.stackCovers) : [r];
            for (const piece of left)
                out.push(root.toSurface(piece));
        }
        return out;
    }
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

    /**
     * <summary>Where the dock sits: the layer shell on Wayland, placed by hand on X11 (PLAN.md section 25.3).</summary>
     * <remarks>The same values the layer shell's own properties carried before 3.5.0.</remarks>
     */
    DockSurface {
        id: surface
        window: root
        role: DockSurface.Dock
        anchors: root.turned ? ((root.settings.edge === "left" ? DockSurface.AnchorLeft : DockSurface.AnchorRight) | DockSurface.AnchorTop
                                | DockSurface.AnchorBottom)
                             : ((dock.atTop ? DockSurface.AnchorTop : DockSurface.AnchorBottom) | DockSurface.AnchorLeft
                                | DockSurface.AnchorRight)
        /** <summary>In front of windows, or behind them for a dock set to stay behind while it is not in use. The autohiding dock is always in front.</summary> */
        layer: root.settings.mode === "behind" && !dock.raised ? DockSurface.LayerBottom : DockSurface.LayerTop
        /** <summary>What the store worked out for this dock: its own reservation, none, or to ignore reservations and sit beside the dock that carries one.</summary> */
        exclusiveZone: root.zone
        keyboard: false
        scope: "wobbledock"
    }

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
        stackHeld: root.store.stackRevision >= 0 && root.store.stackHeld(root.settings)
        stackEdge: root.store.stackRevision >= 0 && root.store.stackOnEdge(root.settings)
        holdMenu: root.demoMenu
        /** <summary>"Quit Wobbledock" in the dock's menu asks first, and then only the question's own Quit button ends the program. Run without a prompt, it quits at once.</summary> */
        onQuitRequested: {
            if (root.quitPrompt)
                root.quitPrompt.ask();
            else
                Qt.quit();
        }
        onSettingsRequested: root.openSettings()
        settingsOpen: root.settingsShowing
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
            dockLayerScreen: surface.screen
            atTop: dock.atTop
            sideEdge: root.turned ? root.settings.edge : ""
            dockLength: root.turned ? root.height : 0
            dockDepth: dock.restingHeight
            // Any answer but "plain" puts this dock inside a reserved strip
            // that the menu is then placed beyond.
            dockReserves: root.zone !== 0
            buttonX: dock.startMenuX
            settings: root.settings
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
     * <summary>Asks for this dock's settings to be shown.</summary>
     * <remarks>Since 3.3.0 the program has one settings window for every dock, which Root owns; this only asks for it.</remarks>
     */
    function openSettings() {
        root.settingsWanted();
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
        // moved by however far it is slid, and on the strip as well. A dock
        // stacked beyond a nearer one that is showing gives way to it, so
        // neither its gap nor its strip takes the nearer dock's pointer.
        rects: dock.menuOpen ? [Qt.rect(0, 0, root.width, root.height)]
             : !dock.shown ? root.cutForStack([root.edgeStripLocal])
             : root.cutForStack([Qt.rect(dock.activeRect.x, dock.activeRect.y + dock.slideY, dock.activeRect.width, dock.activeRect.height), root.edgeStripLocal])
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
