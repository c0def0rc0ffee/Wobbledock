/**
 * <summary>The line of slots for one dock: see DockSlots.h and PLAN.md section 21.5 rule A.</summary>
 */
#include "DockSlots.h"

namespace Wobbledock {

DockSlots::DockSlots(int rows, bool showStart, bool showClock, bool clockAtLeft)
    : m_rows(rows > 0 ? rows : 0)
    , m_start(showStart)
    , m_clockLeft(showClock && clockAtLeft)
    , m_clockRight(showClock && !clockAtLeft)
{
}

int DockSlots::lead() const
{
    return (m_start ? 1 : 0) + (m_clockLeft ? 1 : 0);
}

int DockSlots::trail() const
{
    return m_clockRight ? 1 : 0;
}

int DockSlots::count() const
{
    return lead() + m_rows + trail();
}

SlotKind DockSlots::kindAt(int slot) const
{
    if (slot < 0 || slot >= count()) {
        return SlotKind::None;
    }
    if (slot == startSlot()) {
        return SlotKind::Start;
    }
    if (slot == clockSlot()) {
        return SlotKind::Clock;
    }
    return SlotKind::Row;
}

int DockSlots::rowAt(int slot) const
{
    return kindAt(slot) == SlotKind::Row ? slot - lead() : -1;
}

int DockSlots::slotOfRow(int row) const
{
    return row >= 0 && row < m_rows ? row + lead() : -1;
}

int DockSlots::startSlot() const
{
    return m_start ? 0 : -1;
}

int DockSlots::clockSlot() const
{
    if (m_clockLeft) {
        return lead() - 1;
    }
    return m_clockRight ? count() - 1 : -1;
}

} // namespace Wobbledock
