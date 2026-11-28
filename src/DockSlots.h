/**
 * <summary>
 * Which place along a dock holds what: the start button, the clock, or an
 * application's row. Arithmetic only, with no screen in it.
 * </summary>
 * <remarks>
 * A dock's layout is a line of slots, left to right. Most are rows, one for
 * each pinned or running application, but a dock may also have a start
 * button at its left end and a clock at either end. The layout, the zoom
 * and the swing work on slots and do not care which is which; everything
 * that turns a place into an application has to. This is the one statement
 * of the order, PLAN.md section 21.5 rule A, so that no drawing code works
 * it out for itself.
 * </remarks>
 */
#pragma once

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
    Row
};

/**
 * <summary>The line of slots for one dock. A plain value: build it and ask it.</summary>
 * <remarks>
 * The order is the start button if it shows, the clock if it shows at the
 * left end, the rows, and the clock if it shows at the right end. With the
 * clock not showing this is exactly how a dock was laid out before there
 * was a clock, whatever the clock's place says.
 * </remarks>
 */
struct DockSlots {
    /**
     * <summary>Describes a dock's line of slots.</summary>
     * <param name="rows">How many application rows there are. Below 0 counts as 0.</param>
     * <param name="showStart">Whether the start button shows.</param>
     * <param name="showClock">Whether the clock shows.</param>
     * <param name="clockAtLeft">The clock's place: true for the left end, false for the right. Ignored when the clock does not show.</param>
     */
    DockSlots(int rows, bool showStart, bool showClock, bool clockAtLeft);

    /** <summary>How many slots come before the first row.</summary> <returns>0, 1 or 2.</returns> */
    int lead() const;
    /** <summary>How many slots come after the last row.</summary> <returns>0 or 1.</returns> */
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
    /** <summary>The clock's slot.</summary> <returns>The last slot before the rows or the last slot of all, by its place, or -1 when it does not show.</returns> */
    int clockSlot() const;

private:
    /** <summary>Application rows, never below 0.</summary> */
    int m_rows;
    /** <summary>Whether the start button shows.</summary> */
    bool m_start;
    /** <summary>Whether the clock shows at the left end.</summary> */
    bool m_clockLeft;
    /** <summary>Whether the clock shows at the right end.</summary> */
    bool m_clockRight;
};

} // namespace Wobbledock
