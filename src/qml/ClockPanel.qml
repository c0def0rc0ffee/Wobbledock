/**
 * <summary>The small panel a click on the clock opens: the day and date, and the time in figures.</summary>
 * <remarks>
 * Drawn inside the dock's own surface, as the right click menu is, so it
 * needs no surface of its own (PLAN.md section 21). It only shows what it is
 * given: the two lines of text come from the clock's time object, in the
 * desktop's own format, and change with it while the panel is open. It
 * closes on a press anywhere outside it, and on Escape should the surface
 * ever be given the keyboard, which the dock's is not; the dock closes it
 * as well a few seconds after the pointer has left the surface. Where
 * it sits is set from outside.
 * </remarks>
 */
import QtQuick
import QtQuick.Controls
import Wobbledock
import QtQuick.Layouts

InScenePopup {
    id: panel

    /** <summary>The day and the date in full, such as "Saturday, 28 November 2026".</summary> */
    property string dateText: ""
    /** <summary>The time in figures, such as "19:08".</summary> */
    property string timeText: ""

    // Drawn inside the dock's surface, never as a window of its own: a layer
    // shell surface cannot be the parent of one. InScenePopup, the base, says
    // so to Qt where Qt has the setting (PLAN.md section 25.11 item 1).
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    padding: 12

    // The time large, the date beneath it. The name for a screen reader is
    // given here and not on the panel, which is not an item and cannot
    // carry one.
    contentItem: ColumnLayout {
        spacing: 2
        Accessible.role: Accessible.Pane
        Accessible.name: qsTr("Date and time")

        // The time in figures.
        // A little over twice the desktop's own text size, so it grows
        // with it.
        Label {
            text: panel.timeText
            font.pointSize: Application.font.pointSize * 2.2
            font.bold: true
            Layout.alignment: Qt.AlignHCenter
        }
        // The day and the date.
        Label {
            text: panel.dateText
            Layout.alignment: Qt.AlignHCenter
        }
    }
}
