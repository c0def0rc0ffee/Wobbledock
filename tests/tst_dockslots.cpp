/**
 * <summary>Tests for DockSlots, the line of slots in one dock.</summary>
 * <remarks>
 * Written from PLAN.md section 21.5, rule A, alone. Covers the order of the
 * slots, lead, trail and count, what each slot holds, the row to slot mapping
 * both ways, the start button and clock slots, the 3.0.1 case with no clock,
 * and the things that must always hold. Expected numbers are plain literals
 * worked by hand in comments. The few checks that sweep every combination use
 * a small reference line written from rule A.1 in the test, never the code
 * under test.
 * </remarks>
 */
#include <QtTest>

#include "DockSlots.h"

#include <QString>

using namespace Wobbledock;

/** <summary>Tests for DockSlots.</summary> */
class TstDockSlots : public QObject
{
    Q_OBJECT

    /**
     * <summary>The line of slots written out by hand from rule A.1, one letter per slot.</summary>
     * <param name="rows">Number of rows; below 0 counts as 0.</param>
     * <param name="start">Whether the start button shows.</param>
     * <param name="clock">Whether the clock shows.</param>
     * <param name="left">Whether the clock's place is the left end.</param>
     * <returns>S for the start button, C for the clock, R for a row.</returns>
     */
    static QString reference(int rows, bool start, bool clock, bool left)
    {
        QString line;
        if (start)
            line += QLatin1Char('S');
        if (clock && left)
            line += QLatin1Char('C');
        line += QString(rows > 0 ? rows : 0, QLatin1Char('R'));
        if (clock && !left)
            line += QLatin1Char('C');
        return line;
    }

    /**
     * <summary>The row counts the sweeps use: none, one, two, five and a negative.</summary>
     * <returns>The counts.</returns>
     */
    static QList<int> rowCounts() { return {0, 1, 2, 5, -3}; }

private Q_SLOTS:
    /** <summary>Rule A.2 worked by hand: start, clock at left, 3 rows gives lead 2, trail 0, count 5.</summary> */
    void startClockLeftThreeRows()
    {
        // S C R R R: two slots before the first row, none after, 2 + 3 + 0 = 5.
        const DockSlots d(3, true, true, true);
        QCOMPARE(d.lead(), 2);
        QCOMPARE(d.trail(), 0);
        QCOMPARE(d.count(), 5);
    }

    /** <summary>Rule A.2 worked by hand: start, clock at right, 3 rows gives lead 1, trail 1, count 5.</summary> */
    void startClockRightThreeRows()
    {
        // S R R R C: 1 + 3 + 1 = 5.
        const DockSlots d(3, true, true, false);
        QCOMPARE(d.lead(), 1);
        QCOMPARE(d.trail(), 1);
        QCOMPARE(d.count(), 5);
    }

    /** <summary>Rule A.2 worked by hand: no start, clock at left, 3 rows gives lead 1, trail 0, count 4.</summary> */
    void noStartClockLeftThreeRows()
    {
        // C R R R: 1 + 3 + 0 = 4.
        const DockSlots d(3, false, true, true);
        QCOMPARE(d.lead(), 1);
        QCOMPARE(d.trail(), 0);
        QCOMPARE(d.count(), 4);
    }

    /** <summary>Rule A.2 worked by hand: no start, clock at right, 3 rows gives lead 0, trail 1, count 4.</summary> */
    void noStartClockRightThreeRows()
    {
        // R R R C: 0 + 3 + 1 = 4.
        const DockSlots d(3, false, true, false);
        QCOMPARE(d.lead(), 0);
        QCOMPARE(d.trail(), 1);
        QCOMPARE(d.count(), 4);
    }

    /** <summary>Rule A.2: start button only gives lead 1, trail 0, count rows + 1.</summary> */
    void startOnlyThreeRows()
    {
        // S R R R: 1 + 3 + 0 = 4.
        const DockSlots d(3, true, false, false);
        QCOMPARE(d.lead(), 1);
        QCOMPARE(d.trail(), 0);
        QCOMPARE(d.count(), 4);
    }

