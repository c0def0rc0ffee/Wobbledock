/**
 * <summary>
 * Which place along a dock holds what: the start button, a docklet such as
 * the clock, or an application's row. Arithmetic only, with no screen in it.
 * </summary>
 * <remarks>
 * A dock's layout is a line of slots, left to right. Most are rows, one for
 * each pinned or running application, but a dock may also have a start
 * button at its left end and docklets at either end: the clock, the
 * notifications bell, the show desktop button and the system tray, which
 * takes one slot for each of its items. The layout, the zoom and the swing
 * work on slots and do not care which is which; everything that turns a
 * place into an application has to. This is the one statement of the order,
 * PLAN.md section 21.5 rule A as widened in 3.3.0, so that no drawing code
 * works it out for itself.
 * </remarks>
 */
#pragma once

#include <vector>

namespace Wobbledock {

/** <summary>What a slot holds.</summary> */
enum class SlotKind {
    /** <summary>Nothing: the number is not a slot of this dock.</summary> */
    None,
    /** <summary>The start button.</summary> */
    Start,
    /** <summary>The clock.</summary> */
    Clock,
    /** <summary>An application's row.</summary> */
    Row,
    /** <summary>The show desktop button.</summary> */
    Desktop,
    /** <summary>One item of the system tray.</summary> */
    Tray,
    /** <summary>The notifications bell.</summary> */
    Notices
};

/**
 * <summary>Which docklets a dock shows and at which end, for the full form of DockSlots.</summary>
 * <remarks>Every docklet is off unless switched on, and every place is the right end unless set to the left.</remarks>
 */
struct DockExtras {
    /** <summary>Whether the clock shows.</summary> */
    bool clock = false;
    /** <summary>Whether the clock's place is the left end.</summary> */
    bool clockLeft = false;
    /** <summary>Whether the clock is the wide one, which takes two slots side by side. Ignored when the clock does not show.</summary> */
    bool clockWide = false;
    /** <summary>Whether the clock is the extra wide one, which takes three slots side by side. Wins over clockWide when both are set. Ignored when the clock does not show.</summary> */
    bool clockExtraWide = false;
    /** <summary>Whether the show desktop button shows.</summary> */
    bool desktop = false;
    /** <summary>Whether the show desktop button's place is the left end.</summary> */
    bool desktopLeft = false;
    /** <summary>How many items the system tray shows. 0, or below, means no tray slots at all.</summary> */
    int tray = 0;
    /** <summary>Whether the tray's place is the left end.</summary> */
    bool trayLeft = false;
    /** <summary>Whether the notifications bell shows.</summary> */
    bool notices = false;
    /** <summary>Whether the bell's place is the left end.</summary> */
    bool noticesLeft = false;
};

/**
 * <summary>The line of slots for one dock. A plain value: build it and ask it.</summary>
 * <remarks>
 * Reading from the left: the start button if it shows; then the docklets
 * placed at the left end, from the outer end inwards: show desktop, bell,
 * clock, tray; then the rows; then the docklets placed at the right end,
 * from the rows outwards: tray, clock, bell, show desktop. So each end is
 * the mirror of the other, the tray always sits next to the applications
 * and the show desktop button always at the very end. With nothing but the
 * clock showing this is exactly the line before 3.3.0, and with no docklet
 * at all exactly the line before there was a clock. The wide clock takes
 * two slots together where the square clock would take one, so each of its halves
 * grows with the zoom like any slot and the arithmetic of the line is
 * unchanged. The extra wide clock does the same across three slots.
 * </remarks>
 */
class DockSlots
{
public:
    /**
     * <summary>Describes a dock with at most a start button and a clock, as before 3.3.0.</summary>
     * <param name="rows">How many application rows there are. Below 0 counts as 0.</param>
     * <param name="showStart">Whether the start button shows.</param>
     * <param name="showClock">Whether the clock shows.</param>
     * <param name="clockAtLeft">The clock's place: true for the left end, false for the right. Ignored when the clock does not show.</param>
     */
    DockSlots(int rows, bool showStart, bool showClock, bool clockAtLeft);

    /**
     * <summary>Describes a dock with any of the docklets.</summary>
     * <param name="rows">How many application rows there are. Below 0 counts as 0.</param>
     * <param name="showStart">Whether the start button shows.</param>
     * <param name="extras">Which docklets show and where.</param>
     */
    DockSlots(int rows, bool showStart, const DockExtras &extras);

    /** <summary>How many slots come before the first row.</summary> <returns>The start button and the docklets at the left end.</returns> */
    int lead() const;
    /** <summary>How many slots come after the last row.</summary> <returns>The docklets at the right end.</returns> */
    int trail() const;
    /** <summary>How many slots there are in all.</summary> <returns>lead, the rows and trail together.</returns> */
    int count() const;
    /**
     * <summary>What one slot holds.</summary>
     * <param name="slot">Slot number from 0 at the left.</param>
     * <returns>None for a number that is not a slot.</returns>
     */
    SlotKind kindAt(int slot) const;
    /**
     * <summary>The row a slot holds.</summary>
     * <param name="slot">Slot number.</param>
     * <returns>The row's number from 0, or -1 when the slot is not a row.</returns>
     */
    int rowAt(int slot) const;
    /**
     * <summary>The slot a row is at.</summary>
     * <param name="row">Row number from 0.</param>
     * <returns>row plus lead, or -1 when there is no such row.</returns>
     */
    int slotOfRow(int row) const;
    /** <summary>The start button's slot.</summary> <returns>0, or -1 when it does not show.</returns> */
    int startSlot() const;
    /** <summary>The clock's slot.</summary> <returns>Its slot, the leftmost of the two or three for the wide clocks, or -1 when it does not show.</returns> */
    int clockSlot() const;
    /**
     * <summary>The first slot of a kind of slot that is not a row.</summary>
     * <param name="kind">Start, Clock, Desktop, Tray or Notices.</param>
     * <returns>The slot, the leftmost one for the tray, or -1 when that kind does not show. Always -1 for Row and None.</returns>
     */
    int firstSlotOf(SlotKind kind) const;
    /**
     * <summary>Which tray item a slot holds.</summary>
     * <param name="slot">Slot number.</param>
     * <returns>The item's number from 0, counted from the tray's left, or -1 when the slot is not a tray slot.</returns>
     */
    int trayIndexAt(int slot) const;

private:
    /** <summary>Fills m_lead and m_trail from the docklets.</summary> <param name="showStart">Whether the start button shows.</param> <param name="extras">The docklets.</param> */
    void build(bool showStart, const DockExtras &extras);

    /** <summary>Application rows, never below 0.</summary> */
    int m_rows;
    /** <summary>The slots before the rows, left to right.</summary> */
    std::vector<SlotKind> m_lead;
    /** <summary>The slots after the rows, left to right.</summary> */
    std::vector<SlotKind> m_trail;
};

} // namespace Wobbledock
