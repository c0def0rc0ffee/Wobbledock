/**
 * <summary>Specification tests for the slot order of a dock with docklets, written from the rule in DockSlots.h alone.</summary>
 * <remarks>
 * The rule: reading from the left, the start button; then the docklets placed
 * at the left end, outermost first (show desktop, bell, clock, tray); then
 * the rows; then the docklets placed at the right end, from the rows outwards
 * (tray, clock, bell, show desktop). Every combination is walked, not only a
 * few chosen ones, so a pair that is out of order anywhere is found.
 * </remarks>
 */
#include <QtTest>

#include "DockSlots.h"

#include <algorithm>
#include <vector>

using namespace Wobbledock;

/** <summary>Specification tests for the order of slots with docklets.</summary> */
class TstSpecDockletsSlots : public QObject
{
    Q_OBJECT

    /**
     * <summary>Lists every slot's kind from the left.</summary>
     * <param name="s">The slots.</param>
     * <returns>One kind for each slot, slot 0 first.</returns>
     */
    static std::vector<SlotKind> kinds(const DockSlots &s)
    {
        std::vector<SlotKind> out;
        for (int i = 0; i < s.count(); ++i)
            out.push_back(s.kindAt(i));
        return out;
    }

    /**
     * <summary>Builds the docklet choice for one of the 256 combinations of the eight switches.</summary>
     * <param name="bits">Bits 0 to 7: clock, clockLeft, desktop, desktopLeft, tray present, trayLeft, notices, noticesLeft.</param>
     * <param name="trayItems">How many tray items to use when the tray bit is set.</param>
     * <returns>The extras.</returns>
     */
    static DockExtras extrasFor(int bits, int trayItems)
    {
        DockExtras e;
        e.clock = bits & 1;
        e.clockLeft = bits & 2;
        e.desktop = bits & 4;
        e.desktopLeft = bits & 8;
        e.tray = (bits & 16) ? trayItems : 0;
        e.trayLeft = bits & 32;
        e.notices = bits & 64;
        e.noticesLeft = bits & 128;
        return e;
    }

private Q_SLOTS:
    /** <summary>Everything at the left end: start, then show desktop, bell, clock, tray, then the rows.</summary> */
    void leftEndOrderIsDesktopBellClockTray()
    {
        DockExtras e;
        e.clock = e.clockLeft = e.desktop = e.desktopLeft = e.notices = e.noticesLeft = e.trayLeft = true;
        e.tray = 2;
        const DockSlots s(2, true, e);
        const std::vector<SlotKind> want{SlotKind::Start, SlotKind::Desktop, SlotKind::Notices, SlotKind::Clock,
                                         SlotKind::Tray,  SlotKind::Tray,    SlotKind::Row,     SlotKind::Row};
        QVERIFY(kinds(s) == want);
        QCOMPARE(s.lead(), 6);
        QCOMPARE(s.trail(), 0);
    }

    /** <summary>Everything at the right end: the rows, then tray, clock, bell, show desktop.</summary> */
    void rightEndOrderIsTrayClockBellDesktop()
    {
        DockExtras e;
        e.clock = e.desktop = e.notices = true;
        e.tray = 3;
        const DockSlots s(2, true, e);
        const std::vector<SlotKind> want{SlotKind::Start, SlotKind::Row,     SlotKind::Row,   SlotKind::Tray,    SlotKind::Tray,
                                         SlotKind::Tray,  SlotKind::Clock,   SlotKind::Notices, SlotKind::Desktop};
        QVERIFY(kinds(s) == want);
        QCOMPARE(s.lead(), 1);
        QCOMPARE(s.trail(), 6);
    }

    /** <summary>The right end is the mirror of the left: the same docklets placed left read backwards on the right.</summary> */
    void eachEndIsTheMirrorOfTheOther()
    {
        DockExtras left;
        left.clock = left.clockLeft = left.desktop = left.desktopLeft = left.notices = left.noticesLeft = left.trayLeft = true;
        left.tray = 2;
        DockExtras right = left;
        right.clockLeft = right.desktopLeft = right.noticesLeft = right.trayLeft = false;
        const std::vector<SlotKind> a = kinds(DockSlots(0, false, left));
        std::vector<SlotKind> b = kinds(DockSlots(0, false, right));
        std::reverse(b.begin(), b.end());
        QVERIFY(a == b);
    }

