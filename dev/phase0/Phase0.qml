/**
 * <summary>
 * The phase 0 proof surface: a strip on the bottom edge that reports what
 * the task model sees and opens a right click menu.
 * </summary>
 * <remarks>
 * Proves three things from PLAN.md: a surface taller than its exclusive
 * zone, the window list from the KDE task manager module, and a menu opened
 * from a surface that takes no keyboard focus. It prints counts only, never
 * window titles or application names. The task model is configured the way
 * section 5.4 says the real dock will configure it.
 * </remarks>
 */
import QtQuick
import QtQuick.Controls
import QtQuick.Window
import org.kde.layershell as LayerShell
import org.kde.taskmanager as TaskManager

Window {
    id: root

    /** <summary>Height of the visible strip, and the exclusive zone.</summary> */
    readonly property int restingHeight: 56
    /** <summary>Milliseconds since the epoch when the menu last opened, to time how long it stayed up.</summary> */
    property double menuOpenedAt: 0

    width: 420
    height: 140
    color: "transparent"
    visible: true

    LayerShell.Window.anchors: LayerShell.Window.AnchorBottom
    LayerShell.Window.layer: LayerShell.Window.LayerTop
    LayerShell.Window.exclusionZone: root.restingHeight
    LayerShell.Window.keyboardInteractivity: LayerShell.Window.KeyboardInteractivityNone
    LayerShell.Window.scope: "wobbledock-phase0"

    /**
     * <summary>Prints one line of counts from the task model.</summary>
     * <param name="why">Short label saying what triggered the report.</param>
     */
    function report(why) {
        let windows = 0, launchers = 0;
        for (let i = 0; i < rows.count; ++i) {
            const row = rows.objectAt(i);
            if (!row)
                continue;
            if (row.isWindow)
                ++windows;
            if (row.isLauncher)
                ++launchers;
        }
        console.info("PHASE0 report=" + why + " rows=" + tasks.count + " windows=" + windows
                     + " launchers=" + launchers + " launcherListLength=" + tasks.launcherList.length
                     + " surface=" + root.width + "x" + root.height + " screenY=" + root.y);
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
        launcherList: ["applications:org.kde.dolphin.desktop", "applications:org.kde.konsole.desktop"]
    }

    // One invisible object per model row, so roles can be read by name
    // without depending on the module's role enum being exported to QML.
    Instantiator {
        id: rows
        model: tasks
        delegate: QtObject {
            readonly property bool isWindow: model.IsWindow === true
            readonly property bool isLauncher: model.IsLauncher === true
        }
    }

    Rectangle {
        id: strip
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: root.restingHeight
        radius: 14
        color: "#cc20262e"
        border.color: "#663daee9"

        Text {
            anchors.centerIn: parent
            color: "white"
            text: "Wobbledock phase 0   rows: " + tasks.count + "   right click here"
        }

        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.LeftButton | Qt.RightButton
            onClicked: mouse => {
                if (mouse.button === Qt.RightButton) {
                    console.info("PHASE0 rightclick");
                    menu.popup();
                } else {
                    root.report("leftclick");
                }
            }
        }
    }

    Menu {
        id: menu
        popupType: Popup.Window
        onOpened: {
            root.menuOpenedAt = Date.now();
            console.info("PHASE0 menu=opened");
        }
        onClosed: console.info("PHASE0 menu=closed afterMs=" + (Date.now() - root.menuOpenedAt))
        MenuItem {
            text: "Proof item"
            onTriggered: console.info("PHASE0 menu=item-triggered")
        }
        MenuItem {
            text: "Quit"
            onTriggered: {
                console.info("PHASE0 menu=quit-triggered");
                Qt.quit();
            }
        }
    }

    Timer {
        interval: 2500
        running: true
        onTriggered: root.report("startup")
    }

    Timer {
        interval: Math.max(1, autoQuitSeconds) * 1000
        running: autoQuitSeconds > 0
        onTriggered: {
            root.report("autoquit");
            Qt.quit();
        }
    }
}