    /** <summary>Rule A.2: nothing but rows gives lead 0, trail 0, count rows.</summary> */
    void rowsOnlyThreeRows()
    {
        // R R R: 0 + 3 + 0 = 3.
        const DockSlots d(3, false, false, false);
        QCOMPARE(d.lead(), 0);
        QCOMPARE(d.trail(), 0);
        QCOMPARE(d.count(), 3);
    }

    /** <summary>Rule A.3 and A.4 worked by hand for the start button, clock at left, 3 rows: S C R R R.</summary> */
    void slotsForStartClockLeft()
    {
        const DockSlots d(3, true, true, true);
        QCOMPARE(d.kindAt(0), SlotKind::Start);
        QCOMPARE(d.kindAt(1), SlotKind::Clock);
        QCOMPARE(d.kindAt(2), SlotKind::Row);
        QCOMPARE(d.kindAt(3), SlotKind::Row);
        QCOMPARE(d.kindAt(4), SlotKind::Row);
        QCOMPARE(d.rowAt(0), -1);
        QCOMPARE(d.rowAt(1), -1);
        QCOMPARE(d.rowAt(2), 0);
        QCOMPARE(d.rowAt(3), 1);
        QCOMPARE(d.rowAt(4), 2);
        QCOMPARE(d.slotOfRow(0), 2);
        QCOMPARE(d.slotOfRow(1), 3);
        QCOMPARE(d.slotOfRow(2), 4);
        QCOMPARE(d.startSlot(), 0);
        QCOMPARE(d.clockSlot(), 1);
    }

    /** <summary>Rule A.3 and A.4 worked by hand for the start button, clock at right, 3 rows: S R R R C.</summary> */
    void slotsForStartClockRight()
    {
        const DockSlots d(3, true, true, false);
        QCOMPARE(d.kindAt(0), SlotKind::Start);
        QCOMPARE(d.kindAt(1), SlotKind::Row);
        QCOMPARE(d.kindAt(2), SlotKind::Row);
        QCOMPARE(d.kindAt(3), SlotKind::Row);
        QCOMPARE(d.kindAt(4), SlotKind::Clock);
        QCOMPARE(d.rowAt(1), 0);
        QCOMPARE(d.rowAt(3), 2);
        QCOMPARE(d.rowAt(4), -1);
        QCOMPARE(d.slotOfRow(0), 1);
        QCOMPARE(d.slotOfRow(2), 3);
        QCOMPARE(d.startSlot(), 0);
        QCOMPARE(d.clockSlot(), 4);
    }

    /** <summary>Rule A.5: with no start button and the clock at left, the clock is slot 0 and the start slot is -1.</summary> */
    void clockLeftWithoutStart()
    {
        // C R R: lead 1, so the clock is at 1 - 1 = 0.
        const DockSlots d(2, false, true, true);
        QCOMPARE(d.kindAt(0), SlotKind::Clock);
        QCOMPARE(d.kindAt(1), SlotKind::Row);
        QCOMPARE(d.kindAt(2), SlotKind::Row);
        QCOMPARE(d.clockSlot(), 0);
        QCOMPARE(d.startSlot(), -1);
        QCOMPARE(d.slotOfRow(0), 1);
        QCOMPARE(d.slotOfRow(1), 2);
    }

    /** <summary>Rule A.5: with no start button and the clock at right, the clock is the last slot.</summary> */
    void clockRightWithoutStart()
    {
        // R R C: count 3, so the clock is at 3 - 1 = 2.
        const DockSlots d(2, false, true, false);
        QCOMPARE(d.kindAt(0), SlotKind::Row);
        QCOMPARE(d.kindAt(1), SlotKind::Row);
        QCOMPARE(d.kindAt(2), SlotKind::Clock);
        QCOMPARE(d.clockSlot(), 2);
        QCOMPARE(d.startSlot(), -1);
        QCOMPARE(d.slotOfRow(0), 0);
    }

    /** <summary>Rule A.5: the start button's slot is -1 when it is not shown, and the clock's is -1 when it is not shown.</summary> */
    void absentThingsHaveSlotMinusOne()
    {
        const DockSlots d(2, false, false, true);
        QCOMPARE(d.startSlot(), -1);
        QCOMPARE(d.clockSlot(), -1);
        const DockSlots e(2, true, false, false);
        QCOMPARE(e.startSlot(), 0);
        QCOMPARE(e.clockSlot(), -1);
    }

