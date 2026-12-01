/**
 * <summary>The wide clocks' face: the time and the day, date and month, across two slots, or three for the extra wide clock, so they stay readable when the icons are small.</summary>
 * <remarks>
 * Laid out once at a fixed design size and scaled to whatever size the
 * clock is, as the digital face is, so the text is not laid out again on
 * every frame of the zoom. It is given a box span times as long as it is
 * deep. On the bottom and top edges that box is wide. Across two slots the
 * time sits large on top and the date beneath. Across three the time takes
 * the full depth on the left, larger than the two slot face can make it,
 * with the day over the date and month beside it on the right. On a side
 * edge the dock hands it the box turned upright, and the face stacks the
 * time over the day and over the date and month instead, so every line
 * still reads across; three slots give each line more room. The colours
 * are the other faces' own. It knows nothing about the time: the text is
 * handed in.
 * </remarks>
 */
import QtQuick

Item {
    id: face

    /** <summary>The time in figures, in the desktop's own short form.</summary> */
    property string timeText: ""
    /** <summary>The day, date and month, short, such as "Mon 30 Nov".</summary> */
    property string dateText: ""
    /** <summary>Whether the date shows with the time.</summary> */
    property bool showDate: true
    /** <summary>How many slots the face spans: 2 for the wide clock, 3 for the extra wide one. Anything else counts as 2.</summary> */
    property int span: 2
    /** <summary>Whether the box is taller than it is wide, as it is on a side edge.</summary> */
    readonly property bool upright: height > width
    /** <summary>Whether this is the three slot face.</summary> */
    readonly property bool three: span === 3
    /** <summary>The short side of the face, before it is scaled.</summary> */
    readonly property real designShort: 96
    /** <summary>The long side of the face, before it is scaled.</summary> */
    readonly property real designLong: designShort * (three ? 3 : 2)
    /** <summary>The day on its own, the first word of the date, for the faces that put it on a line of its own.</summary> */
    readonly property string dayText: dateText.split(" ")[0]
    /** <summary>The date and month, everything after the day.</summary> */
    readonly property string dayOfMonthText: dateText.split(" ").slice(1).join(" ")

    // The tile, laid out at the design size and scaled to the clock's size.
    Rectangle {
        id: tile
        width: face.upright ? face.designShort : face.designLong
        height: face.upright ? face.designLong : face.designShort
        scale: Math.min(face.width / width, face.height / height)
        transformOrigin: Item.TopLeft
        radius: face.designShort * 0.22
        color: "#1b1b1f"
        antialiasing: true

        // Two slots wide: the time across the top, the date across the bottom.
        Column {
            visible: !face.upright && !face.three
            anchors.centerIn: parent

            Text {
                width: tile.width - 20
                height: face.showDate ? 52 : 80
                text: face.timeText
                color: "#f6f2ea"
                font.bold: true
                font.pixelSize: face.showDate ? 46 : 60
                fontSizeMode: Text.Fit
                minimumPixelSize: 10
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
            Text {
                visible: face.showDate
                width: tile.width - 20
                height: 30
                text: face.dateText
                color: "#f57c00"
                font.bold: true
                font.pixelSize: 26
                fontSizeMode: Text.Fit
                minimumPixelSize: 8
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
        }

        // Three slots wide: the time the full depth on the left, the day over
        // the date and month on the right. Without the date the time has the
        // whole tile.
        Row {
            visible: !face.upright && face.three
            anchors.centerIn: parent
            spacing: 6

            Text {
                width: face.showDate ? 172 : tile.width - 20
                height: 80
                text: face.timeText
                color: "#f6f2ea"
                font.bold: true
                font.pixelSize: 68
                fontSizeMode: Text.Fit
                minimumPixelSize: 10
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
            Column {
                visible: face.showDate
                anchors.verticalCenter: parent.verticalCenter

                Text {
                    width: tile.width - 20 - 172 - 6
                    height: 38
                    text: face.dayText
                    color: "#f57c00"
                    font.bold: true
                    font.pixelSize: 32
                    fontSizeMode: Text.Fit
                    minimumPixelSize: 8
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                Text {
                    width: tile.width - 20 - 172 - 6
                    height: 38
                    text: face.dayOfMonthText
                    color: "#f57c00"
                    font.bold: true
                    font.pixelSize: 32
                    fontSizeMode: Text.Fit
                    minimumPixelSize: 8
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
        }

        // Upright: the time on top, then the day, then the date and month.
        Column {
            visible: face.upright
            anchors.centerIn: parent

            Text {
                width: tile.width - 12
                height: face.showDate ? (face.three ? 120 : 70) : (face.three ? 260 : 110)
                text: face.timeText
                color: "#f6f2ea"
                font.bold: true
                font.pixelSize: face.three ? 44 : 36
                fontSizeMode: Text.Fit
                minimumPixelSize: 10
                wrapMode: Text.WordWrap
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
            Text {
                visible: face.showDate
                width: tile.width - 12
                height: face.three ? 140 : 90
                // The day on one line, the date and month on the next.
                text: face.dayText + "\n" + face.dayOfMonthText
                color: "#f57c00"
                font.bold: true
                font.pixelSize: face.three ? 30 : 24
                fontSizeMode: Text.Fit
                minimumPixelSize: 8
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
        }
    }
}
