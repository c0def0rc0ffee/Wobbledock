/**
 * <summary>Tests for ZoomCurve::reach, ZoomCurve::room and ZoomCurve::startAlong.</summary>
 * <remarks>
 * Written from PLAN.md section 20.5 alone. Expected numbers that the rule
 * fixes are plain literals with the working in a comment. The properties
 * (the reach covers every layout, it is not wasteful, the row stays clear of
 * the ends of the surface) are checked against ZoomCurve::layout over sweeps
 * of pointer positions. No Qt types are used in the functions under test.
 * </remarks>
 */
#include <QtTest>

#include "ZoomCurve.h"

#include <algorithm>
#include <cmath>
#include <vector>

using Wobbledock::ZoomCurve;
using Wobbledock::ZoomLayout;
using Wobbledock::ZoomParams;

/** <summary>Tests for the reach, the room and the starting point of a row.</summary> */
class TstEdgePosition : public QObject
{
    Q_OBJECT

    /**
     * <summary>Builds a row.</summary>
     * <param name="count">Number of icons.</param>
     * <param name="base">Resting size.</param>
     * <param name="max">Size under the pointer.</param>
     * <param name="gap">Gap between icons.</param>
     * <param name="spread">Distance at which an icon is back to base.</param>
     * <returns>The row.</returns>
     */
    static ZoomParams row(int count, double base, double max, double gap, double spread)
    {
        ZoomParams p;
        p.count = count;
        p.base = base;
        p.max = max;
        p.gap = gap;
        p.spread = spread;
        return p;
    }

    /** <summary>A spread of rows, including the defaults and rows where a pointer inside reaches further than one at the end.</summary> */
    static std::vector<ZoomParams> sampleRows()
    {
        return {
            row(1, 48, 96, 8, 150),
            row(2, 48, 96, 8, 150),
            row(5, 48, 96, 8, 150),
            row(12, 48, 96, 8, 150),
            row(8, 48, 96, 8, 160),
            row(7, 48, 200, 8, 40),
            row(10, 32, 160, 4, 30),
            row(6, 64, 80, 0, 100),
            row(9, 24, 48, 12, 400),
            row(4, 48, 49, 8, 150),
        };
    }

    /**
     * <summary>Greatest overhang of the row past either end over a sweep.</summary>
     * <param name="p">The row.</param>
     * <param name="engagement">Engagement to lay out at.</param>
     * <param name="from">First pointer position.</param>
     * <param name="to">Last pointer position.</param>
     * <param name="step">Step between positions.</param>
     * <param name="leftOverhang">Receives the greatest overhang to the left of 0.</param>
     * <param name="rightOverhang">Receives the greatest overhang past the resting width.</param>
     */
    static void sweep(const ZoomParams &p, double engagement, double from, double to, double step,
                      double &leftOverhang, double &rightOverhang)
    {
        const double resting = ZoomCurve::restingWidth(p);
        leftOverhang = -1e9;
        rightOverhang = -1e9;
        for (double x = from; x <= to; x += step) {
            const ZoomLayout l = ZoomCurve::layout(p, x, engagement);
            leftOverhang = std::max(leftOverhang, -l.left);
            rightOverhang = std::max(rightOverhang, l.left + l.width - resting);
        }
    }

private Q_SLOTS:
    /** <summary>An empty row, or a count below zero, has a reach of 0.</summary> */
    void reachZeroForEmptyRow()
    {
        QCOMPARE(ZoomCurve::reach(row(0, 48, 96, 8, 150)), 0.0);
        QCOMPARE(ZoomCurve::reach(row(-3, 48, 96, 8, 150)), 0.0);
    }

    /** <summary>A max that is not above base (equal or below) means no zoom, so a reach of 0.</summary> */
    void reachZeroWhenMaxNotAboveBase()
    {
        QCOMPARE(ZoomCurve::reach(row(5, 48, 48, 8, 150)), 0.0);
        QCOMPARE(ZoomCurve::reach(row(5, 48, 40, 8, 150)), 0.0);
    }

    /** <summary>A spread of 0 or less means no zoom, so a reach of 0.</summary> */
    void reachZeroWhenSpreadNotPositive()
    {
        QCOMPARE(ZoomCurve::reach(row(5, 48, 96, 8, 0)), 0.0);
        QCOMPARE(ZoomCurve::reach(row(5, 48, 96, 8, -20)), 0.0);
    }

    /** <summary>With a real zoom the reach is above 0.</summary> */
    void reachPositiveWhenZoomed()
    {
        for (const ZoomParams &p : sampleRows()) {
            QVERIFY2(ZoomCurve::reach(p) > 0.0, "a zoomed row must come out past its ends");
        }
    }