    /** <summary>The tray is next to the rows and the show desktop button at the very end, whichever end, in all 256 combinations.</summary> */
    void trayNextToRowsAndDesktopAtTheVeryEnd()
    {
        for (int bits = 0; bits < 256; ++bits) {
            const DockExtras e = extrasFor(bits, 2);
            const DockSlots s(3, true, e);
            const QByteArray label = "combination " + QByteArray::number(bits);
            // Left end: ranks must not fall (a tray has several slots of one rank) from the start button towards the rows.
            const auto leftRank = [](SlotKind k) {
                switch (k) {
                case SlotKind::Start: return 0;
                case SlotKind::Desktop: return 1;
                case SlotKind::Notices: return 2;
                case SlotKind::Clock: return 3;
                case SlotKind::Tray: return 4;
                default: return -1;
                }
            };
            int last = -1;
            for (int i = 0; i < s.lead(); ++i) {
                const int r = leftRank(s.kindAt(i));
                QVERIFY2(r >= last, label.constData());
                last = r;
            }
            // Right end: ranks must rise from the rows outwards.
            const auto rightRank = [](SlotKind k) {
                switch (k) {
                case SlotKind::Tray: return 0;
                case SlotKind::Clock: return 1;
                case SlotKind::Notices: return 2;
                case SlotKind::Desktop: return 3;
                default: return -1;
                }
            };
            last = -1;
            for (int i = s.count() - s.trail(); i < s.count(); ++i) {
                const int r = rightRank(s.kindAt(i));
                QVERIFY2(r >= last, label.constData());
                last = r;
            }
        }
    }

    /** <summary>Every combination has the right totals: count is lead plus rows plus trail, and every slot is exactly one thing.</summary> */
    void countIsLeadRowsTrailForEveryCombination()
    {
        for (int bits = 0; bits < 256; ++bits) {
            for (int start = 0; start < 2; ++start) {
                const DockSlots s(4, start, extrasFor(bits, 3));
                const QByteArray label = "combination " + QByteArray::number(bits);
                QVERIFY2(s.count() == s.lead() + 4 + s.trail(), label.constData());
                int rows = 0;
                for (int i = 0; i < s.count(); ++i) {
                    QVERIFY2(s.kindAt(i) != SlotKind::None, label.constData());
                    if (s.kindAt(i) == SlotKind::Row)
                        ++rows;
                }
                QVERIFY2(rows == 4, label.constData());
            }
        }
    }

    /** <summary>Mixed ends: show desktop and clock at the left, bell and tray at the right.</summary> */
    void mixedEnds()
    {
        DockExtras e;
        e.desktop = e.desktopLeft = true;
        e.clock = e.clockLeft = true;
        e.notices = true;
        e.tray = 1;
        const DockSlots s(1, false, e);
        const std::vector<SlotKind> want{SlotKind::Desktop, SlotKind::Clock, SlotKind::Row, SlotKind::Tray, SlotKind::Notices};
        QVERIFY(kinds(s) == want);
        QCOMPARE(s.slotOfRow(0), 2);
        QCOMPARE(s.rowAt(2), 0);
    }

    /** <summary>With the tray and the clock both at the left, the tray is the one beside the rows.</summary> */
    void trayBesideRowsAtTheLeft()
    {
        DockExtras e;
        e.clock = e.clockLeft = e.tray = 1;
        e.trayLeft = true;
        const DockSlots s(1, true, e);
        const std::vector<SlotKind> want{SlotKind::Start, SlotKind::Clock, SlotKind::Tray, SlotKind::Row};
        QVERIFY(kinds(s) == want);
    }

    /** <summary>A tray of nought or fewer items takes no slots, and firstSlotOf says -1 for it.</summary> */
    void zeroOrNegativeTrayTakesNothing()
    {
        for (int items : {0, -1, -50}) {
            DockExtras e;
            e.tray = items;
            e.clock = true;
            const DockSlots s(2, true, e);
            QCOMPARE(s.count(), 4);
            QCOMPARE(s.firstSlotOf(SlotKind::Tray), -1);
            for (int i = -1; i <= s.count(); ++i)
                QCOMPARE(s.trayIndexAt(i), -1);
        }
    }

    /** <summary>firstSlotOf gives the leftmost slot of the tray, and trayIndexAt counts from the tray's left.</summary> */
    void trayIndexCountsFromTheLeft()
    {
        DockExtras e;
        e.tray = 3;
        e.trayLeft = true;
        const DockSlots s(2, true, e);
        const int first = s.firstSlotOf(SlotKind::Tray);
        QCOMPARE(first, 1);
        for (int i = 0; i < 3; ++i)
            QCOMPARE(s.trayIndexAt(first + i), i);
        QCOMPARE(s.trayIndexAt(0), -1);
        QCOMPARE(s.trayIndexAt(first + 3), -1);
    }

