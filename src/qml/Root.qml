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
 * Adding a dock, removing one, and going from one dock's settings to
 * another's are asked for in a dock's settings window and carried out here
 * (PLAN.md section 19.11). Each is done a moment later, not at once: the
 * request comes from inside a window that the change destroys.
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

    /**
     * <summary>Shows the settings window of the dock at a place in the store's list.</summary>
     * <param name="index">The dock's place, from 0.</param>
     */
    function showSettingsOf(index) {
        const window = docks.objectAt(index);
        if (window)
            window.openSettings();
    }

    /** <summary>Adds a dock and shows its settings. Does nothing more if the store could not add one.</summary> */
    function addDock() {
        Qt.callLater(() => {
            const added = root.store.addDock();
            if (!added)
                return;
            // The windows have all been made again by now; the new dock's
            // settings are shown once that has settled.
            Qt.callLater(() => root.showSettingsOf(root.store.docks.indexOf(added)));
        });
    }

    /**
     * <summary>Takes a dock out of use. Its window and its settings window go with it.</summary>
     * <param name="settings">The dock's settings object.</param>
     */
    function removeDock(settings) {
        Qt.callLater(() => root.store.removeDock(settings));
    }

    /**
     * <summary>Goes from one dock's settings window to another's.</summary>
     * <param name="from">The window of the dock whose settings are showing.</param>
     * <param name="index">The place in the store's list of the dock to show instead.</param>
     */
    function switchSettings(from, index) {
        Qt.callLater(() => {
            // The windows may have been made again in between.
            if (from)
                from.closeSettings();
            root.showSettingsOf(index);
        });
    }

    /** <summary>One window for each dock in use, in the store's order.</summary> */
    property Instantiator docks: Instantiator {
        model: root.store.docks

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
            verbose: root.verbose
            demoSweepSeconds: index === 0 ? root.demoSweepSeconds : 0
            quitAfterSeconds: index === 0 ? root.quitAfterSeconds : 0
            reportCounts: index === 0 && root.reportCounts
            demoMenu: index === 0 && root.demoMenu
            demoReveal: index === 0 && root.demoReveal
            demoSettings: index === 0 ? root.demoSettings : ""
            /** <summary>"Add a dock" in this dock's settings window.</summary> */
            onAddDockRequested: root.addDock()
            /** <summary>"Remove this dock" in this dock's settings window.</summary> */
            onRemoveDockRequested: root.removeDock(modelData)
            /** <summary>Another dock chosen in this dock's settings window.</summary> */
            onOtherDockRequested: other => root.switchSettings(dockWindow, other)
        }
    }
}
