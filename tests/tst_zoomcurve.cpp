/**
 * <summary>
 * Unit tests for Wobbledock::ZoomCurve, written from PLAN.md section 5.3 alone.
 * </summary>
 * <remarks>
 * Every expected figure is worked by hand from the specification, never taken
 * from the implementation. All comparisons use the 0.01 pixel tolerance of
 * section 5.3 through the single helper near(). The anchor rule is checked
 * against the resting position of the pointer: a pointer a fraction u across
 * icon k at rest must be a fraction u across icon k once zoomed, the same for
 * a gap, a pointer left of the row leaves the zoomed row's left edge at 0, and
 * a pointer right of the row leaves the zoomed row's right edge at the resting
 * width.
 * </remarks>
 */
#include <QtTest>

#include <cmath>
#include <limits>
#include <optional>

#include "ZoomCurve.h"

using Wobbledock::IconPlacement;
using Wobbledock::ZoomCurve;
using Wobbledock::ZoomLayout;
using Wobbledock::ZoomParams;

namespace {

/** <summary>The comparison tolerance of section 5.3, in pixels.</summary> */
constexpr double kTolerance = 0.01;

/**
 * <summary>Compares two numbers within the 0.01 pixel tolerance.</summary>
 * <param name="a">First value.</param>
 * <param name="b">Second value.</param>
 * <returns>True when they differ by no more than the tolerance.</returns>
 */
bool near(double a, double b)
{
    return std::fabs(a - b) <= kTolerance;
}

/**
 * <summary>Builds a parameter set in one line.</summary>
 * <param name="count">Number of icons.</param>
 * <param name="base">Resting size.</param>
 * <param name="max">Fully zoomed size.</param>
 * <param name="gap">Space between icons.</param>
 * <param name="spread">Distance at which zoom ends.</param>
 * <returns>The parameter set.</returns>
 */
ZoomParams makeParams(int count, double base, double max, double gap, double spread)
{
    ZoomParams p;
    p.count = count;
    p.base = base;
    p.max = max;
    p.gap = gap;
    p.spread = spread;
    return p;
}

/**
 * <summary>The reference row used by most tests: five icons, base 48, max 96, gap 8.</summary>
 * <param name="spread">Spread in pixels.</param>
 * <returns>The parameter set. Resting width is 272, centres 24, 80, 136, 192, 248.</returns>
 */
ZoomParams reference(double spread = 112.0)
{
    return makeParams(5, 48.0, 96.0, 8.0, spread);
}

/**
 * <summary>Checks a layout is exactly the resting row.</summary>
 * <param name="l">The layout under test.</param>
 * <param name="p">The row as configured.</param>
 * <returns>True when sizes, left edges, row left and row width all match rest.</returns>
 */
bool isResting(const ZoomLayout &l, const ZoomParams &p)
{
    if (int(l.icons.size()) != std::max(p.count, 0)) {
        return false;
    }
    for (int i = 0; i < p.count; ++i) {
        if (!near(l.icons[size_t(i)].size, p.base)) {
            return false;
        }
        if (!near(l.icons[size_t(i)].left, i * (p.base + p.gap))) {
            return false;
        }
    }
    return near(l.left, 0.0) && near(l.width, ZoomCurve::restingWidth(p));
}

/**
 * <summary>Largest absolute difference between two layouts of equal count.</summary>
 * <param name="a">First layout.</param>
 * <param name="b">Second layout.</param>
 * <returns>The largest difference in any size, left edge, row left or row width.</returns>
 */
double maxDifference(const ZoomLayout &a, const ZoomLayout &b)
{
    double worst = std::max(std::fabs(a.left - b.left), std::fabs(a.width - b.width));
    for (size_t i = 0; i < a.icons.size(); ++i) {
        worst = std::max(worst, std::fabs(a.icons[i].size - b.icons[i].size));
        worst = std::max(worst, std::fabs(a.icons[i].left - b.icons[i].left));
    }
    return worst;
}

} // namespace

/**
 * <summary>Tests for ZoomCurve, one slot per rule of PLAN.md section 5.3.</summary>
 */
