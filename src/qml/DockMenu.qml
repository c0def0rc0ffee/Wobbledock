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
 * nothing about the task manager. Since 3.5.0 it also offers, for an item
 * that can carry pictures of its own, to choose or remove its icon picture
 * and its background picture.
 * </remarks>
 */
import QtQuick
import QtQuick.Controls
import Wobbledock

InSceneMenu {
    id: menu

    /** <summary>Row the menu was opened on, or -1 when it was opened on the strip itself.</summary> */
    property int row: -1
    /** <summary>Whether the row's application has a window open.</summary> */
    property bool running: false
    /** <summary>Whether the row's application is pinned.</summary> */
    property bool pinned: false
    /** <summary>Whether the row can be pinned at all. Some windows belong to no installed application.</summary> */
    property bool pinnable: false

    /** <summary>The key the item's own pictures are kept under: its launcher address, or the start button's key. Empty for anything that cannot carry pictures, and the four picture choices are then left out.</summary> */
    property string imageKey: ""
    /** <summary>Whether the item has an icon picture of its own now, so that removing it is offered.</summary> */
    property bool hasIcon: false
    /** <summary>Whether the item has a background picture of its own now, so that removing it is offered.</summary> */
    property bool hasBackground: false

    /** <summary>"Choose icon picture" was chosen for the item.</summary> */
    signal iconRequested
    /** <summary>"Choose background picture" was chosen for the item.</summary> */
    signal backgroundRequested
    /** <summary>"Remove icon picture" was chosen for the item.</summary> */
    signal iconCleared
    /** <summary>"Remove background picture" was chosen for the item.</summary> */
    signal backgroundCleared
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

    // An item in the dock's own scene, never a window; InSceneMenu, the base,
    // says so to Qt where Qt has the setting (PLAN.md section 25.11 item 1).
    // See the remarks above.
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
        visible: menu.row >= 0 && menu.imageKey !== ""
        height: visible ? implicitHeight : 0
    }
    /** <summary>Offered only for an item that can carry pictures, which is one with an imageKey. Only asks: the dock opens the file chooser.</summary> */
    MenuItem {
        text: qsTr("Choose icon picture…")
        visible: menu.imageKey !== ""
        height: visible ? implicitHeight : 0
        onTriggered: menu.iconRequested()
    }
    /** <summary>Offered only while the item has an icon picture of its own, so there is never a choice that would do nothing.</summary> */
    MenuItem {
        text: qsTr("Remove icon picture")
        visible: menu.imageKey !== "" && menu.hasIcon
        height: visible ? implicitHeight : 0
        onTriggered: menu.iconCleared()
    }
    /** <summary>Offered only for an item with an imageKey, as the icon picture is. Only asks: the dock opens the file chooser.</summary> */
    MenuItem {
        text: qsTr("Choose background picture…")
        visible: menu.imageKey !== ""
        height: visible ? implicitHeight : 0
        onTriggered: menu.backgroundRequested()
    }
    /** <summary>Offered only while the item has a background picture of its own.</summary> */
    MenuItem {
        text: qsTr("Remove background picture")
        visible: menu.imageKey !== "" && menu.hasBackground
        height: visible ? implicitHeight : 0
        onTriggered: menu.backgroundCleared()
    }
    MenuSeparator {
        visible: menu.row >= 0 || menu.imageKey !== ""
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
