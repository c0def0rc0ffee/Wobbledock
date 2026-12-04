/**
 * <summary>
 * Everything the dock knows about launchers and running windows.
 * </summary>
 * <remarks>
 * Wraps a window list model and offers the dock a small fixed set of
 * things to do with a row, so that if the library ever has to be replaced
 * only this file changes (PLAN.md section 5.4). Since 3.5.0 the model is
 * Plasma's task manager (KdeTasks.qml) where that module is built in and the
 * session is Wayland, and our own X11Tasks on X11 (section 25.3); both offer
 * the same calls and the same role names, and the choice is made once, in
 * Component.onCompleted, before the launcher list is handed over, so there
 * is no moment where the list could be saved from an empty model. Both are
 * set up to behave alike: grouped by application, in manual order, launchers
 * kept in place when their application starts, and no filtering by desktop or
 * activity (KdeTasks.qml and X11Tasks.h say how each does it). Which running
 * applications show is the dock's own choice of three (PLAN.md section 19.9):
 * none, those on the dock's own screen, or all. With KdeTasks the window list
 * only arrives if KWin has matched this program to its launcher entry
 * (section 5.5); without that the model holds launchers only and nothing
 * shows as running. X11Tasks reads the windows itself and needs no such match.
 * Rows are numbered from 0 in the order the dock shows them. When running
 * applications are switched off in the settings, a filter leaves out those
 * that are not pinned; callers still number only the rows they can see, and
 * this file turns those numbers into the window list's own.
 * </remarks>
 */
import QtQuick
import Wobbledock