    /** <summary>Rule A.3: slot numbers below 0 and from count upwards are nothing, for every combination.</summary> */
    void slotsOutOfRangeAreNone()
    {
        for (int rows : rowCounts())
            for (int mask = 0; mask < 8; ++mask) {
                const bool start = mask & 1, clock = mask & 2, left = mask & 4;
                const DockSlots d(rows, start, clock, left);
                QCOMPARE(d.kindAt(-1), SlotKind::None);
                QCOMPARE(d.kindAt(-100), SlotKind::None);
                QCOMPARE(d.kindAt(d.count()), SlotKind::None);
                QCOMPARE(d.kindAt(d.count() + 1), SlotKind::None);
                QCOMPARE(d.kindAt(1000), SlotKind::None);
                QCOMPARE(d.rowAt(-1), -1);
                QCOMPARE(d.rowAt(d.count()), -1);
                QCOMPARE(d.rowAt(1000), -1);
            }
    }

    /** <summary>Rule A.4: row numbers below 0 and from rows upwards have no slot, -1.</summary> */
    void rowsOutOfRangeHaveNoSlot()
    {
        const DockSlots d(3, true, true, true);
        QCOMPARE(d.slotOfRow(-1), -1);
        QCOMPARE(d.slotOfRow(3), -1);
        QCOMPARE(d.slotOfRow(4), -1);
        QCOMPARE(d.slotOfRow(1000), -1);
        const DockSlots none(0, true, true, true);
        QCOMPARE(none.slotOfRow(0), -1);
    }

    /** <summary>Rule A.1 to A.5 over all sixteen combinations of start, clock and place, times each row count: every slot as the reference line says.</summary> */
    void allCombinationsMatchTheOrder()
    {
        int checked = 0;
        for (int rows : rowCounts())
            for (int mask = 0; mask < 16; ++mask) {
                // The sixteen: start (2) times clock (2) times place (2) is eight,
                // and the place is also stated for the no clock case, so the
                // fourth bit repeats the eight with the place word flipped.
                const bool start = mask & 1, clock = mask & 2, left = mask & 4;
                const bool flipped = mask & 8;
                const DockSlots d(rows, start, clock, flipped ? !left : left);
                const QString line = reference(rows, start, clock, flipped ? !left : left);
                const QByteArray what = QStringLiteral("rows %1 mask %2").arg(rows).arg(mask).toUtf8();
                QVERIFY2(d.count() == line.size(), what.constData());
                for (int s = 0; s < line.size(); ++s) {
                    const QChar c = line.at(s);
                    const SlotKind want = c == QLatin1Char('S') ? SlotKind::Start
                        : c == QLatin1Char('C') ? SlotKind::Clock : SlotKind::Row;
                    QVERIFY2(d.kindAt(s) == want, what.constData());
                }
                ++checked;
            }
        QCOMPARE(checked, 80);
    }

    /** <summary>Rule A.2 for every combination: lead and trail as literals per combination, count as lead + rows + trail.</summary> */
    void leadTrailCountForEveryCombination()
    {
        struct Case { bool start, clock, left; int lead, trail; };
        const Case cases[] = {
            // start clock left : lead trail
            {false, false, false, 0, 0}, // R R
            {false, false, true,  0, 0}, // R R, place ignored
            {true,  false, false, 1, 0}, // S R R
            {true,  false, true,  1, 0}, // S R R, place ignored
            {false, true,  false, 0, 1}, // R R C
            {false, true,  true,  1, 0}, // C R R
            {true,  true,  false, 1, 1}, // S R R C
            {true,  true,  true,  2, 0}, // S C R R
        };
        for (int rows : rowCounts()) {
            const int shown = rows > 0 ? rows : 0;
            for (const Case &c : cases) {
                const DockSlots d(rows, c.start, c.clock, c.left);
                const QByteArray what = QStringLiteral("rows %1 lead %2 trail %3").arg(rows).arg(c.lead).arg(c.trail).toUtf8();
                QVERIFY2(d.lead() == c.lead, what.constData());
                QVERIFY2(d.trail() == c.trail, what.constData());
                QVERIFY2(d.count() == c.lead + shown + c.trail, what.constData());
            }
        }
    }