class TstZoomCurve : public QObject
{
    Q_OBJECT

private slots:
    void restingWidth_formula_data();
    void restingWidth_formula();
    void restingCentre_formula();
    void resting_noPointer_isRestingRow();
    void resting_engagementZero_isRestingRow();
    void resting_nonFinitePointer_isRestingRow_data();
    void resting_nonFinitePointer_isRestingRow();
    void size_centreUnderPointer_isMaxAtFullEngagement();
    void size_atSpreadOrBeyond_isBase();
    void size_halfwayAcrossSpread_handWorked();
    void size_halfEngagement_handWorked();
    void size_alwaysBetweenBaseAndMax_data();
    void size_alwaysBetweenBaseAndMax();
    void anchor_overIcon_data();
    void anchor_overIcon();
    void anchor_overGap_data();
    void anchor_overGap();
    void anchor_leftOfRow_keepsLeftEdge_data();
    void anchor_leftOfRow_keepsLeftEdge();
    void anchor_rightOfRow_keepsRightEdge_data();
    void anchor_rightOfRow_keepsRightEdge();
    void anchor_handWorkedPositions();
    void order_noOverlap_gapExact_extentMatches();
    void continuity_pointerSweep();
    void continuity_engagementSweep();
    void symmetry_mirroredPointer_mirrorsResult_data();
    void symmetry_mirroredPointer_mirrorsResult();
    void edge_countZero_isEmpty();
    void edge_countOne_rulesApply();
    void edge_maxBelowBase_noZoom();
    void edge_spreadZeroOrNegative_noZoom_data();
    void edge_spreadZeroOrNegative_noZoom();
    void edge_engagementClamped_data();
    void edge_engagementClamped();
    void edge_nonFinitePointer_treatedAsNoPointer();
    void fit_alreadyFits_unchanged();
    void fit_countZero_unchanged();
    void fit_tooWide_restingWidthEqualsAvailable();
    void fit_tooWide_keepsMaxToBaseRatio();
    void fit_floorOfSixteenPixels();
    void fit_countOne_baseEqualsAvailable();
};

/**
 * <summary>Rows for the resting width formula (section 5.3 Resting layout).</summary>
 */
void TstZoomCurve::restingWidth_formula_data()
{
    QTest::addColumn<int>("count");
    QTest::addColumn<double>("expected");

    QTest::newRow("zero icons is zero") << 0 << 0.0;
    QTest::newRow("one icon is base") << 1 << 48.0;
    QTest::newRow("two icons add one gap") << 2 << 104.0;
    QTest::newRow("five icons") << 5 << 272.0;
}

/**
 * <summary>Resting width is count * base + (count - 1) * gap, and zero for count 0.</summary>
 */
void TstZoomCurve::restingWidth_formula()
{
    QFETCH(int, count);
    QFETCH(double, expected);
    QVERIFY(near(ZoomCurve::restingWidth(makeParams(count, 48.0, 96.0, 8.0, 160.0)), expected));
}

/**
 * <summary>Resting centre is c(i) = i * (base + gap) + base / 2.</summary>
 */
void TstZoomCurve::restingCentre_formula()
{
    const ZoomParams p = reference();
    QVERIFY(near(ZoomCurve::restingCentre(p, 0), 24.0));
    QVERIFY(near(ZoomCurve::restingCentre(p, 1), 80.0));
    QVERIFY(near(ZoomCurve::restingCentre(p, 4), 248.0));
}

/**
 * <summary>With no pointer the output equals the resting layout exactly.</summary>
 */
void TstZoomCurve::resting_noPointer_isRestingRow()
{
    const ZoomParams p = reference();
    QVERIFY(isResting(ZoomCurve::layout(p, std::nullopt, 1.0), p));
}

/**
 * <summary>With engagement 0 the output equals the resting layout, wherever the pointer is.</summary>
 */
void TstZoomCurve::resting_engagementZero_isRestingRow()
{
    const ZoomParams p = reference();
    for (double pointer : {-40.0, 0.0, 24.0, 100.0, 272.0, 400.0}) {
        QVERIFY(isResting(ZoomCurve::layout(p, pointer, 0.0), p));
    }
}

/**
 * <summary>Non finite pointer values for the resting layout rule.</summary>
 */
