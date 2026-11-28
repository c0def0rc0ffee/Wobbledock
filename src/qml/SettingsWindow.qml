/**
 * <summary>The settings window: every setting of the dock in one place, so the settings file need not be edited by hand. The file can still be opened from a button here.</summary>
 * <remarks>
 * An ordinary window, separate from the dock's own surface. Every control
 * writes straight to the settings object, which saves at once and which the
 * dock is already listening to, so a change is seen as it is made; there is
 * no OK, Apply or Cancel (PLAN.md section 11.6), and a line at the top of
 * the window says so before anything is touched. Controls also follow the
 * settings object, so an edit made to the settings file while the window is
 * open shows here too.
 *
 * Built to be usable without a pointer and with a screen reader, after an
 * accessibility review on 26th November 2026: each section is a group box,
 * so its title is announced with the controls in it; the choices that
 * exclude one another are in button groups, so they are announced as "one
 * of three" and the arrow keys move between them; a control that takes the
 * keyboard focus is scrolled into view; nothing is explained only in a
 * tooltip; and explanatory text is at full strength, not faded. Escape
 * closes the window. The Zoom and Swing sections each begin with the tick
 * box that switches the effect, and the sliders that only matter while it
 * is on grey out with it.
 *
 * The window must not be given the dock as its parent window: the dock is a
 * layer shell surface, which an ordinary window cannot be attached to.
 * </remarks>
 */
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Wobbledock

