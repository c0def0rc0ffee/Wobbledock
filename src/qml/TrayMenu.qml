/**
 * <summary>A system tray item's menu, drawn inside the dock's own surface.</summary>
 * <remarks>
 * The entries come from the item itself by the dbusmenu protocol
 * (TrayMenuModel), one level at a time. A submenu replaces the list, with a
 * Back entry at the top to return; that keeps the menu inside one popup in
 * the dock's surface, where a cascade of popups would need room the
 * surface may not have. Choosing an entry tells the item and closes the
 * menu. Like the dock's own menu it is worked by the pointer; where it
 * sits is set from outside. It closes on a press outside it.
 * </remarks>
 */
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Wobbledock

Popup {
    id: trayMenu

    /** <summary>The bus name of the item's menu.</summary> */
    property alias service: entries.service
    /** <summary>The object path of the item's menu.</summary> */
    property alias path: entries.path
    /** <summary>The tallest the menu may be before its list scrolls.</summary> */
    property real maxHeight: 360
    /** <summary>The item's name, shown at the head of the menu.</summary> */
    property string title: ""

    popupType: Popup.Item
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    padding: 6
    width: 260

    /** <summary>Reads the top level as the menu opens.</summary> */
    onOpened: entries.open()
    /** <summary>Tells the item its menu has closed.</summary> */
    onClosed: entries.close()

    TrayMenuModel {
        id: entries
    }

    contentItem: ColumnLayout {
        spacing: 2
        Accessible.role: Accessible.PopupMenu
        Accessible.name: trayMenu.title !== "" ? qsTr("Menu of %1").arg(trayMenu.title) : qsTr("Tray menu")

        // The item's name.
        Label {
            visible: trayMenu.title !== ""
            text: trayMenu.title
            textFormat: Text.PlainText
            font.bold: true
            elide: Text.ElideRight
            Layout.fillWidth: true
            Layout.margins: 4
        }
        // Back to the level above, inside a submenu.
        ItemDelegate {
            visible: entries.depth > 0
            text: qsTr("Back")
            icon.name: "go-previous"
            Layout.fillWidth: true
            onClicked: entries.back()
        }
        // Said while the item has not answered yet.
        Label {
            visible: !entries.ready
            text: qsTr("Reading the menu")
            Layout.margins: 4
        }
        // Said when the level has nothing in it.
        Label {
            visible: entries.ready && list.count === 0
            text: qsTr("This item has no menu entries.")
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
            Layout.margins: 4
        }
        ListView {
            id: list
            model: entries
            clip: true
            interactive: contentHeight > height
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(contentHeight, trayMenu.maxHeight)
            boundsBehavior: Flickable.StopAtBounds

            // One entry: a line for a separator, otherwise a row to choose.
            // The row's values are read through "model", since two of the
            // role names, enabled and checked, are also names every item has.
            delegate: Loader {
                id: entryHost
                required property int index
                required property var model

                width: ListView.view.width
                sourceComponent: model.separator ? line : entry

                /** <summary>A separator.</summary> */
                Component {
                    id: line
                    MenuSeparator {}
                }
                /** <summary>An entry to choose, with its tick, its picture and a mark for a submenu.</summary> */
                Component {
                    id: entry
                    ItemDelegate {
                        text: entryHost.model.label + (entryHost.model.submenu ? "  \u203a" : "")
                        enabled: entryHost.model.enabled
                        icon.name: entryHost.model.toggle !== ""
                            ? (entryHost.model.checked ? (entryHost.model.toggle === "radio" ? "radio-checked" : "checkbox-checked") : "")
                            : entryHost.model.iconName
                        Accessible.role: entryHost.model.toggle === "radio" ? Accessible.RadioButton
                            : entryHost.model.toggle !== "" ? Accessible.CheckBox : Accessible.MenuItem
                        Accessible.checkable: entryHost.model.toggle !== ""
                        Accessible.checked: entryHost.model.checked
                        /** <summary>Chooses the entry; an action closes the menu, a submenu opens in its place.</summary> */
                        onClicked: {
                            if (entries.choose(entryHost.index))
                                trayMenu.close();
                        }
                    }
                }
            }
        }
    }
}
