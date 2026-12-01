/**
 * <summary>The QML bridges to DockSlots, ClockHands and EdgeFrame: see DockParts.h.</summary>
 * <remarks>Nothing is decided here beyond when the clock is running; the order of slots, docklets included, every number about the clock and everything about the edge come from the tested rules.</remarks>
 */
#include "DockParts.h"

#include "ClockHands.h"
#include "DockSlots.h"
#include "EdgeFrame.h"

#include <QDateTime>
#include <QLocale>
#include <QTime>

namespace {

/**
 * <summary>The rule's own description of a dock, from a map's facts.</summary>
 * <param name="rows">Application rows.</param>
 * <param name="start">Whether the start button shows.</param>
 * <param name="extras">Which docklets show and where.</param>
 * <returns>The line of slots.</returns>
 */
Wobbledock::DockSlots slotsFor(int rows, bool start, const Wobbledock::DockExtras &extras)
{
    return Wobbledock::DockSlots(rows, start, extras);
}

} // namespace

DockSlotMap::DockSlotMap(QObject *parent)
    : QObject(parent)
{
}

Wobbledock::DockSlots DockSlotMap::line() const
{
    Wobbledock::DockExtras extras;
    extras.clock = m_showClock;
    extras.clockLeft = m_clockAtLeft;
    extras.clockWide = m_clockWide;
    extras.clockExtraWide = m_clockExtraWide;
    extras.desktop = m_showDesktop;
    extras.desktopLeft = m_desktopAtLeft;
    extras.tray = m_trayCount;
    extras.trayLeft = m_trayAtLeft;
    extras.notices = m_showNotices;
    extras.noticesLeft = m_noticesAtLeft;
    return slotsFor(m_rows, m_showStart, extras);
}

int DockSlotMap::lead() const
{
    return line().lead();
}

int DockSlotMap::trail() const
{
    return line().trail();
}

int DockSlotMap::count() const
{
    return line().count();
}

int DockSlotMap::startSlot() const
{
    return line().startSlot();
}

int DockSlotMap::clockSlot() const
{
    return line().clockSlot();
}

int DockSlotMap::clockSpan() const
{
    return m_clockExtraWide ? 3 : m_clockWide ? 2 : 1;
}

int DockSlotMap::desktopSlot() const
{
    return line().firstSlotOf(Wobbledock::SlotKind::Desktop);
}

int DockSlotMap::traySlot() const
{
    return line().firstSlotOf(Wobbledock::SlotKind::Tray);
}

int DockSlotMap::noticesSlot() const
{
    return line().firstSlotOf(Wobbledock::SlotKind::Notices);
}

int DockSlotMap::trayIndexAt(int slot) const
{
    return line().trayIndexAt(slot);
}

int DockSlotMap::rowAt(int slot) const
{
    return line().rowAt(slot);
}

int DockSlotMap::slotOfRow(int row) const
{
    return line().slotOfRow(row);
}

ClockTime::ClockTime(QObject *parent)
    : QObject(parent)
{
    m_timer.setSingleShot(true);
    // The wait is to a whole minute; the ordinary coarse timer may be late
    // by a twentieth of it.
    m_timer.setTimerType(Qt::PreciseTimer);
    connect(&m_timer, &QTimer::timeout, this, &ClockTime::look);
}

void ClockTime::setRunning(bool running)
{
    if (running == m_running) {
        return;
    }
    m_running = running;
    if (m_running) {
        look();
    } else {
        m_timer.stop();
    }
    Q_EMIT runningChanged();
}

double ClockTime::hourAngle() const
{
    return Wobbledock::ClockHands::hourAngle(m_hour, m_minute);
}

double ClockTime::minuteAngle() const
{
    return Wobbledock::ClockHands::minuteAngle(m_minute);
}

QString ClockTime::text() const
{
    return QLocale::system().toString(QTime(m_hour, m_minute), QLocale::ShortFormat);
}

QString ClockTime::dateText() const
{
    return QLocale::system().toString(m_date, QLocale::LongFormat);
}

QString ClockTime::shortDateText() const
{
    // "ddd" is the short day name in the desktop's own language.
    return QLocale::system().toString(m_date, QStringLiteral("ddd d"));
}

QString ClockTime::mediumDateText() const
{
    // "MMM" is the short month name in the desktop's own language.
    return QLocale::system().toString(m_date, QStringLiteral("ddd d MMM"));
}

void ClockTime::look()
{
    const QDateTime now = QDateTime::currentDateTime();
    const QTime time = now.time();
    if (time.hour() != m_hour || time.minute() != m_minute || now.date() != m_date) {
        m_hour = time.hour();
        m_minute = time.minute();
        m_date = now.date();
        Q_EMIT timeChanged();
    }
    if (m_running) {
        // A timer that fires a moment early finds the same minute and is
        // given the short wait that is left, so it cannot miss the turn.
        m_timer.start(static_cast<int>(Wobbledock::ClockHands::waitForNextLook(now.toMSecsSinceEpoch())));
    }
}

DockEdge::DockEdge(QObject *parent)
    : QObject(parent)
{
}

QString DockEdge::frame() const
{
    return QString::fromStdString(Wobbledock::EdgeFrame::frame(m_edge.toStdString()));
}

bool DockEdge::turned() const
{
    return Wobbledock::EdgeFrame::turned(m_edge.toStdString());
}

QString DockEdge::swingSide() const
{
    return QString::fromStdString(Wobbledock::EdgeFrame::swingSide(m_edge.toStdString(), m_side.toStdString()));
}

QString DockEdge::startEnd() const
{
    return QString::fromStdString(Wobbledock::EdgeFrame::startEnd(m_edge.toStdString()));
}

QString DockEdge::otherEnd() const
{
    return QString::fromStdString(Wobbledock::EdgeFrame::otherEnd(m_edge.toStdString()));
}
