/**
 * <summary>
 * The dock's window: a layer shell surface along the bottom or the top edge
 * of the screen, as the settings say, holding one Dock.
 * </summary>
 * <remarks>
 * The surface spans the screen's width and is tall enough for the largest
 * zoomed icon and for the right click menu, which is drawn inside it. Only
 * the strip's resting height is reserved from other windows, and that only
 * in the "reserve" mode. What takes pointer input (InputMask) is one of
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
    /** <summary>The settings object created in main. Handed down to the dock.</summary> */
    required property QtObject settings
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
    readonly property rect edgeStrip: Qt.rect(dock.originX - dock.pad, dock.atTop ? 0 : root.height - 2, dock.layout.restingWidth + 2 * dock.pad, 2)

    width: Screen.width
    height: Math.ceil(dock.surfaceHeight)
    color: "transparent"
    flags: Qt.FramelessWindowHint
    // Starts hidden on purpose: ScreenFollower picks the screen and then
    // shows the window. Do not set this to true here.
    visible: false

    LayerShell.Window.anchors: (dock.atTop ? LayerShell.Window.AnchorTop : LayerShell.Window.AnchorBottom) | LayerShell.Window.AnchorLeft
        | LayerShell.Window.AnchorRight
    LayerShell.Window.layer: LayerShell.Window.LayerTop
    // Space is reserved from other windows only in the "reserve" mode. Zero
    // means reserve nothing but stay clear of what other panels reserve.
    LayerShell.Window.exclusionZone: root.settings.mode === "reserve" ? Math.round(dock.restingHeight) : 0
    LayerShell.Window.keyboardInteractivity: LayerShell.Window.KeyboardInteractivityNone
    LayerShell.Window.scope: "wobbledock"

    Dock {
        id: dock
        // Found by name from main.cpp for the drag self test.
        objectName: "dock"
        anchors.fill: parent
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

    /** <summary>If the dock's surface moves to another screen, a menu left open would be beside where the dock used to be.</summary> */
    onScreenChanged: root.closeStartMenu()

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
            dockDepth: dock.restingHeight
            dockReserves: root.settings.mode === "reserve"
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
            animationsOff: root.motion.animationsOff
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
             : [Qt.rect(dock.activeRect.x, dock.activeRect.y + dock.slideY, dock.activeRect.width, dock.activeRect.height), root.edgeStrip]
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
