/**
 * <summary>
 * Everything the dock knows about launchers and running windows. This is
 * the only file that imports the KDE task manager.
 * </summary>
 * <remarks>
 * Wraps the task manager's model and offers the dock a small fixed set of
 * things to do with a row, so that if the library ever has to be replaced
 * only this file changes (PLAN.md section 5.4). The model is configured
 * explicitly and never left on its defaults: grouped by application, in
 * manual order, launchers kept in place when their application starts, and
 * no filtering by desktop, activity or screen. The window list only arrives
 * if KWin has matched this program to its launcher entry (section 5.5);
 * without that the model holds launchers only and nothing shows as running.
 * Rows are numbered from 0 in the order the dock shows them.
 * </remarks>
 */
import QtQuick
import org.kde.taskmanager as TaskManager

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
    /** <summary>False until the launcher list has been handed over, so the empty list the model starts with is never saved.</summary> */
    property bool ready: false

    /** <summary>The model to show: one row per pinned launcher or running application.</summary> */
    readonly property alias model: tasks
    /** <summary>Number of rows.</summary> */
    readonly property int count: tasks.count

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
        const index = tasks.makeModelIndex(row);
        if (isActive) {
            tasks.requestToggleMinimized(index);
        } else if (isGroup) {
            tasks.requestActivate(tasks.makeModelIndex(row, 0));
        } else {
            tasks.requestActivate(index);
        }
    }

    /**
     * <summary>Starts another instance of the row's application, whether or not one is running.</summary>
     * <param name="row">Row number.</param>
     */
    function newInstance(row) {
        tasks.requestNewInstance(tasks.makeModelIndex(row));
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
     * <summary>Closes the row's window, or every window of a group.</summary>
     * <param name="row">Row number.</param>
     */
    function close(row) {
        tasks.requestClose(tasks.makeModelIndex(row));
    }

    /**
     * <summary>Moves a row to a new place in the dock, for drag to reorder.</summary>
     * <param name="from">Row number now.</param>
     * <param name="to">Row number wanted.</param>
     * <returns>True when the row moved.</returns>
     * <remarks>Call commitOrder once the drag ends; until then the launcher list is not updated.</remarks>
     */
    function move(from, to) {
        return tasks.move(from, to);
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
        tasks.launcherList = source.settings.launchers;
        source.ready = true;
    }

    Connections {
        target: tasks
        function onLauncherListChanged() {
            if (source.ready)
                source.settings.launchers = tasks.launcherList;
        }
    }

    Connections {
        target: source.settings
        function onLaunchersChanged() {
            // The settings file was edited while the dock was running.
            if (source.ready && !source.sameList(tasks.launcherList, source.settings.launchers))
                tasks.launcherList = source.settings.launchers;
        }
    }

    TaskManager.TasksModel {
        id: tasks
        groupMode: TaskManager.TasksModel.GroupApplications
        sortMode: TaskManager.TasksModel.SortManual
        separateLaunchers: false
        launchInPlace: true
        filterByVirtualDesktop: false
        filterByActivity: false
        filterByScreen: false
        // launcherList is not bound here. It is handed over once in
        // Component.onCompleted above and is the model's to change after that.
    }
}