void TstZoomCurve::resting_nonFinitePointer_isRestingRow_data()
{
    QTest::addColumn<double>("pointer");

    QTest::newRow("NaN") << std::numeric_limits<double>::quiet_NaN();
    QTest::newRow("positive infinity") << std::numeric_limits<double>::infinity();
    QTest::newRow("negative infinity") << -std::numeric_limits<double>::infinity();
}

/**
 * <summary>A pointer that is not a finite number is treated as no pointer, giving the resting row.</summary>
 */
void TstZoomCurve::resting_nonFinitePointer_isRestingRow()
{
    QFETCH(double, pointer);
    const ZoomParams p = reference();
    QVERIFY(isResting(ZoomCurve::layout(p, pointer, 1.0), p));
}

/**
 * <summary>An icon whose resting centre is under the pointer is at max when engagement is 1.</summary>
 */
void TstZoomCurve::size_centreUnderPointer_isMaxAtFullEngagement()
{
    const ZoomParams p = reference();
    for (int i = 0; i < p.count; ++i) {
        const ZoomLayout l = ZoomCurve::layout(p, ZoomCurve::restingCentre(p, i), 1.0);
        QVERIFY(near(l.icons[size_t(i)].size, 96.0));
    }
}

/**
 * <summary>An icon spread or further from the pointer is at base size.</summary>
 * <remarks>
 * Pointer 24 (centre of icon 0), spread 112. Icon 2 centre 136 is exactly 112
 * away, icons 3 and 4 are further. All three must be base.
 * </remarks>
 */
void TstZoomCurve::size_atSpreadOrBeyond_isBase()
{
    const ZoomLayout l = ZoomCurve::layout(reference(112.0), 24.0, 1.0);
    QVERIFY(near(l.icons[2].size, 48.0));
    QVERIFY(near(l.icons[3].size, 48.0));
    QVERIFY(near(l.icons[4].size, 48.0));
}

/**
 * <summary>The size formula at t = 0.5.</summary>
 * <remarks>
 * Pointer 24, spread 112. Icon 1 centre 80 gives d = 56, t = 0.5. f = cos
 * squared of (pi / 4) = 0.5. Size = 48 + 48 * 1 * 0.5 = 72.
 * </remarks>
 */
void TstZoomCurve::size_halfwayAcrossSpread_handWorked()
{
    const ZoomLayout l = ZoomCurve::layout(reference(112.0), 24.0, 1.0);
    QVERIFY(near(l.icons[0].size, 96.0));
    QVERIFY(near(l.icons[1].size, 72.0));
}

/**
 * <summary>Engagement scales the size increase linearly.</summary>
 * <remarks>
 * Pointer 24, spread 112, engagement 0.5. Icon 0: 48 + 48 * 0.5 * 1 = 72.
 * Icon 1 (t = 0.5, f = 0.5): 48 + 48 * 0.5 * 0.5 = 60.
 * </remarks>
 */
void TstZoomCurve::size_halfEngagement_handWorked()
{
    const ZoomLayout l = ZoomCurve::layout(reference(112.0), 24.0, 0.5);
    QVERIFY(near(l.icons[0].size, 72.0));
    QVERIFY(near(l.icons[1].size, 60.0));
    QVERIFY(near(l.icons[2].size, 48.0));
}

/**
 * <summary>Row descriptions for the size range sweep.</summary>
 */
void TstZoomCurve::size_alwaysBetweenBaseAndMax_data()
{
    QTest::addColumn<int>("count");
    QTest::addColumn<double>("spread");
    QTest::addColumn<double>("engagement");

    QTest::newRow("five icons, tight spread, full") << 5 << 60.0 << 1.0;
    QTest::newRow("five icons, wide spread, full") << 5 << 400.0 << 1.0;
    QTest::newRow("five icons, half engagement") << 5 << 112.0 << 0.5;
    QTest::newRow("one icon") << 1 << 112.0 << 1.0;
    QTest::newRow("twenty icons") << 20 << 160.0 << 0.8;
}

/**
 * <summary>Every size is from base to max inclusive, over a sweep of pointer positions.</summary>
 */
