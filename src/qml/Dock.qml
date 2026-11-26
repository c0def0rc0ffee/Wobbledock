/**
 * <summary>
 * The dock itself: a row of icons on a rounded strip that swell and swing
 * under the pointer, each if switched on, with the right click menu, drag
 * to reorder and pinning.
 * </summary>
 * <remarks>
 * Fills the whole surface, which is as wide as the screen and taller than
 * the strip so zoomed icons have room (PLAN.md section 5.2). The row sits
 * centred along the bottom or the top edge, as the settings say. All the
 * sizes come from DockLayout; this file turns the pointer into an input for
 * it and draws the result. With the zoom switched off the layout is simply
 * given no larger size to grow to. The rows
 * come from TaskSource: pinned launchers and running applications. The
 * sizes and the spread come from the settings object and change live.
 *
 * Five things beyond the zoom live here: the menu, reordering, pinning,
 * the swing tracker and the autohide slide. The right click menu (DockMenu)
 * is opened for whatever row is under the pointer and its choices are
 * passed to TaskSource. Drag to reorder is one handler for the whole dock:
 * the held icon rides under the pointer, each crossing of a slot moves the
 * row in the task manager at once, the other icons slide, and the order is
 * committed, which saves it, when the button is let go. Pinning goes
 * through the menu. The swing tracker, further down, decides when an icon
 * is pushed. Autohide is decided by AutoHideController from what
 * this file tells it; this file only slides the dock off its edge and back.
 *
 * Two traps. The pointer is tracked in resting row coordinates, which stay
 * valid while zooming only because the zoom is anchored to the pointer.
 * And hover events stop while a mouse button is held, so during a drag the
 * zoom is fed from the drag handler, not the hover handler.
 * </remarks>
 */
import QtQuick
import Wobbledock

