/**
 * <summary>
 * A picture from a file, cut to a rectangle with rounded corners and filled
 * edge to edge, for Qt 6.5 and later. Used for the pictures a person chooses:
 * behind a dock item and behind the menu of applications.
 * </summary>
 * <remarks>
 * CMake builds this or the Qt 6.4 version in under the name RoundedImage, as
 * it does IconGlow (PLAN.md section 25.11 item 1). The corners are cut with
 * MultiEffect's mask, which arrived in Qt 6.5. The picture is scaled to cover
 * the whole box and whatever overhangs is cut off, so it is never stretched
 * out of shape. It is read from the disk off the drawing thread and at no
 * more than the size asked for in "decode", so a very large photograph costs
 * neither a stall nor its full size in memory. Nothing is drawn until the
 * picture has been read, or if it cannot be: "ready" says which, so the
 * caller can keep its ordinary look meanwhile.
 * </remarks>
 */
import QtQuick
import QtQuick.Effects

Item {
    id: box

    /** <summary>The picture's file address. Empty draws nothing.</summary> */
    property url source
    /** <summary>The corners' radius, in pixels.</summary> */
    property real radius: 8
    /** <summary>The largest size the picture is read at, in the file's own pixels. Should not follow a size that changes often: each change reads the file again.</summary> */
    property size decode: Qt.size(256, 256)
    /** <summary>Whether the picture has been read and is being drawn.</summary> */
    readonly property bool ready: picture.status === Image.Ready

    /** <summary>The picture itself, never drawn directly: the effect below draws it through the mask.</summary> */
    Image {
        id: picture
        anchors.fill: parent
        visible: false
        source: box.source
        sourceSize: box.decode
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
        smooth: true
        mipmap: true
    }

    /** <summary>The shape the picture is cut to. Never drawn directly either.</summary> */
    Item {
        id: shape
        anchors.fill: parent
        visible: false
        layer.enabled: true

        Rectangle {
            anchors.fill: parent
            radius: box.radius
            color: "black"
        }
    }

    /** <summary>Draws the picture where the shape is solid, with the shape's own smooth edge.</summary> */
    MultiEffect {
        anchors.fill: parent
        visible: box.ready
        source: picture
        maskEnabled: true
        maskSource: shape
        maskThresholdMin: 0.5
        maskSpreadAtMin: 1.0
    }
}