void TstZoomCurve::size_alwaysBetweenBaseAndMax()
{
    QFETCH(int, count);
    QFETCH(double, spread);
    QFETCH(double, engagement);
    const ZoomParams p = makeParams(count, 48.0, 96.0, 8.0, spread);
    const double w = ZoomCurve::restingWidth(p);
    for (double x = -150.0; x <= w + 150.0; x += 0.7) {
        const ZoomLayout l = ZoomCurve::layout(p, x, engagement);
        for (const IconPlacement &icon : l.icons) {
            QVERIFY2(icon.size >= 48.0 - kTolerance && icon.size <= 96.0 + kTolerance,
                     qPrintable(QString("size %1 at pointer %2").arg(icon.size).arg(x)));
        }
    }
}

/**
 * <summary>Rows (icon index, fraction across) for the over icon anchor rule.</summary>
 */
void TstZoomCurve::anchor_overIcon_data()
{
    QTest::addColumn<int>("index");
    QTest::addColumn<double>("fraction");

    for (int k : {0, 1, 2, 4}) {
        for (double u : {0.0, 0.25, 0.5, 0.9, 1.0}) {
            QTest::newRow(qPrintable(QString("icon %1 at %2").arg(k).arg(u))) << k << u;
        }
    }
}

/**
 * <summary>A pointer a fraction u across icon k at rest is a fraction u across icon k when zoomed.</summary>
 * <remarks>
 * Resting pointer = k * (base + gap) + u * base. Zoomed requirement:
 * left(k) + u * size(k) = pointer.
 * </remarks>
 */
void TstZoomCurve::anchor_overIcon()
{
    QFETCH(int, index);
    QFETCH(double, fraction);
    const ZoomParams p = reference();
    const double pointer = index * (p.base + p.gap) + fraction * p.base;
    const ZoomLayout l = ZoomCurve::layout(p, pointer, 1.0);
    const IconPlacement &icon = l.icons[size_t(index)];
    QVERIFY2(near(icon.left + fraction * icon.size, pointer),
             qPrintable(QString("got %1, wanted %2").arg(icon.left + fraction * icon.size).arg(pointer)));
}

/**
 * <summary>Rows (gap after icon k, fraction across the gap).</summary>
 */
void TstZoomCurve::anchor_overGap_data()
{
    QTest::addColumn<int>("index");
    QTest::addColumn<double>("fraction");

    for (int k : {0, 1, 2, 3}) {
        for (double u : {0.25, 0.5, 0.75}) {
            QTest::newRow(qPrintable(QString("gap after icon %1 at %2").arg(k).arg(u))) << k << u;
        }
    }
}

/**
 * <summary>A pointer a fraction u across the gap after icon k stays that fraction across that gap.</summary>
 * <remarks>
 * Resting pointer = k * (base + gap) + base + u * gap. Zoomed requirement:
 * left(k) + size(k) + u * gap = pointer, with gaps never zoomed.
 * </remarks>
 */
void TstZoomCurve::anchor_overGap()
{
    QFETCH(int, index);
    QFETCH(double, fraction);
    const ZoomParams p = reference();
    const double pointer = index * (p.base + p.gap) + p.base + fraction * p.gap;
    const ZoomLayout l = ZoomCurve::layout(p, pointer, 1.0);
    const IconPlacement &icon = l.icons[size_t(index)];
    QVERIFY(near(icon.left + icon.size + fraction * p.gap, pointer));
}

/**
 * <summary>Distances left of the row.</summary>
 */
void TstZoomCurve::anchor_leftOfRow_keepsLeftEdge_data()
{
    QTest::addColumn<double>("pointer");

    QTest::newRow("1 left") << -1.0;
    QTest::newRow("30 left") << -30.0;
    QTest::newRow("500 left") << -500.0;
}

/**
 * <summary>A pointer left of the row by D stays left of the zoomed row by D.</summary>
 * <remarks>
 * Pointer at -D means the zoomed row's left edge is at pointer + D = 0. The
 * first icon's left edge is the row's left edge.
 * </remarks>
 */