Item {
    id: dock

    /** <summary>Space between the icons and the edge of the strip.</summary> */
    property real pad: 8
    /** <summary>Space between the strip and the screen edge.</summary> */
    property real edgeMargin: 6
    /** <summary>Pretend pointer position in resting row coordinates, for measuring. NaN when not in use.</summary> */
    property real demoPointer: NaN
    /** <summary>The settings object: sizes for the layout, the pinned launchers, where the dock sits, and whether and how icons zoom and swing.</summary> */
    required property QtObject settings
    /**
     * <summary>Whether the dock is on the top edge of the screen.</summary>
     * <remarks>
     * Everything vertical is mirrored when this is true: the strip and the
     * icons sit against the top, icons grow downwards, the menu opens below,
     * and each icon puts its running mark and its drag lift on the other
     * side (PLAN.md section 11.5). Nothing horizontal changes.
     * </remarks>
     */
    readonly property bool atTop: settings.edge === "top"
    /** <summary>When true, menu and drag events are written to the log with their positions. For testing.</summary> */
    property bool verbose: false
    /** <summary>Height kept free beside the strip, on the side away from the screen edge, so the menu has room inside the surface.</summary> */
    readonly property real menuRoom: 250
    /** <summary>Whether the right click menu is showing. The window widens its input region while it is.</summary> */
    readonly property bool menuOpen: menu.visible
    /** <summary>Row being dragged to a new place, or -1.</summary> */
    property int dragRow: -1
    /** <summary>Whether the desktop has animations switched off. The swing then stays still whatever its own setting says.</summary> */
    property bool animationsOff: false
    /** <summary>Whether the pointer is on the screen edge strip. Set by the window, which owns the strip.</summary> */
    property bool pointerOnEdge: false
    /** <summary>A pretend touch on the edge strip, for showing autohide in a screenshot.</summary> */
    property bool demoEdge: false
    /** <summary>Whether the dock is showing. Always true unless the mode is autohide.</summary> */
    readonly property bool shown: hider.showing
    /** <summary>How far the dock is slid off its edge, in pixels: 0 when showing, its whole resting height and 2 pixels more when hidden so that nothing is left in view, easing between.</summary> */
    property real slide: shown ? 0 : restingHeight + 2
    /** <summary>The same slide as a signed vertical offset: down for a bottom dock, up for a top one.</summary> */
    readonly property real slideY: atTop ? -slide : slide

    Behavior on slide {
        NumberAnimation {
            duration: 200
            easing.type: Easing.InOutQuad
        }
    }

    // The whole dock, menu included, moves as one. Positions inside this
    // item are unaffected; only the window needs slideY, for the input region.
    transform: Translate {
        y: dock.slideY
    }

    AutoHideController {
        id: hider
        enabled: dock.settings.mode === "autohide"
        // A hidden dock is slid out from under the pointer's own coordinates,
        // so its hover test can read true while nothing is visible there.
        // Only a showing dock may count as having the pointer over it.
        pointerOverDock: dock.pointerInside && dock.shown
        pointerOnEdge: dock.pointerOnEdge || dock.demoEdge
        // The settings window holds the dock just as the menu does.
        menuOpen: dock.menuOpen || dock.settingsOpen
        dragging: dock.dragRow >= 0
    }

    // ------------------------------------------------------------------
    // The swing tracker (PLAN.md section 12.4): decides when an icon is
    // pushed and which way. It only ever acts on the pointer itself moving.
    // ------------------------------------------------------------------

    /** <summary>The slot the tracker believes the pointer is in, or -1 while it is idle or has just woken.</summary> */
    property int swingSlot: -1
    /** <summary>Where the pointer was when it arrived in the present slot, in resting row coordinates.</summary> */
    property real swingNotedX: 0
    /** <summary>Whether the present slot's icon has already had its push for this visit.</summary> */
    property bool swingPushed: false
    /**
     * <summary>Whether the tracker is idle: remembering nothing and pushing nothing.</summary>
     * <remarks>Idle when the pointer is not over the dock, during a drag, while the menu is open, while the dock is hidden, when the swing is switched off, and when the desktop has animations switched off.</remarks>
     */
    readonly property bool swingIdle: !(pointerInside || !isNaN(demoPointer)) || dragRow >= 0 || menuOpen || !shown || !settings.swing
        || animationsOff

    onSwingIdleChanged: {
        if (swingIdle)
            swingSlot = -1;
    }

    /**
     * <summary>Which slot a point of the row is in.</summary>
     * <param name="p">Position along the row, in resting row coordinates.</param>
     * <returns>The slot's row number, or -1 when there are no icons.</returns>
     * <remarks>
     * A slot is an icon's width with half the gap on each side, so slots tile
     * the row with nothing between them; beyond either end the nearest slot
     * is given. Unlike rowAt, this never answers "between icons", which is
     * what stops a pointer on a gap from pushing icons over and over.
     * </remarks>
     */
    function slotAt(p) {
        const n = taskSource.count;
        if (n <= 0)
            return -1;
        const pitch = layout.effectiveBase + layout.gap;
        return Math.max(0, Math.min(n - 1, Math.floor((p + layout.gap / 2) / pitch)));
    }

    /**
     * <summary>Tells the tracker the pointer has moved. May push one icon.</summary>
     * <param name="p">The pointer's position along the row, in resting row coordinates.</param>
     */
    function swingTrack(p) {
        if (swingIdle || isNaN(p)) {
            swingSlot = -1;
            return;
        }
        const here = slotAt(p);
        if (here < 0)
            return;
        if (swingSlot < 0 || swingSlot >= taskSource.count) {
            // Just woken: note where we are and push nothing yet.
            swingSlot = here;
            swingNotedX = p;
            swingPushed = false;
            return;
        }
        const pitch = layout.effectiveBase + layout.gap;
        const left = swingSlot * pitch - layout.gap / 2;
        const right = left + pitch;
        // A boundary only counts once it is passed by 3 pixels, so a pointer
        // trembling on it does not push two icons back and forth.
        const direction = p >= right + 3 ? 1 : p <= left - 3 ? -1 : 0;
        if (direction !== 0 && here !== swingSlot) {
            swingSlot = here;
            swingNotedX = p;
            swingPushed = true;
            const item = icons.itemAt(here);
            if (item)
                item.kick(direction);
        } else if (!swingPushed && here === swingSlot && Math.abs(p - swingNotedX) >= 6) {
            // Arrived from off the dock, and has now moved sideways enough to
            // say which way it is going.
            swingPushed = true;
            const item = icons.itemAt(swingSlot);
            if (item)
                item.kick(p > swingNotedX ? 1 : -1);
        }
    }

    onDemoPointerChanged: swingTrack(demoPointer)

    Connections {
        target: taskSource
        // The row changed under a pointer that may not have moved: forget the
        // slot, so the next real movement is noted afresh and pushes nothing.
        function onCountChanged() {
            dock.swingSlot = -1;
        }
    }

    Connections {
        target: dock.settings
        // The surface is re-created for these, which counts as arriving anew.
        function onEdgeChanged() {
            hider.restart();
        }
        function onScreenChanged() {
            hider.restart();
        }
    }
    /** <summary>Where the pointer is during a drag, in surface coordinates. The held icon is centred on it.</summary> */
    property real dragX: 0
    /**
     * <summary>True during a drag and for a moment after it, while icons are still sliding into place.</summary>
     * <remarks>
     * Icons only animate their position along the dock while this is true. At any other
     * time they must follow the zoom exactly, frame by frame, or the zoom
     * would feel rubbery.
     * </remarks>
     */
    readonly property bool reordering: dragRow >= 0 || settle.running
    /** <summary>When true the menu is not closed for want of a pointer. Only for showing it in a screenshot.</summary> */
    property bool holdMenu: false

    /** <summary>The user chose "Quit Wobbledock".</summary> */
    signal quitRequested
    /** <summary>The user chose "Settings". The window, which owns the settings window, opens it.</summary> */
    signal settingsRequested
    /** <summary>Whether the settings window is open. An autohiding dock stays showing while it is, so changes can be seen.</summary> */
    property bool settingsOpen: false

    /** <summary>The layout object, so the window can size itself from it.</summary> */
    readonly property alias layout: layout
    /** <summary>Height the strip needs at rest, edge margin included. In the "reserve" mode this is the space reserved from other windows; in the other modes nothing is reserved.</summary> */
    readonly property real restingHeight: layout.effectiveBase + 2 * pad + edgeMargin
    /** <summary>Height the surface needs: room for the largest icon, or for the menu beside the strip, whichever is more.</summary> */
    readonly property real surfaceHeight: Math.max(layout.effectiveMax + 2 * pad + edgeMargin, restingHeight + menuRoom)
    /** <summary>Where the left end of the resting row sits on the surface.</summary> */
    readonly property real originX: Math.round((width - layout.restingWidth) / 2)
    /**
     * <summary>The dock's own rectangle for pointer input, in this item's coordinates, before any autohide slide.</summary>
     * <remarks>
     * The strip, grown away from the screen edge to cover the tallest icon
     * while zoomed and towards it as far as the edge itself, so a pointer
     * resting on the edge still reaches the dock. It is one of three things
     * the window may give the pointer to; Main.qml decides which: the whole
     * surface while the menu is open, only the thin edge strip while the
     * dock is hidden, and otherwise this rectangle moved by slideY together
     * with the edge strip.
     * </remarks>
     */
    readonly property rect activeRect: Qt.rect(originX + layout.rowLeft - pad,
                                               atTop ? 0 : height - edgeMargin - 2 * pad - layout.largestSize,
                                               layout.rowWidth + 2 * pad,
                                               layout.largestSize + 2 * pad + edgeMargin)

    /** <summary>Last real pointer position in resting row coordinates. Kept after the pointer leaves so icons shrink back smoothly.</summary> */
    property real lastPointer: NaN
    /** <summary>Whether the real pointer is over the active rectangle.</summary> */
    property bool pointerInside: false
    /** <summary>Whether the zoom should be on: a real pointer over the dock, or the demo pointer running.</summary> */
    readonly property bool engaged: pointerInside || !isNaN(demoPointer)
    /** <summary>0 at rest, 1 fully zoomed. Eases between the two so the dock opens and closes smoothly.</summary> */
    property real engagement: engaged ? 1 : 0

    Behavior on engagement {
        NumberAnimation {
            duration: 150
            easing.type: Easing.OutCubic
        }
    }

    DockLayout {
        id: layout
        count: taskSource.count
        // From the settings object, already checked and in range, whether the
        // value came from the file or from the settings window. The gap is not
        // a setting.
        baseSize: dock.settings.baseSize
        // With the zoom switched off the icons simply have no larger size to
        // grow to; the setting itself is kept for when it is switched back on.
        maxSize: dock.settings.zoom ? dock.settings.maxSize : dock.settings.baseSize
        gap: 8
        spread: dock.settings.spread
        // The resting strip may use the screen's width less its own padding
        // and 16 pixels of clear screen at each end, so it never touches
        // the corners.
        available: Math.max(1, dock.width - 2 * dock.pad - 32)
        pointer: isNaN(dock.demoPointer) ? dock.lastPointer : dock.demoPointer
        engagement: dock.engagement
    }

    HoverHandler {
        id: hover
        // The surface is wider and taller than the dock. The compositor only
        // delivers the pointer inside the input region, but that region is
        // set a moment after start, so the position is checked here as well.
        onPointChanged: {
            const p = point.position;
            const r = dock.activeRect;
            const inside = hovered && p.x >= r.x && p.x <= r.x + r.width && p.y >= r.y && p.y <= r.y + r.height;
            dock.pointerInside = inside;
            if (inside) {
                dock.lastPointer = p.x - dock.originX;
                dock.swingTrack(dock.lastPointer);
            }
        }
        onHoveredChanged: {
            if (!hovered)
                dock.pointerInside = false;
        }
    }

    Rectangle {
        id: strip
        x: dock.originX + layout.rowLeft - dock.pad
        y: dock.atTop ? dock.edgeMargin : dock.height - dock.edgeMargin - height
        width: layout.rowWidth + 2 * dock.pad
        height: layout.effectiveBase + 2 * dock.pad
        radius: 16
        color: "#b8161a20"
        border.width: 1
        border.color: "#30ffffff"
    }

    TaskSource {
        id: taskSource
        settings: dock.settings
    }

    /**
     * <summary>Which row is under a point of the surface.</summary>
     * <param name="x">Horizontal position in surface coordinates.</param>
     * <returns>The row number, or -1 for a gap or anywhere off the row.</returns>
     * <remarks>
     * Worked out on the resting row, which is valid while zoomed because the
     * zoom keeps the point under the pointer under the pointer. Only right
     * for the pointer's own position, not for an arbitrary point.
     * </remarks>
     */
    function rowAt(x) {
        const p = x - originX;
        const pitch = layout.effectiveBase + layout.gap;
        if (p < 0 || pitch <= 0)
            return -1;
        const row = Math.floor(p / pitch);
        if (row >= taskSource.count || p - row * pitch > layout.effectiveBase)
            return -1;
        return row;
    }

    /**
     * <summary>Where the middle of a row's icon is on the surface at rest.</summary>
     * <param name="row">Row number.</param>
     * <returns>A point in surface coordinates. Used by the drag self test to aim its pretend pointer.</returns>
     */
    function rowCentre(row) {
        return Qt.point(originX + row * (layout.effectiveBase + layout.gap) + layout.effectiveBase / 2,
                        atTop ? edgeMargin + pad + layout.effectiveBase / 2 : height - edgeMargin - pad - layout.effectiveBase / 2);
    }

    /**
     * <summary>Opens the menu for whatever is under a point.</summary>
     * <param name="x">Horizontal position in surface coordinates.</param>
     * <param name="y">Vertical position in surface coordinates.</param>
     */
    function openMenuAt(x, y) {
        const row = rowAt(x);
        const item = row >= 0 ? icons.itemAt(row) : null;
        menu.row = item ? row : -1;
        menu.running = item ? item.running : false;
        menu.pinnable = item ? String(item.launcherUrl) !== "" : false;
        menu.pinned = menu.pinnable ? taskSource.isPinned(item.launcherUrl) : false;
        // Horizontal place is fixed here; the vertical place is a binding on
        // the menu, because its height is only known once it has laid out.
        menu.wantedX = x - 12;
        if (dock.verbose)
            console.info("MENU open row=" + menu.row + " at=" + Math.round(x) + "," + Math.round(y));
        menu.open();
    }

    DockMenu {
        id: menu
        /** <summary>When the menu last opened, to log how long it stayed up.</summary> */
        property double openedAt: 0
        /** <summary>Where the menu's left edge should be, before it is kept inside the surface.</summary> */
        property real wantedX: 0

        // Sits just clear of the strip, on the side away from the screen edge,
        // kept inside the surface on both axes.
        x: Math.max(4, Math.min(dock.width - width - 4, wantedX))
        y: dock.atTop ? Math.min(dock.height - height, dock.restingHeight + 4) : Math.max(0, dock.height - dock.restingHeight - height - 4)

        onOpened: {
            openedAt = Date.now();
            if (dock.verbose)
                console.info("MENU shown rect=" + Math.round(x) + "," + Math.round(y) + " " + Math.round(width) + "x" + Math.round(height));
        }
        onClosed: {
            if (dock.verbose)
                console.info("MENU closed afterMs=" + (Date.now() - openedAt));
        }
        onPinToggled: {
            const item = icons.itemAt(row);
            if (dock.verbose)
                console.info("MENU chose=" + (pinned ? "unpin" : "pin") + " row=" + row);
            if (item)
                taskSource.setPinned(item.launcherUrl, !pinned);
        }
        onNewInstanceRequested: {
            if (dock.verbose)
                console.info("MENU chose=newInstance row=" + row);
            taskSource.newInstance(row);
        }
        onCloseRequested: {
            if (dock.verbose)
                console.info("MENU chose=close row=" + row);
            taskSource.close(row);
        }
        onSettingsRequested: {
            if (dock.verbose)
                console.info("MENU chose=settings");
            dock.settingsRequested();
        }
        onQuitRequested: {
            if (dock.verbose)
                console.info("MENU chose=quit");
            dock.quitRequested();
        }
    }

    Timer {
        // The menu lives inside this surface, so a click on another window
        // never reaches it. Leaving the surface is the next best signal.
        interval: 900
        running: dock.menuOpen && !hover.hovered && !dock.holdMenu
        onTriggered: menu.close()
    }

    TapHandler {
        acceptedButtons: Qt.RightButton
        onTapped: (eventPoint, button) => dock.openMenuAt(eventPoint.position.x, eventPoint.position.y)
    }

    Timer {
        id: settle
        // Long enough for the dropped icon to slide into its slot.
        interval: 220
    }

    DragHandler {
        id: reorder
        // Moves nothing by itself; the row is moved in the model and the
        // layout follows.
        target: null
        acceptedButtons: Qt.LeftButton
        dragThreshold: 12
        onActiveChanged: {
            if (active) {
                dock.dragX = centroid.position.x;
                dock.dragRow = dock.rowAt(centroid.pressPosition.x);
                if (dock.verbose)
                    console.info("DRAG start row=" + dock.dragRow);
            } else {
                if (dock.dragRow >= 0) {
                    const began = Date.now();
                    taskSource.commitOrder();
                    if (dock.verbose)
                        console.info("DRAG end row=" + dock.dragRow + " commitMs=" + (Date.now() - began));
                    settle.restart();
                }
                dock.dragRow = -1;
            }
        }
        onCentroidChanged: {
            if (!active || dock.dragRow < 0)
                return;
            // Hover events stop while a button is held, so the zoom is fed
            // from here for the length of the drag.
            dock.dragX = centroid.position.x;
            const p = centroid.position.x - dock.originX;
            dock.lastPointer = p;
            dock.pointerInside = true;
            const pitch = layout.effectiveBase + layout.gap;
            const target = Math.max(0, Math.min(taskSource.count - 1, Math.floor(p / pitch)));
            if (target === dock.dragRow)
                return;
            const began = Date.now();
            if (taskSource.move(dock.dragRow, target)) {
                if (dock.verbose)
                    console.info("DRAG move " + dock.dragRow + " to " + target + " tookMs=" + (Date.now() - began));
                dock.dragRow = target;
            }
        }
    }

    /**
     * <summary>One line of counts for the "report" option: rows, running applications and bare launchers.</summary>
     * <returns>Text such as "rows=9 running=6 launchersOnly=3". Never any names.</returns>
     */
    function describeCounts() {
        let running = 0;
        for (let i = 0; i < icons.count; ++i) {
            const item = icons.itemAt(i);
            if (item && item.running)
                ++running;
        }
        return "rows=" + icons.count + " running=" + running + " launchersOnly=" + (icons.count - running);
    }

    Repeater {
        id: icons
        model: taskSource.model

        DockIcon {
            required property int index
            // The task manager's roles, read by name. Its role names start
            // with a capital letter, which QML cannot declare as required
            // properties one by one, so the whole row is taken as "model".
            required property var model

            source: model.decoration
            running: model.IsWindow === true || model.IsGroupParent === true
            active: model.IsActive === true
            onLeftClicked: taskSource.activate(index, active, model.IsGroupParent === true)
            onMiddleClicked: taskSource.newInstance(index)
            launcherUrl: model.LauncherUrlWithoutIcon ?? ""
            dragged: dock.dragRow === index
            maxSize: layout.effectiveMax
            width: layout.sizes[index] ?? layout.effectiveBase
            height: width
            // The held icon rides under the pointer; every other icon sits
            // in its slot. While reordering, a change of slot is a slide,
            // not a jump, which is what makes the drag readable.
            x: dragged ? dock.dragX - width / 2 : dock.originX + (layout.lefts[index] ?? 0)
            // A dragged icon in front of everything, a swinging one in front
            // of its still neighbours, since it leans over them.
            z: dragged ? 2 : swinging ? 1 : 0
            edgeRoom: dock.edgeMargin + dock.pad
            settings: dock.settings

            Behavior on x {
                enabled: dock.reordering && !dragged
                SmoothedAnimation {
                    duration: 140
                    velocity: -1
                }
            }
            y: dock.atTop ? dock.edgeMargin + dock.pad : dock.height - dock.edgeMargin - dock.pad - height
            atTop: dock.atTop
        }
    }
}
