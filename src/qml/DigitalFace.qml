/**
 * <summary>The digital clock's face: the time in figures and, beneath it, the day and date.</summary>
 * <remarks>
 * Drawn once at a fixed design size and scaled to whatever size the icon
 * is, so the text is laid out once and not again on every frame of the
 * zoom. The colours are the analogue face's own: a dark tile, light
 * figures and the date in the Wobbledock orange, so the two styles look
 * like one family. It knows nothing about the time: the text is handed in.
 * The time fits its width however long the desktop's own format makes it.
 * </remarks>
 */
import QtQuick

Item {
    id: face

    /** <summary>The time in figures, in the desktop's own short form.</summary> */
    property string timeText: ""
    /** <summary>The short day and date, such as "Mon 30".</summary> */
    property string dateText: ""
    /** <summary>Whether the date shows under the time.</summary> */
    property bool showDate: true
    /** <summary>The size the face is laid out at before it is scaled.</summary> */
    readonly property real design: 96

    // The tile, laid out at the design size and scaled to the icon's size.
    Rectangle {
        width: face.design
        height: face.design
        scale: face.width / face.design
        transformOrigin: Item.TopLeft
        radius: face.design * 0.22
        color: "#1b1b1f"
        antialiasing: true

        Column {
            anchors.centerIn: parent
            spacing: 0

            // The time, as large as fits the width.
            Text {
                width: face.design - 14
                height: face.showDate ? 42 : 60
                text: face.timeText
                color: "#f6f2ea"
                font.bold: true
                font.pixelSize: face.showDate ? 34 : 40
                fontSizeMode: Text.Fit
                minimumPixelSize: 10
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
            // The day and the date, when asked for.
            Text {
                visible: face.showDate
                width: face.design - 14
                height: 26
                text: face.dateText
                color: "#f57c00"
                font.bold: true
                font.pixelSize: 20
                fontSizeMode: Text.Fit
                minimumPixelSize: 8
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
        }
    }
}