ApplicationWindow {
    id: win

    /** <summary>The settings object shared with the dock.</summary> */
    required property QtObject settings
    /**
     * <summary>Whether the desktop has animations switched off.</summary>
     * <remarks>
     * When true the swing does not run. The swing's tick box then keeps
     * showing the user's own choice, which is not altered, but cannot be
     * changed here, and a line of plain text says why (PLAN.md section
     * 12.5).
     * </remarks>
     */
    property bool animationsOff: false
    /** <summary>Whether the swing's sliders are of any use just now.</summary> */
    readonly property bool swingUsable: settings.swing && !animationsOff
    /** <summary>The item holding everything the window shows, for the test option that saves a picture of it.</summary> */
    readonly property Item pictureTarget: scroll

    title: qsTr("Wobbledock Settings")
    width: 560
    // As tall as its contents need, up to 900 pixels; beyond that, and on any
    // screen too short for it, the contents scroll.
    height: Math.min(page.implicitHeight + 2 * page.anchors.margins, 900)
    minimumWidth: 420
    minimumHeight: 320
    visible: true

    /**
     * <summary>The choices for the screen box.</summary>
     * <returns>
     * "First screen" first, then each connected screen, then the saved
     * screen marked as not connected if it is not among them, so that a
     * saved choice is never silently dropped.
     * </returns>
     */
    function screenChoices() {
        const list = [{
            "name": "",
            "label": qsTr("First screen (follows the desktop)")
        }];
        let found = win.settings.screen === "";
        for (const screen of screenList.screens) {
            list.push(screen);
            if (screen.name === win.settings.screen)
                found = true;
        }
        if (!found)
            list.push({
                "name": win.settings.screen,
                "label": qsTr("%1 (not connected)").arg(win.settings.screen)
            });
        return list;
    }

    /**
     * <summary>Scrolls the page so that an item is wholly in view.</summary>
     * <param name="item">The item to show, normally the one that has just taken the keyboard focus.</param>
     * <remarks>
     * A scrolling area does not do this by itself, so without it the Tab key
     * could move the focus to a control that is off the bottom of a short
     * window, where the user cannot see what they are about to change.
     * Does nothing for an item that is not on the page.
     * </remarks>
     */
    function reveal(item) {
        const flick = scroll.contentItem;
        if (!item || !flick)
            return;
        let onPage = false;
        for (let p = item.parent; p; p = p.parent) {
            if (p === page) {
                onPage = true;
                break;
            }
        }
        if (!onPage)
            return;
        const top = item.mapToItem(page, 0, 0).y + page.y - 8;
        const bottom = top + item.height + 16;
        if (top < flick.contentY)
            flick.contentY = Math.max(0, top);
        else if (bottom > flick.contentY + flick.height)
            flick.contentY = Math.max(0, bottom - flick.height);
    }

    onActiveFocusItemChanged: reveal(activeFocusItem)

    /**
     * <summary>About how many swings can be seen after one push, with the present settings.</summary>
     * <returns>A whole number, at least 1: the swings there and back before the lean falls below one degree.</returns>
     * <remarks>
     * From the same formulas as the motion (PLAN.md section 12.3): the first
     * peak, and the factor each peak shrinks by. It only describes the
     * setting to the user; nothing in the motion depends on it.
     * </remarks>
     */
    function visibleSwings() {
        const d = win.settings.swingDamping;
        const root = Math.sqrt(1 - d * d);
        const firstPeak = win.settings.swingLean * Math.exp(-d * Math.acos(d) / root);
        if (firstPeak <= 1)
            return 1;
        const perHalfSwing = Math.PI * d / root;
        const halfSwings = Math.log(firstPeak) / perHalfSwing;
        // However gently it is set to settle, a swing is faded out six
        // seconds after its last push, so no more can be seen than fit in that.
        const inSixSeconds = Math.max(1, Math.round(6000 / win.settings.swingPeriod));
        return Math.max(1, Math.min(inSixSeconds, Math.round((halfSwings + 1) / 2)));
    }

    ScreenList {
        id: screenList
    }

    Shortcut {
        sequences: [StandardKey.Cancel, StandardKey.Close]
        onActivated: win.close()
    }

    ScrollView {
        id: scroll
        anchors.fill: parent
        contentWidth: availableWidth

        ColumnLayout {
            id: page
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 18
            spacing: 12

            Label {
                // Said before anything is touched, because the dock may move
                // to another screen or slide out of sight at one key press.
                text: qsTr("Changes take effect straight away and are saved as you make them.")
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }

            GroupBox {
                title: qsTr("Where the dock sits")
                Layout.fillWidth: true

                GridLayout {
                    anchors.fill: parent
                    columns: 2
                    columnSpacing: 12
                    rowSpacing: 8

                    Label {
                        text: qsTr("Screen:")
                        wrapMode: Text.WordWrap
                        Layout.maximumWidth: win.width / 3
                        Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                    }
                    ComboBox {
                        id: screenBox
                        Layout.fillWidth: true
                        Accessible.name: qsTr("Screen")
                        textRole: "label"
                        valueRole: "name"
                        model: win.screenChoices()
                        // Set again whenever the choices or the setting change,
                        // because a new model resets the box to its first entry.
                        onModelChanged: currentIndex = Math.max(0, indexOfValue(win.settings.screen))
                        Component.onCompleted: {
                            currentIndex = Math.max(0, indexOfValue(win.settings.screen));
                            // The first control takes the keyboard when the
                            // window opens, so Tab starts from the top.
                            forceActiveFocus();
                        }
                        onActivated: win.settings.screen = currentValue
                    }

                    Label {
                        text: qsTr("Position:")
                        wrapMode: Text.WordWrap
                        Layout.maximumWidth: win.width / 3
                        Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                    }
                    RowLayout {
                        spacing: 16
                        // Announced as a group, so "Bottom" and "Top" are not
                        // read out with nothing to say what they are positions of.
                        Accessible.role: Accessible.Grouping
                        Accessible.name: qsTr("Position")

                        ButtonGroup {
                            id: edgeGroup
                        }
                        RadioButton {
                            text: qsTr("Bottom")
                            ButtonGroup.group: edgeGroup
                            checked: win.settings.edge === "bottom"
                            onToggled: if (checked)
                                win.settings.edge = "bottom"
                        }
                        RadioButton {
                            text: qsTr("Top")
                            ButtonGroup.group: edgeGroup
                            checked: win.settings.edge === "top"
                            onToggled: if (checked)
                                win.settings.edge = "top"
                        }
                    }
                }
            }

            GroupBox {
                title: qsTr("With windows")
                Layout.fillWidth: true

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 6

                    // One group for all three, so they are announced as one
                    // of three and the arrow keys move between them.
                    ButtonGroup {
                        id: modeGroup
                    }

                    // One button and one line of explanation for each way of
                    // sitting with windows.
                    Repeater {
                        model: [{
                                "value": "reserve",
                                "title": qsTr("Keep its own space"),
                                "detail": qsTr("Windows resize to leave room. The dock is always visible.")
                            }, {
                                "value": "front",
                                "title": qsTr("Stay in front"),
                                "detail": qsTr("Windows use the whole screen. The dock is always visible, drawn over them.")
                            }, {
                                "value": "autohide",
                                "title": qsTr("Hide when not in use"),
                                "detail": qsTr("Windows use the whole screen. The dock slides away, and comes back when the pointer rests on that edge.")
                            }]

                        ColumnLayout {
                            id: modeRow
                            /** <summary>One way of sitting with windows: its settings value, its title and its line of explanation.</summary> */
                            required property var modelData
                            spacing: 0
                            Layout.fillWidth: true

                            RadioButton {
                                text: modeRow.modelData.title
                                ButtonGroup.group: modeGroup
                                Accessible.description: modeRow.modelData.detail
                                checked: win.settings.mode === modeRow.modelData.value
                                onToggled: if (checked)
                                    win.settings.mode = modeRow.modelData.value
                            }
                            Label {
                                text: modeRow.modelData.detail
                                wrapMode: Text.WordWrap
                                // Already given to a screen reader as the
                                // button's description; without this it
                                // would be spoken twice.
                                Accessible.ignored: true
                                Layout.fillWidth: true
                                Layout.leftMargin: 30
                            }
                        }
                    }

                    // Off: only pinned applications have icons. A pinned one
                    // that is running keeps its icon and its mark.
                    CheckBox {
                        id: runningBox
                        text: qsTr("Show running applications that are not pinned")
                        Accessible.description: qsTr("When off, only pinned applications have icons. A pinned application that is running keeps its icon and its mark. An application can then only be pinned by dragging it onto the dock.")
                        Layout.topMargin: 6
                        checked: win.settings.showRunning
                        onToggled: win.settings.showRunning = checked
                    }
                    // In plain view, not in a tooltip, so it is there for
                    // someone using the keyboard as well.
                    Label {
                        text: qsTr("When this is off, an application can only be pinned by dragging it onto the dock.")
                        wrapMode: Text.WordWrap
                        // Already given to a screen reader as the tick box's
                        // description; without this it would be spoken twice.
                        Accessible.ignored: true
                        Layout.fillWidth: true
                        Layout.leftMargin: 30
                    }
                }
            }

            GroupBox {
                title: qsTr("Appearance")
                Layout.fillWidth: true

                GridLayout {
                    anchors.fill: parent
                    columns: 3
                    columnSpacing: 12
                    rowSpacing: 8

                    // The button at the left end of the dock that opens the
                    // menu of applications.
                    CheckBox {
                        id: startBox
                        text: qsTr("Show the start button")
                        Accessible.description: qsTr("A button at the left end of the dock that opens the menu of applications.")
                        Layout.columnSpan: 3
                        checked: win.settings.showStartButton
                        onToggled: win.settings.showStartButton = checked
                    }

                    Label {
                        text: qsTr("Background:")
                        wrapMode: Text.WordWrap
                        Layout.maximumWidth: win.width / 3
                        Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                    }
                    // How solid the strip behind the icons is. The icons
                    // themselves are not affected. Steps of 2, so the arrow
                    // keys cross the range in 50 presses and the default of
                    // 72 can still be reached.
                    Slider {
                        id: opacitySlider
                        Layout.fillWidth: true
                        Accessible.name: qsTr("Background opacity, in per cent")
                        Accessible.description: qsTr("0 is clear, 100 is solid. The icons are not affected.")
                        from: 0
                        to: 100
                        stepSize: 2
                        snapMode: Slider.SnapAlways
                        value: win.settings.backgroundOpacity
                        onMoved: win.settings.backgroundOpacity = value
                    }
                    Label {
                        text: qsTr("%1 per cent").arg(Math.round(win.settings.backgroundOpacity))
                        Accessible.ignored: true
                        Layout.minimumWidth: 110
                    }
                }
            }

            GroupBox {
                title: qsTr("Zoom")
                Layout.fillWidth: true

                GridLayout {
                    anchors.fill: parent
                    columns: 3
                    columnSpacing: 12
                    rowSpacing: 8

                    CheckBox {
                        id: zoomBox
                        text: qsTr("Zoom icons under the pointer")
                        Layout.columnSpan: 3
                        checked: win.settings.zoom
                        onToggled: win.settings.zoom = checked
                    }

                    Label {
                        text: qsTr("Icon size:")
                        wrapMode: Text.WordWrap
                        Layout.maximumWidth: win.width / 3
                        Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                    }
                    Slider {
                        id: baseSlider
                        Layout.fillWidth: true
                        Accessible.name: qsTr("Icon size in pixels")
                        from: win.settings.baseMinimum
                        to: win.settings.baseMaximum
                        stepSize: 1
                        snapMode: Slider.SnapAlways
                        value: win.settings.baseSize
                        onMoved: win.settings.baseSize = value
                    }
                    Label {
                        text: qsTr("%1 pixels").arg(Math.round(win.settings.baseSize))
                        // The slider gives its own value to a screen reader.
                        Accessible.ignored: true
                        Layout.minimumWidth: 110
                    }

                    Label {
                        text: qsTr("Size under the pointer:")
                        wrapMode: Text.WordWrap
                        enabled: win.settings.zoom
                        Layout.maximumWidth: win.width / 3
                        Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                    }
                    Slider {
                        id: maxSlider
                        Layout.fillWidth: true
                        // Greyed out, value kept, while the zoom is off.
                        enabled: win.settings.zoom
                        Accessible.name: qsTr("Size under the pointer in pixels")
                        // Never below the icon size: the settings refuse it, and
                        // the slider says so by not going there.
                        from: win.settings.baseSize
                        to: win.settings.maxMaximum
                        stepSize: 1
                        snapMode: Slider.SnapAlways
                        value: win.settings.maxSize
                        onMoved: win.settings.maxSize = value
                    }
                    Label {
                        text: qsTr("%1 pixels").arg(Math.round(win.settings.maxSize))
                        enabled: win.settings.zoom
                        Accessible.ignored: true
                        Layout.minimumWidth: 110
                    }

                    Label {
                        text: qsTr("Zoom reaches:")
                        wrapMode: Text.WordWrap
                        enabled: win.settings.zoom
                        Layout.maximumWidth: win.width / 3
                        Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                    }
                    Slider {
                        id: spreadSlider
                        Layout.fillWidth: true
                        enabled: win.settings.zoom
                        Accessible.name: qsTr("Zoom reaches, in pixels")
                        from: win.settings.spreadMinimum
                        to: win.settings.spreadMaximum
                        stepSize: 5
                        snapMode: Slider.SnapAlways
                        value: win.settings.spread
                        onMoved: win.settings.spread = value
                    }
                    Label {
                        text: qsTr("%1 pixels").arg(Math.round(win.settings.spread))
                        enabled: win.settings.zoom
                        Accessible.ignored: true
                        Layout.minimumWidth: 110
                    }
                }
            }

            GroupBox {
                title: qsTr("Swing")
                Layout.fillWidth: true

                GridLayout {
                    anchors.fill: parent
                    columns: 3
                    columnSpacing: 12
                    rowSpacing: 8

                    CheckBox {
                        id: swingBox
                        text: qsTr("Swing icons as the pointer passes")
                        Layout.columnSpan: 3
                        enabled: !win.animationsOff
                        // A disabled control is skipped by Tab, so the reason
                        // travels with the control for a screen reader.
                        Accessible.description: win.animationsOff ? animationsNote.text : ""
                        checked: win.settings.swing
                        onToggled: win.settings.swing = checked
                    }

                    Label {
                        id: animationsNote
                        // In plain view, not a tooltip, and only when it applies.
                        visible: win.animationsOff
                        text: qsTr("Animations are switched off for the desktop in System Settings, so icons will not swing. Your choice here is kept for when they are switched back on.")
                        wrapMode: Text.WordWrap
                        Accessible.ignored: true
                        Layout.columnSpan: 3
                        Layout.fillWidth: true
                    }

                    Label {
                        text: qsTr("How far it leans:")
                        wrapMode: Text.WordWrap
                        enabled: win.swingUsable
                        Layout.maximumWidth: win.width / 3
                        Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                    }
                    Slider {
                        id: leanSlider
                        Layout.fillWidth: true
                        enabled: win.swingUsable
                        Accessible.name: qsTr("How far it leans, in degrees")
                        from: win.settings.swingLeanMinimum
                        to: win.settings.swingLeanMaximum
                        stepSize: 1
                        snapMode: Slider.SnapAlways
                        value: win.settings.swingLean
                        onMoved: win.settings.swingLean = value
                    }
                    Label {
                        text: qsTr("%1 degrees").arg(Math.round(win.settings.swingLean))
                        enabled: win.swingUsable
                        Accessible.ignored: true
                        Layout.minimumWidth: 110
                    }

                    Label {
                        text: qsTr("One swing takes:")
                        wrapMode: Text.WordWrap
                        enabled: win.swingUsable
                        Layout.maximumWidth: win.width / 3
                        Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                    }
                    Slider {
                        id: periodSlider
                        Layout.fillWidth: true
                        enabled: win.swingUsable
                        // The slider works in milliseconds; what is shown and
                        // spoken is seconds, so the two never disagree.
                        Accessible.name: qsTr("One swing takes")
                        Accessible.description: periodLabel.text
                        from: win.settings.swingPeriodMinimum
                        to: win.settings.swingPeriodMaximum
                        stepSize: 50
                        snapMode: Slider.SnapAlways
                        value: win.settings.swingPeriod
                        onMoved: win.settings.swingPeriod = value
                    }
                    Label {
                        id: periodLabel
                        text: qsTr("%1 seconds").arg((win.settings.swingPeriod / 1000).toFixed(2))
                        enabled: win.swingUsable
                        Accessible.ignored: true
                        Layout.minimumWidth: 110
                    }

                    Label {
                        text: qsTr("Settles:")
                        wrapMode: Text.WordWrap
                        enabled: win.swingUsable
                        Layout.maximumWidth: win.width / 3
                        Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                    }
                    Slider {
                        id: dampingSlider
                        Layout.fillWidth: true
                        enabled: win.swingUsable
                        // The raw number means little to anyone, so a screen
                        // reader is told what it does instead.
                        Accessible.name: qsTr("Settles")
                        Accessible.description: qsTr("Further right settles sooner. Now %1.").arg(settlesLabel.text)
                        from: win.settings.swingDampingMinimum
                        to: win.settings.swingDampingMaximum
                        stepSize: 0.01
                        snapMode: Slider.SnapAlways
                        value: win.settings.swingDamping
                        onMoved: win.settings.swingDamping = value
                    }
                    Label {
                        id: settlesLabel
                        // Two whole strings, not one with a bracketed plural, so it
                        // reads properly and can be translated properly.
                        text: win.visibleSwings() === 1 ? qsTr("after about 1 swing") : qsTr("after about %1 swings").arg(win.visibleSwings())
                        enabled: win.swingUsable
                        Accessible.ignored: true
                        Layout.minimumWidth: 110
                    }
                }
            }

            CheckBox {
                text: qsTr("Start when I log in")
                checked: win.settings.startWithSession
                onToggled: win.settings.startWithSession = checked
            }

            GroupBox {
                title: qsTr("About")
                Layout.fillWidth: true

                RowLayout {
                    anchors.fill: parent
                    spacing: 14

                    /**
                     * <summary>The application icon, drawn from circles and not loaded from a file.</summary>
                     * <remarks>
                     * Drawn to the same formula as data/icons/wobbledock.svg,
                     * so the window needs no image file and no image plugin
                     * to show it. The figures below are that file's, in its
                     * own 256 by 256 units: a black disc 240 across, fourteen
                     * dots on a circle of radius 80, and a centre dot 72
                     * across. Change both together; the formula is explained
                     * in that file.
                     * </remarks>
                     */
                    Item {
                        id: mark
                        /** <summary>Edge of the icon, in pixels. Everything inside is a fraction of this.</summary> */
                        readonly property real edge: 64
                        /** <summary>One unit of the icon's own 256 by 256 drawing, in pixels.</summary> */
                        readonly property real unit: edge / 256
                        implicitWidth: edge
                        implicitHeight: edge
                        // Decoration: the name beside it says the same thing.
                        Accessible.ignored: true

                        Rectangle {
                            anchors.centerIn: parent
                            width: 240 * mark.unit
                            height: width
                            radius: width / 2
                            color: "#000000"
                        }
                        /** <summary>How many dots the ring has. The same number as in the icon file.</summary> */
                        readonly property int dots: 14

                        /**
                         * <summary>The ring: dots on a circle, the top one largest, falling away by the curve the dock's zoom uses.</summary>
                         */
                        Repeater {
                            model: mark.dots
                            Rectangle {
                                /** <summary>Which dot this is, from 0 at the top, going clockwise.</summary> */
                                required property int index
                                /** <summary>Where the dot sits on the ring, in radians: 0 points right, so the top dot is at minus a quarter turn.</summary> */
                                readonly property real angle: -Math.PI / 2 + 2 * Math.PI * index / mark.dots
                                /** <summary>How far round from the top the dot is, the short way: 0 at the top, 1 at the bottom.</summary> */
                                readonly property real fromTop: Math.min(index, mark.dots - index) / (mark.dots / 2)
                                /** <summary>The dot's radius in pixels: 6.5 units at the bottom, 19 at the top, by the cosine squared of a quarter turn times fromTop.</summary> */
                                readonly property real dotRadius: (6.5 + 12.5 * Math.pow(Math.cos(Math.PI * fromTop / 2), 2)) * mark.unit
                                x: mark.edge / 2 + 80 * mark.unit * Math.cos(angle) - dotRadius
                                y: mark.edge / 2 + 80 * mark.unit * Math.sin(angle) - dotRadius
                                width: 2 * dotRadius
                                height: width
                                radius: dotRadius
                                color: "#f57c00"
                            }
                        }
                        Rectangle {
                            anchors.centerIn: parent
                            width: 72 * mark.unit
                            height: width
                            radius: width / 2
                            color: "#f57c00"
                        }
                    }

                    ColumnLayout {
                        spacing: 2
                        Layout.fillWidth: true

                        Label {
                            text: qsTr("Wobbledock")
                            font.bold: true
                        }
                        Label {
                            text: qsTr("Version %1").arg(Qt.application.version)
                        }
                        Label {
                            text: qsTr("An animated application dock for KDE Plasma.")
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: 4
                spacing: 8

                Button {
                    text: qsTr("Defaults")
                    Accessible.description: defaultsNote.text
                    onClicked: win.settings.resetSizesAndPlacement()
                }
                Button {
                    text: qsTr("Open settings file")
                    onClicked: Qt.openUrlExternally(win.settings.fileUrl)
                }
                Item {
                    Layout.fillWidth: true
                }
                Button {
                    text: qsTr("Close")
                    onClicked: win.close()
                }
            }

            Label {
                id: defaultsNote
                // In plain view, not in a tooltip: a tooltip is never seen by
                // someone using the keyboard.
                text: qsTr("Defaults puts back the sizes, the position, the screen, how the dock sits with windows, the background, the start button, the showing of running applications, and the zoom and swing. Your pinned applications are not changed.")
                wrapMode: Text.WordWrap
                // Given to a screen reader as the button's description.
                Accessible.ignored: true
                Layout.fillWidth: true
            }
        }
    }

    // A slider stops following its binding once it has been dragged, so the
    // sliders are put right by hand whenever a value changes from elsewhere:
    // the Defaults button, the settings file, or one size pushing another.
    Connections {
        target: win.settings
        function onBaseSizeChanged() {
            baseSlider.value = win.settings.baseSize;
        }
        function onMaxSizeChanged() {
            maxSlider.value = win.settings.maxSize;
        }
        function onSpreadChanged() {
            spreadSlider.value = win.settings.spread;
        }
        function onScreenChanged() {
            screenBox.currentIndex = Math.max(0, screenBox.indexOfValue(win.settings.screen));
        }
        function onSwingLeanChanged() {
            leanSlider.value = win.settings.swingLean;
        }
        function onSwingPeriodChanged() {
            periodSlider.value = win.settings.swingPeriod;
        }
        function onSwingDampingChanged() {
            dampingSlider.value = win.settings.swingDamping;
        }
        function onBackgroundOpacityChanged() {
            opacitySlider.value = win.settings.backgroundOpacity;
        }
        // A tick box stops following its binding once it has been clicked,
        // just as a slider does once dragged.
        function onShowRunningChanged() {
            runningBox.checked = win.settings.showRunning;
        }
        function onShowStartButtonChanged() {
            startBox.checked = win.settings.showStartButton;
        }
    }
}
