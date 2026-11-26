/**
 * <summary>
 * Tests for the five points of PLAN.md section 5.3 that were settled after
 * tst_zoomcurve.cpp was written.
 * </summary>
 * <remarks>
 * Kept in a file of its own so the first test file stays exactly as it was
 * written from the specification, without sight of the code. These cases
 * were added by the author of the code, so they are a weaker check than those:
 * they confirm the code does what the added sentences say, nothing more.
 * </remarks>
 */
#include <QtTest>

#include "ZoomCurve.h"

using Wobbledock::ZoomCurve;
using Wobbledock::ZoomParams;

/** <summary>Tests for the later additions to section 5.3.</summary> */
class TstZoomCurveSettled : public QObject
{
    Q_OBJECT

    /** <summary>The reference row used throughout: five icons of 48 zooming to 96, 8 apart.</summary> */
    static ZoomParams row()
    {
        ZoomParams p;
        p.count = 5;
        p.base = 48;
        p.max = 96;
        p.gap = 8;
        p.spread = 112;
        return p;
    }

private Q_SLOTS:
    /** <summary>A count of zero or less gives an empty layout with left edge 0 and width 0.</summary> */
    void emptyRow_leftAndWidthAreZero()
    {
        for (int count : {0, -3}) {
            ZoomParams p = row();
            p.count = count;
            const auto layout = ZoomCurve::layout(p, 24.0, 1.0);
            QVERIFY(layout.icons.empty());
            QCOMPARE(layout.left, 0.0);
            QCOMPARE(layout.width, 0.0);
        }
    }

    /** <summary>Fitting changes base and max only; count, gap and spread come back as given.</summary> */
    void fit_leavesCountGapAndSpreadAlone()
    {
        const ZoomParams fitted = ZoomCurve::fitToWidth(row(), 200.0);
        QCOMPARE(fitted.count, 5);
        QCOMPARE(fitted.gap, 8.0);
        QCOMPARE(fitted.spread, 112.0);
        QVERIFY(fitted.base < 48.0);
    }

    /** <summary>A row exactly as wide as the space fits and is returned unchanged in every field.</summary> */
    void fit_exactWidthIsUnchanged()
    {
        const ZoomParams p = row();
        const ZoomParams fitted = ZoomCurve::fitToWidth(p, ZoomCurve::restingWidth(p));
        QCOMPARE(fitted.base, p.base);
        QCOMPARE(fitted.max, p.max);
    }

    /** <summary>The 16 pixel floor applies when the space is zero or negative, and max keeps its ratio there.</summary> */
    void fit_floorWhenSpaceIsZeroOrNegative()
    {
        for (double available : {0.0, -100.0}) {
            const ZoomParams fitted = ZoomCurve::fitToWidth(row(), available);
            QCOMPARE(fitted.base, ZoomCurve::minimumBase);
            QCOMPARE(fitted.max, 2.0 * ZoomCurve::minimumBase);
        }
    }

    /** <summary>When max is below base, fitting returns max equal to the new base.</summary> */
    void fit_maxBelowBaseBecomesNewBase()
    {
        ZoomParams p = row();
        p.max = 20;
        const ZoomParams fitted = ZoomCurve::fitToWidth(p, 200.0);
        QVERIFY(qAbs(fitted.base - 33.6) < 0.01);
        QCOMPARE(fitted.max, fitted.base);
    }

    /**
     * <summary>The fall off curve is pinned a quarter of the way out, where a straight line and other smooth curves give a different size.</summary>
     * <remarks>
     * Worked by hand from section 5.3: with spread 224 and the pointer on
     * icon 0's centre, icon 1 is 56 away, so t is 0.25 and f is the cosine
     * of pi over 8, squared, which is 0.8535534. Size is 48 + 48 * f. The
     * first test file pins t of 0, 0.5 and 1 only, where a straight line
     * agrees with the real curve; the test audit showed that gap.
     * </remarks>
     */
    void fallOff_quarterWayPinsTheCurve()
    {
        ZoomParams p = row();
        p.spread = 224;
        const auto layout = ZoomCurve::layout(p, 24.0, 1.0);
        QVERIFY(qAbs(layout.icons[1].size - 88.9705627) < 1.0e-6);
        // Icon 2 is 112 away, t is 0.5, f is 0.5.
        QVERIFY(qAbs(layout.icons[2].size - 72.0) < 1.0e-6);
        // Icon 3 is 168 away, t is 0.75, f is 0.1464466.
        QVERIFY(qAbs(layout.icons[3].size - 55.0294373) < 1.0e-6);
    }

    /** <summary>Fitting never makes an icon bigger: a base already under the 16 pixel floor is left as it is.</summary> */
    void fit_neverGrowsASmallBase()
    {
        ZoomParams p = row();
        p.base = 10;
        p.max = 20;
        const ZoomParams fitted = ZoomCurve::fitToWidth(p, 20.0);
        QCOMPARE(fitted.base, 10.0);
        QCOMPARE(fitted.max, 20.0);
    }

    /** <summary>An empty row is returned untouched even when the space is negative.</summary> */
    void fit_emptyRowUnchangedWhateverTheSpace()
    {
        for (int count : {0, -2}) {
            ZoomParams p = row();
            p.count = count;
            const ZoomParams fitted = ZoomCurve::fitToWidth(p, -50.0);
            QCOMPARE(fitted.base, 48.0);
            QCOMPARE(fitted.max, 96.0);
            QCOMPARE(fitted.count, count);
        }
    }
};

QTEST_APPLESS_MAIN(TstZoomCurveSettled)
#include "tst_zoomcurve_settled.moc"
