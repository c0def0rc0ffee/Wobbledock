/**
 * <summary>
 * Plasma's task manager model, set up the way the dock has always used it.
 * The only file that imports the KDE task manager.
 * </summary>
 * <remarks>
 * PLAN.md sections 5.4 and 25.3. Moved here from TaskSource.qml in 3.5.0,
 * unchanged, so that a build without the task manager module (Linux Mint,
 * X11) never compiles an import it cannot resolve: CMake adds this file only
 * where the module is installed, and TaskSource loads it by address. X11Tasks
 * offers the same calls and roles on X11.
 *
 * The model is configured explicitly and never left on its defaults: grouped
 * by application, in manual order, launchers kept in place when their
 * application starts, and no filtering by desktop or activity. The window
 * list only arrives if KWin has matched this program to its launcher entry
 * (section 5.5); without that the model holds launchers only.
 * </remarks>
 */
import QtQuick
import org.kde.taskmanager as TaskManager

TaskManager.TasksModel {
    id: tasks

    /**
     * <summary>The launcher address of a row, as text.</summary>
     * <param name="row">The row in this model, hidden rows counted.</param>
     * <returns>The LauncherUrlWithoutIcon role's value as text.</returns>
     * <remarks>Here because the role's number is the task manager's own, which only this file may name.</remarks>
     */
    function launcherUrlAt(row) {
        return String(tasks.data(tasks.makeModelIndex(row), TaskManager.AbstractTasksModel.LauncherUrlWithoutIcon));
    }

    groupMode: TaskManager.TasksModel.GroupApplications
    sortMode: TaskManager.TasksModel.SortManual
    separateLaunchers: false
    launchInPlace: true
    filterByVirtualDesktop: false
    filterByActivity: false
    // filterByScreen and screenGeometry are bound by TaskSource, which knows
    // the dock's settings and screen. launcherList is handed over once by
    // TaskSource and is the model's to change after that.
}