void TstZoomCurve::anchor_leftOfRow_keepsLeftEdge()
{
    QFETCH(double, pointer);
    const ZoomLayout l = ZoomCurve::layout(reference(), pointer, 1.0);
    QVERIFY(near(l.left, 0.0));
    QVERIFY(near(l.icons.front().left, 0.0));
}

/**
 * <summary>Distances right of the row (resting width is 272).</summary>
 */
void TstZoomCurve::anchor_rightOfRow_keepsRightEdge_data()
{
    QTest::addColumn<double>("pointer");

    QTest::newRow("1 right") << 273.0;
    QTest::newRow("30 right") << 302.0;
    QTest::newRow("500 right") << 772.0;
}

/**
 * <summary>A pointer right of the row by D stays right of the zoomed row by D.</summary>
 * <remarks>
 * The zoomed row's right edge is at pointer - D, which is the resting width
 * 272. So left + width = 272.
 * </remarks>
 */
void TstZoomCurve::anchor_rightOfRow_keepsRightEdge()
{
    QFETCH(double, pointer);
    const ZoomParams p = reference();
    const ZoomLayout l = ZoomCurve::layout(p, pointer, 1.0);
    QVERIFY(near(l.left + l.width, 272.0));
    const IconPlacement &last = l.icons.back();
    QVERIFY(near(last.left + last.size, 272.0));
}

/**
 * <summary>Absolute positions worked by hand, covering the anchor rule and the outputs.</summary>
 * <remarks>
 * Reference row, spread 112, pointer 24 (half way across icon 0, u = 0.5).
 * Engagement 1: sizes 96, 72, 48, 48, 48. Anchor: left0 + 0.5 * 96 = 24 so
 * left0 = -24. Then left1 = -24 + 96 + 8 = 80, left2 = 80 + 72 + 8 = 160,
 * left3 = 160 + 48 + 8 = 216, left4 = 272. Width = 96 + 72 + 144 + 32 = 344.
 * Engagement 0.5: sizes 72, 60, 48, 48, 48. left0 = 24 - 36 = -12,
 * left1 = -12 + 72 + 8 = 68, left2 = 68 + 60 + 8 = 136, left3 = 192,
 * left4 = 248. Width = 72 + 60 + 144 + 32 = 308.
 * </remarks>
 */
void TstZoomCurve::anchor_handWorkedPositions()
{
    const ZoomParams p = reference(112.0);

    const ZoomLayout full = ZoomCurve::layout(p, 24.0, 1.0);
    const double fullLeft[] = {-24.0, 80.0, 160.0, 216.0, 272.0};
    for (int i = 0; i < 5; ++i) {
        QVERIFY2(near(full.icons[size_t(i)].left, fullLeft[i]), qPrintable(QString("full icon %1").arg(i)));
    }
    QVERIFY(near(full.left, -24.0));
    QVERIFY(near(full.width, 344.0));

    const ZoomLayout half = ZoomCurve::layout(p, 24.0, 0.5);
    const double halfLeft[] = {-12.0, 68.0, 136.0, 192.0, 248.0};
    for (int i = 0; i < 5; ++i) {
        QVERIFY2(near(half.icons[size_t(i)].left, halfLeft[i]), qPrintable(QString("half icon %1").arg(i)));
    }
    QVERIFY(near(half.left, -12.0));
    QVERIFY(near(half.width, 308.0));
}

/**
 * <summary>Icons are in order, never overlap, are exactly gap apart, and the row extent matches.</summary>
 * <remarks>
 * Checked over a sweep of pointers: each icon's left edge equals the previous
 * icon's right edge plus gap, the row left equals the first icon's left, and
 * the row width equals the sum of sizes plus the gaps.
 * </remarks>
 */
void TstZoomCurve::order_noOverlap_gapExact_extentMatches()
{
    const ZoomParams p = reference();
    for (double x = -100.0; x <= 372.0; x += 1.3) {
        const ZoomLayout l = ZoomCurve::layout(p, x, 1.0);
        QCOMPARE(int(l.icons.size()), 5);
        QVERIFY(near(l.left, l.icons[0].left));
        double sum = 0.0;
        for (size_t i = 0; i < l.icons.size(); ++i) {
            sum += l.icons[i].size;
            if (i > 0) {
                const double previousRight = l.icons[i - 1].left + l.icons[i - 1].size;
                QVERIFY2(near(l.icons[i].left - previousRight, p.gap),
                         qPrintable(QString("gap wrong at pointer %1 icon %2").arg(x).arg(i)));
                QVERIFY(l.icons[i].left > previousRight);
            }
        }
        sum += 4 * p.gap;
        QVERIFY(near(l.width, sum));
    }
}

