/**
 * <summary>
 * A picture from a file, cut to a rectangle with rounded corners and filled
 * edge to edge, for Qt 6.4. Used for the pictures a person chooses: behind a
 * dock item and behind the menu of applications.
 * </summary>
 * <remarks>
 * CMake builds this or the Qt 6.5 version in under the name RoundedImage, as
 * it does IconGlow (PLAN.md section 25.11 items 1 and 11). The corners are
 * cut with Qt5Compat's OpacityMask because MultiEffect does not exist before
 * Qt 6.5, so it needs the qml6-module-qt5compat-graphicaleffects package, as
 * the glow already does. Everything else is as the other version: the
 * picture covers the whole box without being stretched out of shape, is read
 * off the drawing thread at no more than the size asked for in "decode", and
 * nothing is drawn until it has been read; "ready" says whether it has.
 * </remarks>
 */
import QtQuick
import Qt5Compat.GraphicalEffects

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

    /** <summary>The picture itself, never drawn directly: the mask below draws it.</summary> */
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
    Rectangle {
        id: shape
        anchors.fill: parent
        visible: false
        radius: box.radius
        color: "black"
    }

    /** <summary>Draws the picture where the shape is solid.</summary> */
    OpacityMask {
        anchors.fill: parent
        visible: box.ready
        source: picture
        maskSource: shape
    }
}
