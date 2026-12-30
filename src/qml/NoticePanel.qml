/**
 * <summary>The panel a click on the notifications bell opens: the notifications that have arrived, a do not disturb switch and a way to clear them.</summary>
 * <remarks>
 * Drawn inside the dock's own surface, as the clock's panel is. It shows
 * what NoticeModel holds, newest first: only what arrived while the dock
 * was running, not Plasma's own history. Opening it counts everything as
 * looked at. Choosing a notification whose program is still waiting for an
 * answer takes its default action, which usually brings that program
 * forward, and closes the panel. Where it sits is set from outside.
 * </remarks>
 */
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Wobbledock

InScenePopup {
    id: panel

    /** <summary>The notifications.</summary> */
    required property NoticeModel notices
    /** <summary>The tallest the panel may be before its list scrolls.</summary> */
    property real maxHeight: 360

    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    padding: 10
    width: 320

    /** <summary>Everything showing has now been seen.</summary> */
    onOpened: notices.markRead()

    contentItem: ColumnLayout {
        spacing: 6
        Accessible.role: Accessible.Pane
        Accessible.name: qsTr("Notifications")

        RowLayout {
            Layout.fillWidth: true

            Label {
                text: qsTr("Notifications")
                font.bold: true
                Layout.fillWidth: true
            }
            // Forgets every notification the dock holds.
            Button {
                text: qsTr("Clear")
                flat: true
                enabled: panel.notices.count > 0
                onClicked: panel.notices.clear()
            }
        }
        // Do not disturb, held by the dock.
        Switch {
            text: qsTr("Do not disturb")
            checked: panel.notices.quietByDock
            Accessible.description: Platform.cinnamon ? qsTr("Holds new notifications back until switched off, here or in Cinnamon. It stays as you leave it when the dock stops.")
                                                       : qsTr("Holds new notifications back until switched off, or until the dock stops.")
            /** <summary>Switches the dock's do not disturb.</summary> */
            onToggled: panel.notices.quietByDock = checked
        }
        // Said when do not disturb is on, but not by the dock.
        Label {
            visible: panel.notices.quiet && !panel.notices.quietByDock
            text: qsTr("Do not disturb is on, switched on somewhere else.")
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }
        // Said when there is nothing to show.
        Label {
            visible: panel.notices.count === 0
            text: qsTr("No notifications since the dock started.")
            wrapMode: Text.WordWrap
            opacity: 0.7
            Layout.fillWidth: true
        }
        ListView {
            model: panel.notices
            clip: true
            spacing: 4
            interactive: contentHeight > height
            boundsBehavior: Flickable.StopAtBounds
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(contentHeight, panel.maxHeight)

            // One notification: the program's picture, its name and time, the heading and the text.
            delegate: ItemDelegate {
                required property int index
                required property string app
                required property string iconName
                required property string summary
                required property string body
                required property string time
                required property bool openable

                width: ListView.view.width
                hoverEnabled: openable
                Accessible.name: qsTr("%1, %2: %3. %4").arg(app).arg(time).arg(summary).arg(body)
                /** <summary>Takes the notification's default action, if it has one, and closes the panel.</summary> */
                onClicked: {
                    if (panel.notices.open(index))
                        panel.close();
                }

                contentItem: RowLayout {
                    spacing: 8

                    IconItem {
                        source: iconName
                        maxSize: 32
                        Layout.preferredWidth: 32
                        Layout.preferredHeight: 32
                        Layout.alignment: Qt.AlignTop
                    }
                    ColumnLayout {
                        spacing: 1
                        Layout.fillWidth: true

                        Label {
                            text: app !== "" ? qsTr("%1 · %2").arg(app).arg(time) : time
                            // The name is whatever the sending program wrote.
                            textFormat: Text.PlainText
                            opacity: 0.7
                            font.pointSize: Application.font.pointSize * 0.85
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }
                        Label {
                            text: summary
                            textFormat: Text.PlainText
                            font.bold: true
                            wrapMode: Text.WordWrap
                            maximumLineCount: 2
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }
                        Label {
                            visible: body !== ""
                            text: body
                            textFormat: Text.PlainText
                            wrapMode: Text.WordWrap
                            maximumLineCount: 3
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }
                    }
                }
            }
        }
    }
}
