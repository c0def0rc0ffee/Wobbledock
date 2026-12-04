/**
 * <summary>
 * The base of every popup the dock draws inside its own surface. Qt 6.8 and later: says outright that the popup is drawn inside the window it belongs to, never as a window of its own.
 * </summary>
 * <remarks>
 * PLAN.md section 25.11 item 1. CMake builds one of the two versions in under
 * the name InScenePopup, chosen by the Qt version, because QML cannot set a
 * property its Qt does not have. Keep the two versions the same apart from
 * that one line. The dock's surface is the only place a popup can be drawn
 * on the layer shell (PLAN.md section 2, "Menu").
 * </remarks>
 */
import QtQuick
import QtQuick.Controls

Popup {
    popupType: Popup.Item
}
