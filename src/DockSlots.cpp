/**
 * <summary>The line of slots for one dock: see DockSlots.h and PLAN.md section 21.5 rule A.</summary>
 */
#include "DockSlots.h"

#include <algorithm>

namespace Wobbledock {

DockSlots::DockSlots(int rows, bool showStart, bool showClock, bool clockAtLeft)
    : m_rows(rows > 0 ? rows : 0)
{
    DockExtras extras;
    extras.clock = showClock;
    extras.clockLeft = clockAtLeft;
    build(showStart, extras);
}

DockSlots::DockSlots(int rows, bool showStart, const DockExtras &extras)
    : m_rows(rows > 0 ? rows : 0)
{
    build(showStart, extras);
}

void DockSlots::build(bool showStart, const DockExtras &extras)
{
    if (showStart) {
        m_lead.push_back(SlotKind::Start);
    }
    // The left end, from the outer end inwards.
    if (extras.desktop && extras.desktopLeft) {
        m_lead.push_back(SlotKind::Desktop);
    }
    if (extras.notices && extras.noticesLeft) {
        m_lead.push_back(SlotKind::Notices);
    }
    // The wide clock is two slots side by side, the extra wide one three.
    const size_t clockSlots = extras.clockExtraWide ? 3 : extras.clockWide ? 2 : 1;
    if (extras.clock && extras.clockLeft) {
        m_lead.insert(m_lead.end(), clockSlots, SlotKind::Clock);
    }
    if (extras.trayLeft) {
        m_lead.insert(m_lead.end(), static_cast<size_t>(std::max(0, extras.tray)), SlotKind::Tray);
    }
    // The right end, from the rows outwards: the mirror of the left.
    if (!extras.trayLeft) {
        m_trail.insert(m_trail.end(), static_cast<size_t>(std::max(0, extras.tray)), SlotKind::Tray);
    }
    if (extras.clock && !extras.clockLeft) {
        m_trail.insert(m_trail.end(), clockSlots, SlotKind::Clock);
    }
    if (extras.notices && !extras.noticesLeft) {
        m_trail.push_back(SlotKind::Notices);
    }
    if (extras.desktop && !extras.desktopLeft) {
        m_trail.push_back(SlotKind::Desktop);
    }
}

int DockSlots::lead() const
{
    return static_cast<int>(m_lead.size());
}

int DockSlots::trail() const
{
    return static_cast<int>(m_trail.size());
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
    if (slot < lead()) {
        return m_lead[static_cast<size_t>(slot)];
    }
    if (slot < lead() + m_rows) {
        return SlotKind::Row;
    }
    return m_trail[static_cast<size_t>(slot - lead() - m_rows)];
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
    return firstSlotOf(SlotKind::Start);
}

int DockSlots::clockSlot() const
{
    return firstSlotOf(SlotKind::Clock);
}

int DockSlots::firstSlotOf(SlotKind kind) const
{
    if (kind == SlotKind::Row || kind == SlotKind::None) {
        return -1;
    }
    const auto inLead = std::find(m_lead.begin(), m_lead.end(), kind);
    if (inLead != m_lead.end()) {
        return static_cast<int>(inLead - m_lead.begin());
    }
    const auto inTrail = std::find(m_trail.begin(), m_trail.end(), kind);
    if (inTrail != m_trail.end()) {
        return lead() + m_rows + static_cast<int>(inTrail - m_trail.begin());
    }
    return -1;
}

int DockSlots::trayIndexAt(int slot) const
{
    if (kindAt(slot) != SlotKind::Tray) {
        return -1;
    }
    return slot - firstSlotOf(SlotKind::Tray);
}

} // namespace Wobbledock