    /** <summary>firstSlotOf is always -1 for Row and None, and for any docklet that does not show.</summary> */
    void firstSlotOfAbsentKindsIsMinusOne()
    {
        const DockSlots s(3, false, DockExtras());
        QCOMPARE(s.firstSlotOf(SlotKind::Row), -1);
        QCOMPARE(s.firstSlotOf(SlotKind::None), -1);
        QCOMPARE(s.firstSlotOf(SlotKind::Start), -1);
        QCOMPARE(s.firstSlotOf(SlotKind::Clock), -1);
        QCOMPARE(s.firstSlotOf(SlotKind::Desktop), -1);
        QCOMPARE(s.firstSlotOf(SlotKind::Tray), -1);
        QCOMPARE(s.firstSlotOf(SlotKind::Notices), -1);
        QCOMPARE(s.startSlot(), -1);
        QCOMPARE(s.clockSlot(), -1);
    }

    /** <summary>firstSlotOf finds each docklet that shows, and agrees with startSlot and clockSlot.</summary> */
    void firstSlotOfFindsShownKinds()
    {
        DockExtras e;
        e.desktop = e.notices = e.clock = true;
        e.tray = 1;
        const DockSlots s(1, true, e);
        // Start, row, tray, clock, bell, desktop.
        QCOMPARE(s.firstSlotOf(SlotKind::Start), 0);
        QCOMPARE(s.firstSlotOf(SlotKind::Tray), 2);
        QCOMPARE(s.firstSlotOf(SlotKind::Clock), 3);
        QCOMPARE(s.firstSlotOf(SlotKind::Notices), 4);
        QCOMPARE(s.firstSlotOf(SlotKind::Desktop), 5);
        QCOMPARE(s.startSlot(), 0);
        QCOMPARE(s.clockSlot(), 3);
    }

    /** <summary>The slot just outside the line is None, on both sides, and rowAt is -1 for it.</summary> */
    void outsideTheLineIsNone()
    {
        DockExtras e;
        e.desktop = true;
        const DockSlots s(2, true, e);
        QCOMPARE(s.kindAt(-1), SlotKind::None);
        QCOMPARE(s.kindAt(s.count()), SlotKind::None);
        QCOMPARE(s.rowAt(-1), -1);
        QCOMPARE(s.rowAt(s.count()), -1);
    }

    /** <summary>Rows round trip with docklets at both ends, and a row number outside 0 to rows less one has no slot.</summary> */
    void rowsRoundTripAndBounds()
    {
        DockExtras e;
        e.desktop = e.desktopLeft = true;
        e.notices = true;
        e.tray = 2;
        const DockSlots s(3, true, e);
        for (int r = 0; r < 3; ++r)
            QCOMPARE(s.rowAt(s.slotOfRow(r)), r);
        QCOMPARE(s.slotOfRow(0), s.lead());
        QCOMPARE(s.slotOfRow(-1), -1);
        QCOMPARE(s.slotOfRow(3), -1);
    }

    /** <summary>Rows below nought count as nought with the full form, and the docklets still show.</summary> */
    void negativeRowsCountAsNought()
    {
        DockExtras e;
        e.desktop = true;
        e.notices = true;
        const DockSlots s(-7, true, e);
        QCOMPARE(s.count(), 3);
        QCOMPARE(s.slotOfRow(0), -1);
    }

    /** <summary>With nothing but the clock showing, the full form gives the line from before 3.3.0.</summary> */
    void clockAloneMatchesTheOldForm()
    {
        for (int atLeft = 0; atLeft < 2; ++atLeft) {
            DockExtras e;
            e.clock = true;
            e.clockLeft = atLeft;
            QVERIFY(kinds(DockSlots(3, true, e)) == kinds(DockSlots(3, true, true, atLeft)));
        }
    }

    /** <summary>With no docklet at all, the line is exactly the line from before there was a clock.</summary> */
    void noDockletMatchesTheOldestForm()
    {
        QVERIFY(kinds(DockSlots(3, true, DockExtras())) == kinds(DockSlots(3, true, false, false)));
        QVERIFY(kinds(DockSlots(0, false, DockExtras())).empty());
    }

    /** <summary>The old form ignores the clock's place when the clock does not show.</summary> */
    void clockPlaceIgnoredWhenClockOff()
    {
        QVERIFY(kinds(DockSlots(2, true, false, true)) == kinds(DockSlots(2, true, false, false)));
    }

    /** <summary>A place for a docklet that is off changes nothing.</summary> */
    void placesOfSwitchedOffDockletsAreIgnored()
    {
        DockExtras e;
        e.desktopLeft = e.clockLeft = e.trayLeft = e.noticesLeft = true;
        QVERIFY(kinds(DockSlots(2, true, e)) == kinds(DockSlots(2, true, DockExtras())));
    }
};

QTEST_APPLESS_MAIN(TstSpecDockletsSlots)
#include "tst_spec_docklets_slots.moc"
