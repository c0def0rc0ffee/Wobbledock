/**
 * <summary>The dock's right click menu.</summary>
 * <remarks>
 * Drawn inside the dock's own surface, not as a separate popup window. In
 * phase 0 a popup window opened from this surface, which takes no keyboard
 * focus, lost clicks on its items (JOURNAL.md), so the plan's last fallback
 * was taken: the surface is made tall enough to hold the menu and the menu
 * is an ordinary item in it. The price is that a click outside the surface
 * cannot close it, so Dock.qml closes it shortly after the pointer leaves.
 * This file only shows the choices and reports the one picked; it knows
 * nothing about the task manager.
 * </remarks>
 */
import QtQuick
import QtQuick.Controls

Menu {
    id: menu

    /** <summary>Row the menu was opened on, or -1 when it was opened on the strip itself.</summary> */
    property int row: -1
    /** <summary>Whether the row's application has a window open.</summary> */
    property bool running: false
    /** <summary>Whether the row's application is pinned.</summary> */
    property bool pinned: false
    /** <summary>Whether the row can be pinned at all. Some windows belong to no installed application.</summary> */
    property bool pinnable: false

    /** <summary>"Pin to dock" or "Unpin from dock" was chosen for the row.</summary> */
    signal pinToggled
    /** <summary>"New instance" was chosen for the row.</summary> */
    signal newInstanceRequested
    /** <summary>"Close" was chosen for the row.</summary> */
    signal closeRequested
    /** <summary>"Settings" was chosen.</summary> */
    signal settingsRequested
    /** <summary>"Quit Wobbledock" was chosen.</summary> */
    signal quitRequested

    // An item in the dock's own scene, never a window. See the remarks above.
    popupType: Popup.Item
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    MenuItem {
        text: menu.pinned ? qsTr("Unpin from dock") : qsTr("Pin to dock")
        visible: menu.row >= 0 && menu.pinnable
        height: visible ? implicitHeight : 0
        onTriggered: menu.pinToggled()
    }
    MenuItem {
        text: qsTr("New instance")
        visible: menu.row >= 0 && menu.pinnable
        height: visible ? implicitHeight : 0
        onTriggered: menu.newInstanceRequested()
    }
    MenuItem {
        text: qsTr("Close")
        visible: menu.row >= 0 && menu.running
        height: visible ? implicitHeight : 0
        onTriggered: menu.closeRequested()
    }
    MenuSeparator {
        visible: menu.row >= 0
        height: visible ? implicitHeight : 0
    }
    MenuItem {
        text: qsTr("Settings")
        onTriggered: menu.settingsRequested()
    }
    MenuItem {
        text: qsTr("Quit Wobbledock")
        onTriggered: menu.quitRequested()
    }
}