/**
 * <summary>Sizes and positions are continuous in the pointer, across icons, gaps and both row ends.</summary>
 * <remarks>
 * Step 0.1 pixel over a range reaching 100 pixels beyond each end. The size
 * slope is at most 48 * (pi / 2) / 112, about 0.67 per pixel, so any one
 * step changes a size by under 0.07 and a position by well under 1.
 * </remarks>
 */
void TstZoomCurve::continuity_pointerSweep()
{
    const ZoomParams p = reference();
    ZoomLayout previous = ZoomCurve::layout(p, -100.0, 1.0);
    for (int step = 1; step <= 4720; ++step) {
        const double x = -100.0 + step * 0.1;
        const ZoomLayout current = ZoomCurve::layout(p, x, 1.0);
        QVERIFY2(maxDifference(previous, current) < 1.0,
                 qPrintable(QString("jump at pointer %1").arg(x)));
        previous = current;
    }
}

/**
 * <summary>Sizes and positions are continuous in engagement.</summary>
 * <remarks>
 * Step 0.001 of engagement. A size can change by at most 48 * 0.001, so a
 * jump above 1 pixel anywhere is a discontinuity. Tried at several pointers,
 * including beyond both ends.
 * </remarks>
 */
void TstZoomCurve::continuity_engagementSweep()
{
    const ZoomParams p = reference();
    for (double pointer : {-60.0, 24.0, 108.0, 150.0, 300.0}) {
        ZoomLayout previous = ZoomCurve::layout(p, pointer, 0.0);
        for (int step = 1; step <= 1000; ++step) {
            const ZoomLayout current = ZoomCurve::layout(p, pointer, step * 0.001);
            QVERIFY2(maxDifference(previous, current) < 1.0,
                     qPrintable(QString("jump at engagement %1, pointer %2").arg(step * 0.001).arg(pointer)));
            previous = current;
        }
    }
}

/**
 * <summary>Pointers for the mirror symmetry rule, including beyond both ends.</summary>
 */
void TstZoomCurve::symmetry_mirroredPointer_mirrorsResult_data()
{
    QTest::addColumn<double>("pointer");

    for (double x : {-50.0, 0.0, 10.0, 24.0, 60.0, 108.0, 136.0, 200.0, 272.0, 330.0}) {
        QTest::newRow(qPrintable(QString("pointer %1").arg(x))) << x;
    }
}

/**
 * <summary>Mirroring the pointer about the row's centre mirrors the result.</summary>
 * <remarks>
 * The resting row's centre is W / 2 = 136. Pointer x mirrors to 272 - x.
 * Icon i then matches icon (n - 1 - i) with the same size and a left edge of
 * 272 - (left + size) of the original.
 * </remarks>
 */
void TstZoomCurve::symmetry_mirroredPointer_mirrorsResult()
{
    QFETCH(double, pointer);
    const ZoomParams p = reference();
    const double w = 272.0;
    const ZoomLayout a = ZoomCurve::layout(p, pointer, 1.0);
    const ZoomLayout b = ZoomCurve::layout(p, w - pointer, 1.0);
    for (size_t i = 0; i < 5; ++i) {
        const IconPlacement &mine = a.icons[i];
        const IconPlacement &theirs = b.icons[4 - i];
        QVERIFY(near(mine.size, theirs.size));
        QVERIFY(near(theirs.left, w - (mine.left + mine.size)));
    }
    QVERIFY(near(b.left, w - (a.left + a.width)));
    QVERIFY(near(a.width, b.width));
}

/**
 * <summary>Count 0 gives empty output and width 0, without error.</summary>
 */