    /** <summary>What must hold, 3.0.1 exactly: with the clock not showing, lead is 1 or 0, trail 0, count rows + lead, whatever the place says.</summary> */
    void clockOffIsThreeNoughtOne()
    {
        for (int rows : rowCounts())
            for (bool place : {false, true}) {
                const int shown = rows > 0 ? rows : 0;
                const DockSlots with(rows, true, false, place);
                QCOMPARE(with.lead(), 1);
                QCOMPARE(with.trail(), 0);
                QCOMPARE(with.count(), shown + 1);
                QCOMPARE(with.clockSlot(), -1);
                const DockSlots without(rows, false, false, place);
                QCOMPARE(without.lead(), 0);
                QCOMPARE(without.trail(), 0);
                QCOMPARE(without.count(), shown);
                QCOMPARE(without.clockSlot(), -1);
            }
    }

    /** <summary>A negative row count counts as 0: same answers as no rows, and no row is found.</summary> */
    void negativeRowsCountAsZero()
    {
        for (int mask = 0; mask < 8; ++mask) {
            const bool start = mask & 1, clock = mask & 2, left = mask & 4;
            const DockSlots neg(-4, start, clock, left);
            const DockSlots zero(0, start, clock, left);
            QCOMPARE(neg.lead(), zero.lead());
            QCOMPARE(neg.trail(), zero.trail());
            QCOMPARE(neg.count(), zero.count());
            QCOMPARE(neg.slotOfRow(0), -1);
            for (int s = 0; s < neg.count(); ++s)
                QVERIFY(neg.kindAt(s) != SlotKind::Row);
        }
    }

    /** <summary>A dock with no rows at all: start and clock alone, or nothing.</summary> */
    void dockWithNoRows()
    {
        // S C: count 2.
        const DockSlots a(0, true, true, true);
        QCOMPARE(a.count(), 2);
        QCOMPARE(a.kindAt(0), SlotKind::Start);
        QCOMPARE(a.kindAt(1), SlotKind::Clock);
        // S C again with the clock at right: count 2, the clock is last.
        const DockSlots b(0, true, true, false);
        QCOMPARE(b.count(), 2);
        QCOMPARE(b.kindAt(0), SlotKind::Start);
        QCOMPARE(b.kindAt(1), SlotKind::Clock);
        QCOMPARE(b.clockSlot(), 1);
        // C alone: count 1.
        const DockSlots c(0, false, true, true);
        QCOMPARE(c.count(), 1);
        QCOMPARE(c.clockSlot(), 0);
        // Nothing at all: count 0 and every slot is nothing.
        const DockSlots n(0, false, false, false);
        QCOMPARE(n.count(), 0);
        QCOMPARE(n.lead(), 0);
        QCOMPARE(n.trail(), 0);
        QCOMPARE(n.kindAt(0), SlotKind::None);
        QCOMPARE(n.startSlot(), -1);
        QCOMPARE(n.clockSlot(), -1);
        // Start alone: count 1.
        const DockSlots s(0, true, false, true);
        QCOMPARE(s.count(), 1);
        QCOMPARE(s.kindAt(0), SlotKind::Start);
    }

    /** <summary>A single row between the start button and a clock at either end.</summary> */
    void oneRowBetweenTheEnds()
    {
        // S C R
        const DockSlots l(1, true, true, true);
        QCOMPARE(l.slotOfRow(0), 2);
        QCOMPARE(l.count(), 3);
        // S R C
        const DockSlots r(1, true, true, false);
        QCOMPARE(r.slotOfRow(0), 1);
        QCOMPARE(r.clockSlot(), 2);
    }

    /** <summary>What must hold: going from a row to its slot and back gives the same row, and a slot to its row and back gives the same slot.</summary> */
    void rowToSlotAndBack()
    {
        for (int rows : rowCounts())
            for (int mask = 0; mask < 8; ++mask) {
                const DockSlots d(rows, mask & 1, mask & 2, mask & 4);
                const int shown = rows > 0 ? rows : 0;
                for (int r = 0; r < shown; ++r) {
                    const int s = d.slotOfRow(r);
                    QVERIFY(s >= 0);
                    QCOMPARE(d.kindAt(s), SlotKind::Row);
                    QCOMPARE(d.rowAt(s), r);
                }
                for (int s = 0; s < d.count(); ++s)
                    if (d.kindAt(s) == SlotKind::Row)
                        QCOMPARE(d.slotOfRow(d.rowAt(s)), s);
                    else
                        QCOMPARE(d.rowAt(s), -1);
            }
    }

