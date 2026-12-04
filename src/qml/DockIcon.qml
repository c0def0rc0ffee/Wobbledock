/**
 * <summary>One icon in the dock, with its running mark and its clicks.</summary>
 * <remarks>
 * Position and size are set from outside by Dock.qml, and so is the slide
 * along the dock when icons are reordered. The icon does two things to
 * itself. It lifts and fades a little while it is the one being dragged.
 * And it swings: it owns the swing's state, asks for frames while it is
 * moving, and draws the lean by rotating its picture about the middle of
 * one of its four sides, though it is only ever pushed from outside, by
 * the dock's tracker. Which side stays put is the dock's setting: the one
 * nearest the screen edge unless another is chosen. Only the picture
 * rotates; the running mark and the click area stay still.
 *
 * The picture is usually an icon, rasterised once at its largest size (see
 * IconItem) so neither zooming nor swinging repaints it. It may instead be
 * something drawn, handed in as "picture": the clock is. Either way it is
 * the picture that leans.
 *
 * Since 3.5.0 the owner may give an item two pictures of their own from
 * files: one shown in place of its icon ("customImage") and one behind it
 * ("backgroundImage"), a tile with rounded corners that fills the item's
 * square. Both are part of the picture, so they grow, lean, hop and glow
 * with it. Each is used only once it has been read; while a file is missing
 * or cannot be read the item looks as it would without it. On a tile the
 * icon is drawn a little smaller, so the tile shows round it.
 *
 * Since 3.3.0 it can also glow while the pointer is on it, hop once when
 * the pointer arrives, and carry a small count in its corner, such as the
 * notifications bell's unread count. The dock decides when to glow and when
 * to hop; the icon only draws them. The glow and the hop move with the
 * picture, so a glowing icon still swings and a hopping one still leans.
 *
 * An icon is square, except the wide clocks, which are as long as two
 * or three icons and the gaps between them; the dock sets their size.
 *
 * When the dock is drawn turned a quarter turn, on a side edge, the picture
 * is also turned back so that it stands upright; the lean is still about a
 * side of the icon in the dock's own frame. The running mark sits in the
 * strip's padding on the side of the icon nearest the screen edge and does
 * not scale with the zoom. Clicks are reported as signals and acted on by
 * the dock, so this file knows nothing about the task manager.
 * </remarks>
 */
import QtQuick
import QtQuick.Window
import Wobbledock