void TstZoomCurve::edge_countZero_isEmpty()
{
    const ZoomParams p = makeParams(0, 48.0, 96.0, 8.0, 160.0);
    const ZoomLayout withPointer = ZoomCurve::layout(p, 10.0, 1.0);
    QVERIFY(withPointer.icons.empty());
    QVERIFY(near(withPointer.width, 0.0));
    const ZoomLayout withoutPointer = ZoomCurve::layout(p, std::nullopt, 1.0);
    QVERIFY(withoutPointer.icons.empty());
    QVERIFY(near(withoutPointer.width, 0.0));
}

/**
 * <summary>Count 1 applies the same rules.</summary>
 * <remarks>
 * Base 48, max 96, spread 160. Pointer at the centre (24): size 96 and, by the
 * anchor rule with u = 0.5, left = 24 - 48 = -24, width 96. Pointer 12 (u =
 * 0.25): d = 12, t = 0.075, f = cos squared (0.1178) which is about 0.9862,
 * so the test only checks the anchor, not the size.
 * </remarks>
 */
void TstZoomCurve::edge_countOne_rulesApply()
{
    const ZoomParams p = makeParams(1, 48.0, 96.0, 8.0, 160.0);
    const ZoomLayout centre = ZoomCurve::layout(p, 24.0, 1.0);
    QCOMPARE(int(centre.icons.size()), 1);
    QVERIFY(near(centre.icons[0].size, 96.0));
    QVERIFY(near(centre.icons[0].left, -24.0));
    QVERIFY(near(centre.width, 96.0));

    const ZoomLayout quarter = ZoomCurve::layout(p, 12.0, 1.0);
    QVERIFY(near(quarter.icons[0].left + 0.25 * quarter.icons[0].size, 12.0));
    QVERIFY(near(quarter.width, quarter.icons[0].size));

    QVERIFY(isResting(ZoomCurve::layout(p, std::nullopt, 1.0), p));
}

/**
 * <summary>A max below base is treated as max equal to base, so no zoom.</summary>
 */
void TstZoomCurve::edge_maxBelowBase_noZoom()
{
    const ZoomParams p = makeParams(5, 48.0, 20.0, 8.0, 112.0);
    for (double pointer : {-30.0, 24.0, 100.0, 136.0, 300.0}) {
        QVERIFY(isResting(ZoomCurve::layout(p, pointer, 1.0), p));
    }
}

/**
 * <summary>Spread values that mean no zoom.</summary>
 */
void TstZoomCurve::edge_spreadZeroOrNegative_noZoom_data()
{
    QTest::addColumn<double>("spread");

    QTest::newRow("zero") << 0.0;
    QTest::newRow("negative") << -50.0;
}

/**
 * <summary>A spread of zero or less means no zoom.</summary>
 */
void TstZoomCurve::edge_spreadZeroOrNegative_noZoom()
{
    QFETCH(double, spread);
    const ZoomParams p = makeParams(5, 48.0, 96.0, 8.0, spread);
    for (double pointer : {-30.0, 24.0, 100.0, 136.0, 300.0}) {
        QVERIFY(isResting(ZoomCurve::layout(p, pointer, 1.0), p));
    }
}

/**
 * <summary>Engagement values outside 0 to 1 and the value they clamp to.</summary>
 */
void TstZoomCurve::edge_engagementClamped_data()
{
    QTest::addColumn<double>("given");
    QTest::addColumn<double>("clamped");

    QTest::newRow("minus one") << -1.0 << 0.0;
    QTest::newRow("slightly negative") << -0.001 << 0.0;
    QTest::newRow("two") << 2.0 << 1.0;
    QTest::newRow("just above one") << 1.001 << 1.0;
}

/**
 * <summary>Engagement outside 0 to 1 is clamped, giving the same layout as the nearest bound.</summary>
 */
void TstZoomCurve::edge_engagementClamped()
{
    QFETCH(double, given);
    QFETCH(double, clamped);
    const ZoomParams p = reference();
    const ZoomLayout a = ZoomCurve::layout(p, 90.0, given);
    const ZoomLayout b = ZoomCurve::layout(p, 90.0, clamped);
    QVERIFY(maxDifference(a, b) <= kTolerance);
}

/**
 * <summary>A non finite pointer behaves as no pointer, matching the empty optional exactly.</summary>
 */
