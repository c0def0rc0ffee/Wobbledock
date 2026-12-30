/**
 * <summary>
 * The dock itself: a row of icons on a rounded strip that swell and swing
 * under the pointer, each if switched on, with the right click menu, drag
 * to reorder, pinning, pinning by dragging an application in from
 * another program, a start button at its first end, and docklets at either
 * end: a clock with a panel for the date, a show desktop button, a
 * notifications bell with its panel, and the system tray.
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
 * The start button (PLAN.md section 17.8) and the docklets (section 21 for
 * the clock; the others since 3.3.0) are not rows. The layout is told there
 * are more icons than rows: the button, when it shows, is slot 0; the
 * docklets at the left end follow it and those at the right end follow the
 * rows; and a row's slot is its number plus "lead". The zoom, the strip and
 * the swing work on slots and need nothing more. Which slot is what is
 * asked of the slot map, never worked out here, and everything that turns a
 * position into a row treats the button's slot and every docklet's as no
 * row. The window list, the pinned only filter and the settings never hear
 * of them.
 *
 * Two effects follow the pointer from slot to slot (3.3.0): the glow, drawn
 * on whichever icon the pointer is on, and the hop, which an icon makes once
 * as the pointer arrives on it. Both are worked out from hoverSlot, and both
 * stay still while a drag or a menu is under way.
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
    /**
     * <summary>Space between the strip and the screen edge, from the settings (edgeDistance, 6 unless set).</summary>
     * <remarks>
     * Everything that measures from the edge goes through this one value:
     * the resting height, and with it the reserved space and the hiding
     * slide, the surface's depth, and activeRect, which reaches down to the
     * edge across the gap. So a pointer in the gap under the dock is over the
     * dock, and holds an autohiding dock up, whatever the gap's size.
     * </remarks>
     */
    readonly property real edgeMargin: settings.edgeDistance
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
     * first click. A dock with the tray or the bell keeps 400 for a dock
     * that is not turned, since their menus and panel run longer; anything
     * longer still scrolls.
     * </remarks>
     */
    readonly property real menuRoom: turned ? Math.max(320, menu.width + 12, clockPanel.width + 12, noticePanel.width + 12, trayMenu.width + 12)
                                            : (settings.showTray || settings.showNotifications ? 400 : 250)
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
    /** <summary>Whether the right click menu, the clock's panel, the bell's panel or a tray item's menu is showing. The window widens its input region while any is, and the dock is held in view.</summary> */
    readonly property bool menuOpen: menu.visible || clockPanel.visible || noticePanel.visible || trayMenu.visible
    /** <summary>How many slots at the left end of the layout are not rows: the start button and the docklets at the left end, whichever are showing.</summary> */
    readonly property int lead: slotMap.lead
    /** <summary>How many slots the layout has: the rows, the start button and the docklets.</summary> */
    readonly property int slots: slotMap.count
    /** <summary>Half a slot: how far anything stands aside for the drop gap.</summary> */
    readonly property real halfSlot: (layout.effectiveBase + layout.gap) / 2

    /** <summary>Which slot is the start button, which a docklet and which a row (PLAN.md section 21.5, rule A).</summary> */
    DockSlotMap {
        id: slotMap
        rows: taskSource.count
        showStart: dock.settings.showStartButton
        showClock: dock.settings.showClock
        clockAtLeft: dock.settings.clockPlace === "left"
        clockWide: dock.settings.clockStyle === "wide"
        clockExtraWide: dock.settings.clockStyle === "extrawide"
        showDesktop: dock.settings.showDesktopButton
        desktopAtLeft: dock.settings.desktopPlace === "left"
        trayCount: tray.count
        trayAtLeft: dock.settings.trayPlace === "left"
        showNotices: dock.settings.showNotifications
        noticesAtLeft: dock.settings.notificationsPlace === "left"
    }

    /** <summary>KWin's show desktop, for the button. Does nothing while the dock has no such button.</summary> */
    DesktopToggle {
        id: desktopToggle
        running: dock.settings.showDesktopButton
    }

    /** <summary>The system tray's items. Empty, and the host not registered, while the dock has no tray.</summary> */
    TrayModel {
        id: tray
        running: dock.settings.showTray
        // Only where a click has something of the desktop's own to open.
        status: dock.settings.trayStatus && (Platform.kde || Platform.cinnamon)
        /** <summary>An item that would not activate itself has a menu to show instead.</summary> */
        onMenuWanted: row => dock.openTrayMenu(row)
    }

    /** <summary>The notifications for the bell. Not watching while the dock has no bell.</summary> */
    NoticeModel {
        id: noticeSource
        running: dock.settings.showNotifications
        /** <summary>A notification that arrives while the panel is open has been seen already.</summary> */
        onUnreadChanged: {
            if (unread > 0 && noticePanel.visible)
                markRead();
        }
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

    /** <summary>Another dock stacked with this one is in use. Set by the window from the settings store (PLAN.md section 27).</summary> */
    property bool stackHeld: false
    /** <summary>The pointer is on the edge strip of another dock stacked with this one. Set by the window from the settings store.</summary> */
    property bool stackEdge: false
    /**
     * <summary>This dock's own share of being in use, for the other docks of its stack.</summary>
     * <remarks>Only this dock's own pointer, menus and drags, never what it hears from the stack, or two docks would hold each other up for ever.</remarks>
     */
    readonly property bool heldHere: ((dock.pointerInside || dock.externalDrag) && dock.shown) || dock.menuOpen || dock.settingsOpen || dock.startMenuOpen || dock.dragRow >= 0
    /** <summary>The pointer, or a drag, on this dock's own edge strip, for the other docks of its stack.</summary> */
    readonly property bool edgeHere: dock.pointerOnEdge || dock.demoEdge || (dock.externalDrag && !dock.shown)

    AutoHideController {
        id: hider
        enabled: dock.settings.mode === "autohide"
        // A hidden dock is slid out from under the pointer's own coordinates,
        // so its hover test can read true while nothing is visible there.
        // Only a showing dock may count as having the pointer over it.
        // A drag from another program over the showing dock holds it up as
        // the pointer would, and one that reaches the hidden dock's edge strip
        // brings it out as the pointer would, after the same short wait.
        // Stacked docks move as one (PLAN.md section 27): another dock of the
        // stack in use holds this one as the pointer would, and the edge
        // under the stack, which only one of their surfaces can hear, brings
        // them all out.
        pointerOverDock: ((dock.pointerInside || dock.externalDrag) && dock.shown) || dock.stackHeld
        pointerOnEdge: dock.edgeHere || dock.stackEdge
        /** <summary>The settings window and the menu of applications hold the dock just as the right click menu does.</summary> */
        menuOpen: dock.menuOpen || dock.settingsOpen || dock.startMenuOpen
        dragging: dock.dragRow >= 0
        /** <summary>The two waits, from this dock's settings since 3.6.0.</summary> */
        showDelay: Math.round(dock.settings.showDelay)
        hideDelay: Math.round(dock.settings.hideDelay)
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
     * <returns>The start button, a docklet or a tray item for their slots, the row's icon for any other, or null.</returns>
     */
    function itemForSlot(slot) {
        if (slot < 0)
            return null;
        if (slot === slotMap.startSlot)
            return startButton;
        // Read from the slot map, never from the clock's own properties: this
        // runs while the pointer moves, and the clock's may be mid update.
        if (slotMap.clockSlot >= 0 && slot >= slotMap.clockSlot && slot < slotMap.clockSlot + slotMap.clockSpan)
            return clock;
        if (slot === slotMap.desktopSlot)
            return desktopButton;
        if (slot === slotMap.noticesSlot)
            return bell;
        const trayIndex = slotMap.trayIndexAt(slot);
        if (trayIndex >= 0)
            return trayIcons.itemAt(trayIndex);
        const row = slotMap.rowAt(slot);
        return row >= 0 ? icons.itemAt(row) : null;
    }

    /**
     * <summary>How far a slot that is not a row stands aside for the drop gap.</summary>
     * <param name="slot">The slot.</param>
     * <returns>Half a slot to the left before the rows, half to the right after them, 0 when no gap is showing.</returns>
     */
    function asideFor(slot) {
        if (gapIndex < 0)
            return 0;
        return slot < lead ? -halfSlot : halfSlot;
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
            // Crossing from one part of a wide clock to another is not
            // arriving on a new icon, so it pushes nothing.
            const sameIcon = itemForSlot(here) === itemForSlot(swingSlot);
            swingSlot = here;
            swingNotedX = p;
            swingPushed = true;
            const item = itemForSlot(here);
            if (item && !sameIcon)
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

    /**
     * <summary>The slot the pointer is on, for the glow and the hop, or -1.</summary>
     * <remarks>-1 while the pointer is off the dock, during a drag of either kind, while a menu or panel is open, and while the dock is hidden, so nothing glows or hops then.</remarks>
     */
    readonly property int hoverSlot: (pointerInside || !isNaN(demoPointer)) && dragRow < 0 && !externalDrag && !menuOpen && shown
        ? slotAt(isNaN(demoPointer) ? lastPointer : demoPointer) : -1

    /** <summary>How many slots there were when the hover slot last changed, so that slots moving under a still pointer are not taken for the pointer moving.</summary> */
    property int hopSlotsSeen: 0
    /** <summary>The icon the pointer was last on, so that crossing from one part of a wide clock to another does not make it hop again.</summary> */
    property Item hopItemSeen: null

    /** <summary>The pointer has arrived on a new slot: its icon hops, if the hop is switched on and the desktop has animations on. A change made by an icon coming or going under a still pointer makes nothing hop.</summary> */
    onHoverSlotChanged: {
        const shifted = slots !== hopSlotsSeen;
        hopSlotsSeen = slots;
        const item = itemForSlot(hoverSlot);
        const same = item !== null && item === hopItemSeen;
        hopItemSeen = item;
        if (shifted || same || hoverSlot < 0 || !settings.hoverBounce || animationsOff)
            return;
        if (item)
            item.bounce();
    }

    /**
     * <summary>Whether the icon in a slot should glow now.</summary>
     * <param name="slot">The icon's slot.</param>
     * <returns>True when the glow is switched on and the pointer is on that slot.</returns>
     */
    function glowsAt(slot) {
        return settings.hoverGlow && slot >= 0 && slot === hoverSlot;
    }

    onDemoPointerChanged: swingTrack(demoPointer)
    /** <summary>The start button or a docklet coming, going or changing ends moves slots under a pointer that may not have moved: the swing tracker forgets its slot, as for a change in the rows.</summary> */
    onLeadChanged: swingSlot = -1
    /** <summary>The same, for a docklet at the right end coming or going.</summary> */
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
        // With verbose logging, says when this dock shows or hides, so that
        // stacked docks can be seen moving together.
        if (dock.verbose)
            console.info("AUTOHIDE dock=" + dock.settings.number + " shown=" + dock.shown + " t=" + Date.now() % 100000);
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

    /**
     * <summary>Whether the dock is being used: the pointer, or the demo pointer, on it, a menu or panel of it open, the settings window on it, the menu of applications open, or a drag under way.</summary>
     * <remarks>A dock that stays behind windows comes to the front while this is true, so its growing icons and its menus are not hidden under a window.</remarks>
     */
    readonly property bool inUse: pointerInside || !isNaN(demoPointer) || demoEdge || menuOpen || settingsOpen || startMenuOpen || dragRow >= 0 || externalDrag
    /**
     * <summary>Whether a dock that stays behind windows should be in front of them now. Set by inUse, and cleared a moment after use ends.</summary>
     * <remarks>The moment lets the icons shrink back in view and stops the dock dropping behind and rising again as the pointer brushes its edge. Read by the window, which owns the layer; meaningless in the other modes.</remarks>
     */
    property bool raised: false
    /** <summary>Logs the dock rising and dropping back, for testing.</summary> */
    onRaisedChanged: if (dock.verbose)
        console.info("LAYER raised=" + raised + " mode=" + settings.mode)
    /** <summary>Use began: rise at once. Use ended: drop back after a moment.</summary> */
    onInUseChanged: {
        if (inUse) {
            lowerAgain.stop();
            raised = true;
        } else {
            lowerAgain.restart();
        }
    }
    /** <summary>Drops the dock back behind windows once it has been out of use for 1.2 seconds: long enough for a pointer that overshoots or pauses to come back without losing it.</summary> */
    Timer {
        id: lowerAgain
        interval: 1200
        onTriggered: dock.raised = false
    }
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

    /**
     * <summary>The mark that says "this is the dock" when Settings shows it: a blue outline and tint over the strip, flashed by flashMark.</summary>
     * <remarks>
     * Drawing only, over the strip and under the icons, and invisible at
     * rest. Follows the strip as it grows with the zoom. Flashed three times
     * over 1.8 seconds, under two flashes a second, well inside the limit of
     * three a second for anything that flashes. With the desktop's
     * animations off it does not flash at all: it shows steadily for 1.5
     * seconds and goes.
     * </remarks>
     */
    Rectangle {
        id: markOutline
        x: strip.x - 3
        y: strip.y - 3
        width: strip.width + 6
        height: strip.height + 6
        radius: strip.radius + 3
        color: Qt.rgba(0x3d / 255, 0xae / 255, 0xe9 / 255, 0.28)
        border.width: 3
        border.color: "#3daee9"
        opacity: 0
        visible: opacity > 0

        /** <summary>Three flashes: up quickly, held, down, a short rest.</summary> */
        SequentialAnimation {
            id: markFlash
            loops: 3
            NumberAnimation { target: markOutline; property: "opacity"; to: 1; duration: 150; easing.type: Easing.OutQuad }
            PauseAnimation { duration: 150 }
            NumberAnimation { target: markOutline; property: "opacity"; to: 0; duration: 200; easing.type: Easing.InQuad }
            PauseAnimation { duration: 100 }
        }

        /** <summary>The steady showing used instead of the flashes while animations are off.</summary> */
        Timer {
            id: markSteady
            interval: 1500
            onTriggered: markOutline.opacity = 0
        }
    }

    /**
     * <summary>Flashes the mark round this dock, so the person can see which dock the settings are for.</summary>
     * <remarks>Starts again from the beginning if it is already flashing. Shows steadily for a moment instead while the desktop has animations off.</remarks>
     */
    function flashMark() {
        markFlash.stop();
        markSteady.stop();
        markOutline.opacity = 0;
        if (animationsOff) {
            markOutline.opacity = 1;
            markSteady.start();
        } else {
            markFlash.start();
        }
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
        return slotMap.rowAt(slotUnder(x));
    }

    /**
     * <summary>Which slot's icon is under a point of the surface.</summary>
     * <param name="x">Horizontal position in surface coordinates.</param>
     * <returns>The slot, or -1 for a gap between icons or anywhere off the row. Only right for the pointer's own position, as rowAt.</returns>
     */
    function slotUnder(x) {
        const p = x - originX;
        const pitch = layout.effectiveBase + layout.gap;
        if (p < 0 || pitch <= 0)
            return -1;
        const slot = Math.floor(p / pitch);
        // The space between two icons belongs to neither.
        if (p - slot * pitch > layout.effectiveBase || slot >= slots)
            return -1;
        return slot;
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
        // A tray item has a menu of its own, which a right click opens in
        // place of the dock's.
        const trayIndex = slotMap.trayIndexAt(slotUnder(x));
        if (trayIndex >= 0) {
            openTrayMenu(trayIndex);
            return;
        }
        const row = rowAt(x);
        const item = row >= 0 ? icons.itemAt(row) : null;
        // What may carry pictures of its own: an application with a
        // launcher, by its launcher address, and the start button.
        const onStart = slotMap.startSlot === 0 && slotUnder(x) === 0;
        menu.imageKey = item ? String(item.launcherUrl) : onStart ? dock.settings.startButtonKey : "";
        menu.hasIcon = menu.imageKey !== "" && String(dock.settings.itemIcon(menu.imageKey)) !== "";
        menu.hasBackground = menu.imageKey !== "" && String(dock.settings.itemBackground(menu.imageKey)) !== "";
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
        /** <summary>Opens the file chooser for the picture shown in place of the item's icon. The item is named by the menu's imageKey, not by its row, which may have moved by the time a file is chosen.</summary> */
        onIconRequested: {
            if (dock.verbose)
                console.info("MENU chose=iconPicture");
            imagePicker.ask(imageKey, false);
        }
        /** <summary>Opens the file chooser for the picture shown behind the item's icon, for the item the menu's imageKey names.</summary> */
        onBackgroundRequested: {
            if (dock.verbose)
                console.info("MENU chose=backgroundPicture");
            imagePicker.ask(imageKey, true);
        }
        /** <summary>Takes the item's own icon picture out of the settings, which saves at once; the item goes back to its ordinary icon. The file itself is not touched.</summary> */
        onIconCleared: {
            if (dock.verbose)
                console.info("MENU chose=removeIconPicture");
            dock.settings.setItemIcon(imageKey, "");
        }
        /** <summary>Takes the item's own background picture out of the settings, which saves at once. The file itself is not touched.</summary> */
        onBackgroundCleared: {
            if (dock.verbose)
                console.info("MENU chose=removeBackgroundPicture");
            dock.settings.setItemBackground(imageKey, "");
        }
        onQuitRequested: {
            if (dock.verbose)
                console.info("MENU chose=quit");
            dock.quitRequested();
        }
    }

    /**
     * <summary>The file chooser for an item's own pictures, and the note of which item and which picture it was opened for.</summary>
     * <remarks>The chooser is a window of its own and does not block, so the answer arrives later; the item is remembered by its key, which still names it if the dock's rows have changed meanwhile.</remarks>
     */
    ImagePicker {
        id: imagePicker
        /** <summary>The key of the item the chooser was opened for.</summary> */
        property string key: ""
        /** <summary>Whether the picture asked for goes behind the icon; otherwise it takes the icon's place.</summary> */
        property bool background: false

        /**
         * <summary>Opens the chooser for one of an item's two pictures.</summary>
         * <param name="forKey">The item's key.</param>
         * <param name="forBackground">True for the picture behind the icon, false for the one in its place.</param>
         */
        function ask(forKey, forBackground) {
            key = forKey;
            background = forBackground;
            pick(forBackground ? qsTr("Choose a background picture") : qsTr("Choose an icon picture"));
        }

        /** <summary>A file was chosen: the settings clean the path, keep it, and the item is drawn with it at once.</summary> */
        onPicked: path => {
            if (key === "")
                return;
            if (background)
                dock.settings.setItemBackground(key, path);
            else
                dock.settings.setItemIcon(key, path);
            if (dock.verbose)
                console.info("PICTURE set background=" + background);
        }
    }

    /**
     * <summary>The owner's own picture for an item, to show in place of its icon.</summary>
     * <param name="key">The item's key: a launcher address, or the start button's key. Empty has none.</param>
     * <returns>A file address, or an empty one.</returns>
     * <remarks>Reads the settings' list as well as asking for the one entry, so that whatever is bound to this is worked out again when the list changes.</remarks>
     */
    function iconPictureFor(key) {
        const list = dock.settings.itemIcons;
        return key === "" || list.length === 0 ? "" : dock.settings.itemIcon(key);
    }

    /**
     * <summary>The owner's own picture for an item, to show behind its icon.</summary>
     * <param name="key">The item's key, as for iconPictureFor.</param>
     * <returns>A file address, or an empty one.</returns>
     */
    function backgroundPictureFor(key) {
        const list = dock.settings.itemBackgrounds;
        return key === "" || list.length === 0 ? "" : dock.settings.itemBackground(key);
    }

    Timer {
        // The menu lives inside this surface, so a click on another window
        // never reaches it. Leaving the surface is the next best signal.
        // The clock's panel is there to be read, so it is given three
        // seconds where the menu has under one. A panel opened without the
        // pointer has its own, longer, timer below.
        interval: clockPanel.visible || noticePanel.visible ? 3000 : 900
        running: dock.menuOpen && !hover.hovered && !dock.holdMenu && !clockPanel.openedByPress
        onTriggered: {
            menu.close();
            clockPanel.close();
            noticePanel.close();
            trayMenu.close();
        }
    }

    TapHandler {
        acceptedButtons: Qt.RightButton
        onTapped: (eventPoint, button) => dock.openMenuAt(eventPoint.position.x, eventPoint.position.y)
    }

    /** <summary>A turn of the wheel over a tray item goes to that item; volume controls use it. Anywhere else it does nothing.</summary> */
    WheelHandler {
        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
        onWheel: event => {
            const trayIndex = slotMap.trayIndexAt(dock.slotUnder(point.position.x));
            if (trayIndex < 0)
                return;
            const sideways = Math.abs(event.angleDelta.x) > Math.abs(event.angleDelta.y);
            tray.scroll(trayIndex, sideways ? event.angleDelta.x : event.angleDelta.y, sideways);
        }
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
        // Plasma's mark for its application menu. IconItem finds what another
        // desktop's theme has in its place.
        source: "start-here-kde"
        customImage: dock.iconPictureFor(dock.settings.startButtonKey)
        backgroundImage: dock.backgroundPictureFor(dock.settings.startButtonKey)
        glowing: dock.glowsAt(0)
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

        /**
         * <summary>How many slots the clock spans: 1, 2 for the wide clock, 3 for the extra wide one.</summary>
         * <remarks>The slot map's own figure and nothing else: reading the clock's slot or the layout here makes a binding loop (found by trying, 1st December 2026). So it can be above 1 while the clock is hidden; everything that uses it to claim more slots also checks the clock is showing, so a hidden clock never claims slot 0. The width copes with the moment after the style changes, before the layout has the extra slots.</remarks>
         */
        readonly property int span: slotMap.clockSpan
        /** <summary>Whether this is one of the wide clocks, which span more than their own slot.</summary> */
        readonly property bool wide: span > 1
        /** <summary>The clock's rightmost slot: its own for a square clock.</summary> */
        readonly property int lastSlot: slot + span - 1

        visible: slot >= 0
        source: ""
        picture: wide ? widePicture : dock.settings.clockStyle === "digital" ? digitalPicture : clockPicture
        glowing: slot >= 0 && dock.hoverSlot >= slot && dock.hoverSlot <= lastSlot && dock.glowsAt(dock.hoverSlot)
        maxSize: span * layout.effectiveMax + (span - 1) * layout.gap
        // Across all its slots and the gaps between them; as deep as the
        // largest of them, which the zoom may have grown differently.
        width: wide && layout.sizes[lastSlot] !== undefined ? layout.lefts[lastSlot] + layout.sizes[lastSlot] - (layout.lefts[slot] ?? 0)
                    : layout.sizes[slot] ?? layout.effectiveBase
        height: wide ? Math.max(layout.sizes[slot] ?? layout.effectiveBase, layout.sizes[slot + 1] ?? layout.effectiveBase,
                                span > 2 ? layout.sizes[slot + 2] ?? layout.effectiveBase : 0) : width
        // Before the rows it stands aside to the left for the drop gap, as
        // the start button does; after them, to the right.
        x: dock.originX + (layout.lefts[slot] ?? 0) + dock.asideFor(slot)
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
        /** <summary>The bell was switched off or moved: its panel goes with it.</summary> */
        function onShowNotificationsChanged() {
            noticePanel.close();
        }
        /** <summary>The same, for a move to the other end.</summary> */
        function onNotificationsPlaceChanged() {
            noticePanel.close();
        }
        /** <summary>The tray was switched off or moved: an open item menu goes with it.</summary> */
        function onShowTrayChanged() {
            trayMenu.close();
        }
        /** <summary>The same, for a move to the other end.</summary> */
        function onTrayPlaceChanged() {
            trayMenu.close();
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

    /** <summary>The wide clocks' picture: the time large and the day, date and month, across two slots, or three for the extra wide clock.</summary> */
    Component {
        id: widePicture

        WideFace {
            span: clock.span
            timeText: clockTime.text
            dateText: clockTime.mediumDateText
            showDate: dock.settings.clockDate
        }
    }

    /** <summary>The digital clock's picture: the time in figures and, if wanted, the date.</summary> */
    Component {
        id: digitalPicture

        DigitalFace {
            timeText: clockTime.text
            dateText: clockTime.shortDateText
            showDate: dock.settings.clockDate
        }
    }

    /**
     * <summary>The show desktop button, when it is showing.</summary>
     * <remarks>
     * A left click asks KWin to show the desktop, or to bring the windows
     * back if it already is. While the desktop is showing the button wears
     * the active mark, so it says which way the next click goes. It stands
     * for no row, as the clock does.
     * </remarks>
     */
    DockIcon {
        id: desktopButton
        /** <summary>The button's slot, or -1 when the dock has none.</summary> */
        readonly property int slot: slotMap.desktopSlot

        visible: slot >= 0
        source: "user-desktop"
        glowing: dock.glowsAt(slot)
        running: desktopToggle.showing
        active: desktopToggle.showing
        maxSize: layout.effectiveMax
        width: layout.sizes[slot] ?? layout.effectiveBase
        height: width
        x: dock.originX + (layout.lefts[slot] ?? 0) + dock.asideFor(slot)
        y: dock.atTop ? dock.edgeMargin + dock.pad : dock.height - dock.edgeMargin - dock.pad - height
        z: swinging ? 1 : 0
        atTop: dock.atTop
        turned: dock.turned
        swingSide: dock.swingSide
        edgeRoom: dock.edgeMargin + dock.pad
        settings: dock.settings
        Accessible.role: Accessible.Button
        Accessible.name: desktopToggle.showing ? qsTr("Bring the windows back") : qsTr("Show the desktop")
        /** <summary>A screen reader's "press" does what a click does.</summary> */
        Accessible.onPressAction: desktopToggle.toggle()
        /** <summary>Shows the desktop, or brings the windows back.</summary> */
        onLeftClicked: {
            if (dock.verbose)
                console.info("DESKTOP clicked showing=" + desktopToggle.showing);
            desktopToggle.toggle();
        }

        /** <summary>Slides aside for the drop gap, and otherwise follows the zoom frame by frame.</summary> */
        Behavior on x {
            enabled: dock.reordering || dock.gapSliding
            SmoothedAnimation {
                duration: 140
                velocity: -1
            }
        }
    }

    /**
     * <summary>The notifications bell, when it is showing.</summary>
     * <remarks>
     * Its corner carries the number of notifications that have arrived
     * since the panel was last opened, and its picture changes while do not
     * disturb is on. A left click opens the panel and a second closes it,
     * as the clock's does.
     * </remarks>
     */
    DockIcon {
        id: bell
        /** <summary>The bell's slot, or -1 when the dock has none.</summary> */
        readonly property int slot: slotMap.noticesSlot

        visible: slot >= 0
        source: noticeSource.quiet ? "notifications-disabled" : "notifications"
        badge: noticeSource.unread
        glowing: dock.glowsAt(slot)
        maxSize: layout.effectiveMax
        width: layout.sizes[slot] ?? layout.effectiveBase
        height: width
        x: dock.originX + (layout.lefts[slot] ?? 0) + dock.asideFor(slot)
        y: dock.atTop ? dock.edgeMargin + dock.pad : dock.height - dock.edgeMargin - dock.pad - height
        z: swinging ? 1 : 0
        atTop: dock.atTop
        turned: dock.turned
        swingSide: dock.swingSide
        edgeRoom: dock.edgeMargin + dock.pad
        settings: dock.settings
        Accessible.role: Accessible.Button
        Accessible.name: noticeSource.unread > 0 ? qsTr("Notifications, %n new", "", noticeSource.unread) : qsTr("Notifications")
        Accessible.description: noticeSource.quiet ? qsTr("Do not disturb is on.") : ""
        /** <summary>A screen reader's "press" opens or closes the panel.</summary> */
        Accessible.onPressAction: dock.toggleNoticePanel()
        /** <summary>Notes when the press of a click began, so the click that closed the panel does not open it again.</summary> */
        onLeftPressed: noticePanel.pressedAt = Date.now()
        /** <summary>Opens the panel, or leaves it closed if this same click has just closed it.</summary> */
        onLeftClicked: dock.toggleNoticePanel()

        /** <summary>Slides aside for the drop gap, and otherwise follows the zoom frame by frame.</summary> */
        Behavior on x {
            enabled: dock.reordering || dock.gapSliding
            SmoothedAnimation {
                duration: 140
                velocity: -1
            }
        }
    }

    /**
     * <summary>Opens the bell's panel, or closes it.</summary>
     * <remarks>The same rule as the clock's panel: a press outside closes the panel before the click arrives, so a panel that closed at or after this click's press is left closed.</remarks>
     */
    function toggleNoticePanel() {
        if (noticePanel.visible) {
            noticePanel.close();
            return;
        }
        if (noticePanel.closedAt >= noticePanel.pressedAt - 100)
            return;
        noticePanel.wantedCentre = bell.x + bell.width / 2;
        noticePanel.open();
    }

    /** <summary>The bell's panel, beside the strip on the side away from the screen edge, in line with the bell.</summary> */
    NoticePanel {
        id: noticePanel
        /** <summary>When the panel last closed.</summary> */
        property double closedAt: 0
        /** <summary>When the left button was last pressed on the bell.</summary> */
        property double pressedAt: 0
        /** <summary>Where the middle of the bell was when the panel opened.</summary> */
        property real wantedCentre: 0

        notices: noticeSource
        maxHeight: Math.max(120, (dock.turned ? dock.hostHeight : dock.menuRoom) - 140)
        parent: dock.popupHost
        x: dock.popupLeft(wantedCentre - width / 2, width)
        y: dock.popupTop(wantedCentre - height / 2, height)
        onClosed: closedAt = Date.now()
    }

    /**
     * <summary>Opens a tray item's menu, or asks the item to show its own if it offers none.</summary>
     * <param name="trayIndex">The item's number in the tray.</param>
     */
    function openTrayMenu(trayIndex) {
        const item = trayIcons.itemAt(trayIndex);
        if (!item)
            return;
        if (tray.menuService(trayIndex) === "") {
            tray.contextMenu(trayIndex);
            return;
        }
        if (dock.verbose)
            console.info("TRAY menu open index=" + trayIndex);
        trayMenu.close();
        trayMenu.service = tray.menuService(trayIndex);
        trayMenu.path = tray.menuPath(trayIndex);
        trayMenu.title = item.title;
        trayMenu.wantedCentre = item.x + item.width / 2;
        trayMenu.open();
    }

    /** <summary>A tray item's menu, beside the strip in line with the item.</summary> */
    TrayMenu {
        id: trayMenu
        /** <summary>Where the middle of the item was when the menu opened.</summary> */
        property real wantedCentre: 0

        maxHeight: Math.max(120, (dock.turned ? dock.hostHeight : dock.menuRoom) - 80)
        parent: dock.popupHost
        x: dock.popupLeft(wantedCentre - width / 2, width)
        y: dock.popupTop(wantedCentre - height / 2, height)
    }

    /**
     * <summary>One icon for each item of the system tray, next to the applications.</summary>
     * <remarks>
     * Each takes a slot of its own and grows and swings like any icon. A
     * left click activates the item, or opens its menu if that is what the
     * item asks for; a middle click is the item's second action; a right
     * click opens its menu; the wheel is passed to it. While the drop gap
     * is open they stand aside on their own side of it.
     * </remarks>
     */
    Repeater {
        id: trayIcons
        model: tray

        /** <summary>One tray item's icon.</summary> */
        DockIcon {
            required property int index
            required property var trayIcon
            required property string title
            required property string tip
            required property bool attention
            /** <summary>This item's slot.</summary> */
            readonly property int slot: slotMap.traySlot >= 0 ? slotMap.traySlot + index : -1

            source: trayIcon
            glowing: dock.glowsAt(slot)
            // An item asking for attention wears the active mark.
            running: attention
            active: attention
            maxSize: layout.effectiveMax
            width: layout.sizes[slot] ?? layout.effectiveBase
            height: width
            x: dock.originX + (layout.lefts[slot] ?? 0) + dock.asideFor(slot)
            y: dock.atTop ? dock.edgeMargin + dock.pad : dock.height - dock.edgeMargin - dock.pad - height
            z: swinging ? 1 : 0
            atTop: dock.atTop
            turned: dock.turned
            swingSide: dock.swingSide
            edgeRoom: dock.edgeMargin + dock.pad
            settings: dock.settings
            Accessible.role: Accessible.Button
            Accessible.name: title
            Accessible.description: tip
            /** <summary>A screen reader's "press" does what a left click does.</summary> */
            Accessible.onPressAction: {
                if (tray.activate(index))
                    dock.openTrayMenu(index);
            }
            /** <summary>Activates the item, or opens its menu if it asks for that.</summary> */
            onLeftClicked: {
                if (dock.verbose)
                    console.info("TRAY clicked index=" + index);
                if (tray.activate(index))
                    dock.openTrayMenu(index);
            }
            /** <summary>The item's second action.</summary> */
            onMiddleClicked: tray.secondaryActivate(index)

            /** <summary>Slides aside for the drop gap, and otherwise follows the zoom frame by frame.</summary> */
            Behavior on x {
                enabled: dock.reordering || dock.gapSliding
                SmoothedAnimation {
                    duration: 140
                    velocity: -1
                }
            }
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
            customImage: dock.iconPictureFor(String(launcherUrl))
            backgroundImage: dock.backgroundPictureFor(String(launcherUrl))
            dragged: dock.dragRow === index
            glowing: !dragged && dock.glowsAt(index + dock.lead)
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