Item {
    id: icon

    /** <summary>What to draw: an icon object from the task manager, or an icon theme name. Not used when "picture" is set.</summary> */
    required property var source
    /** <summary>Something drawn to show in place of an icon, filling the same square and leaning with the swing as an icon does. Null for an ordinary icon.</summary> */
    property Component picture: null
    /** <summary>The file address of a picture to show in place of the icon, or empty. Not used when "picture" is set.</summary> */
    property url customImage
    /** <summary>The file address of a picture to show behind the icon, or empty.</summary> */
    property url backgroundImage
    /** <summary>Whether the owner's own icon picture has been read and is the one showing.</summary> */
    readonly property bool customShowing: customLoader.item !== null && customLoader.item.status === Image.Ready
    /** <summary>Whether the owner's own background picture has been read and is showing.</summary> */
    readonly property bool tileShowing: tileLoader.item !== null && tileLoader.item.ready
    /** <summary>The edge, in the screen's own pixels, that the owner's pictures are read at: the icon's largest size on this screen.</summary> */
    readonly property int decodeEdge: Math.ceil(Math.max(1, maxSize) * Screen.devicePixelRatio)
    /** <summary>Largest size this icon is ever drawn at, in logical pixels.</summary> */
    required property real maxSize
    /** <summary>Whether the application has at least one window open. Shows the mark.</summary> */
    property bool running: false
    /** <summary>Whether the application is at the front. Widens and brightens the mark.</summary> */
    property bool active: false
    /** <summary>Whether this icon is the one being dragged to a new place. Lifts and fades it a little.</summary> */
    property bool dragged: false
    /** <summary>Whether the dock is drawn in the top frame: on the top edge, or turned on the right edge. Puts the running mark above the icon and lifts a dragged icon downwards, both in the dock's own frame.</summary> */
    property bool atTop: false
    /** <summary>Pixels between this icon and the edge of the surface on its screen edge side. Limits how far the icon may be drawn leaning.</summary> */
    property real edgeRoom: 14
    /** <summary>True while the icon is swinging, so the dock can draw it in front of its neighbours.</summary> */
    readonly property bool swinging: !swing.atRest
    /** <summary>Whether the dock is drawn turned a quarter turn clockwise. The picture is then turned back, so that it stands upright on the screen.</summary> */
    property bool turned: false
    /** <summary>The side icons swing from, in the dock's own frame: "edge", or a side by name. Handed in by the dock, which has already translated the owner's choice for a turned dock.</summary> */
    property string swingSide: "edge"
    /**
     * <summary>The side of the icon that stays put while it swings, in the dock's own frame: "top", "bottom", "left" or "right".</summary>
     * <remarks>"edge" means the side nearest the dock's screen edge, which is how every dock swung before this was a setting.</remarks>
     */
    readonly property string pivot: swingSide === "edge" ? (atTop ? "top" : "bottom") : swingSide
    /**
     * <summary>The lean actually drawn, in degrees clockwise.</summary>
     * <remarks>
     * The swing's own angle, held within whatever keeps the icon's corners
     * on the surface at the screen edge for its present size (PLAN.md
     * section 12.4). Pivoted on its top or bottom, a corner can reach
     * towards the screen edge by half the icon's width times the sine of the
     * lean; pivoted on a side, by its whole width, so a side pivot is held
     * to a smaller lean, most of all when the icon is large. The sign is
     * chosen so that a push to the right leans the free end to the right
     * for a top or bottom pivot, and dips it towards the bottom for a side
     * pivot.
     * </remarks>
     */
    readonly property real shownAngle: {
        const sideways = pivot === "left" || pivot === "right";
        const reach = Math.max(1, sideways ? width : width / 2);
        const safe = Math.asin(Math.min(1, edgeRoom / reach)) * 180 / Math.PI;
        const held = Math.max(-safe, Math.min(safe, swing.angle));
        return pivot === "top" || pivot === "right" ? -held : held;
    }

    /**
     * <summary>Pushes the icon so that it swings.</summary>
     * <param name="direction">Above zero pushes to the right, below zero to the left.</param>
     */
    function kick(direction) {
        swing.kick(direction);
    }

    /** <summary>Whether the icon glows now. Set by the dock while the pointer is on it and the glow is switched on.</summary> */
    property bool glowing: false
    /** <summary>A count to show in the icon's corner, such as unread notifications. Nothing shows at 0; above 99 it shows "99+".</summary> */
    property int badge: 0
    /** <summary>How far the picture is lifted by a hop now, in pixels, away from the screen edge. 0 at rest.</summary> */
    property real hop: 0
    /** <summary>How high a hop goes: under a third of the icon, and never more than 36 pixels, so a large icon is not carried off the surface.</summary> */
    readonly property real hopHeight: Math.min(Math.min(width, height) * 0.3, 36)

    /** <summary>Makes the picture hop once. A hop already under way is left to finish, so a pointer moving to and fro does not make it judder.</summary> */
    function bounce() {
        if (!hopAnimation.running)
            hopAnimation.start();
    }

    /** <summary>Up quickly, then down with two small bounces on landing.</summary> */
    SequentialAnimation {
        id: hopAnimation
        NumberAnimation {
            target: icon
            property: "hop"
            to: icon.hopHeight
            duration: 150
            easing.type: Easing.OutQuad
        }
        NumberAnimation {
            target: icon
            property: "hop"
            to: 0
            duration: 480
            easing.type: Easing.OutBounce
        }
    }

    /** <summary>The settings object, for the swing's four numbers.</summary> */
    required property QtObject settings

    SwingController {
        id: swing
        periodMs: icon.settings.swingPeriod
        damping: icon.settings.swingDamping
        kickDegrees: icon.settings.swingLean
        maxDegrees: icon.settings.swingLimit
    }

    FrameAnimation {
        // Asks for frames only while the icon is moving, so a still dock
        // draws nothing.
        running: !swing.atRest
        onTriggered: swing.advance(frameTime * 1000)
    }
    /** <summary>The application's launcher address, empty when it belongs to no installed application.</summary> */
    property url launcherUrl

    opacity: dragged ? 0.85 : 1
    transform: Translate {
        // Always away from the screen edge.
        y: icon.dragged ? (icon.atTop ? 10 : -10) : 0

        Behavior on y {
            NumberAnimation {
                duration: 100
            }
        }
    }

    /** <summary>Left button released on the icon.</summary> */
    signal leftClicked
    /** <summary>Left button pressed on the icon, before it is known whether this will be a click or a drag.</summary> */
    signal leftPressed
    /** <summary>Middle button released on the icon.</summary> */
    signal middleClicked

    Item {
        // Only the picture swings and hops. The running mark and the click
        // area are outside this item and stay put.
        anchors.fill: parent
        // About the middle of the side that stays put, then lifted by the
        // hop, always away from the screen edge.
        transform: [
            Rotation {
                origin.x: icon.pivot === "left" ? 0 : icon.pivot === "right" ? icon.width : icon.width / 2
                origin.y: icon.pivot === "top" ? 0 : icon.pivot === "bottom" ? icon.height : icon.height / 2
                angle: icon.shownAngle
            },
            Translate {
                y: icon.atTop ? icon.hop : -icon.hop
            }
        ]

        // The picture itself. Hidden while glowing, when the glow below
        // draws it with its halo instead.
        Item {
            id: pictureBox
            anchors.fill: parent
            visible: !icon.glowing

            // The icon, unless something drawn stands in for it. Turned back a
            // quarter turn about its own middle when the dock is turned, inside
            // the swing's rotation, so the swing still leans it about the side
            // that stays put.
            /**
             * <summary>The owner's own tile behind the icon, when one is set.</summary>
             * <remarks>Made only then, and only while the item shows, so an ordinary icon carries nothing extra. Turned back upright on a turned dock, as the icon is.</remarks>
             */
            Loader {
                id: tileLoader
                anchors.fill: parent
                rotation: icon.turned ? -90 : 0
                active: String(icon.backgroundImage) !== "" && icon.visible
                sourceComponent: RoundedImage {
                    source: icon.backgroundImage
                    radius: Math.min(width, height) * 0.2
                    decode: Qt.size(icon.decodeEdge, icon.decodeEdge)
                }
            }
            IconItem {
                anchors.fill: parent
                // A little smaller on a tile, so the tile shows round it.
                anchors.margins: icon.tileShowing ? Math.min(parent.width, parent.height) * 0.12 : 0
                rotation: icon.turned ? -90 : 0
                visible: icon.picture === null && !icon.customShowing
                source: icon.source
                maxSize: icon.maxSize
            }
            /**
             * <summary>The owner's own picture in place of the icon, when one is set: the whole picture, never cut or stretched out of shape.</summary>
             * <remarks>The icon above stays until this has been read, and for good if it cannot be. Not made for an item with something drawn as its picture, such as the clock.</remarks>
             */
            Loader {
                id: customLoader
                anchors.fill: parent
                anchors.margins: icon.tileShowing ? Math.min(parent.width, parent.height) * 0.12 : 0
                rotation: icon.turned ? -90 : 0
                active: String(icon.customImage) !== "" && icon.picture === null && icon.visible
                sourceComponent: Image {
                    source: icon.customImage
                    sourceSize: Qt.size(icon.decodeEdge, icon.decodeEdge)
                    fillMode: Image.PreserveAspectFit
                    asynchronous: true
                    smooth: true
                    mipmap: true
                    visible: status === Image.Ready
                }
            }
            // The drawn picture, when there is one. Not made at all while the
            // icon is hidden, so a dock without a clock carries no clock face.
            // Given its box with the sides swapped on a turned dock, so that
            // once turned back upright it fills the icon: this matters only
            // for the wide clocks, the only icons that are not square.
            Loader {
                anchors.centerIn: parent
                width: icon.turned ? parent.height : parent.width
                height: icon.turned ? parent.width : parent.height
                rotation: icon.turned ? -90 : 0
                active: icon.picture !== null && icon.visible
                sourceComponent: icon.picture
            }
        }

        // The glow: the picture with a soft halo in the dock's blue round
        // its own outline. Made only while glowing, so a still dock does no
        // extra drawing.
        Loader {
            anchors.fill: parent
            active: icon.glowing
            // IconGlow comes in a version for each Qt (PLAN.md section 25.11).
            sourceComponent: IconGlow {
                source: pictureBox
            }
        }
    }

    /**
     * <summary>The count in the icon's corner, on the side away from the screen edge.</summary>
     * <remarks>Outside the picture, so it does not lean or hop, and turned back upright on a side edge so it can be read.</remarks>
     */
    Rectangle {
        visible: icon.badge > 0
        readonly property real across: Math.max(16, icon.width * 0.36)
        width: Math.max(across, badgeText.implicitWidth + 8)
        height: across
        radius: height / 2
        x: icon.width - width * 0.8
        y: icon.atTop ? icon.height - height * 0.2 : -height * 0.2
        rotation: icon.turned ? -90 : 0
        color: "#da4453"
        border.width: 1
        border.color: "#b0000000"
        Accessible.ignored: true

        Text {
            id: badgeText
            anchors.centerIn: parent
            text: icon.badge > 99 ? "99+" : String(icon.badge)
            color: "white"
            font.bold: true
            font.pixelSize: parent.height * 0.62
        }
    }

    /**
     * <summary>A dark edge one pixel wide round the running mark.</summary>
     * <remarks>
     * The strip behind the icons can be faded right away in the settings,
     * and the mark then sits on whatever is behind the dock. On a light
     * wallpaper a pale mark would be lost; the dark edge keeps it readable
     * against anything.
     * </remarks>
     */
    Rectangle {
        visible: runningMark.visible
        x: runningMark.x - 1
        y: runningMark.y - 1
        width: runningMark.width + 2
        height: runningMark.height + 2
        radius: runningMark.radius + 1
        color: "#b0000000"
    }

    /** <summary>The running mark: a short bar on the side nearest the screen edge, wider and blue when the application is at the front.</summary> */
    Rectangle {
        id: runningMark
        visible: icon.running
        anchors.horizontalCenter: parent.horizontalCenter
        // Always on the side nearest the screen edge.
        y: icon.atTop ? -height - 2 : parent.height + 2
        width: icon.active ? 16 : 5
        height: 3
        radius: 1.5
        color: icon.active ? "#3daee9" : "#d0ffffff"

        Behavior on width {
            NumberAnimation {
                duration: 120
            }
        }
    }

    TapHandler {
        acceptedButtons: Qt.LeftButton
        // Gives way as soon as the pointer moves far enough to be a drag,
        // so reordering an icon never also launches it.
        gesturePolicy: TapHandler.DragThreshold
        onTapped: icon.leftClicked()
        /** <summary>Reports the press itself, for whoever needs to know what was showing when the click began.</summary> */
        onPressedChanged: {
            if (pressed)
                icon.leftPressed();
        }
    }

    TapHandler {
        acceptedButtons: Qt.MiddleButton
        onTapped: icon.middleClicked()
    }
}