Item {
    id: source

    /**
     * <summary>The settings object, which owns the pinned launcher list.</summary>
     * <remarks>
     * The list is handed to the task manager once at start. After that every
     * pin, unpin and reorder goes to the task manager first, and whatever
     * list it then reports is written straight back to the settings. An edit
     * to the settings file while the dock runs comes the other way.
     * </remarks>
     */
    required property QtObject settings
    /** <summary>The window list model: KdeTasks or X11Tasks, made in Component.onCompleted. Null only when neither is available.</summary> */
    property QtObject tasks: null
    /** <summary>False until the launcher list has been handed over, so the empty list the model starts with is never saved.</summary> */
    property bool ready: false
    /** <summary>True while pinAt is at work, so its steps are saved once at the end and not one by one.</summary> */
    property bool holding: false

    /** <summary>The model to show: one row per pinned launcher or running application.</summary> */
    readonly property alias model: shownRows
    /** <summary>Number of rows shown. Row numbers everywhere outside this file count these rows.</summary> */
    readonly property int count: shownRows.count

    /**
     * <summary>What a left click does: start it, bring it forward, or tuck it away.</summary>
     * <param name="row">Row number.</param>
     * <param name="isActive">Whether the row's application is at the front right now.</param>
     * <param name="isGroup">Whether the row stands for several windows of one application.</param>
     * <remarks>
     * A launcher with no window is started. A running application is brought
     * to the front, or minimised if it is already there. For a group, the
     * first window is the one brought forward, and minimising applies to the
     * whole group; cycling through a group's windows is in the backlog.
     * </remarks>
     */
    function activate(row, isActive, isGroup) {
        const index = tasks.makeModelIndex(shownRows.sourceRow(row));
        if (isActive) {
            tasks.requestToggleMinimized(index);
        } else if (isGroup) {
            tasks.requestActivate(tasks.makeModelIndex(shownRows.sourceRow(row), 0));
        } else {
            tasks.requestActivate(index);
        }
    }

    /**
     * <summary>Starts another instance of the row's application, whether or not one is running.</summary>
     * <param name="row">Row number.</param>
     */
    function newInstance(row) {
        tasks.requestNewInstance(tasks.makeModelIndex(shownRows.sourceRow(row)));
    }

    /**
     * <summary>Whether an application is pinned.</summary>
     * <param name="launcherUrl">The row's launcher address, from the LauncherUrlWithoutIcon role.</param>
     * <returns>True when the address is in the launcher list.</returns>
     */
    function isPinned(launcherUrl) {
        return tasks.launcherPosition(launcherUrl) !== -1;
    }

    /**
     * <summary>Pins or unpins an application. The settings file follows by itself.</summary>
     * <param name="launcherUrl">The row's launcher address.</param>
     * <param name="pin">True to pin, false to unpin.</param>
     */
    function setPinned(launcherUrl, pin) {
        if (pin)
            tasks.requestAddLauncher(launcherUrl);
        else
            tasks.requestRemoveLauncher(launcherUrl);
    }

    /**
     * <summary>Which row of the window list stands for an application.</summary>
     * <param name="launcherUrl">A launcher address in the "applications:" form.</param>
     * <returns>The row number in the window list itself, hidden rows counted, or -1 when no row has that address.</returns>
     */
    function rowOf(launcherUrl) {
        for (let i = 0; i < tasks.count; ++i) {
            if (tasks.launcherUrlAt(i) === launcherUrl)
                return i;
        }
        return -1;
    }

    /**
     * <summary>Pins an application and puts its icon at a chosen place, for a drop from another program.</summary>
     * <param name="launcherUrl">The launcher address the drop rule produced, in the "applications:" form.</param>
     * <param name="place">Where the icon should go, counted in the rows shown now: 0 is before the first, the row count is after the last.</param>
     * <returns>True when the application's row was found, so it is where it was asked to be; false when it was pinned but could not be placed.</returns>
     * <remarks>
     * An application that is not pinned is pinned first. Its row, new or
     * already there, running or not, is then moved the way a drag to reorder
     * moves one, and the launcher list is made to follow. The settings are
     * written once, at the end, so the file never holds a half done state
     * (PLAN.md section 16.8).
     * </remarks>
     */
    function pinAt(launcherUrl, place) {
        let row = -1;
        // Worked out before anything changes, in the window list's own rows,
        // which may include rows the dock is not showing.
        const sourcePlace = shownRows.sourcePlace(place);
        source.holding = true;
        try {
            if (tasks.launcherPosition(launcherUrl) === -1)
                tasks.requestAddLauncher(launcherUrl);
            row = rowOf(launcherUrl);
            if (row >= 0) {
                // Taking the row out of its old place shifts everything after it.
                const wanted = sourcePlace > row ? sourcePlace - 1 : sourcePlace;
                const target = Math.max(0, Math.min(tasks.count - 1, wanted));
                if (target !== row && tasks.move(row, target))
                    tasks.syncLaunchers();
            }
        } finally {
            // Whatever happened, saving must not stay switched off.
            source.holding = false;
        }
        if (!sameList(tasks.launcherList, source.settings.launchers))
            source.settings.launchers = tasks.launcherList;
        return row >= 0;
    }

    /**
     * <summary>Closes the row's window, or every window of a group.</summary>
     * <param name="row">Row number.</param>
     */
    function close(row) {
        tasks.requestClose(tasks.makeModelIndex(shownRows.sourceRow(row)));
    }

    /**
     * <summary>Moves a row to a new place in the dock, for drag to reorder.</summary>
     * <param name="from">Row number now.</param>
     * <param name="to">Row number wanted.</param>
     * <returns>True when the row moved.</returns>
     * <remarks>Call commitOrder once the drag ends; until then the launcher list is not updated.</remarks>
     */
    function move(from, to) {
        const sourceFrom = shownRows.sourceRow(from);
        const sourceTo = shownRows.sourceRow(to);
        return sourceFrom >= 0 && sourceTo >= 0 && tasks.move(sourceFrom, sourceTo);
    }

    /** <summary>Makes the launcher list follow the order the rows are now in, which also saves it.</summary> */
    function commitOrder() {
        tasks.syncLaunchers();
    }

    /**
     * <summary>Compares two launcher lists entry by entry.</summary>
     * <param name="a">One list.</param>
     * <param name="b">The other.</param>
     * <returns>True when both hold the same addresses in the same order.</returns>
     */
    function sameList(a, b) {
        if (a.length !== b.length)
            return false;
        for (let i = 0; i < a.length; ++i) {
            if (String(a[i]) !== String(b[i]))
                return false;
        }
        return true;
    }

    Component.onCompleted: {
        if (Platform.kdeTasks) {
            // By address, not by type, because the file is only built in
            // where the task manager module is installed.
            const component = Qt.createComponent(Qt.resolvedUrl("KdeTasks.qml"));
            if (component.status === Component.Ready)
                source.tasks = component.createObject(source);
            else
                console.warn("wobbledock: the KDE task manager could not be loaded: " + component.errorString());
        } else {
            source.tasks = Platform.newX11Tasks(source);
        }
        if (!source.tasks) {
            console.warn("wobbledock: no window list is available in this session; the dock shows nothing");
            return;
        }
        // "screen": only the windows on the screen this dock is on. The
        // model is told that screen by its place on the desktop.
        source.tasks.filterByScreen = Qt.binding(() => source.settings.running === "screen");
        source.tasks.screenGeometry = Qt.binding(() => Qt.rect(source.Screen.virtualX, source.Screen.virtualY, source.Screen.width, source.Screen.height));
        source.tasks.launcherList = source.settings.launchers;
        source.ready = true;
    }

    Connections {
        target: tasks
        /** <summary>Saves the launcher list whenever the window list changes it, except before the first hand over and while pinAt is in the middle of its steps.</summary> */
        function onLauncherListChanged() {
            if (source.ready && !source.holding)
                source.settings.launchers = tasks.launcherList;
        }
    }

    Connections {
        target: source.settings
        function onLaunchersChanged() {
            // The settings file was edited while the dock was running.
            if (source.ready && tasks && !source.sameList(tasks.launcherList, source.settings.launchers))
                tasks.launcherList = source.settings.launchers;
        }
    }

    /** <summary>What the dock shows: every row, or pinned applications only when running ones are switched off in the settings (PLAN.md section 16.10).</summary> */
    PinnedFilter {
        id: shownRows
        sourceModel: tasks
        pinnedOnly: source.settings.running === "none"
    }
}
