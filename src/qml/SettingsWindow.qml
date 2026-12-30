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
 * Since 3.3.0 the settings are in five sections, Placement, Appearance,
 * Effects, Docklets and About, chosen from a list down the left with a
 * picture and a name for each, so that none is a long scroll. The list is
 * one stop for the Tab key and the up and down arrows move through it; a
 * screen reader hears it as page tabs. Add a dock is at its foot. Beside
 * it, and so always in view, are the line saying changes are saved at once
 * and, once there is more than one dock, the dock chooser with Remove,
 * since it then says whose settings these are; it is a named group, though
 * not a group box, to save room. With one dock it is hidden and the list
 * takes the keyboard when the window opens. Below the section showing,
 * also always in view, are Defaults, with a line saying what it puts back,
 * Open settings file and Close. The section's name stands above it as a
 * heading.
 * Control and Page Down or Page Up move between the sections from
 * anywhere, as do Control and Tab, and the keyboard goes to the list. Each
 * section's page is a pane named after it. The paragraph saying each dock
 * has its own settings moved to About to make the room, and is also the
 * dock chooser's description, a decision taken after the accessibility
 * review of 1st December 2026.
 *
 * The window must not be given the dock as its parent window: the dock is a
 * layer shell surface, which an ordinary window cannot be attached to.
 *
 * Since there can be several docks, the window is for one of them at a time
 * and says which. There is one window for all of them (since 3.3.0):
 * choosing another dock in the box moves it to that dock's settings in
 * place. Adding a dock, removing this one and moving to another are asked
 * for by signal and carried out by whoever owns the docks. Running
 * applications are a box of three choices, and which side icons swing from
 * a box of five. Where the dock sits along its edge is a slider under
 * "Where the dock sits". A clock is a tick box under "Docklets", with a box
 * for which end it sits at and a box for how it is drawn, beside the other
 * docklets: the show desktop button, the system tray and the notifications
 * bell, each with a box for its end. The glow and the hop are under "Under
 * the pointer".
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
    /** <summary>The settings store: the docks in use, and whether the settings file may be written. Used by the "Docks" part of the window.</summary> */
    required property QtObject store
    /** <summary>The updater, for the Updates box in About. Null when the window is made without one; the box is then hidden.</summary> */
    property QtObject updater: null

    /** <summary>What this dock's screen edge means for the words used here: a dock on a side edge has a top end and a bottom end where others have a left and a right (PLAN.md section 22.7).</summary> */
    DockEdge {
        id: edgeWords
        edge: win.settings.edge
    }
    /** <summary>Where this window's dock is in the store's list, from 0; -1 if it is no longer there.</summary> */
    readonly property int dockIndex: store.docks.indexOf(settings)

    /** <summary>The user chose "Add a dock". Whoever owns the docks adds one and shows its settings.</summary> */
    signal addDockRequested
    /** <summary>The user chose "Remove this dock". Whoever owns the docks takes this window's dock out of use.</summary> */
    signal removeDockRequested
    /** <summary>Whether the controls beside the list have been made once already. The first making takes the keyboard; later ones only if it was there.</summary> */
    property bool builtOnce: false
    /** <summary>Whether the keyboard was among the controls beside the list when they were last made afresh, so the new chooser should take it.</summary> */
    property bool focusWasBeside: false

    /**
     * <summary>The user chose another dock in the box. Whoever owns the docks moves this window to that dock's settings, which makes the controls afresh.</summary>
     * <param name="index">The chosen dock's place in the store's list, from 0.</param>
     */
    signal otherDockRequested(int index)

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
    /** <summary>The item holding everything the window shows, its background included, for the test option that saves a picture of it.</summary> */
    readonly property Item pictureTarget: main
    /** <summary>Which tab shows, from 0: Placement, Appearance, Effects, Docklets, About. The test option that saves pictures steps through them.</summary> */
    property alias currentTab: tabs.currentIndex
    /** <summary>How many tabs there are.</summary> */
    readonly property int tabCount: tabs.count

    /**
     * <summary>A box for which end of the dock a docklet sits at.</summary>
     * <remarks>
     * Shows the setting's value and says when a choice is made; the owner
     * stores it. Follows the value when it changes from elsewhere, since a
     * box stops following its binding once a choice has been made in it.
     * The words follow the dock's edge: left and right, or on a side edge
     * top and bottom.
     * </remarks>
     */
    component PlaceBox: ComboBox {
        /** <summary>The setting's value now: "right" or "left".</summary> */
        property string place: "right"
        /** <summary>Whether the dock is on a side edge, which changes the words.</summary> */
        property bool turned: false
        /** <summary>The two choices, in the order shown, by the names the settings use.</summary> */
        readonly property var choices: ["right", "left"]
        /** <summary>A choice was made in the box.</summary> <param name="value">"right" or "left".</param> */
        signal chosen(string value)

        model: turned ? [qsTr("The bottom end"), qsTr("The top end")] : [qsTr("The right end"), qsTr("The left end")]
        currentIndex: Math.max(0, choices.indexOf(place))
        /** <summary>A new list of words puts the box back on its first entry: it is set right again.</summary> */
        onModelChanged: currentIndex = Math.max(0, choices.indexOf(place))
        /** <summary>Follows a change made elsewhere.</summary> */
        onPlaceChanged: currentIndex = Math.max(0, choices.indexOf(place))
        /** <summary>Passes the choice on.</summary> */
        onActivated: index => chosen(choices[index])
        // A greyed out box is passed over by Tab, so its reason travels with it.
        Accessible.description: enabled ? "" : qsTr("Tick the box above to choose where it sits.")
    }

    // Says which dock it is for once there is more than one.
    title: store.docks.length > 1 ? qsTr("Wobbledock Settings, dock %1").arg(settings.number) : qsTr("Wobbledock Settings")
    width: 860
    // One height for every tab, so the window does not jump as tabs are
    // changed: 900 pixels, or less on a screen with less room, when a
    // tab's contents scroll. Wide enough that the docklets go two to a row.
    height: Math.min(900, Screen.desktopAvailableHeight > 0 ? Screen.desktopAvailableHeight - 60 : 900)
    minimumWidth: 700
    minimumHeight: 320
    visible: true

    /**
     * <summary>A wait in milliseconds in words, for beside the autohide sliders.</summary>
     * <param name="ms">The wait, in whole milliseconds.</param>
     * <returns>"At once" for nought, "1 second" for a thousand, otherwise the seconds as a plain number, such as "0.15 seconds". Two whole strings, never "second(s)" (docs/GOTCHAS.md 40).</returns>
     */
    function waitWords(ms) {
        if (ms <= 0)
            return qsTr("At once");
        if (ms === 1000)
            return qsTr("1 second");
        // Whole milliseconds over a thousand print exactly, as 0.15 or 2.5.
        return qsTr("%1 seconds").arg(String(Math.round(ms) / 1000));
    }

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
     * Does nothing for an item that is not on one of the tabs.
     * </remarks>
     */
    function reveal(item) {
        if (!item)
            return;
        let view = null;
        for (let p = item.parent; p; p = p.parent) {
            if (p.objectName === "settingsPage") {
                view = p;
                break;
            }
        }
        const flick = view ? view.contentItem : null;
        if (!flick || !flick.contentItem)
            return;
        const top = item.mapToItem(flick.contentItem, 0, 0).y - 8;
        const bottom = top + item.height + 16;
        if (top < flick.contentY)
            flick.contentY = Math.max(0, top);
        else if (bottom > flick.contentY + flick.height)
            flick.contentY = Math.max(0, bottom - flick.height);
    }

    onActiveFocusItemChanged: reveal(activeFocusItem)

    /**
     * <summary>Shows a section and puts the keyboard on the list of sections.</summary>
     * <param name="index">The tab, from 0.</param>
     * <remarks>Used by the tab shortcuts. Without moving the keyboard, a control on the tab being hidden would lose it to nothing, and a screen reader would not say which tab is now showing.</remarks>
     */
    function showTab(index) {
        tabs.currentIndex = index;
        tabs.forceActiveFocus();
    }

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
    /** <summary>Control and Page Down, or Control and Tab, goes to the next tab, round to the first.</summary> */
    Shortcut {
        sequences: [StandardKey.NextChild, "Ctrl+PgDown"]
        onActivated: win.showTab((tabs.currentIndex + 1) % tabs.count)
    }
    /** <summary>Control and Page Up, or Control, Shift and Tab, goes to the tab before, round to the last.</summary> */
    Shortcut {
        sequences: [StandardKey.PreviousChild, "Ctrl+PgUp"]
        onActivated: win.showTab((tabs.currentIndex + tabs.count - 1) % tabs.count)
    }

    // Everything the window shows: the list of sections down the left, and
    // beside it what applies to every section at the top, the section
    // showing, and the buttons that act on the whole dock at the foot.
    RowLayout {
        id: main
        anchors.fill: parent
        spacing: 0

        // The list of sections, on a panel of its own down the left. A pane,
        // so the style draws it in the theme's own colours, light or dark.
        Pane {
            Layout.fillHeight: true
            Layout.preferredWidth: 200
            padding: 0

            // The panel's edge: a thin line in the theme's own colour.
            Rectangle {
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                width: 1
                color: win.palette.mid
            }

            /**
             * <summary>The sections, each with a picture and a name. Choosing one shows its settings beside the list.</summary>
             * <remarks>
             * One stop for the Tab key; the up and down arrows then move
             * between the sections, and the section follows at once. For a
             * screen reader it is a list of page tabs, each saying whether
             * it is the one showing. The pictures are the desktop's own,
             * from its icon theme.
             * </remarks>
             */
            ListView {
                id: tabs
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.bottom: addDockButton.top
                anchors.margins: 10
                spacing: 4
                interactive: false
                activeFocusOnTab: true
                keyNavigationEnabled: true
                highlightMoveDuration: 0
                Accessible.role: Accessible.PageTabList
                Accessible.name: qsTr("Sections")
                Accessible.description: qsTr("Up and down arrows move between the sections. Control and Page Down or Page Up do too, from anywhere in the window.")
                model: [{
                        "name": qsTr("Placement"),
                        "icon": "preferences-desktop-display"
                    }, {
                        "name": qsTr("Appearance"),
                        "icon": "preferences-desktop-theme"
                    }, {
                        "name": qsTr("Effects"),
                        "icon": "preferences-desktop-effects"
                    }, {
                        "name": qsTr("Docklets"),
                        "icon": "applications-utilities"
                    }, {
                        "name": qsTr("About"),
                        "icon": "help-about"
                    }]

                // One section: its picture and its name, marked when it is
                // the one showing, and outlined when the list has the keyboard.
                delegate: ItemDelegate {
                    required property int index
                    required property var modelData

                    /** <summary>Whether this is the section showing.</summary> */
                    readonly property bool current: ListView.isCurrentItem
                    /** <summary>The theme's text colour, from which the marks below are drawn.</summary> */
                    readonly property color ink: palette.windowText

                    width: ListView.view.width
                    // Grows with the text size, never below 44 pixels.
                    height: Math.max(44, implicitHeight)
                    text: modelData.name
                    icon.name: modelData.icon
                    icon.width: 28
                    icon.height: 28
                    // The section showing is marked by a shade, bold text in
                    // the ordinary text colour, and a bar at its left edge in
                    // that colour: not by the theme's highlight, whose white
                    // text on light blue is too faint to read (accessibility
                    // review of 1st December 2026).
                    font.bold: current
                    leftPadding: 14
                    // The list takes the keyboard, not each row.
                    focusPolicy: Qt.NoFocus
                    Accessible.role: Accessible.PageTab
                    Accessible.name: modelData.name
                    Accessible.selected: current
                    // Told to a screen reader as focused while the list has the
                    // keyboard, so that moving with the arrows is announced.
                    Accessible.focusable: true
                    Accessible.focused: current && tabs.activeFocus
                    /** <summary>Shows this section and puts the keyboard on the list, so a control on the page being hidden does not take the keyboard with it.</summary> */
                    onClicked: win.showTab(index)

                    background: Rectangle {
                        radius: 6
                        color: Qt.rgba(parent.ink.r, parent.ink.g, parent.ink.b, parent.current ? 0.12 : parent.hovered ? 0.06 : 0)

                        // The bar at the left edge of the section showing.
                        Rectangle {
                            visible: parent.parent.current
                            x: 3
                            anchors.verticalCenter: parent.verticalCenter
                            width: 4
                            height: parent.height - 16
                            radius: 2
                            color: parent.parent.ink
                        }
                    }

                    // The keyboard's place: an outline in the text colour round
                    // the section showing, while the list has the keyboard.
                    Rectangle {
                        anchors.fill: parent
                        visible: tabs.activeFocus && parent.current
                        color: "transparent"
                        border.width: 2
                        border.color: parent.ink
                        radius: 6
                    }
                }
            }

            // Says, to a screen reader, which dock's settings are now
            // showing after a move in place. Outside the controls that are
            // made afresh, so it is there to speak. Takes no room.
            Label {
                id: switchNote
                width: 0
                height: 0
                clip: true
                Accessible.role: Accessible.AlertMessage
                Accessible.name: text
            }

            // Asks whoever owns the docks for one more. At the foot of the
            // list so it is in reach whether or not the dock chooser shows.
            // After the list in the file, so the keyboard and a screen
            // reader meet it after the list, as it is seen.
            Button {
                id: addDockButton
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                anchors.margins: 10
                text: qsTr("Add a dock")
                icon.name: "list-add"
                enabled: win.store.writable
                Accessible.description: qsTr("Adds a dock and shows its settings in this window. A dock removed earlier comes back as it was; otherwise a new, empty dock appears on an edge without one. Each dock has its own settings and its own pinned applications.")
                onClicked: win.addDockRequested()
            }

        }

        // Beside the list: the line about saving, the dock chooser, the
        // section showing, and the buttons. On a pane, as the list is, so
        // the style draws the whole window in the theme's own colours.
        Pane {
            Layout.fillWidth: true
            Layout.fillHeight: true
            padding: 18

            // Everything beside the list, made afresh for each dock (see
            // bodyComponent).
            Loader {
                id: body
                anchors.fill: parent
                sourceComponent: bodyComponent
            }
        }
    }

    /**
     * <summary>Everything beside the list of sections: the line about saving, the dock chooser, the section showing, and the buttons.</summary>
     * <remarks>
     * Made afresh whenever the window is moved to another dock's settings,
     * so that every control starts from that dock's values. Moving the
     * controls over by their bindings alone would not do: a control that
     * has been used has let go of its binding (a slider dragged, a box
     * ticked, a screen edge chosen), and would go on showing the other
     * dock's value. The list of sections is outside it, so the section
     * showing stays the same.
     * </remarks>
     */
    Component {
        id: bodyComponent

        ColumnLayout {
            spacing: 10

            Label {
                // Said before anything is touched, because the dock may move
                // to another screen or slide out of sight at one key press.
                text: qsTr("Changes take effect straight away and are saved as you make them.")
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }

            // Said plainly and first when it applies, since nothing below
            // will be kept. Marked as an alert so that a screen reader says
            // it without being taken to it.
            Label {
                id: savingNote
                visible: !win.store.writable
                text: qsTr("The settings file could not be copied aside, so nothing is being saved this time. Changes made here last until the dock closes.")
                wrapMode: Text.WordWrap
                font.bold: true
                Accessible.role: Accessible.AlertMessage
                Accessible.name: text
                Layout.fillWidth: true
            }

            // Which dock this window is for, the way to another dock's
            // settings, and adding and removing docks.
            // No group box: two rows, so the section starts high in the
            // window. Still a named group for a screen reader. Shown only
            // when there is a choice to make: with one dock there is
            // nothing to choose or remove, so it gives its room to the
            // section (the owner, 1st December 2026). It also shows when
            // nothing is being saved, to say why docks cannot change.
            Item {
                id: docksBlock
                visible: win.store.docks.length > 1 || !win.store.writable
                Layout.fillWidth: true
                implicitHeight: docksParts.implicitHeight
                Accessible.role: Accessible.Grouping
                Accessible.name: qsTr("Docks")

                // The parts of the group, one under another.
                ColumnLayout {
                    id: docksParts
                    anchors.fill: parent
                    spacing: 8

                    // The dock chooser with its label and its button.
                    RowLayout {
                        spacing: 12
                        Layout.fillWidth: true

                        // Says what the box beside it shows.
                        Label {
                            text: qsTr("These settings are for:")
                            wrapMode: Text.WordWrap
                            Layout.maximumWidth: win.width / 3
                        }
                        // Choosing a dock moves this window to its settings at once, in
                        // place: only the controls beside the list are made again, so the
                        // window does not close, move or lose its section. Since 3.3.0;
                        // before, a button beside the box opened another window.
                        ComboBox {
                            id: dockBox
                            Layout.fillWidth: true
                            Accessible.name: qsTr("Dock these settings are for")
                            // When nothing is being saved, the warning at the
                            // top of the window travels with the control the
                            // keyboard starts on, so that it is heard.
                            Accessible.description: (win.store.writable ? "" : savingNote.text + " ") + qsTr("Choose a dock from the list, or move to it with the arrow keys and press Enter, to show its settings in this window. Each dock has its own settings and its own pinned applications.")
                            /**
                             * <summary>Takes the keyboard when the window opens, so Tab starts from the top and the dock the window is for is what gets read; with one dock, when this is hidden, the list of sections takes it instead.</summary>
                             * <remarks>When the controls are made afresh for another dock, it takes the keyboard only if the keyboard was among the old ones; after Add a dock, for one, the keyboard stays on that button (accessibility review of 1st December 2026).</remarks>
                             */
                            Component.onCompleted: {
                                const first = !win.builtOnce;
                                win.builtOnce = true;
                                if (!first && !win.focusWasBeside)
                                    return;
                                if (docksBlock.visible)
                                    forceActiveFocus();
                                else
                                    tabs.forceActiveFocus();
                            }
                            model: win.store.docks.map(d => qsTr("Dock %1").arg(d.number))
                            currentIndex: win.dockIndex
                            /**
                             * <summary>Moves this window to the dock showing in the box, if it is another.</summary>
                             * <remarks>
                             * Only on a deliberate choice: a pick from the open list, or Enter
                             * on the closed box. The arrow keys on a closed box change its
                             * value at every press, and moving there must not swap the
                             * settings under someone who is only looking (accessibility
                             * review of 1st December 2026). A box left without a choice goes
                             * back to the dock showing.
                             * </remarks>
                             */
                            function choose() {
                                if (currentIndex >= 0 && currentIndex !== win.dockIndex)
                                    win.otherDockRequested(currentIndex);
                            }
                            /** <summary>A pick from the open list is a choice.</summary> */
                            onActivated: {
                                if (popup.visible)
                                    choose();
                            }
                            Keys.onReturnPressed: choose()
                            Keys.onEnterPressed: choose()
                            /** <summary>Left without a choice: back to the dock showing.</summary> */
                            onActiveFocusChanged: {
                                if (!activeFocus && !popup.visible)
                                    currentIndex = win.dockIndex;
                            }
                        }
                    }

                    // Said while the box shows a dock other than the one
                    // whose settings these are, so the way to go there is
                    // in plain view.
                    Label {
                        visible: dockBox.currentIndex >= 0 && dockBox.currentIndex !== win.dockIndex
                        text: qsTr("Press Enter to show the settings of the dock chosen above.")
                        wrapMode: Text.WordWrap
                        Accessible.ignored: true
                        Layout.fillWidth: true
                    }

                    // Removing. Adding is at the foot of the list of
                    // sections, where it is always in reach.
                    RowLayout {
                        spacing: 12
                        Layout.fillWidth: true

                        // Asks for this window's dock to be taken out of use.
                        Button {
                            text: qsTr("Remove this dock")
                            enabled: win.store.writable && win.store.docks.length > 1
                            Accessible.description: qsTr("Takes this dock away and shows the first dock's settings in this window. Its settings and pinned applications are kept, and adding a dock later brings it back as it was.")
                            onClicked: win.removeDockRequested()
                        }
                    }

                    // Why neither Add a dock nor Remove this dock can be
                    // used, when nothing is being saved: a dock added or
                    // removed would not last.
                    Label {
                        visible: !win.store.writable
                        text: qsTr("Docks cannot be added or removed while nothing is being saved.")
                        wrapMode: Text.WordWrap
                        Layout.fillWidth: true
                    }
                }
            }

            // The name of the section showing, as a heading above it.
            Label {
                text: tabs.model[tabs.currentIndex].name
                font.bold: true
                font.pointSize: Application.font.pointSize * 1.4
                Accessible.role: Accessible.Heading
                Layout.topMargin: 4
            }

            // The section showing. Only it is in the Tab key's round, since the
            // others are hidden.
            StackLayout {
                id: pages
                currentIndex: tabs.currentIndex
                Layout.fillWidth: true
                Layout.fillHeight: true

                // The "Placement" tab.
                ScrollView {
                    id: placementPage
                    /** <summary>Marks a tab's scrolling page, for reveal().</summary> */
                    objectName: "settingsPage"
                    // Qt has no role for a tab's panel; a named pane is the nearest.
                    Accessible.role: Accessible.Pane
                    Accessible.name: qsTr("Placement")
                    clip: true
                    contentWidth: availableWidth

                    ColumnLayout {
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.top: parent.top
                        anchors.topMargin: 12
                        spacing: 12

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
                                    Component.onCompleted: currentIndex = Math.max(0, indexOfValue(win.settings.screen))
                                    onActivated: win.settings.screen = currentValue
                                }

                                Label {
                                    text: qsTr("Screen edge:")
                                    wrapMode: Text.WordWrap
                                    Layout.maximumWidth: win.width / 3
                                    Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                                }
                                GridLayout {
                                    columns: 2
                                    columnSpacing: 16
                                    rowSpacing: 4
                                    // Announced as a group, so the four edges are not read
                                    // out with nothing to say what they are. Two to a row,
                                    // so that all four fit a narrow window and large
                                    // text. Called
                                    // the screen edge, not the position, which is what the
                                    // slider below sets.
                                    Accessible.role: Accessible.Grouping
                                    Accessible.name: qsTr("Screen edge")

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
                                    // A dock on a side edge runs down the screen from the top.
                                    RadioButton {
                                        text: qsTr("Left")
                                        ButtonGroup.group: edgeGroup
                                        checked: win.settings.edge === "left"
                                        /** <summary>Puts this dock on the left edge.</summary> */
                                        onToggled: if (checked)
                                            win.settings.edge = "left"
                                    }
                                    // The same, on the right edge.
                                    RadioButton {
                                        text: qsTr("Right")
                                        ButtonGroup.group: edgeGroup
                                        checked: win.settings.edge === "right"
                                        /** <summary>Puts this dock on the right edge.</summary> */
                                        onToggled: if (checked)
                                            win.settings.edge = "right"
                                    }
                                }

                                // Says what the slider beside it sets.
                                Label {
                                    text: qsTr("Along the edge:")
                                    wrapMode: Text.WordWrap
                                    Layout.maximumWidth: win.width / 3
                                    Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                                }
                                // The slider and, beside it, where it stands in words.
                                RowLayout {
                                    spacing: 12
                                    Layout.fillWidth: true

                                    // Where the dock sits along its edge. Steps of 2, so
                                    // the arrow keys cross the range in 50 presses and the
                                    // middle and both ends can be reached exactly.
                                    Slider {
                                        id: positionSlider
                                        Layout.fillWidth: true
                                        Accessible.name: qsTr("Along the edge, in per cent")
                                        Accessible.description: (edgeWords.turned ? qsTr("Where the dock sits along its screen edge. 0 is the top end, 50 is the middle, 100 is the bottom end.") : qsTr("Where the dock sits along its screen edge. 0 is the left end, 50 is the middle, 100 is the right end.")) + " " + qsTr("The dock moves as you adjust this. At the ends it stops short of the corner by the room its icons need to grow, and a dock too long to move stays in the middle. Two docks on one edge can be set apart with this.")
                                        from: 0
                                        to: 100
                                        stepSize: 2
                                        snapMode: Slider.SnapAlways
                                        value: win.settings.position
                                        onMoved: win.settings.position = value
                                    }
                                    // In plain view for someone using the pointer; a
                                    // screen reader has the slider's own value.
                                    Label {
                                        text: win.settings.position === 0 ? (edgeWords.turned ? qsTr("Top end") : qsTr("Left end")) : win.settings.position === 50 ? qsTr("Middle") : win.settings.position === 100 ? (edgeWords.turned ? qsTr("Bottom end") : qsTr("Right end")) : qsTr("%1 per cent").arg(Math.round(win.settings.position))
                                        Accessible.ignored: true
                                        Layout.minimumWidth: 110
                                    }
                                }

                                // Says what the slider beside it sets.
                                Label {
                                    text: qsTr("From the edge:")
                                    wrapMode: Text.WordWrap
                                    Layout.maximumWidth: win.width / 3
                                    Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                                }
                                // The slider and, beside it, the gap in words.
                                RowLayout {
                                    spacing: 12
                                    Layout.fillWidth: true

                                    // How far the dock stands off its screen edge. Steps
                                    // of 2, so the default of 6 can be reached exactly.
                                    Slider {
                                        id: edgeDistanceSlider
                                        Layout.fillWidth: true
                                        Accessible.name: qsTr("From the edge, in pixels")
                                        Accessible.description: qsTr("How far the dock stands off its screen edge. 0 means the dock touches the edge. The gap between the dock and the edge counts as part of the dock: a hiding dock stays out while the pointer is in it, and clicks in the gap go to the dock, not to a window behind it.")
                                        from: win.settings.edgeDistanceMinimum
                                        to: win.settings.edgeDistanceMaximum
                                        stepSize: 2
                                        snapMode: Slider.SnapAlways
                                        value: win.settings.edgeDistance
                                        onMoved: win.settings.edgeDistance = value
                                    }
                                    // In plain view for someone using the pointer; a
                                    // screen reader has the slider's own value.
                                    Label {
                                        text: win.settings.edgeDistance === 0 ? qsTr("Touching") : win.settings.edgeDistance === 1 ? qsTr("1 pixel") : qsTr("%1 pixels").arg(Math.round(win.settings.edgeDistance))
                                        Accessible.ignored: true
                                        Layout.minimumWidth: 110
                                    }
                                }
                                // An empty first cell, so the note below sits under the
                                // slider. A cell asked for by column alone is placed in
                                // the first row, over the screen box.
                                Item {}
                                // Said in plain view, not only to a screen reader.
                                Label {
                                    text: qsTr("The gap between the dock and the edge counts as part of the dock: the pointer there keeps a hiding dock out, and clicks there go to the dock, not to a window behind it.")
                                    wrapMode: Text.WordWrap
                                    Layout.fillWidth: true
                                    Accessible.ignored: true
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
                                            // On X11 the window manager only keeps space on an edge
                                            // of the whole screen area (PLAN.md section 25.11 item 2).
                                            "detail": qsTr("Windows resize to leave room. The dock is always visible.") + (Platform.x11 ? " " + qsTr("On this desktop a dock can only keep space on an edge that no other screen touches; elsewhere it stays in front instead.") : "")
                                        }, {
                                            "value": "front",
                                            "title": qsTr("Stay in front"),
                                            "detail": qsTr("Windows use the whole screen. The dock is always visible, drawn over them.")
                                        }, {
                                            "value": "behind",
                                            "title": qsTr("Stay behind windows"),
                                            "detail": qsTr("Windows use the whole screen and are drawn over the dock, so a window that covers it hides it completely: move or minimise the window, or show the desktop, to reach it. While you use it, it comes to the front, and goes back behind when you move away.")
                                        }, {
                                            "value": "autohide",
                                            "title": qsTr("Hide when not in use"),
                                            "detail": qsTr("Windows use the whole screen. The dock slides away, and comes back when the pointer rests on that edge. The two waits below set how long each takes.")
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

                                // The two waits of "Hide when not in use". Shown in every
                                // mode so they can be found, and greyed out in the others.
                                GridLayout {
                                    columns: 2
                                    columnSpacing: 12
                                    rowSpacing: 8
                                    Layout.fillWidth: true
                                    Layout.leftMargin: 30
                                    enabled: win.settings.mode === "autohide"

                                    Label {
                                        text: qsTr("Wait before showing:")
                                        wrapMode: Text.WordWrap
                                        Layout.maximumWidth: win.width / 3
                                        Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                                    }
                                    RowLayout {
                                        spacing: 12
                                        Layout.fillWidth: true

                                        // Steps of 50, so the default of 150 can be reached.
                                        Slider {
                                            id: showDelaySlider
                                            Layout.fillWidth: true
                                            Accessible.name: qsTr("Wait before showing, in milliseconds")
                                            // A greyed out slider is passed over by Tab, so its reason travels with it.
                                            Accessible.description: (enabled ? "" : qsTr("Choose Hide when not in use above to change this.") + " ") + qsTr("How long the pointer must rest on the screen edge before a hidden dock comes out. 0 means it comes out at once.")
                                            from: win.settings.showDelayMinimum
                                            to: win.settings.showDelayMaximum
                                            stepSize: 50
                                            snapMode: Slider.SnapAlways
                                            value: win.settings.showDelay
                                            onMoved: win.settings.showDelay = value
                                        }
                                        Label {
                                            text: win.waitWords(win.settings.showDelay)
                                            Accessible.ignored: true
                                            Layout.minimumWidth: 110
                                        }
                                    }

                                    Label {
                                        text: qsTr("Wait before hiding:")
                                        wrapMode: Text.WordWrap
                                        Layout.maximumWidth: win.width / 3
                                        Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                                    }
                                    RowLayout {
                                        spacing: 12
                                        Layout.fillWidth: true

                                        // Steps of 100, so the default of 600 can be reached.
                                        Slider {
                                            id: hideDelaySlider
                                            Layout.fillWidth: true
                                            Accessible.name: qsTr("Wait before hiding, in milliseconds")
                                            Accessible.description: (enabled ? "" : qsTr("Choose Hide when not in use above to change this.") + " ") + qsTr("How long the dock waits, once the pointer has left it and nothing of it is open, before it slides away.")
                                            from: win.settings.hideDelayMinimum
                                            to: win.settings.hideDelayMaximum
                                            stepSize: 100
                                            snapMode: Slider.SnapAlways
                                            value: win.settings.hideDelay
                                            onMoved: win.settings.hideDelay = value
                                        }
                                        Label {
                                            text: win.waitWords(win.settings.hideDelay)
                                            Accessible.ignored: true
                                            Layout.minimumWidth: 110
                                        }
                                    }
                                }
                                // Why the waits are greyed out, in plain view. Outside their
                                // grid, so it is not greyed out with them and stays readable.
                                Label {
                                    visible: win.settings.mode !== "autohide"
                                    text: qsTr("These two waits only apply to Hide when not in use.")
                                    wrapMode: Text.WordWrap
                                    Layout.fillWidth: true
                                    Layout.leftMargin: 30
                                    // Already said by each greyed slider's description.
                                    Accessible.ignored: true
                                }
                            }
                        }

                        // In a box of its own, so it does not sit loose under the
                        // placement settings.
                        // What belongs to the program, not to this dock: the same for every dock.
                        GroupBox {
                            title: qsTr("The whole program, every dock")
                            Layout.fillWidth: true

                            ColumnLayout {
                                anchors.left: parent.left
                                anchors.right: parent.right

                                CheckBox {
                                    text: qsTr("Start when I log in")
                                    checked: win.settings.startWithSession
                                    onToggled: win.settings.startWithSession = checked
                                }
                                // The program's own icon in the system tray.
                                CheckBox {
                                    id: trayIconBox
                                    text: qsTr("Show an icon in the system tray")
                                    Accessible.description: qsTr("Left click it for these settings; its menu has Settings, Add a dock, Hide or Show the docks, and Quit. With it off, settings are only in a dock's right click menu, and docks hidden from the icon come back.")
                                    checked: win.store.trayIcon
                                    /** <summary>Shows or takes away the program's tray icon.</summary> */
                                    onToggled: win.store.trayIcon = checked
                                }
                                // The desktop's own panel moved out of the docks' way, on
                                // the two desktops whose panel the program can move.
                                CheckBox {
                                    id: hidePanelBox
                                    visible: Platform.kde || Platform.cinnamon
                                    text: Platform.cinnamon ? qsTr("Move Cinnamon's panel out of the way while Wobbledock runs")
                                                           : qsTr("Move Plasma's panel out of the way while Wobbledock runs")
                                    Accessible.description: hidePanelNote.text
                                    checked: win.store.hidePlasmaPanel
                                    /** <summary>Moves the desktop's main panel out of the way, or puts it back.</summary> */
                                    onToggled: win.store.hidePlasmaPanel = checked
                                }
                                // Says what that does, and that it is undone.
                                Label {
                                    id: hidePanelNote
                                    visible: Platform.kde || Platform.cinnamon
                                    text: Platform.cinnamon ? qsTr("The panel with the window list moves to the edge chosen below and hides itself. If another panel is already on that edge it hides where it is. Its edge and hiding are put back when you quit Wobbledock or untick this, unless another panel has taken its edge.")
                                                           : qsTr("The panel with the task manager moves to the edge chosen below, hides itself and is made as thin as Plasma allows. Its edge, hiding and size are put back when you quit Wobbledock or untick this.")
                                    wrapMode: Text.WordWrap
                                    Layout.fillWidth: true
                                    Layout.leftMargin: hidePanelBox.indicator ? hidePanelBox.indicator.width + hidePanelBox.spacing : 0
                                    // Already given as the box's description.
                                    Accessible.ignored: true
                                }
                                // Which edge the moved panel hides on. Greyed out
                                // until the box above is ticked, since it does
                                // nothing before then.
                                RowLayout {
                                    visible: Platform.kde || Platform.cinnamon
                                    Layout.fillWidth: true
                                    Layout.leftMargin: hidePanelBox.indicator ? hidePanelBox.indicator.width + hidePanelBox.spacing : 0

                                    Label {
                                        text: qsTr("Hide the panel on:")
                                        enabled: hidePanelBox.checked
                                        // Room for large text in a narrow window.
                                        wrapMode: Text.WordWrap
                                        Layout.maximumWidth: placementPage.availableWidth / 2
                                    }
                                    ComboBox {
                                        id: panelEdgeBox
                                        /** <summary>The four edges, in the order shown, by the names the settings use.</summary> */
                                        readonly property var choices: ["top", "bottom", "left", "right"]

                                        enabled: hidePanelBox.checked
                                        Layout.fillWidth: true
                                        Accessible.name: qsTr("Hide the panel on")
                                        // A greyed out box is passed over by Tab, so its reason travels with it.
                                        // The hint beneath is given whole either way, since it is wanted before the box above is ticked.
                                        Accessible.description: (enabled ? qsTr("The screen edge the panel moves to and hides on. A panel already moved goes to the new edge at once.") : qsTr("Tick the box above to choose the edge.")) + " " + panelEdgeNote.text
                                        model: [qsTr("The top edge"), qsTr("The bottom edge"), qsTr("The left edge"), qsTr("The right edge")]
                                        currentIndex: Math.max(0, choices.indexOf(win.store.plasmaPanelEdge))
                                        /** <summary>Stores the edge; a panel already out of the way moves to it.</summary> */
                                        onActivated: index => win.store.plasmaPanelEdge = choices[index]
                                    }
                                }
                                // In plain view, not in a tooltip, so it is there for
                                // someone using the keyboard as well. At full
                                // strength while the box is greyed out: it is
                                // wanted before ticking, which moves the panel at once.
                                Label {
                                    id: panelEdgeNote
                                    visible: Platform.kde || Platform.cinnamon
                                    text: qsTr("Choose an edge with no dock on it: the hidden panel pops up when the pointer touches its edge.")
                                    wrapMode: Text.WordWrap
                                    Layout.fillWidth: true
                                    Layout.leftMargin: hidePanelBox.indicator ? hidePanelBox.indicator.width + hidePanelBox.spacing : 0
                                    // Already given as the edge box's description.
                                    Accessible.ignored: true
                                }
                            }
                        }
                    }
                }
                // The "Appearance" tab.
                ScrollView {
                    id: appearancePage
                    /** <summary>Marks a tab's scrolling page, for reveal().</summary> */
                    objectName: "settingsPage"
                    // Qt has no role for a tab's panel; a named pane is the nearest.
                    Accessible.role: Accessible.Pane
                    Accessible.name: qsTr("Appearance")
                    clip: true
                    contentWidth: availableWidth

                    ColumnLayout {
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.top: parent.top
                        anchors.topMargin: 12
                        spacing: 12

                        GroupBox {
                            title: qsTr("Size and background")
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
                                    Accessible.description: edgeWords.turned ? qsTr("A button at the top end of the dock that opens the menu of applications.") : qsTr("A button at the left end of the dock that opens the menu of applications.")
                                    Layout.columnSpan: 3
                                    checked: win.settings.showStartButton
                                    onToggled: win.settings.showStartButton = checked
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

                        /**
                         * <summary>The owner's own picture behind the menu of applications: which it is, a button to choose one and a button to remove it.</summary>
                         * <remarks>Follows the settings object by binding alone and needs no entry in the list of handlers that put controls right: nothing here is dragged or typed into, so no binding is ever broken.</remarks>
                         */
                        GroupBox {
                            title: qsTr("Menu of applications")
                            Layout.fillWidth: true

                            ColumnLayout {
                                anchors.fill: parent
                                spacing: 8

                                /** <summary>Says which picture is set, by its full path, or that there is none. Text, so a screen reader reads it with the group.</summary> */
                                Label {
                                    Layout.fillWidth: true
                                    wrapMode: Text.WordWrap
                                    text: win.settings.startMenuBackground === "" ? qsTr("Background picture: none. The menu has its own dark background.")
                                                                                  : qsTr("Background picture: %1").arg(win.settings.startMenuBackground)
                                }
                                RowLayout {
                                    spacing: 8

                                    /** <summary>Opens the desktop's file chooser. Nothing changes unless a file is chosen there.</summary> */
                                    Button {
                                        text: qsTr("Choose picture…")
                                        Accessible.description: qsTr("Opens a file chooser for the picture drawn behind the menu of applications.")
                                        onClicked: menuPicturePicker.pick(qsTr("Choose a background picture for the menu"))
                                    }
                                    /** <summary>Goes back to the menu's own dark background. Greyed out when there is no picture to remove. The file itself is not touched.</summary> */
                                    Button {
                                        text: qsTr("Remove picture")
                                        enabled: win.settings.startMenuBackground !== ""
                                        onClicked: win.settings.startMenuBackground = ""
                                    }
                                }
                                /** <summary>Says where the menu's size and a dock item's own pictures are changed, since neither is in this window.</summary> */
                                Label {
                                    Layout.fillWidth: true
                                    wrapMode: Text.WordWrap
                                    text: qsTr("The picture is dimmed so that names can be read on it. To change the menu's size, open it and pull its edge or corner. To give a dock item its own icon or background picture, right click it on the dock.")
                                }

                                /** <summary>The file chooser for the menu's background picture. What is chosen goes straight to the settings, which clean the path and save.</summary> */
                                ImagePicker {
                                    id: menuPicturePicker
                                    onPicked: path => win.settings.startMenuBackground = path
                                }
                            }
                        }
                    }
                }
                // The "Effects" tab.
                ScrollView {
                    id: motionPage
                    /** <summary>Marks a tab's scrolling page, for reveal().</summary> */
                    objectName: "settingsPage"
                    // Qt has no role for a tab's panel; a named pane is the nearest.
                    Accessible.role: Accessible.Pane
                    Accessible.name: qsTr("Effects")
                    clip: true
                    contentWidth: availableWidth

                    ColumnLayout {
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.top: parent.top
                        anchors.topMargin: 12
                        spacing: 12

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

                                // Says what the box beside it chooses.
                                Label {
                                    text: qsTr("Icons swing from:")
                                    wrapMode: Text.WordWrap
                                    enabled: win.swingUsable
                                    Layout.maximumWidth: win.width / 3
                                    Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                                }
                                // Which side of an icon stays put while it swings. The
                                // first choice is how every dock swung before this was a
                                // setting, and follows the dock if it is moved.
                                ComboBox {
                                    id: swingFromBox
                                    /** <summary>The five choices, in the order shown, by the names the settings use.</summary> */
                                    readonly property var choices: ["edge", "top", "bottom", "left", "right"]

                                    Layout.fillWidth: true
                                    Layout.columnSpan: 2
                                    enabled: win.swingUsable
                                    Accessible.name: qsTr("Icons swing from")
                                    Accessible.description: qsTr("The side of an icon that stays put while it swings. The screen edge is the side nearest the edge of the screen the dock is on, and follows the dock if it is moved.") + " " + (edgeWords.turned ? qsTr("On a dock down the side of the screen, swinging from the top or the bottom leans less, most of all with large icons, so that icons stay on the screen.") : qsTr("Swinging from the left or the right leans less, most of all with large icons, so that icons stay on the screen."))
                                    model: [qsTr("The screen edge"), qsTr("The top"), qsTr("The bottom"), qsTr("The left"), qsTr("The right")]
                                    currentIndex: Math.max(0, choices.indexOf(win.settings.swingFrom))
                                    onActivated: index => win.settings.swingFrom = choices[index]
                                }
                            }
                        }

                        GroupBox {
                            title: qsTr("Under the pointer")
                            Layout.fillWidth: true

                            ColumnLayout {
                                anchors.fill: parent
                                spacing: 8

                                // A soft blue glow round the icon the pointer is on.
                                CheckBox {
                                    id: glowBox
                                    text: qsTr("Glow round the icon under the pointer")
                                    checked: win.settings.hoverGlow
                                    /** <summary>Switches the glow on or off for this dock.</summary> */
                                    onToggled: win.settings.hoverGlow = checked
                                }
                                // A single hop as the pointer arrives on an icon.
                                CheckBox {
                                    id: bounceBox
                                    text: qsTr("Make an icon hop as the pointer arrives on it")
                                    enabled: !win.animationsOff
                                    // A disabled control is skipped by Tab, so the reason
                                    // travels with the control for a screen reader.
                                    Accessible.description: win.animationsOff ? bounceNote.text : ""
                                    checked: win.settings.hoverBounce
                                    /** <summary>Switches the hop on or off for this dock.</summary> */
                                    onToggled: win.settings.hoverBounce = checked
                                }
                                Label {
                                    id: bounceNote
                                    visible: win.animationsOff
                                    text: qsTr("Animations are switched off for the desktop in System Settings, so icons will not hop. Your choice here is kept for when they are switched back on.")
                                    wrapMode: Text.WordWrap
                                    Accessible.ignored: true
                                    Layout.fillWidth: true
                                }
                            }
                        }
                    }
                }
                // The "Docklets" tab.
                ScrollView {
                    id: dockletsPage
                    /** <summary>Marks a tab's scrolling page, for reveal().</summary> */
                    objectName: "settingsPage"
                    // Qt has no role for a tab's panel; a named pane is the nearest.
                    Accessible.role: Accessible.Pane
                    Accessible.name: qsTr("Docklets")
                    clip: true
                    contentWidth: availableWidth

                    ColumnLayout {
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.top: parent.top
                        anchors.topMargin: 12
                        spacing: 12

                        // Said once for every docklet below.
                        Label {
                            // What each docklet needs, said for the desktop in use (PLAN.md section 25).
                            text: Platform.kde ? qsTr("Each docklet sits at the end of the dock you choose. They work with Plasma: show desktop needs KWin, and the tray and the bell need Plasma's own services.")
                                 : Platform.cinnamon ? qsTr("Each docklet sits at the end of the dock you choose. All of them work with Cinnamon.")
                                               : qsTr("Each docklet sits at the end of the dock you choose. On this desktop the clock, show desktop and the tray work; the notifications bell needs Plasma or Cinnamon.")
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }

                        // Two boxes to a row, so the tab fits without scrolling; one
                        // to a row in a narrow window, where two would cut their
                        // words off.
                        GridLayout {
                            id: dockletGrid
                            columns: dockletsPage.availableWidth >= 560 ? 2 : 1
                            columnSpacing: 12
                            rowSpacing: 12
                            Layout.fillWidth: true
                            // Columns of equal width. uniformCellWidths is Qt 6.6,
                            // so it is set from script only where it exists; on
                            // older Qt the columns follow their contents (PLAN.md
                            // section 25).
                            Component.onCompleted: {
                                if ("uniformCellWidths" in dockletGrid)
                                    dockletGrid.uniformCellWidths = true;
                            }

                            GroupBox {
                                title: qsTr("Clock")
                                Layout.fillWidth: true
                                Layout.alignment: Qt.AlignTop

                                GridLayout {
                                    anchors.fill: parent
                                    columns: 3
                                    columnSpacing: 12
                                    rowSpacing: 8

                                    // A clock on the dock: a round face with an hour hand
                                    // and a minute hand.
                                    CheckBox {
                                        id: clockBox
                                        text: qsTr("Show a clock")
                                        Accessible.description: qsTr("A clock face with an hour hand and a minute hand, at one end of the dock.")
                                        Layout.columnSpan: 3
                                        checked: win.settings.showClock
                                        /** <summary>Switches this dock's clock on or off.</summary> */
                                        onToggled: win.settings.showClock = checked
                                    }

                                    // Says what the box beside it chooses.
                                    Label {
                                        text: qsTr("Clock at:")
                                        wrapMode: Text.WordWrap
                                        enabled: win.settings.showClock
                                        Layout.maximumWidth: win.width / 3
                                        Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                                    }
                                    // Which end of the dock the clock sits at. The choice is
                                    // kept while the clock is off.
                                    ComboBox {
                                        id: clockPlaceBox
                                        /** <summary>The two choices, in the order shown, by the names the settings use.</summary> */
                                        readonly property var choices: ["right", "left"]

                                        Layout.fillWidth: true
                                        Layout.columnSpan: 2
                                        enabled: win.settings.showClock
                                        Accessible.name: qsTr("Clock at")
                                        Accessible.description: win.settings.showClock ? (edgeWords.turned ? qsTr("Which end of the dock the clock sits at. At the top end it comes after the start button.") : qsTr("Which end of the dock the clock sits at. At the left end it comes after the start button.")) : qsTr("Which end of the dock the clock sits at. Tick Show a clock to use this.")
                                        model: edgeWords.turned ? [qsTr("The bottom end"), qsTr("The top end")] : [qsTr("The right end"), qsTr("The left end")]
                                        currentIndex: Math.max(0, choices.indexOf(win.settings.clockPlace))
                                        /** <summary>The words change when the dock moves between a side edge and the bottom or top, and a new list puts the box back on its first entry: it is set right again.</summary> */
                                        onModelChanged: currentIndex = Math.max(0, choices.indexOf(win.settings.clockPlace))
                                        /** <summary>Moves this dock's clock to the chosen end.</summary> */
                                        onActivated: index => win.settings.clockPlace = choices[index]
                                    }
                                    // Why the box above cannot be used, in plain view: a
                                    // greyed out control is passed over by the Tab key.
                                    Label {
                                        visible: !win.settings.showClock
                                        text: qsTr("Tick \"Show a clock\" to choose where it sits and how it looks.")
                                        wrapMode: Text.WordWrap
                                        Layout.columnSpan: 3
                                        Layout.fillWidth: true
                                    }

                                    // Says what the box beside it chooses.
                                    Label {
                                        text: qsTr("Clock shows:")
                                        wrapMode: Text.WordWrap
                                        enabled: win.settings.showClock
                                        Layout.maximumWidth: win.width / 3
                                        Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                                    }
                                    // How the clock is drawn: a face with hands, or figures.
                                    ComboBox {
                                        id: clockStyleBox
                                        /** <summary>The four choices, in the order shown, by the names the settings use.</summary> */
                                        readonly property var choices: ["analogue", "digital", "wide", "extrawide"]

                                        Layout.fillWidth: true
                                        Layout.columnSpan: 2
                                        enabled: win.settings.showClock
                                        Accessible.name: qsTr("Clock shows")
                                        model: [qsTr("A face with hands"), qsTr("The time in figures"), qsTr("Wide time and date"), qsTr("Extra wide time and date")]
                                        currentIndex: Math.max(0, choices.indexOf(win.settings.clockStyle))
                                        /** <summary>Draws this dock's clock the chosen way.</summary> */
                                        onActivated: index => win.settings.clockStyle = choices[index]
                                    }
                                    // The date with the figures. Only the digital and wide clocks have room for it.
                                    CheckBox {
                                        id: clockDateBox
                                        text: qsTr("Show the day and date with the time")
                                        enabled: win.settings.showClock && win.settings.clockStyle !== "analogue"
                                        Accessible.description: qsTr("Only when the clock shows the time in figures, or one of the wide times and dates.")
                                        Layout.columnSpan: 3
                                        checked: win.settings.clockDate
                                        /** <summary>Shows or hides the date on this dock's digital clock.</summary> */
                                        onToggled: win.settings.clockDate = checked
                                    }
                                }
                            }

                            GroupBox {
                                title: qsTr("Show desktop")
                                Layout.fillWidth: true
                                Layout.alignment: Qt.AlignTop

                                GridLayout {
                                    anchors.fill: parent
                                    columns: 3
                                    columnSpacing: 12
                                    rowSpacing: 8

                                    // A button that shows the desktop, and brings the
                                    // windows back on a second click.
                                    CheckBox {
                                        id: desktopBox
                                        text: qsTr("Show a button that shows the desktop")
                                        Accessible.description: qsTr("A button that moves every window aside to show the desktop, and brings them back when clicked again.")
                                        Layout.columnSpan: 3
                                        checked: win.settings.showDesktopButton
                                        /** <summary>Switches this dock's show desktop button on or off.</summary> */
                                        onToggled: win.settings.showDesktopButton = checked
                                    }
                                    Label {
                                        text: qsTr("Button at:")
                                        enabled: win.settings.showDesktopButton
                                        Layout.maximumWidth: win.width / 3
                                        Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                                    }
                                    PlaceBox {
                                        Layout.fillWidth: true
                                        Layout.columnSpan: 2
                                        enabled: win.settings.showDesktopButton
                                        Accessible.name: qsTr("Show desktop button at")
                                        turned: edgeWords.turned
                                        place: win.settings.desktopPlace
                                        /** <summary>Moves the button to the chosen end.</summary> */
                                        onChosen: value => win.settings.desktopPlace = value
                                    }
                                }
                            }

                            GroupBox {
                                title: qsTr("System tray")
                                Layout.fillWidth: true
                                Layout.alignment: Qt.AlignTop

                                GridLayout {
                                    anchors.fill: parent
                                    columns: 3
                                    columnSpacing: 12
                                    rowSpacing: 8

                                    // The icons other programs put in the system tray.
                                    CheckBox {
                                        id: trayBox
                                        text: qsTr("Show the system tray")
                                        Accessible.description: trayNote.text
                                        Layout.columnSpan: 3
                                        checked: win.settings.showTray
                                        /** <summary>Switches this dock's system tray on or off.</summary> */
                                        onToggled: win.settings.showTray = checked
                                    }
                                    Label {
                                        id: trayNote
                                        text: qsTr("One icon for each item, beside the applications. Items with nothing to say just now are left out, as the desktop's own panel does. A right click opens an item's menu.")
                                        wrapMode: Text.WordWrap
                                        Accessible.ignored: true
                                        Layout.columnSpan: 3
                                        Layout.fillWidth: true
                                    }
                                    // The dock's own icons for what the desktop's panel keeps to itself.
                                    CheckBox {
                                        id: trayStatusBox
                                        text: qsTr("Show status icons too")
                                        Accessible.description: trayStatusNote.text
                                        Layout.columnSpan: 3
                                        visible: Platform.kde || Platform.cinnamon
                                        enabled: win.settings.showTray
                                        checked: win.settings.trayStatus
                                        /** <summary>Adds the status icons to this dock's tray or takes them out.</summary> */
                                        onToggled: win.settings.trayStatus = checked
                                    }
                                    Label {
                                        id: trayStatusNote
                                        text: Platform.cinnamon ? qsTr("Network, USB devices, volume, Bluetooth and battery. Each shows only when the computer has it, and USB only while something is plugged in. A click opens Cinnamon's settings for it, or your files for USB; a right click opens a second tool where one is installed. The wheel over the volume changes it and a middle click mutes it.")
                                                               : qsTr("Network, USB devices, volume, Bluetooth and battery. Each shows only when the computer has it, and USB only while something is plugged in. A click opens Plasma's own window for it, a right click its settings. The wheel over the volume changes it and a middle click mutes it.")
                                        wrapMode: Text.WordWrap
                                        visible: Platform.kde || Platform.cinnamon
                                        enabled: win.settings.showTray
                                        Accessible.ignored: true
                                        Layout.columnSpan: 3
                                        Layout.fillWidth: true
                                    }
                                    Label {
                                        text: qsTr("Tray at:")
                                        enabled: win.settings.showTray
                                        Layout.maximumWidth: win.width / 3
                                        Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                                    }
                                    PlaceBox {
                                        Layout.fillWidth: true
                                        Layout.columnSpan: 2
                                        enabled: win.settings.showTray
                                        Accessible.name: qsTr("System tray at")
                                        turned: edgeWords.turned
                                        place: win.settings.trayPlace
                                        /** <summary>Moves the tray to the chosen end.</summary> */
                                        onChosen: value => win.settings.trayPlace = value
                                    }
                                }
                            }

                            GroupBox {
                                title: qsTr("Notifications bell")
                                Layout.fillWidth: true
                                Layout.alignment: Qt.AlignTop

                                GridLayout {
                                    anchors.fill: parent
                                    columns: 3
                                    columnSpacing: 12
                                    rowSpacing: 8

                                    // A bell with a count of new notifications and a panel
                                    // listing them.
                                    CheckBox {
                                        id: bellBox
                                        text: qsTr("Show a notifications bell")
                                        Accessible.description: bellNote.text
                                        // Plasma passes them on itself; on Cinnamon they are read
                                        // from the session bus (Notices.h).
                                        enabled: Platform.kde || Platform.cinnamon || win.settings.showNotifications
                                        Layout.columnSpan: 3
                                        checked: win.settings.showNotifications
                                        /** <summary>Switches this dock's notifications bell on or off.</summary> */
                                        onToggled: win.settings.showNotifications = checked
                                    }
                                    Label {
                                        id: bellNote
                                        text: Platform.kde ? qsTr("Counts the notifications that arrive while the dock runs. A click lists them, with a switch for do not disturb.")
                                             : Platform.cinnamon ? qsTr("Counts the notifications that arrive while the dock runs. A click lists them, with Cinnamon's own switch for do not disturb. While the bell is on, the dock reads every notification as it arrives; they are kept in memory only and forgotten when the bell is switched off or the dock stops. Choosing one opens the program that sent it.")
                                                           : qsTr("Needs Plasma or Cinnamon. On this desktop the dock has no way to see notifications, so the bell is not available here.")
                                        wrapMode: Text.WordWrap
                                        Accessible.ignored: true
                                        Layout.columnSpan: 3
                                        Layout.fillWidth: true
                                    }
                                    Label {
                                        text: qsTr("Bell at:")
                                        enabled: win.settings.showNotifications
                                        Layout.maximumWidth: win.width / 3
                                        Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                                    }
                                    PlaceBox {
                                        Layout.fillWidth: true
                                        Layout.columnSpan: 2
                                        enabled: win.settings.showNotifications
                                        Accessible.name: qsTr("Notifications bell at")
                                        turned: edgeWords.turned
                                        place: win.settings.notificationsPlace
                                        /** <summary>Moves the bell to the chosen end.</summary> */
                                        onChosen: value => win.settings.notificationsPlace = value
                                    }
                                }
                            }
                        }

                        // Which running applications that are not pinned have an
                        // icon. Moved here from Placement on 1st December 2026, at
                        // the owner's request, to sit with the other things the
                        // dock can show.
                        GroupBox {
                            title: qsTr("Running applications")
                            Layout.fillWidth: true

                            ColumnLayout {
                                anchors.fill: parent
                                spacing: 8

                                // Which running applications that are not pinned get an
                                // icon. A pinned one that is running always keeps its icon
                                // and its mark.
                                RowLayout {
                                    spacing: 12
                                    Layout.fillWidth: true

                                    // Says what the box beside it chooses.
                                    Label {
                                        text: qsTr("Running applications that are not pinned:")
                                        wrapMode: Text.WordWrap
                                        Layout.maximumWidth: dockletsPage.availableWidth / 2
                                    }
                                    ComboBox {
                                        id: runningBox
                                        /** <summary>The three choices, in the order shown, by the names the settings use.</summary> */
                                        readonly property var choices: ["all", "screen", "none"]

                                        Layout.fillWidth: true
                                        Accessible.name: qsTr("Running applications that are not pinned")
                                        Accessible.description: qsTr("Show all of them, only those on this dock's screen, or none. With none, an application can only be pinned by dragging it onto the dock.")
                                        model: [qsTr("Show all"), qsTr("Show those on this screen"), qsTr("Show none")]
                                        currentIndex: Math.max(0, choices.indexOf(win.settings.running))
                                        onActivated: index => win.settings.running = choices[index]
                                    }
                                }
                                // In plain view, not in a tooltip, so it is there for
                                // someone using the keyboard as well.
                                Label {
                                    text: qsTr("With none, an application can only be pinned by dragging it onto the dock.")
                                    wrapMode: Text.WordWrap
                                    // Already given to a screen reader as the box's
                                    // description; without this it would be spoken twice.
                                    Accessible.ignored: true
                                    Layout.fillWidth: true
                                }
                            }
                        }
                    }
                }
                // The "About" tab.
                ScrollView {
                    id: aboutPage
                    /** <summary>Marks a tab's scrolling page, for reveal().</summary> */
                    objectName: "settingsPage"
                    // Qt has no role for a tab's panel; a named pane is the nearest.
                    Accessible.role: Accessible.Pane
                    Accessible.name: qsTr("About")
                    clip: true
                    contentWidth: availableWidth

                    ColumnLayout {
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.top: parent.top
                        anchors.topMargin: 12
                        spacing: 12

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
                                    // Moved here from the top of the window in 3.3.0,
                                    // to give the tabs the room.
                                    Label {
                                        text: qsTr("Each dock has its own settings and its own pinned applications. Removing a dock keeps them; adding a dock brings back the one removed, or makes a new empty one if there is none.")
                                        wrapMode: Text.WordWrap
                                        Layout.fillWidth: true
                                        Layout.topMargin: 8
                                    }
                                }
                            }
                        }

                        // New versions: the program's, not this dock's (PLAN.md section 24).
                        GroupBox {
                            title: qsTr("Updates")
                            Layout.fillWidth: true
                            visible: win.updater !== null

                            ColumnLayout {
                                anchors.left: parent.left
                                anchors.right: parent.right

                                CheckBox {
                                    id: checkUpdatesBox
                                    text: qsTr("Look for a new version once a day")
                                    Accessible.description: qsTr("Asks GitHub for the latest release. Nothing else is sent, and nothing is installed unless you choose Update now.")
                                    checked: win.store.checkForUpdates
                                    /** <summary>Switches the daily look for a new version on or off.</summary> */
                                    onToggled: win.store.checkForUpdates = checked
                                }
                                // Where things stand, in one sentence from the updater.
                                Label {
                                    id: updateMessage
                                    text: win.updater ? (win.updater.message !== "" ? win.updater.message : qsTr("Not looked yet since Wobbledock started.")) : ""
                                    wrapMode: Text.WordWrap
                                    Layout.fillWidth: true
                                    Accessible.role: Accessible.StaticText
                                    Accessible.name: text
                                }
                                RowLayout {
                                    spacing: 8

                                    Button {
                                        text: qsTr("Check now")
                                        enabled: win.updater !== null && !win.updater.busy
                                        /** <summary>Asks GitHub now.</summary> */
                                        onClicked: win.updater.checkNow()
                                    }
                                    Button {
                                        text: qsTr("Update now")
                                        visible: win.updater !== null && win.updater.canInstall
                                        Accessible.description: qsTr("Downloads the new version, checks it, installs it and restarts the dock.")
                                        /** <summary>Installs the newer version and restarts the dock.</summary> */
                                        onClicked: win.updater.install()
                                    }
                                    Button {
                                        text: qsTr("Release notes")
                                        visible: win.updater !== null && win.updater.latestVersion !== "" && win.updater.state === "available"
                                        /** <summary>Opens the release's page in the browser.</summary> */
                                        onClicked: win.updater.openReleasePage()
                                    }
                                    Button {
                                        text: qsTr("Not this version")
                                        visible: win.updater !== null && win.updater.state === "available"
                                        /** <summary>Stops offering this version until a newer one comes out.</summary> */
                                        onClicked: win.updater.skipThisVersion()
                                    }
                                }
                            }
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
                    Accessible.description: qsTr("Puts back the sizes, the place along the edge, the distance from the edge, how long it waits before showing or hiding, the screen, how the dock sits with windows, the background, the start button, which running applications show, the zoom, the swing, the glow and the hop. Pinned applications, docklets and the screen edge are kept.")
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
                text: qsTr("Defaults puts back this dock's screen, place along the edge, distance from the edge, how long it waits before showing or hiding, sizes, the menu's size, background, start button, zoom, swing, glow and hop. Pinned applications, docklets, the screen edge and every picture you have chosen are kept.")
                wrapMode: Text.WordWrap
                // Given to a screen reader as the button's description.
                Accessible.ignored: true
                Layout.fillWidth: true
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
                /** <summary>Puts the position slider right when the value changes from elsewhere.</summary> */
                function onPositionChanged() {
                    positionSlider.value = win.settings.position;
                }
                /** <summary>Puts the edge distance slider right, for the same reason.</summary> */
                function onEdgeDistanceChanged() {
                    edgeDistanceSlider.value = win.settings.edgeDistance;
                }
                /** <summary>Puts the wait before showing slider right, for the same reason.</summary> */
                function onShowDelayChanged() {
                    showDelaySlider.value = win.settings.showDelay;
                }
                /** <summary>Puts the wait before hiding slider right, for the same reason.</summary> */
                function onHideDelayChanged() {
                    hideDelaySlider.value = win.settings.hideDelay;
                }
                /** <summary>Puts the running applications box right. A box stops following its binding once a choice has been made in it, just as a slider does once dragged.</summary> */
                function onRunningChanged() {
                    runningBox.currentIndex = Math.max(0, runningBox.choices.indexOf(win.settings.running));
                }
                /** <summary>Puts the "Icons swing from" box right, for the same reason.</summary> */
                function onSwingFromChanged() {
                    swingFromBox.currentIndex = Math.max(0, swingFromBox.choices.indexOf(win.settings.swingFrom));
                }
                /** <summary>Puts the clock's tick box right when the value changes from elsewhere.</summary> */
                function onShowClockChanged() {
                    clockBox.checked = win.settings.showClock;
                }
                /** <summary>Puts the clock's place box right, for the same reason.</summary> */
                function onClockPlaceChanged() {
                    clockPlaceBox.currentIndex = Math.max(0, clockPlaceBox.choices.indexOf(win.settings.clockPlace));
                }
                function onShowStartButtonChanged() {
                    startBox.checked = win.settings.showStartButton;
                }
                /** <summary>Puts the clock style box right when the value changes from elsewhere.</summary> */
                function onClockStyleChanged() {
                    clockStyleBox.currentIndex = Math.max(0, clockStyleBox.choices.indexOf(win.settings.clockStyle));
                }
                /** <summary>Puts the date tick box right, for the same reason.</summary> */
                function onClockDateChanged() {
                    clockDateBox.checked = win.settings.clockDate;
                }
                /** <summary>Puts the show desktop tick box right.</summary> */
                function onShowDesktopButtonChanged() {
                    desktopBox.checked = win.settings.showDesktopButton;
                }
                /** <summary>Puts the tray tick box right.</summary> */
                function onShowTrayChanged() {
                    trayBox.checked = win.settings.showTray;
                }
                /** <summary>Puts the status icons tick box right.</summary> */
                function onTrayStatusChanged() {
                    trayStatusBox.checked = win.settings.trayStatus;
                }
                /** <summary>Puts the bell tick box right.</summary> */
                function onShowNotificationsChanged() {
                    bellBox.checked = win.settings.showNotifications;
                }
                /** <summary>Puts the glow tick box right.</summary> */
                function onHoverGlowChanged() {
                    glowBox.checked = win.settings.hoverGlow;
                }
                /** <summary>Puts the hop tick box right.</summary> */
                function onHoverBounceChanged() {
                    bounceBox.checked = win.settings.hoverBounce;
                }
            }
            // The program's own options, changed elsewhere: by another way in, or in the file.
            Connections {
                target: win.store
                /** <summary>The tray icon was switched on or off.</summary> */
                function onTrayIconChanged() {
                    trayIconBox.checked = win.store.trayIcon;
                }
                /** <summary>Moving Plasma's panel was switched on or off.</summary> */
                function onHidePlasmaPanelChanged() {
                    hidePanelBox.checked = win.store.hidePlasmaPanel;
                }
                /** <summary>The edge Plasma's panel hides on was changed: a box stops following its binding once a choice has been made in it.</summary> */
                function onPlasmaPanelEdgeChanged() {
                    panelEdgeBox.currentIndex = Math.max(0, panelEdgeBox.choices.indexOf(win.store.plasmaPanelEdge));
                }
                /** <summary>Looking for new versions was switched on or off.</summary> */
                function onCheckForUpdatesChanged() {
                    checkUpdatesBox.checked = win.store.checkForUpdates;
                }
            }
        }
    }

    /**
     * <summary>Moved to another dock's settings: everything beside the list is made afresh for it, and the move is announced.</summary>
     * <remarks>Notes first whether the keyboard was among the old controls, so the new chooser takes it only then.</remarks>
     */
    onSettingsChanged: {
        if (body.status === Loader.Null || !body.item)
            return;
        let inside = false;
        for (let p = win.activeFocusItem; p; p = p.parent) {
            if (p === body.item) {
                inside = true;
                break;
            }
        }
        win.focusWasBeside = inside;
        body.sourceComponent = null;
        body.sourceComponent = bodyComponent;
        if (win.settings)
            switchNote.text = qsTr("Showing the settings of dock %1.").arg(win.settings.number);
    }
}