    /** <summary>The reach is a whole number of pixels.</summary> */
    void reachIsWholeNumber()
    {
        for (const ZoomParams &p : sampleRows()) {
            const double r = ZoomCurve::reach(p);
            QCOMPARE(r, std::floor(r));
            QVERIFY(r >= 0.0);
        }
    }

    /** <summary>The reach is at least how far the row comes out at any pointer, at full engagement, inside and outside the row, on whole and fractional positions.</summary> */
    void reachCoversFullEngagement()
    {
        for (const ZoomParams &p : sampleRows()) {
            const double r = ZoomCurve::reach(p);
            const double resting = ZoomCurve::restingWidth(p);
            double left = 0, right = 0;
            sweep(p, 1.0, -300.0, resting + 300.0, 0.37, left, right);
            QVERIFY2(r >= left, "reach must cover the left overhang");
            QVERIFY2(r >= right, "reach must cover the right overhang");
        }
    }

    /** <summary>The reach also covers part engagement, which the animation passes through.</summary> */
    void reachCoversPartEngagement()
    {
        for (const ZoomParams &p : sampleRows()) {
            const double r = ZoomCurve::reach(p);
            const double resting = ZoomCurve::restingWidth(p);
            for (double e : {0.1, 0.25, 0.5, 0.75, 0.9}) {
                double left = 0, right = 0;
                sweep(p, e, -200.0, resting + 200.0, 0.73, left, right);
                QVERIFY2(r >= left, "reach must cover the left overhang at part engagement");
                QVERIFY2(r >= right, "reach must cover the right overhang at part engagement");
            }
        }
    }

    /** <summary>The reach is not wasteful: no more than 2 pixels above the largest overhang a fine sweep finds.</summary> */
    void reachNotWastefullyLarge()
    {
        for (const ZoomParams &p : sampleRows()) {
            const double r = ZoomCurve::reach(p);
            const double resting = ZoomCurve::restingWidth(p);
            double left = 0, right = 0;
            sweep(p, 1.0, 0.0, resting, 0.05, left, right);
            const double finest = std::max(left, right);
            QVERIFY2(r <= finest + 2.0, "reach must not exceed the fine sweep maximum by more than 2");
        }
    }

    /** <summary>The row is symmetrical: the greatest overhang to the right matches the greatest overhang to the left.</summary> */
    void leftAndRightAreSymmetrical()
    {
        for (const ZoomParams &p : sampleRows()) {
            const double resting = ZoomCurve::restingWidth(p);
            double left = 0, right = 0;
            sweep(p, 1.0, 0.0, resting, 0.25, left, right);
            QVERIFY2(std::abs(left - right) < 0.5, "the two ends must overhang alike");
            const double r = ZoomCurve::reach(p);
            QVERIFY2(r >= right, "the one figure must serve the right end too");
        }
    }

    /**
     * <summary>With zoom off the room is half a slot.</summary>
     * <remarks>Base 48, gap 8: (48 + 8) / 2 = 28. Base 47, gap 8: 55 / 2 = 27.5 rounded up to 28.</remarks>
     */
    void roomWithZoomOffIsHalfASlot()
    {
        QCOMPARE(ZoomCurve::room(row(5, 48, 48, 8, 150)), 28.0);
        QCOMPARE(ZoomCurve::room(row(5, 48, 96, 8, 0)), 28.0);
        QCOMPARE(ZoomCurve::room(row(5, 47, 47, 8, 150)), 28.0);
    }

    /** <summary>The room of an empty row is 0, whatever its sizes.</summary> */
    void roomZeroForEmptyRow()
    {
        QCOMPARE(ZoomCurve::room(row(0, 48, 96, 8, 150)), 0.0);
        QCOMPARE(ZoomCurve::room(row(-1, 48, 48, 8, 150)), 0.0);
    }

    /** <summary>The room is the greater of the reach and half a slot, rounded up.</summary> */
    void roomIsGreaterOfReachAndHalfSlot()
    {
        for (const ZoomParams &p : sampleRows()) {
            const double half = std::ceil((p.base + p.gap) / 2.0);
            const double expected = std::max(ZoomCurve::reach(p), half);
            QCOMPARE(ZoomCurve::room(p), expected);
        }
    }

    /** <summary>A row with a tiny reach still keeps half a slot: a max just above base leaves the half slot the larger.</summary> */
    void roomHalfSlotWinsForSmallReach()
    {
        const ZoomParams p = row(4, 48, 49, 8, 150);
        QVERIFY(ZoomCurve::reach(p) < 28.0);
        QCOMPARE(ZoomCurve::room(p), 28.0);
    }

