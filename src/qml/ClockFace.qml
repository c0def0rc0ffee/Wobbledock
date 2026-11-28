/**
 * <summary>A clock face: a dark rim, a light dial, twelve marks and two hands.</summary>
 * <remarks>
 * Drawn from plain shapes, each sized as a fraction of the face's width, so
 * it is the same picture at any size and sharp at all of them; there is no
 * picture file. The colours are the dock's own, those of the Wobbledock
 * mark, and do not follow the desktop's theme. It knows nothing about the
 * time: the two angles are handed in, in degrees clockwise from straight
 * up. Below 40 pixels only the four quarter marks are drawn, since twelve
 * would run together. PLAN.md section 21.
 * </remarks>
 */
import QtQuick

Item {
    id: face

    /** <summary>Where the hour hand points, in degrees clockwise from straight up.</summary> */
    property real hourAngle: 0
    /** <summary>Where the minute hand points, in degrees clockwise from straight up.</summary> */
    property real minuteAngle: 0
    /** <summary>One hundredth of the face's width: the unit every part is measured in.</summary> */
    readonly property real unit: width / 100
    /** <summary>The colour of the rim, the marks and the hands.</summary> */
    readonly property color dark: "#1b1b1f"
    /** <summary>The colour of the dial.</summary> */
    readonly property color light: "#f6f2ea"
    /** <summary>The colour of the twelve o'clock mark and the hub: the orange of the Wobbledock mark.</summary> */
    readonly property color accent: "#f57c00"

    // The rim: a dark disc the size of the face.
    Rectangle {
        anchors.fill: parent
        radius: width / 2
        color: face.dark
        antialiasing: true
    }
    // The dial: a light disc inside it.
    Rectangle {
        anchors.centerIn: parent
        width: parent.width - 12 * face.unit
        height: width
        radius: width / 2
        color: face.light
        antialiasing: true
    }
    // The marks: one for each hour, the four quarters longer and thicker,
    // twelve o'clock in the accent colour.
    Repeater {
        model: 12

        // One mark, turned to its hour.
        Item {
            /** <summary>Which hour this mark is for, 0 for twelve o'clock.</summary> */
            required property int index
            /** <summary>Whether this is one of the four quarter marks.</summary> */
            readonly property bool quarter: index % 3 === 0

            anchors.fill: parent
            rotation: index * 30
            visible: face.width >= 40 || quarter

            // The mark itself, at the top before turning.
            Rectangle {
                antialiasing: true
                width: (parent.quarter ? 5 : 3) * face.unit
                height: (parent.quarter ? 12 : 7) * face.unit
                radius: width / 2
                x: parent.width / 2 - width / 2
                y: 10 * face.unit
                color: parent.index === 0 ? face.accent : face.dark
            }
        }
    }
    // The hour hand: short and thick, turned about the middle of the face.
    Item {
        anchors.fill: parent
        rotation: face.hourAngle

        // Never thinner than a pixel and a half, so it survives the smallest sizes.
        Rectangle {
            antialiasing: true
            width: Math.max(1.6, 8 * face.unit)
            height: 26 * face.unit
            radius: width / 2
            x: parent.width / 2 - width / 2
            y: parent.height / 2 - height + width / 2
            color: face.dark
        }
    }
    // The minute hand: longer and thinner.
    Item {
        anchors.fill: parent
        rotation: face.minuteAngle

        // Never thinner than a pixel and a third.
        Rectangle {
            antialiasing: true
            width: Math.max(1.3, 5.5 * face.unit)
            height: 36 * face.unit
            radius: width / 2
            x: parent.width / 2 - width / 2
            y: parent.height / 2 - height + width / 2
            color: face.dark
        }
    }
    // The hub, over both hands.
    Rectangle {
        anchors.centerIn: parent
        width: Math.max(2, 11 * face.unit)
        height: width
        radius: width / 2
        color: face.accent
        antialiasing: true
    }
}
