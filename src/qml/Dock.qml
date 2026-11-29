/**
 * <summary>
 * The dock itself: a row of icons on a rounded strip that swell and swing
 * under the pointer, each if switched on, with the right click menu, drag
 * to reorder, pinning, pinning by dragging an application in from
 * another program, a start button at its first end, and a clock at either
 * end with a panel for the date.
 * </summary>
 * <remarks>
 * Everything here is written for a dock that lies along the bottom or the
 * top of its surface, left to right, and that is how this file sees itself
 * on all four screen edges. For the left and right edges the window draws
 * it turned a quarter turn clockwise (PLAN.md sections 22.2 and 22.11): its
 * left end is then at the top of the screen, "width" is the screen's
 * height, and the bottom frame stands on the left edge and the top frame on
 * the right. Wherever a comment below says left, right, width, above or
 * below, it means in this file's own frame.
 *
 * Fills the whole surface, which is as long as the screen's edge and deeper
 * than the strip so zoomed icons have room (PLAN.md section 5.2). All the
 * sizes come from DockLayout; this file turns the pointer into an input for
 * it and draws the result. With the zoom switched off the layout is simply
 * given no larger size to grow to. The rows
 * come from TaskSource: pinned launchers and running applications. The
 * sizes, the spread and how solid the strip is come from the settings
 * object and change live.
 *
 * Six things beyond the zoom live here: the menu, reordering, pinning,
 * the swing tracker, the autohide slide and the drop from outside. The right click menu (DockMenu)
 * is opened for whatever row is under the pointer and its choices are
 * passed to TaskSource. Drag to reorder is one handler for the whole dock:
 * the held icon rides under the pointer, each crossing of a slot moves the
 * row in the task manager at once, the other icons slide, and the order is
 * committed, which saves it, when the button is let go. Pinning goes
 * through the menu. The swing tracker, further down, decides when an icon
 * is pushed. Autohide is decided by AutoHideController from what
 * this file tells it; this file only slides the dock off its edge and back.
 * The drop from outside (PLAN.md sections 16.8 and 16.9): a drag from another
 * program is accepted only when LauncherDrop says it names an installed
 * application, the icons part to show where it would land, and on the drop
 * TaskSource pins it there.
 *
 * The start button (PLAN.md section 17.8) and the clock (section 21) are not
 * rows. The layout is told there are more icons than rows: the button, when
 * it shows, is slot 0; the clock, when it shows, is the last slot before the
 * rows or the last slot of all, by its place; and a row's slot is its number
 * plus "lead". The zoom, the strip and the swing work on slots and need
 * nothing more. Which slot is what is asked of the slot map, never worked
 * out here, and everything that turns a position into a row treats the
 * button's slot and the clock's as no row. The window list, the pinned only
 * filter and the settings never hear of either.
 *
 * Two traps. The pointer is tracked in resting row coordinates, which stay
 * valid while zooming only because the zoom is anchored to the pointer.
 * And hover events stop while a mouse button is held, so during a drag the
 * zoom is fed from the drag handler, not the hover handler. A third: a drag
 * from another program brings no pointer or hover events at all, only drag
 * events, so the autohide logic is told about it separately.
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
     * <summary>Whether the dock is drawn in the top frame, with its screen edge side at its head: true on the top edge and, turned, on the right edge.</summary>
     * <remarks>
     * Everything vertical in this file's own frame is mirrored when this is
     * true: the strip and the icons sit against the top, icons grow
     * downwards, the menu opens below, and each icon puts its running mark
     * and its drag lift on the other side (PLAN.md section 11.5). Nothing
     * horizontal changes.
     * </remarks>
     */
    readonly property bool atTop: edgeRule.frame === "top"
    /**
     * <summary>Whether this dock is drawn turned a quarter turn clockwise, as it is on the left and right edges.</summary>
     * <remarks>
     * This file knows nothing of the turn beyond handing it to the icons,
     * which stand their pictures upright again. It goes on believing it is a
     * bottom dock or a top dock as wide as the screen is tall; the window
     * turns it (PLAN.md sections 22.2 and 22.11). A left dock is the bottom
     * dock turned and a right dock the top dock turned, so "atTop" above is
     * true for the top and the right edges.
     * </remarks>
     */
    readonly property bool turned: edgeRule.turned
    /** <summary>The side icons swing from, in this dock's own frame: "edge", "top", "bottom", "left" or "right". The owner chooses it as seen on the screen; for a turned dock that is translated.</summary> */
    readonly property string swingSide: edgeRule.swingSide

    /** <summary>What the dock's screen edge means for its drawing (PLAN.md section 22.7).</summary> */
    DockEdge {
        id: edgeRule
        edge: dock.settings.edge
        side: dock.settings.swingFrom
    }
    /** <summary>When true, menu and drag events are written to the log with their positions. For testing.</summary> */
    property bool verbose: false
    /**
     * <summary>Room kept free beside the strip, on the side away from the screen edge, so the menu and the clock's panel fit inside the surface.</summary>
     * <remarks>
     * For a dock that is not turned this need only be as tall as a menu:
     * 250. For a turned dock it is across the screen and must be as wide as
     * the wider popup. A closed popup does not know its width until it has
     * opened, so a floor of 320 is kept, wide enough for a long date at an
     * ordinary text size, and the surface does not have to grow under the
     * first click.
     * </remarks>
     */
    readonly property real menuRoom: turned ? Math.max(320, menu.width + 12, clockPanel.width + 12) : 250
    /**
     * <summary>The item the right click menu and the clock's panel belong to and are placed in.</summary>
     * <remarks>
     * This dock itself unless the window says otherwise. For a turned dock
     * the window gives an item of its own that is not turned: a popup placed
     * from inside a turned item stays upright but lands in the wrong place,
     * because its position is carried through the turn and its size is not
     * (PLAN.md section 22.11).
     * </remarks>
     */
    property Item popupHost: dock
    /** <summary>How wide the popups' host is: this dock's width, or its depth when it is turned.</summary> */
    readonly property real hostWidth: turned ? height : width
    /** <summary>How tall the popups' host is: this dock's depth, or its length when it is turned.</summary> */
    readonly property real hostHeight: turned ? width : height

    /**
     * <summary>Where a popup's left side goes in the host.</summary>
     * <param name="along">Where the popup should start along the dock, in this dock's own frame.</param>
     * <param name="popupWidth">The popup's width.</param>
     * <returns>For a dock that is not turned, the place along it, kept inside the host. For a turned dock, just clear of the strip on the side away from the screen edge.</returns>
     */
    function popupLeft(along, popupWidth) {
        if (!turned)
            return Math.max(4, Math.min(hostWidth - popupWidth - 4, along));
        // The top frame turned is the right edge; the bottom frame, the left.
        return atTop ? Math.max(0, hostWidth - restingHeight - popupWidth - 4) : Math.min(hostWidth - popupWidth, restingHeight + 4);
    }

    /**
     * <summary>Where a popup's top goes in the host.</summary>
     * <param name="along">Where the popup should start along the dock, in this dock's own frame.</param>
     * <param name="popupHeight">The popup's height.</param>
     * <returns>For a dock that is not turned, just clear of the strip on the side away from the screen edge. For a turned dock, the place along it, which is down the screen, kept inside the host.</returns>
     */
    function popupTop(along, popupHeight) {
        if (turned)
            return Math.max(4, Math.min(hostHeight - popupHeight - 4, along));
        return atTop ? Math.min(hostHeight - popupHeight, restingHeight + 4) : Math.max(0, hostHeight - restingHeight - popupHeight - 4);
    }
    /** <summary>Whether the right click menu or the clock's panel is showing. The window widens its input region while either is, and the dock is held in view.</summary> */
    readonly property bool menuOpen: menu.visible || clockPanel.visible
    /** <summary>How many slots at the left end of the layout are not rows: the start button and a clock at the left end, whichever are showing.</summary> */
    readonly property int lead: slotMap.lead
    /** <summary>How many slots the layout has: the rows, the start button and the clock.</summary> */
    readonly property int slots: slotMap.count
    /** <summary>Half a slot: how far anything stands aside for the drop gap.</summary> */
    readonly property real halfSlot: (layout.effectiveBase + layout.gap) / 2

    /** <summary>Which slot is the start button, which the clock and which a row (PLAN.md section 21.5, rule A).</summary> */
    DockSlotMap {
        id: slotMap
        rows: taskSource.count
        showStart: dock.settings.showStartButton
        showClock: dock.settings.showClock
        clockAtLeft: dock.settings.clockPlace === "left"
    }

    /** <summary>The time for the clock's face. Does nothing while the dock has no clock.</summary> */
    ClockTime {
        id: clockTime
        running: dock.settings.showClock
    }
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
        // A drag from another program over the showing dock holds it up as
        // the pointer would, and one that reaches the hidden dock's edge strip
        // brings it out as the pointer would, after the same short wait.
        pointerOverDock: (dock.pointerInside || dock.externalDrag) && dock.shown
        pointerOnEdge: dock.pointerOnEdge || dock.demoEdge || (dock.externalDrag && !dock.shown)
        /** <summary>The settings window and the menu of applications hold the dock just as the right click menu does.</summary> */
        menuOpen: dock.menuOpen || dock.settingsOpen || dock.startMenuOpen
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
     * <remarks>Idle when the pointer is not over the dock, during a drag of either kind, while the menu is open, while the dock is hidden, when the swing is switched off, and when the desktop has animations switched off.</remarks>
     */
    readonly property bool swingIdle: !(pointerInside || !isNaN(demoPointer)) || dragRow >= 0 || menuOpen || !shown || !settings.swing
        || animationsOff || externalDrag

    onSwingIdleChanged: {
        if (swingIdle)
            swingSlot = -1;
    }

    /**
     * <summary>Which slot a point of the row is in.</summary>
     * <param name="p">Position along the row, in resting row coordinates.</param>
     * <returns>The slot's number in the layout, the start button's slot included, or -1 when there are no icons at all.</returns>
     * <remarks>
     * A slot is an icon's width with half the gap on each side, so slots tile
     * the row with nothing between them; beyond either end the nearest slot
     * is given. Unlike rowAt, this never answers "between icons", which is
     * what stops a pointer on a gap from pushing icons over and over.
     * </remarks>
     */
    function slotAt(p) {
        const n = slots;
        if (n <= 0)
            return -1;
        const pitch = layout.effectiveBase + layout.gap;
        return Math.max(0, Math.min(n - 1, Math.floor((p + layout.gap / 2) / pitch)));
    }

    /**
     * <summary>The icon drawn in a slot.</summary>
     * <param name="slot">A slot number of the layout.</param>
     * <returns>The start button for its slot, the clock for its slot, the row's icon for any other, or null.</returns>
     */
    function itemForSlot(slot) {
        if (slot === slotMap.startSlot)
            return startButton;
        if (slot === slotMap.clockSlot)
            return clock;
        const row = slotMap.rowAt(slot);
        return row >= 0 ? icons.itemAt(row) : null;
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
        if (swingSlot < 0 || swingSlot >= slots) {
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
            const item = itemForSlot(here);
            if (item)
                item.kick(direction);
        } else if (!swingPushed && here === swingSlot && Math.abs(p - swingNotedX) >= 6) {
            // Arrived from off the dock, and has now moved sideways enough to
            // say which way it is going.
            swingPushed = true;
            const item = itemForSlot(swingSlot);
            if (item)
                item.kick(p > swingNotedX ? 1 : -1);
        }
    }

    onDemoPointerChanged: swingTrack(demoPointer)
    /** <summary>The start button or the clock coming, going or changing ends moves slots under a pointer that may not have moved: the swing tracker forgets its slot, as for a change in the rows.</summary> */
    onLeadChanged: swingSlot = -1
    /** <summary>The same, for a clock at the right end coming or going.</summary> */
    onSlotsChanged: swingSlot = -1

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

    // ------------------------------------------------------------------
    // The drop from outside (PLAN.md sections 16.8 and 16.9).
    // ------------------------------------------------------------------

    /** <summary>True from the moment an accepted drag from another program enters the dock until it leaves or is dropped.</summary> */
    property bool externalDrag: false
    /**
     * <summary>Where a dropped application would land, or -1 when no gap is showing.</summary>
     * <remarks>Counted in rows as they are now: 0 is before the first icon, the row count is after the last. Only set while the dock is showing.</remarks>
     */
    property int gapIndex: -1
    /** <summary>Where the drag from another program last was, in surface coordinates. Kept so the gap can be placed the moment a hidden dock has come out, before the hand moves again.</summary> */
    property real externalDragX: 0
    /** <summary>Whether icons slide when the gap opens, moves and closes. False when the desktop has animations switched off, and the gap then jumps.</summary> */
    readonly property bool gapSliding: externalDrag && !animationsOff
    /** <summary>How far the strip grows at each end while the gap is open, so the parted icons stay on it. The layout does not change.</summary> */
    property real gapSpread: gapReach
    /** <summary>The same growth without the easing, for the input region, which must be in place at once and only ever grows under a drag.</summary> */
    readonly property real gapReach: gapIndex >= 0 ? (layout.effectiveBase + layout.gap) / 2 : 0

    /** <summary>The strip grows and shrinks smoothly with the gap, unless the desktop has animations switched off.</summary> */
    Behavior on gapSpread {
        enabled: !dock.animationsOff
        NumberAnimation {
            duration: 140
            easing.type: Easing.OutCubic
        }
    }

    /**
     * <summary>How far an icon stands aside for the gap.</summary>
     * <param name="row">The icon's row number.</param>
     * <returns>Half a slot to the left for icons before the gap, half a slot to the right for the rest, 0 when no gap is showing.</returns>
     */
    function gapShift(row) {
        if (gapIndex < 0)
            return 0;
        const half = (layout.effectiveBase + layout.gap) / 2;
        return row < gapIndex ? -half : half;
    }

    /**
     * <summary>Puts the gap where a drag from another program now is.</summary>
     * <param name="x">The drag's horizontal position in surface coordinates.</param>
     * <remarks>
     * The place is the boundary between slots nearest the drag, on the
     * resting row, from before the first icon to after the last, and never
     * before the start button or a clock at the left end, nor after a clock
     * at the right end. A hidden dock shows no gap; it gets one once it has
     * come out.
     * </remarks>
     */
    function placeGap(x) {
        externalDragX = x;
        if (!shown) {
            gapIndex = -1;
            return;
        }
        const pitch = layout.effectiveBase + layout.gap;
        const p = x - originX;
        // The slots before the rows are taken off, so the gap never opens
        // before them, and the row count is the most, so never after a
        // clock at the right end.
        gapIndex = pitch > 0 ? Math.max(0, Math.min(taskSource.count, Math.round((p + layout.gap / 2) / pitch) - lead)) : 0;
    }

    /** <summary>Ends a drag from another program: the gap closes and the dock is no longer held for it.</summary> */
    function endExternalDrag() {
        if (!animationsOff && (externalDrag || gapIndex >= 0))
            settle.restart();
        externalDrag = false;
        gapIndex = -1;
    }

    /**
     * <summary>Keeps the gap in step with the dock hiding and coming out.</summary>
     * <remarks>
     * A dock that hides takes its gap with it. A dock that comes out under a
     * drag gets its gap at once, where the drag last was: the hand may be
     * waiting at the edge without moving, and a drop then must still land
     * under it and not at the end.
     * </remarks>
     */
    onShownChanged: {
        if (!shown)
            gapIndex = -1;
        else if (externalDrag)
            placeGap(externalDragX);
    }

    /** <summary>The tested drop rule, with this session's application folders and Desktop folder.</summary> */
    LauncherDrop {
        id: dropRule
    }

    /**
     * <summary>A safety net for a drag that is lost without a leave or a drop.</summary>
     * <remarks>
     * The desktop reports a drag's movement, not its staying still, so a
     * short wait would close the gap under a hand at rest. Only if nothing
     * at all is heard for this long is the drag taken as lost and the dock
     * tidied up. A drag that then moves again is taken up again by the drop
     * area.
     * </remarks>
     */
    Timer {
        id: dragLost
        interval: 10000
        running: dock.externalDrag
        onTriggered: {
            if (dock.verbose)
                console.info("DROP lost: no drag event for 10 seconds");
            dock.endExternalDrag();
        }
    }
    /** <summary>When true the menu is not closed for want of a pointer. Only for showing it in a screenshot.</summary> */
    property bool holdMenu: false

    /** <summary>The user chose "Quit Wobbledock".</summary> */
    signal quitRequested
    /** <summary>The start button was clicked. The window, which will own the menu of applications, acts on it.</summary> */
    signal startRequested
    /** <summary>The user chose "Settings". The window, which owns the settings window, opens it.</summary> */
    signal settingsRequested
    /** <summary>Whether the settings window is open. An autohiding dock stays showing while it is, so changes can be seen.</summary> */
    property bool settingsOpen: false
    /** <summary>Whether the menu of applications is open. Set by the window, which owns that menu. An autohiding dock stays showing while it is.</summary> */
    property bool startMenuOpen: false
    /** <summary>Where the menu of applications should line up along the dock: the first end of the strip at rest, which does not move with the zoom. Across the screen, or down it for a turned dock.</summary> */
    readonly property real startMenuX: originX - pad

    /** <summary>The layout object, so the window can size itself from it.</summary> */
    readonly property alias layout: layout
    /** <summary>Height the strip needs at rest, edge margin included. In the "reserve" mode this is the space reserved from other windows; in the other modes nothing is reserved.</summary> */
    readonly property real restingHeight: layout.effectiveBase + 2 * pad + edgeMargin
    /** <summary>Height the surface needs: room for the largest icon, or for the menu beside the strip, whichever is more.</summary> */
    readonly property real surfaceHeight: Math.max(layout.effectiveMax + 2 * pad + edgeMargin, restingHeight + menuRoom)
    /**
     * <summary>Where the left end of the resting row sits on the surface.</summary>
     * <remarks>
     * From the dock's position along its edge (PLAN.md section 20.5): the
     * middle at 50, which is where every dock sat before there was a
     * position, and towards either end as far as leaves room for the zoom
     * and for the 16 pixels of clear screen beyond the strip's padding.
     * Worked out by the layout object from the inputs given to it below.
     * Everything drawn and every rectangle that takes the pointer is placed
     * from this one value.
     * </remarks>
     */
    readonly property real originX: layout.start
    /**
     * <summary>The dock's own rectangle for pointer input, in this item's coordinates, before any autohide slide.</summary>
     * <remarks>
     * The strip, grown away from the screen edge to cover the tallest icon
     * while zoomed and towards it as far as the edge itself, so a pointer
     * resting on the edge still reaches the dock. It is one of three things
     * the window may give the pointer to; Main.qml decides which: the whole
     * surface while the menu is open, only the thin edge strip while the
     * dock is hidden, and otherwise this rectangle moved by slideY together
     * with the edge strip. While the gap is open it reaches half a slot
     * further at each end, as the drawn strip does, so a drag over the grown
     * ends is still over the dock.
     * </remarks>
     */
    readonly property rect activeRect: Qt.rect(originX + layout.rowLeft - pad - gapReach,
                                               atTop ? 0 : height - edgeMargin - 2 * pad - layout.largestSize,
                                               layout.rowWidth + 2 * pad + 2 * gapReach,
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
        /** <summary>The rows and whichever of the start button and the clock are showing.</summary> */
        count: dock.slots
        // From the settings object, already checked and in range, whether the
        // value came from the file or from the settings window. The gap is not
        // a setting.
        baseSize: dock.settings.baseSize
        // With the zoom switched off the icons simply have no larger size to
        // grow to; the setting itself is kept for when it is switched back on.
        maxSize: dock.settings.zoom ? dock.settings.maxSize : dock.settings.baseSize
        gap: 8
        spread: dock.settings.spread
        // The resting strip may use the surface's length less its own
        // padding and 16 pixels of clear screen at each end, so it never
        // touches the corners.
        available: Math.max(1, dock.width - 2 * dock.pad - 32)
        // Where the row sits along the surface: the dock's own setting, with
        // the same 16 pixels of clear screen beyond the strip's padding.
        surfaceWidth: dock.width
        position: dock.settings.position
        clear: dock.pad + 16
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

    /**
     * <summary>Takes drags from other programs and pins an installed application where it is dropped.</summary>
     * <remarks>
     * The whole decision is made as the drag enters, from the addresses it
     * carries: LauncherDrop either names an installed application or the
     * drag is declined, and a declined drag is what makes the desktop show
     * its "no" pointer. The same check is made again on the drop, since the
     * disk may have changed in between. The compositor only delivers a drag
     * inside the input region, so this fills the surface without widening
     * what the dock takes.
     * </remarks>
     */
    DropArea {
        anchors.fill: parent

        /**
         * <summary>The addresses a drag carries, as text.</summary>
         * <param name="drag">The drag event.</param>
         * <returns>Its addresses in order; when it has none but carries text, the lines of that text.</returns>
         */
        function addressesOf(drag) {
            if (drag.hasUrls && drag.urls.length > 0)
                return drag.urls.map(u => String(u));
            if (drag.hasText)
                return String(drag.text).split(/\r?\n/);
            return [];
        }

        /** <summary>Decides the whole drag as it arrives: declined, or accepted with the gap opened and the dock held.</summary> */
        onEntered: drag => {
            const launcher = dropRule.launcherFor(addressesOf(drag));
            if (launcher === "") {
                drag.accepted = false;
                if (dock.verbose)
                    console.info("DROP declined on enter: nothing in the drag is an installed application");
                return;
            }
            drag.accept(Qt.CopyAction);
            dock.externalDrag = true;
            dock.placeGap(drag.x);
            dragLost.restart();
            if (dock.verbose)
                console.info("DROP enter accepted hidden=" + !dock.shown + " gap=" + dock.gapIndex);
        }
        /**
         * <summary>Moves the gap with the drag.</summary>
         * <remarks>Only an accepted drag reports its position. The drag is marked as in progress again here, in case the safety timer had given it up while the hand was still.</remarks>
         */
        onPositionChanged: drag => {
            dock.externalDrag = true;
            dock.placeGap(drag.x);
            dragLost.restart();
        }
        /** <summary>The drag left without a drop: the gap closes and the dock is no longer held.</summary> */
        onExited: {
            if (dock.verbose)
                console.info("DROP leave");
            dock.endExternalDrag();
        }
        /** <summary>Checks the drag once more and pins the application at the gap, or does nothing if the check now fails.</summary> */
        onDropped: drop => {
            const launcher = dropRule.launcherFor(addressesOf(drop));
            // A drop on a dock that has not come out yet has no gap: it goes at the end.
            const place = dock.gapIndex >= 0 ? dock.gapIndex : taskSource.count;
            dock.endExternalDrag();
            if (launcher === "") {
                drop.accepted = false;
                if (dock.verbose)
                    console.info("DROP refused: the check failed at the drop");
                return;
            }
            const placed = taskSource.pinAt(launcher, place);
            drop.accept(Qt.CopyAction);
            if (dock.verbose)
                console.info("DROP pinned place=" + place + " placed=" + placed + " rows=" + taskSource.count);
        }
    }

    /**
     * <summary>The dark rounded strip the icons sit on.</summary>
     * <remarks>
     * Follows the row as it widens under the zoom, grows at both ends while
     * the drop gap is open, and is as solid as the settings say. Drawing
     * only: it takes no input and nothing is laid out from it.
     * </remarks>
     */
    Rectangle {
        id: strip
        // Grown at both ends while the gap is open; see gapSpread.
        x: dock.originX + layout.rowLeft - dock.pad - dock.gapSpread
        y: dock.atTop ? dock.edgeMargin : dock.height - dock.edgeMargin - height
        width: layout.rowWidth + 2 * dock.pad + 2 * dock.gapSpread
        height: layout.effectiveBase + 2 * dock.pad
        radius: 16
        // The strip's own dark colour and faint light edge, both as solid
        // as the settings say. 72 per cent is what they were before this
        // was a setting; at 0 neither is drawn.
        color: Qt.rgba(0x16 / 255, 0x1a / 255, 0x20 / 255, dock.settings.backgroundOpacity / 100)
        border.width: 1
        border.color: Qt.rgba(1, 1, 1, Math.min(1, (0x30 / 255) * dock.settings.backgroundOpacity / 72))
    }

    TaskSource {
        id: taskSource
        settings: dock.settings
    }

    /**
     * <summary>Which row is under a point of the surface.</summary>
     * <param name="x">Horizontal position in surface coordinates.</param>
     * <returns>The row number, or -1 for a gap, the start button, the clock, or anywhere off the row.</returns>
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
        const slot = Math.floor(p / pitch);
        // The space between two icons belongs to neither.
        if (p - slot * pitch > layout.effectiveBase)
            return -1;
        return slotMap.rowAt(slot);
    }

    /**
     * <summary>Where the middle of a row's icon is on the surface at rest.</summary>
     * <param name="row">Row number.</param>
     * <returns>A point in surface coordinates. Used by the drag self test to aim its pretend pointer.</returns>
     */
    function rowCentre(row) {
        return Qt.point(originX + (row + lead) * (layout.effectiveBase + layout.gap) + layout.effectiveBase / 2,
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
        parent: dock.popupHost
        x: dock.popupLeft(wantedX, width)
        y: dock.popupTop(wantedX, height)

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
        // The clock's panel is there to be read, so it is given three
        // seconds where the menu has under one. A panel opened without the
        // pointer has its own, longer, timer below.
        interval: clockPanel.visible ? 3000 : 900
        running: dock.menuOpen && !hover.hovered && !dock.holdMenu && !clockPanel.openedByPress
        onTriggered: {
            menu.close();
            clockPanel.close();
        }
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
            // In rows: the slots before the rows are taken off, so an icon
            // can never be carried in front of the start button or a clock
            // at the left end, nor past a clock at the right end.
            const target = Math.max(0, Math.min(taskSource.count - 1, Math.floor(p / pitch) - dock.lead));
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

    /**
     * <summary>The start button: slot 0 of the layout when it is showing.</summary>
     * <remarks>
     * Drawn with the same component as an icon, so it grows and swings with
     * its neighbours, but it stands for no row: it has no running mark, it
     * cannot be dragged, and while the drop gap is open it stands aside with
     * the icons before the gap. A left click asks for the menu of
     * applications; a right click falls through to the dock's own menu.
     * </remarks>
     */
    DockIcon {
        id: startButton
        visible: slotMap.startSlot === 0
        // The desktop's own mark for its application menu, from the icon theme.
        source: "start-here-kde"
        maxSize: layout.effectiveMax
        width: layout.sizes[0] ?? layout.effectiveBase
        height: width
        x: dock.originX + (layout.lefts[0] ?? 0) - (dock.gapIndex >= 0 ? dock.halfSlot : 0)
        y: dock.atTop ? dock.edgeMargin + dock.pad : dock.height - dock.edgeMargin - dock.pad - height
        z: swinging ? 1 : 0
        atTop: dock.atTop
        turned: dock.turned
        swingSide: dock.swingSide
        edgeRoom: dock.edgeMargin + dock.pad
        settings: dock.settings
        Accessible.role: Accessible.Button
        Accessible.name: qsTr("Applications menu")
        /** <summary>A screen reader's "press" does what a click does.</summary> */
        Accessible.onPressAction: dock.startRequested()
        /** <summary>A left click asks the window for the menu of applications.</summary> */
        onLeftClicked: {
            if (dock.verbose)
                console.info("START clicked");
            dock.startRequested();
        }

        /** <summary>Slides aside with the icons when the drop gap opens and closes, and otherwise follows the zoom frame by frame.</summary> */
        Behavior on x {
            enabled: dock.reordering || dock.gapSliding
            SmoothedAnimation {
                duration: 140
                velocity: -1
            }
        }
    }

    /**
     * <summary>The clock: the last slot before the rows or the last slot of all, by its place, when it is showing.</summary>
     * <remarks>
     * Drawn with the same component as an icon, with a clock face for its
     * picture, so it grows and swings with its neighbours, hands and all. It
     * stands for no row: it has no running mark and cannot be dragged, and
     * while the drop gap is open it stands aside on its own side of the gap.
     * A left click opens the panel with the date and the time in figures,
     * and a second closes it; a right click falls through to the dock's own
     * menu.
     * </remarks>
     */
    DockIcon {
        id: clock
        /** <summary>The clock's slot, or -1 when the dock has no clock.</summary> */
        readonly property int slot: slotMap.clockSlot

        visible: slot >= 0
        source: ""
        picture: clockPicture
        maxSize: layout.effectiveMax
        width: layout.sizes[slot] ?? layout.effectiveBase
        height: width
        // Before the rows it stands aside to the left for the drop gap, as
        // the start button does; after them, to the right.
        x: dock.originX + (layout.lefts[slot] ?? 0) + (dock.gapIndex >= 0 ? (slot < dock.lead ? -dock.halfSlot : dock.halfSlot) : 0)
        y: dock.atTop ? dock.edgeMargin + dock.pad : dock.height - dock.edgeMargin - dock.pad - height
        z: swinging ? 1 : 0
        atTop: dock.atTop
        turned: dock.turned
        swingSide: dock.swingSide
        edgeRoom: dock.edgeMargin + dock.pad
        settings: dock.settings
        Accessible.role: Accessible.Button
        Accessible.name: qsTr("Clock, %1").arg(clockTime.text)
        // The date is given here as well, so that the panel is not the only
        // way to it for someone who cannot see the dock.
        Accessible.description: qsTr("%1. Press to show the date and the time larger.").arg(clockTime.dateText)
        /** <summary>A screen reader's "press" opens or closes the panel. Opened this way it stays up for ten seconds, since there is no pointer to say when it has been read.</summary> */
        Accessible.onPressAction: dock.toggleClockPanel(true)
        /** <summary>Notes when the press of a click began, for toggleClockPanel.</summary> */
        onLeftPressed: clockPanel.pressedAt = Date.now()
        /** <summary>A left click opens the panel, or leaves it closed if this same click has just closed it.</summary> */
        onLeftClicked: dock.toggleClockPanel(false)

        /** <summary>Slides aside with the icons when the drop gap opens and closes, and otherwise follows the zoom frame by frame.</summary> */
        Behavior on x {
            enabled: dock.reordering || dock.gapSliding
            SmoothedAnimation {
                duration: 140
                velocity: -1
            }
        }
    }

    /**
     * <summary>Opens the clock's panel, or closes it.</summary>
     * <param name="byPress">True when asked for by a screen reader's press and not by a click of the pointer.</param>
     * <remarks>
     * A press outside the panel closes it, and the clock is outside it, so
     * the press of a second click has already closed the panel by the time
     * the click itself arrives. A panel that closed at or after the moment
     * this click's press began is therefore left closed, however long the
     * button was held, which is what makes the second click close it and
     * not open it again. The tenth of a second allows for the panel closing
     * a moment before the press is reported here.
     * </remarks>
     */
    function toggleClockPanel(byPress) {
        if (clockPanel.visible) {
            clockPanel.close();
            return;
        }
        if (!byPress && clockPanel.closedAt >= clockPanel.pressedAt - 100)
            return;
        if (dock.verbose)
            console.info("CLOCK panel open");
        // Where the clock is now. Not followed afterwards: the clock moves
        // as the zoom relaxes, and a panel that slid about under the pointer
        // would be hard to read.
        clockPanel.wantedCentre = clock.x + clock.width / 2;
        clockPanel.openedByPress = byPress;
        clockPanel.open();
    }

    /** <summary>Closes a panel that was opened without the pointer, ten seconds after it opened.</summary> */
    Timer {
        interval: 10000
        running: clockPanel.visible && clockPanel.openedByPress
        onTriggered: clockPanel.close()
    }

    /** <summary>A dock whose clock is switched off, or moved to its other end, while the panel is open takes the panel away with it.</summary> */
    Connections {
        target: dock.settings
        /** <summary>The clock was switched on or off.</summary> */
        function onShowClockChanged() {
            clockPanel.close();
        }
        /** <summary>The clock was moved to the other end.</summary> */
        function onClockPlaceChanged() {
            clockPanel.close();
        }
    }

    /** <summary>The panel with the date and the time in figures, beside the strip on the side away from the screen edge, in line with the clock and kept inside the surface.</summary> */
    ClockPanel {
        id: clockPanel
        /** <summary>When the panel last closed, so that the click which closed it does not open it again.</summary> */
        property double closedAt: 0
        /** <summary>When the left button was last pressed on the clock.</summary> */
        property double pressedAt: 0
        /** <summary>Where the middle of the clock was when the panel opened; the panel is centred on it.</summary> */
        property real wantedCentre: 0
        /** <summary>Whether the panel was opened by a screen reader's press and not by the pointer.</summary> */
        property bool openedByPress: false

        dateText: clockTime.dateText
        timeText: clockTime.text
        parent: dock.popupHost
        // Centred on the clock: across for a dock that is not turned, down
        // the screen for one that is.
        x: dock.popupLeft(wantedCentre - width / 2, width)
        y: dock.popupTop(wantedCentre - height / 2, height)
        /** <summary>Notes the moment, for toggleClockPanel.</summary> */
        onClosed: {
            closedAt = Date.now();
            openedByPress = false;
            if (dock.verbose)
                console.info("CLOCK panel closed");
        }
    }

    /** <summary>The clock's picture: the face, with its hands where the time says.</summary> */
    Component {
        id: clockPicture

        ClockFace {
            hourAngle: clockTime.hourAngle
            minuteAngle: clockTime.minuteAngle
        }
    }

    /** <summary>One icon for each row the dock shows.</summary> */
    Repeater {
        id: icons
        model: taskSource.model

        /**
         * <summary>One row's icon, sized and placed by the layout.</summary>
         * <remarks>
         * Its place along the dock is the layout's, except in two cases:
         * the icon held in a reorder drag rides under the pointer, and
         * during a drag from another program every icon stands aside for
         * the gap.
         * </remarks>
         */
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
            width: layout.sizes[index + dock.lead] ?? layout.effectiveBase
            height: width
            // The held icon rides under the pointer; every other icon sits
            // in its slot. While reordering, a change of slot is a slide,
            // not a jump, which is what makes the drag readable.
            // During a drag from another program the icons also stand
            // aside for the gap.
            x: dragged ? dock.dragX - width / 2 : dock.originX + (layout.lefts[index + dock.lead] ?? 0) + dock.gapShift(index)
            // A dragged icon in front of everything, a swinging one in front
            // of its still neighbours, since it leans over them.
            z: dragged ? 2 : swinging ? 1 : 0
            edgeRoom: dock.edgeMargin + dock.pad
            settings: dock.settings

            /** <summary>A change of place is a slide, not a jump, but only while reordering or while the drop gap is moving; at any other time the icon must follow the zoom frame by frame.</summary> */
            Behavior on x {
                enabled: (dock.reordering || dock.gapSliding) && !dragged
                SmoothedAnimation {
                    duration: 140
                    velocity: -1
                }
            }
            y: dock.atTop ? dock.edgeMargin + dock.pad : dock.height - dock.edgeMargin - dock.pad - height
            atTop: dock.atTop
            turned: dock.turned
            swingSide: dock.swingSide
        }
    }
}
