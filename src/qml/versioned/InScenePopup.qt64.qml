/**
 * <summary>
 * The base of every popup the dock draws inside its own surface. Qt 6.4 to 6.7: popups are only ever drawn inside the window they belong to, and the popupType property does not exist yet, so nothing is set.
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
}