    /** <summary>What must hold: every slot is exactly one thing; one Start when shown, one Clock when shown, each row exactly once and in order.</summary> */
    void everySlotIsExactlyOneThing()
    {
        for (int rows : rowCounts())
            for (int mask = 0; mask < 8; ++mask) {
                const bool start = mask & 1, clock = mask & 2;
                const DockSlots d(rows, start, clock, mask & 4);
                const int shown = rows > 0 ? rows : 0;
                int starts = 0, clocks = 0, rowSlots = 0, previousRow = -1;
                for (int s = 0; s < d.count(); ++s) {
                    const SlotKind k = d.kindAt(s);
                    QVERIFY(k != SlotKind::None);
                    if (k == SlotKind::Start)
                        ++starts;
                    else if (k == SlotKind::Clock)
                        ++clocks;
                    else {
                        ++rowSlots;
                        QCOMPARE(d.rowAt(s), previousRow + 1);
                        previousRow = d.rowAt(s);
                    }
                }
                QCOMPARE(starts, start ? 1 : 0);
                QCOMPARE(clocks, clock ? 1 : 0);
                QCOMPARE(rowSlots, shown);
                QCOMPARE(starts + clocks + rowSlots, d.count());
            }
    }

    /** <summary>What must hold: the clock is never between two rows, and never to the left of the start button.</summary> */
    void clockNeverBetweenRowsNorLeftOfStart()
    {
        for (int rows : rowCounts())
            for (int mask = 0; mask < 8; ++mask) {
                const DockSlots d(rows, mask & 1, mask & 2, mask & 4);
                const int c = d.clockSlot();
                if (c < 0)
                    continue;
                QCOMPARE(d.kindAt(c), SlotKind::Clock);
                const int shown = rows > 0 ? rows : 0;
                if (shown > 0) {
                    const int first = d.slotOfRow(0);
                    const int last = d.slotOfRow(shown - 1);
                    QVERIFY(c < first || c > last);
                }
                if (d.startSlot() >= 0)
                    QVERIFY(c > d.startSlot());
            }
    }

    /** <summary>The start button, when shown, is always slot 0, and the clock slot agrees with kindAt.</summary> */
    void startIsSlotZeroAndSlotsAgree()
    {
        for (int rows : rowCounts())
            for (int mask = 0; mask < 8; ++mask) {
                const DockSlots d(rows, mask & 1, mask & 2, mask & 4);
                if (mask & 1) {
                    QCOMPARE(d.startSlot(), 0);
                    QCOMPARE(d.kindAt(0), SlotKind::Start);
                } else {
                    QCOMPARE(d.startSlot(), -1);
                }
                for (int s = 0; s < d.count(); ++s) {
                    if (d.kindAt(s) == SlotKind::Clock)
                        QCOMPARE(d.clockSlot(), s);
                    if (d.kindAt(s) == SlotKind::Start)
                        QCOMPARE(d.startSlot(), s);
                }
            }
    }

    // ------------------------------------------------------------------
    // The docklets of 3.3.0: the line widened to the show desktop button
    // (D), the bell (N) and the tray (T, one per item).
    // ------------------------------------------------------------------

    /**
     * <summary>A dock's line written as letters, from the slot map itself.</summary>
     * <param name="d">The line.</param>
     * <returns>S, C, D, N, T or R for each slot, left to right.</returns>
     */
    static QString letters(const DockSlots &d)
    {
        QString line;
        for (int s = 0; s < d.count(); ++s) {
            switch (d.kindAt(s)) {
            case SlotKind::Start: line += QLatin1Char('S'); break;
            case SlotKind::Clock: line += QLatin1Char('C'); break;
            case SlotKind::Desktop: line += QLatin1Char('D'); break;
            case SlotKind::Notices: line += QLatin1Char('N'); break;
            case SlotKind::Tray: line += QLatin1Char('T'); break;
            case SlotKind::Row: line += QLatin1Char('R'); break;
            case SlotKind::None: line += QLatin1Char('?'); break;
            }
        }
        return line;
    }

