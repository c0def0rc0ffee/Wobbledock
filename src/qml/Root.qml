/**
 * <summary>
 * The top of the program's QML: makes one dock window for each dock in use,
 * and takes a window away when its dock goes out of use.
 * </summary>
 * <remarks>
 * PLAN.md section 19.10. It has no surface of its own. The docks come from
 * the settings store; each gets a Main window bound to its own settings. When
 * the list of docks changes, every window is made again, which is rare and
 * is accepted. The properties used for measuring and for pictures are passed
 * to the first dock only.
 *
 * Since 3.3.0 the program has one settings window, owned here, for every
 * dock: it shows whichever dock's settings are asked for. Going to another
 * dock's settings is done inside it, in place, without closing it. Adding a
 * dock and removing one are asked for in it and carried out here (PLAN.md
 * section 19.11), each a moment later, not at once: every dock's window is
 * made again when the list of docks changes, and the request may come from
 * inside a handler that change would cut short. The settings window itself
 * is not one of those windows, so it stays open through the change.
 * </remarks>
 */
import QtQml
import QtQml.Models

QtObject {
    id: root

    /** <summary>The settings store: which docks are in use, and what belongs to the program as a whole.</summary> */
    required property QtObject store
    /** <summary>Hands each window to a screen follower of its own.</summary> */
    required property QtObject surfaces
    /** <summary>The desktop's "animations off" state, shared by every dock.</summary> */
    required property QtObject motion

    /** <summary>When above zero, a pretend pointer sweeps the first dock for this long and the program quits.</summary> */
    property int demoSweepSeconds: 0
    /** <summary>When above zero, the program quits after this many seconds.</summary> */
    property int quitAfterSeconds: 0
    /** <summary>When true, the first dock prints one line of row counts shortly after start.</summary> */
    property bool reportCounts: false
    /** <summary>When true, every dock logs its menu and drag events.</summary> */
    property bool verbose: false
    /** <summary>When true, the first dock opens its menu by itself shortly after start, for a picture.</summary> */
    property bool demoMenu: false
    /** <summary>When true, a pretend pointer rests on the first dock's edge strip for a while, to show autohide in a picture.</summary> */
    property bool demoReveal: false
    /** <summary>When not empty, the first dock's settings window opens at start and saves a picture of itself to this file.</summary> */
    property string demoSettings: ""

    /** <summary>The program's own tray icon, whose menu asks for the settings, a new dock, the docks hidden or shown, and quitting. Null when run without one.</summary> */
    property QtObject tray: null
    /** <summary>The question asked before quitting from a dock's menu. Null when run without one, and a dock's Quit then quits at once.</summary> */
    property QtObject quitPrompt: null
    /** <summary>The updater, which looks for a new version and installs it when asked. Shown in the settings window's About section. Null when run without one.</summary> */
    property QtObject updater: null

    /** <summary>Whether every dock has been hidden from the tray icon. Their windows are taken away until shown again; nothing in the settings changes.</summary> */
    property bool docksHidden: false
    /** <summary>Tells the tray icon, so its menu says Show or Hide.</summary> */
    onDocksHiddenChanged: if (root.tray)
        root.tray.docksHidden = root.docksHidden

    /** <summary>The docks come back when the tray icon goes, since the icon is the only way to show them again.</summary> */
    property Connections trayGoing: Connections {
        target: root.store
        ignoreUnknownSignals: true
        /** <summary>The tray icon was switched on or off.</summary> */
        function onTrayIconChanged() {
            if (!root.store.trayIcon)
                root.docksHidden = false;
        }
    }

    /** <summary>Carries out what the tray icon asks for.</summary> */
    property Connections trayRequests: Connections {
        target: root.tray
        ignoreUnknownSignals: true
        /** <summary>A left click or Settings in the menu: the first dock's settings, or the window brought forward if it is open.</summary> */
        function onSettingsRequested() {
            if (root.settingsShown)
                root.openSettingsFor(root.settingsShown);
            else
                root.showSettingsOf(0);
        }
        /** <summary>Add a dock in the menu. The docks are shown first, so the new one can be seen.</summary> */
        function onAddDockRequested() {
            root.docksHidden = false;
            root.addDock();
        }
        /** <summary>A middle click, or the menu's Hide or Show entry.</summary> */
        function onToggleDocksRequested() {
            root.docksHidden = !root.docksHidden;
        }
    }

    /** <summary>The settings object of the dock whose settings the window is showing, or null while the window is closed.</summary> */
    property QtObject settingsShown: null

    /**
     * <summary>Opens the settings window on a dock's settings, or brings it forward and moves it to that dock if it is already open.</summary>
     * <param name="settings">The dock's settings object.</param>
     */
    function openSettingsFor(settings) {
        // The user may have changed the desktop's animation setting since the
        // dock started; this is the moment it matters.
        root.motion.refresh();
        root.settingsShown = settings;
        const window = settingsWindow.object;
        if (window) {
            window.raise();
            window.requestActivate();
        }
    }

    /**
     * <summary>Shows the settings of the dock at a place in the store's list.</summary>
     * <param name="index">The dock's place, from 0.</param>
     */
    function showSettingsOf(index) {
        const settings = root.store.docks[index];
        if (settings)
            root.openSettingsFor(settings);
    }

    /** <summary>Adds a dock and shows its settings. Does nothing more if the store could not add one.</summary> */
    function addDock() {
        Qt.callLater(() => {
            const added = root.store.addDock();
            if (added)
                root.openSettingsFor(added);
        });
    }

    /**
     * <summary>Takes a dock out of use. If its settings were showing, the window goes to the first dock's.</summary>
     * <param name="settings">The dock's settings object.</param>
     */
    function removeDock(settings) {
        Qt.callLater(() => {
            root.store.removeDock(settings);
            if (root.settingsShown === settings && root.store.docks.indexOf(settings) < 0)
                root.settingsShown = root.store.docks.length > 0 ? root.store.docks[0] : null;
        });
    }

    /**
     * <summary>The one settings window, made only while it is open.</summary>
     * <remarks>Open whenever settingsShown is set. Closing it clears settingsShown a moment later, not at once: the closing handler runs inside the window, which must not be destroyed from within its own closing.</remarks>
     */
    property Instantiator settingsWindow: Instantiator {
        active: root.settingsShown !== null

        delegate: SettingsWindow {
            settings: root.settingsShown
            store: root.store
            updater: root.updater
            animationsOff: root.motion.animationsOff
            /** <summary>Asks the desktop for the keyboard, as bringing an open settings window forward does. Whether it is given is the desktop's to decide.</summary> */
            Component.onCompleted: requestActivate()
            /** <summary>Adds a dock and moves the window to it.</summary> */
            onAddDockRequested: root.addDock()
            /** <summary>Takes the dock showing out of use.</summary> */
            onRemoveDockRequested: root.removeDock(root.settingsShown)
            /** <summary>Moves the window to another dock's settings, in place, a moment later: the request comes from a control that the move makes again.</summary> */
            onOtherDockRequested: index => Qt.callLater(() => root.showSettingsOf(index))
            transientParent: null
            onClosing: Qt.callLater(() => root.settingsShown = null)
        }
    }

    /**
     * <summary>Keeps the settings window on a dock in use.</summary>
     * <remarks>A dock can leave the list without Remove this dock, when the settings file is edited by hand; the window then moves to the first dock, or closes if there is none.</remarks>
     */
    property Connections followDocks: Connections {
        target: root.store
        function onDocksChanged() {
            if (root.settingsShown && root.store.docks.indexOf(root.settingsShown) < 0)
                root.settingsShown = root.store.docks.length > 0 ? root.store.docks[0] : null;
        }
    }

    /**
     * <summary>Opens the first dock's settings at start for the "demo-settings" option.</summary>
     * <remarks>A moment after start, once the docks exist.</remarks>
     */
    property Timer settingsAtStart: Timer {
        interval: 300
        running: root.demoSettings !== ""
        onTriggered: root.showSettingsOf(0)
    }

    /**
     * <summary>Saves a picture of each section of the settings window, for the "demo-settings" option.</summary>
     * <remarks>
     * The first section goes to the file named; each later section to the
     * same name with its number added before the extension, such as
     * "settings-2.png". Each section is shown, then taken a second later, so
     * it has laid itself out.
     * </remarks>
     */
    property Timer settingsPictures: Timer {
        /** <summary>The section to take next, from 0.</summary> */
        property int tab: 0

        // Long enough for the settings window to have laid itself out.
        interval: tab === 0 ? 1800 : 1000
        running: root.demoSettings !== ""
        repeat: true
        onTriggered: {
            const item = settingsWindow.object;
            if (!item) {
                stop();
                return;
            }
            if (tab === 0)
                console.info("SETTINGS window active=" + item.active + " size=" + item.width + "x" + item.height);
            // A section is shown on one tick and taken on the next, so its
            // sliders and the list's marker have settled first.
            if (item.currentTab !== tab) {
                item.currentTab = tab;
                return;
            }
            const shown = tab + 1;
            const file = tab === 0 ? root.demoSettings : root.demoSettings.replace(/(\.[^.\/]*)?$/, "-" + shown + "$1");
            const asked = item.pictureTarget.grabToImage(result => {
                console.info("SETTINGS picture tab=" + shown + " saved=" + result.saveToFile(file));
            });
            if (!asked)
                console.info("SETTINGS picture could not be taken");
            tab += 1;
            if (tab >= item.tabCount)
                stop();
        }
    }

    /** <summary>One window for each dock in use, in the store's order.</summary> */
    property Instantiator docks: Instantiator {
        // None while hidden from the tray icon: their windows go, and come
        // back as they are made after any change to the list.
        model: root.docksHidden ? [] : root.store.docks

        /** <summary>A dock's window, on its own settings. Only the first is given the measuring and picture options.</summary> */
        delegate: Main {
            id: dockWindow

            /** <summary>This dock's settings object, from the store's list.</summary> */
            required property QtObject modelData
            /** <summary>This dock's place in the store's list, from 0.</summary> */
            required property int index

            settings: modelData
            store: root.store
            surfaces: root.surfaces
            motion: root.motion
            quitPrompt: root.quitPrompt
            verbose: root.verbose
            demoSweepSeconds: index === 0 ? root.demoSweepSeconds : 0
            quitAfterSeconds: index === 0 ? root.quitAfterSeconds : 0
            reportCounts: index === 0 && root.reportCounts
            demoMenu: index === 0 && root.demoMenu
            demoReveal: index === 0 && root.demoReveal
            /** <summary>Whether the settings window is on this dock, which holds an autohiding dock in view.</summary> */
            settingsShowing: root.settingsShown === modelData
            dockCount: root.store.docks.length
            /** <summary>This dock's settings asked for from its right click menu.</summary> */
            onSettingsWanted: root.openSettingsFor(modelData)
        }
    }
}