void TstZoomCurve::edge_nonFinitePointer_treatedAsNoPointer()
{
    const ZoomParams p = reference();
    const ZoomLayout none = ZoomCurve::layout(p, std::nullopt, 1.0);
    const ZoomLayout nan = ZoomCurve::layout(p, std::numeric_limits<double>::quiet_NaN(), 1.0);
    const ZoomLayout inf = ZoomCurve::layout(p, std::numeric_limits<double>::infinity(), 1.0);
    QVERIFY(maxDifference(none, nan) <= kTolerance);
    QVERIFY(maxDifference(none, inf) <= kTolerance);
}

/**
 * <summary>Fitting: a row that already fits is unchanged.</summary>
 * <remarks>The reference row is 272 wide, so 272 (exactly) and 400 both fit.</remarks>
 */
void TstZoomCurve::fit_alreadyFits_unchanged()
{
    const ZoomParams p = reference(160.0);
    for (double available : {272.0, 400.0}) {
        const ZoomParams q = ZoomCurve::fitToWidth(p, available);
        QVERIFY(near(q.base, p.base));
        QVERIFY(near(q.max, p.max));
        QCOMPARE(q.count, p.count);
    }
}

/**
 * <summary>Fitting: count 0 leaves everything unchanged, even with no space.</summary>
 */
void TstZoomCurve::fit_countZero_unchanged()
{
    const ZoomParams p = makeParams(0, 48.0, 96.0, 8.0, 160.0);
    for (double available : {0.0, 10.0, 1000.0}) {
        const ZoomParams q = ZoomCurve::fitToWidth(p, available);
        QVERIFY(near(q.base, 48.0));
        QVERIFY(near(q.max, 96.0));
        QCOMPARE(q.count, 0);
    }
}

/**
 * <summary>Fitting: a too wide row is shrunk until its resting width equals the space available.</summary>
 * <remarks>
 * Five icons, gap 8, available 200: 5 * base + 32 = 200 gives base 33.6.
 * </remarks>
 */
void TstZoomCurve::fit_tooWide_restingWidthEqualsAvailable()
{
    const ZoomParams q = ZoomCurve::fitToWidth(reference(160.0), 200.0);
    QVERIFY(near(q.base, 33.6));
    QVERIFY(near(ZoomCurve::restingWidth(q), 200.0));
}

/**
 * <summary>Fitting: max keeps its ratio to base.</summary>
 * <remarks>
 * Ratio 2 gives max 67.2 at base 33.6. Ratio 1.5 (base 48, max 72) gives 50.4.
 * </remarks>
 */
void TstZoomCurve::fit_tooWide_keepsMaxToBaseRatio()
{
    const ZoomParams a = ZoomCurve::fitToWidth(reference(160.0), 200.0);
    QVERIFY(near(a.max, 67.2));

    const ZoomParams b = ZoomCurve::fitToWidth(makeParams(5, 48.0, 72.0, 8.0, 160.0), 200.0);
    QVERIFY(near(b.base, 33.6));
    QVERIFY(near(b.max, 50.4));
}

/**
 * <summary>Fitting: base is never less than 16 pixels, and max keeps its ratio to that floor.</summary>
 * <remarks>
 * Available 50 would need base (50 - 32) / 5 = 3.6, so the floor 16 applies
 * and max is 16 * 2 = 32.
 * </remarks>
 */
void TstZoomCurve::fit_floorOfSixteenPixels()
{
    const ZoomParams q = ZoomCurve::fitToWidth(reference(160.0), 50.0);
    QVERIFY(near(q.base, 16.0));
    QVERIFY(near(q.max, 32.0));
}

/**
 * <summary>Fitting: with one icon there are no gaps, so base equals the space available.</summary>
 */
void TstZoomCurve::fit_countOne_baseEqualsAvailable()
{
    const ZoomParams p = makeParams(1, 48.0, 96.0, 8.0, 160.0);
    const ZoomParams q = ZoomCurve::fitToWidth(p, 30.0);
    QVERIFY(near(q.base, 30.0));
    QVERIFY(near(q.max, 60.0));
}

QTEST_APPLESS_MAIN(TstZoomCurve)

#include "tst_zoomcurve.moc"