    /**
     * <summary>Position 0 gives lowest and position 100 gives highest.</summary>
     * <remarks>Surface 1000, resting 400, room 30, clear 20: lowest 20 + 30 = 50, highest 1000 - 400 - 20 - 30 = 550.</remarks>
     */
    void startAtEnds()
    {
        QCOMPARE(ZoomCurve::startAlong(1000, 400, 0, 30, 20), 50.0);
        QCOMPARE(ZoomCurve::startAlong(1000, 400, 100, 30, 20), 550.0);
    }

    /**
     * <summary>Positions between the ends lie on the straight line between lowest and highest.</summary>
     * <remarks>Same figures: 50 + 500 * 25 / 100 = 175, 50 + 500 * 10 / 100 = 100, 50 + 500 * 50 / 100 = 300, 50 + 500 * 75 / 100 = 425.</remarks>
     */
    void startBetween()
    {
        QCOMPARE(ZoomCurve::startAlong(1000, 400, 25, 30, 20), 175.0);
        QCOMPARE(ZoomCurve::startAlong(1000, 400, 10, 30, 20), 100.0);
        QCOMPARE(ZoomCurve::startAlong(1000, 400, 50, 30, 20), 300.0);
        QCOMPARE(ZoomCurve::startAlong(1000, 400, 75, 30, 20), 425.0);
    }

    /**
     * <summary>A fractional result is rounded to the nearest whole pixel.</summary>
     * <remarks>Surface 1001, resting 400, room 30, clear 20: lowest 50, highest 551, so position 50 gives 50 + 501 / 2 = 300.5, rounded to 301. Position 10 gives 50 + 50.1 = 100.1, rounded to 100.</remarks>
     */
    void startRoundsToWholePixel()
    {
        QCOMPARE(ZoomCurve::startAlong(1001, 400, 50, 30, 20), 301.0);
        QCOMPARE(ZoomCurve::startAlong(1001, 400, 10, 30, 20), 100.0);
    }

    /** <summary>A higher position never gives a lower start.</summary> */
    void startNeverDecreases()
    {
        for (double surface : {900.0, 1000.0, 1001.0, 1337.0}) {
            double last = -1e9;
            for (double pos = 0.0; pos <= 100.0; pos += 0.5) {
                const double s = ZoomCurve::startAlong(surface, 400, pos, 30, 20);
                QVERIFY2(s >= last, "start went backwards as position rose");
                last = s;
            }
        }
    }

    /**
     * <summary>A position outside 0 to 100 is pulled in to the nearer end.</summary>
     * <remarks>Same figures as startAtEnds: below 0 gives 50, above 100 gives 550.</remarks>
     */
    void positionOutsideRangePulledIn()
    {
        QCOMPARE(ZoomCurve::startAlong(1000, 400, -1, 30, 20), 50.0);
        QCOMPARE(ZoomCurve::startAlong(1000, 400, -500, 30, 20), 50.0);
        QCOMPARE(ZoomCurve::startAlong(1000, 400, 101, 30, 20), 550.0);
        QCOMPARE(ZoomCurve::startAlong(1000, 400, 9000, 30, 20), 550.0);
    }

    /**
     * <summary>With no room to move the row starts in the middle, whatever the position.</summary>
     * <remarks>
     * Surface 500, resting 400, room 30, clear 20: lowest 50, highest 500 - 400 - 50 = 50, not greater, so (500 - 400) / 2 = 50.
     * Surface 450: highest 0 is below lowest 50, so (450 - 400) / 2 = 25.
     * Surface 301, resting 300, room 0, clear 0: highest 1 is above lowest 0, so there is room; the no room case uses surface 300, which gives 0.
     * Surface 451, resting 400, room 30, clear 20: highest 1, no room, (451 - 400) / 2 = 25.5 rounded to 26.
     * </remarks>
     */
    void noRoomGivesMiddle()
    {
        for (double pos : {0.0, 30.0, 50.0, 80.0, 100.0}) {
            QCOMPARE(ZoomCurve::startAlong(500, 400, pos, 30, 20), 50.0);
            QCOMPARE(ZoomCurve::startAlong(450, 400, pos, 30, 20), 25.0);
            QCOMPARE(ZoomCurve::startAlong(451, 400, pos, 30, 20), 26.0);
            QCOMPARE(ZoomCurve::startAlong(300, 300, pos, 0, 0), 0.0);
        }
    }

    /** <summary>Position 50 gives (surface - resting) / 2 rounded, for many widths, rooms and clears, including odd differences.</summary> */
    void positionFiftyIsTheMiddle()
    {
        for (double surface = 600.0; surface <= 1400.0; surface += 37.0) {
            for (double resting : {120.0, 333.0, 400.0, 519.0}) {
                for (double room : {0.0, 28.0, 61.0, 90.0}) {
                    for (double clear : {0.0, 16.0, 40.0}) {
                        const double expected = std::round((surface - resting) / 2.0);
                        QCOMPARE(ZoomCurve::startAlong(surface, resting, 50, room, clear), expected);
                    }
                }
            }
        }
    }