    /** <summary>Everything at the right end: rows, then tray, clock, bell, show desktop, from the rows outwards.</summary> */
    void allAtTheRight()
    {
        DockExtras e;
        e.clock = e.desktop = e.notices = true;
        e.tray = 2;
        const DockSlots d(2, true, e);
        QCOMPARE(letters(d), QStringLiteral("SRRTTCND"));
        QCOMPARE(d.lead(), 1);
        QCOMPARE(d.trail(), 5);
        QCOMPARE(d.count(), 8);
    }

    /** <summary>Everything at the left end: the mirror, start first, show desktop next to it, tray next to the rows.</summary> */
    void allAtTheLeft()
    {
        DockExtras e;
        e.clock = e.desktop = e.notices = true;
        e.clockLeft = e.desktopLeft = e.noticesLeft = e.trayLeft = true;
        e.tray = 2;
        const DockSlots d(2, true, e);
        QCOMPARE(letters(d), QStringLiteral("SDNCTTRR"));
        QCOMPARE(d.lead(), 6);
        QCOMPARE(d.trail(), 0);
    }

    /** <summary>A mix: clock at the left, the rest at the right, no start button.</summary> */
    void mixedEnds()
    {
        DockExtras e;
        e.clock = true;
        e.clockLeft = true;
        e.desktop = true;
        e.tray = 1;
        e.notices = true;
        e.noticesLeft = true;
        const DockSlots d(3, false, e);
        QCOMPARE(letters(d), QStringLiteral("NCRRRTD"));
        QCOMPARE(d.firstSlotOf(SlotKind::Notices), 0);
        QCOMPARE(d.clockSlot(), 1);
        QCOMPARE(d.slotOfRow(0), 2);
        QCOMPARE(d.firstSlotOf(SlotKind::Tray), 5);
        QCOMPARE(d.firstSlotOf(SlotKind::Desktop), 6);
    }

    /** <summary>Tray slots know which item they hold; other slots answer -1.</summary> */
    void trayIndexes()
    {
        DockExtras e;
        e.tray = 3;
        e.clock = true;
        const DockSlots d(1, true, e);
        // S R T T T C
        QCOMPARE(letters(d), QStringLiteral("SRTTTC"));
        QCOMPARE(d.trayIndexAt(2), 0);
        QCOMPARE(d.trayIndexAt(3), 1);
        QCOMPARE(d.trayIndexAt(4), 2);
        QCOMPARE(d.trayIndexAt(1), -1);
        QCOMPARE(d.trayIndexAt(5), -1);
        QCOMPARE(d.trayIndexAt(-1), -1);
        QCOMPARE(d.trayIndexAt(6), -1);
    }

    /** <summary>A tray of no items, or fewer, takes no slots; a tray placed at the left with none is the same.</summary> */
    void emptyTrayTakesNothing()
    {
        DockExtras e;
        e.tray = 0;
        QCOMPARE(letters(DockSlots(2, true, e)), QStringLiteral("SRR"));
        e.tray = -4;
        e.trayLeft = true;
        QCOMPARE(letters(DockSlots(2, true, e)), QStringLiteral("SRR"));
        QCOMPARE(DockSlots(2, true, e).firstSlotOf(SlotKind::Tray), -1);
    }

    /** <summary>The full form with only the clock gives the same line as the old form, for every case the old form covers.</summary> */
    void fullFormMatchesTheOldOne()
    {
        for (int rows : rowCounts())
            for (int mask = 0; mask < 8; ++mask) {
                DockExtras e;
                e.clock = mask & 2;
                e.clockLeft = mask & 4;
                const DockSlots full(rows, mask & 1, e);
                const DockSlots old(rows, mask & 1, mask & 2, mask & 4);
                QCOMPARE(letters(full), letters(old));
                QCOMPARE(letters(full), reference(rows, mask & 1, mask & 2, mask & 4));
            }
    }

    /** <summary>Rows and slots map both ways with docklets at both ends, and no slot is ever two things.</summary> */
    void rowsRoundTripWithDocklets()
    {
        DockExtras e;
        e.clock = e.desktop = e.notices = true;
        e.desktopLeft = true;
        e.tray = 2;
        e.trayLeft = true;
        const DockSlots d(4, true, e);
        // S D T T R R R R C N
        QCOMPARE(letters(d), QStringLiteral("SDTTRRRRCN"));
        for (int row = 0; row < 4; ++row)
            QCOMPARE(d.rowAt(d.slotOfRow(row)), row);
        QCOMPARE(d.slotOfRow(4), -1);
        QCOMPARE(d.rowAt(0), -1);
        QCOMPARE(d.rowAt(9), -1);
        QCOMPARE(d.firstSlotOf(SlotKind::Row), -1);
        QCOMPARE(d.firstSlotOf(SlotKind::None), -1);
    }

    /** <summary>The wide clock at the right end takes two slots together, and clockSlot is the left one.</summary> */
    void wideClockAtTheRight()
    {
        DockExtras e;
        e.clock = true;
        e.clockWide = true;
        e.desktop = true;
        e.tray = 1;
        const DockSlots d(2, true, e);
        // S R R T C C D: start, two rows, tray, the clock's two halves, show desktop.
        QCOMPARE(letters(d), QStringLiteral("SRRTCCD"));
        QCOMPARE(d.clockSlot(), 4);
        QCOMPARE(d.trail(), 4);
        QCOMPARE(d.count(), 7);
        QCOMPARE(d.firstSlotOf(SlotKind::Desktop), 6);
    }

    /** <summary>The wide clock at the left end: both halves before the rows, the rows shifted by two.</summary> */
    void wideClockAtTheLeft()
    {
        DockExtras e;
        e.clock = true;
        e.clockWide = true;
        e.clockLeft = true;
        const DockSlots d(3, true, e);
        // S C C R R R
        QCOMPARE(letters(d), QStringLiteral("SCCRRR"));
        QCOMPARE(d.clockSlot(), 1);
        QCOMPARE(d.lead(), 3);
        QCOMPARE(d.slotOfRow(0), 3);
        QCOMPARE(d.rowAt(2), -1);
    }

    /** <summary>Wide asked for with the clock off takes nothing.</summary> */
    void wideWithNoClockTakesNothing()
    {
        DockExtras e;
        e.clockWide = true;
        const DockSlots d(2, false, e);
        QCOMPARE(letters(d), QStringLiteral("RR"));
        QCOMPARE(d.clockSlot(), -1);
    }

    /** <summary>The extra wide clock at the right end: three clock slots between the tray and show desktop.</summary> */
    void extraWideClockAtTheRight()
    {
        DockExtras e;
        e.clock = true;
        e.clockExtraWide = true;
        e.desktop = true;
        e.tray = 1;
        const DockSlots d(2, true, e);
        // S R R T C C C D
        QCOMPARE(letters(d), QStringLiteral("SRRTCCCD"));
        QCOMPARE(d.clockSlot(), 4);
        QCOMPARE(d.trail(), 5);
        QCOMPARE(d.count(), 8);
        QCOMPARE(d.firstSlotOf(SlotKind::Desktop), 7);
    }

    /** <summary>The extra wide clock at the left end shifts the rows by three, and wins over wide when both are set.</summary> */
    void extraWideClockAtTheLeftWinsOverWide()
    {
        DockExtras e;
        e.clock = true;
        e.clockWide = true;
        e.clockExtraWide = true;
        e.clockLeft = true;
        const DockSlots d(2, true, e);
        // S C C C R R
        QCOMPARE(letters(d), QStringLiteral("SCCCRR"));
        QCOMPARE(d.lead(), 4);
        QCOMPARE(d.slotOfRow(0), 4);
        QCOMPARE(d.rowAt(3), -1);
    }

    /** <summary>Extra wide asked for with the clock off takes nothing.</summary> */
    void extraWideWithNoClockTakesNothing()
    {
        DockExtras e;
        e.clockExtraWide = true;
        const DockSlots d(2, false, e);
        QCOMPARE(letters(d), QStringLiteral("RR"));
        QCOMPARE(d.clockSlot(), -1);
    }
};

QTEST_APPLESS_MAIN(TstDockSlots)
#include "tst_dockslots.moc"