    /** <summary>Odd differences round half up as std::round does: (1001 - 400) / 2 = 300.5 becomes 301, and (1000 - 401) / 2 = 299.5 becomes 300.</summary> */
    void positionFiftyOddDifferences()
    {
        QCOMPARE(ZoomCurve::startAlong(1001, 400, 50, 28, 16), 301.0);
        QCOMPARE(ZoomCurve::startAlong(1000, 401, 50, 28, 16), 300.0);
        QCOMPARE(ZoomCurve::startAlong(1000, 401, 50, 90, 40), 300.0);
    }

    /**
     * <summary>With room to move, the zoomed row at any pointer position stays at least clear from each end of the surface.</summary>
     * <remarks>The room given is the one ZoomCurve::room returns for the row, as the rule requires.</remarks>
     */
    void zoomedRowStaysClearOfEnds()
    {
        const double clear = 24.0;
        for (const ZoomParams &p : sampleRows()) {
            const double room = ZoomCurve::room(p);
            const double resting = ZoomCurve::restingWidth(p);
            for (double extra : {1.0, 2.0, 101.0, 400.0}) {
                // Surface wide enough that highest is above lowest.
                const double surface = resting + 2.0 * (clear + room) + extra;
                for (double pos : {0.0, 1.0, 25.0, 50.0, 51.0, 99.0, 100.0}) {
                    const double start = ZoomCurve::startAlong(surface, resting, pos, room, clear);
                    for (double e : {1.0, 0.5}) {
                        for (double x = -100.0; x <= resting + 100.0; x += 0.61) {
                            const ZoomLayout l = ZoomCurve::layout(p, x, e);
                            const double leftEdge = start + l.left;
                            const double rightEdge = start + l.left + l.width;
                            QVERIFY2(leftEdge >= clear, "the zoomed row came closer than clear to the left end");
                            QVERIFY2(rightEdge <= surface - clear, "the zoomed row came closer than clear to the right end");
                        }
                    }
                }
            }
        }
    }

    /**
     * <summary>The reach is the rule's own figure: the greatest left overhang over the whole pixel sweep, rounded up, plus 1.</summary>
     * <remarks>
     * Worked apart from the function, from the layout alone, over rows that
     * include single icon rows with a short spread, where the greatest
     * overhang comes with the pointer at the far end or in the first half of
     * the row. Added after a check found that the bounds tested elsewhere
     * let a reach a pixel or two short go by.
     * </remarks>
     */
    void reachIsCeilOfWholePixelSweepPlusOne()
    {
        std::vector<ZoomParams> rows = sampleRows();
        rows.push_back(row(1, 24, 36, 0, 20));
        rows.push_back(row(1, 24, 48, 0, 40));
        rows.push_back(row(3, 24, 96, 4, 20));
        for (const ZoomParams &p : rows) {
            const double resting = ZoomCurve::restingWidth(p);
            double furthest = 0.0;
            for (double x = 0.0; x < resting; x += 1.0) {
                furthest = std::max(furthest, -ZoomCurve::layout(p, x, 1.0).left);
            }
            furthest = std::max(furthest, -ZoomCurve::layout(p, resting, 1.0).left);
            QCOMPARE(ZoomCurve::reach(p), std::ceil(furthest) + 1.0);
        }
    }

    /**
     * <summary>The reach of three rows as plain numbers.</summary>
     * <remarks>The default row's whole pixel sweep finds 67.547, so 68 and 1 more is 69, which agrees with the 67.5 measured before the function existed. 9 and 21 are single icon rows that a sweep of half the row, or one that leaves out the far end, gets wrong.</remarks>
     */
    void reachLiterals()
    {
        QCOMPARE(ZoomCurve::reach(row(5, 48, 96, 8, 150)), 69.0);
        QCOMPARE(ZoomCurve::reach(row(1, 24, 36, 0, 20)), 9.0);
        QCOMPARE(ZoomCurve::reach(row(1, 24, 48, 0, 40)), 21.0);
    }

    /**
     * <summary>Away from the middle, a fraction of a half or more rounds up and one below a half rounds down.</summary>
     * <remarks>Surface 1001, resting 400, room 30, clear 20: lowest 50, highest 551. Position 70: 50 + 501 * 0.7 = 400.7, so 401. Position 30: 200.3, so 200.</remarks>
     */
    void startRoundsAwayFromMiddle()
    {
        QCOMPARE(ZoomCurve::startAlong(1001, 400, 70, 30, 20), 401.0);
        QCOMPARE(ZoomCurve::startAlong(1001, 400, 30, 30, 20), 200.0);
    }
};

QTEST_APPLESS_MAIN(TstEdgePosition)
#include "tst_edgeposition.moc"
