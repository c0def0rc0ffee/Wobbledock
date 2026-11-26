/**
 * <summary>Unit tests for the fade that brings every swing to rest, src/SwingController.h.</summary>
 * <remarks>
 * The motion itself is tested in tst_swing.cpp. What is tested here is the
 * one promise the controller adds for accessibility (PLAN.md section 12.11,
 * "A swing always ends"): however gently a swing is set to settle, it is
 * drawn at full strength for four seconds after its last push, eased to
 * nothing by six, and then stopped, so the icon stops asking for frames.
 * Written by the author of the code under test, so a weaker check than the tests written from
 * the plan. Time is fed in 16 ms steps, as a 60 frames a second screen
 * would.
 * </remarks>
 */
#include <QtTest>

#include "SwingController.h"

#include <QSignalSpy>

#include <cmath>

/** <summary>Tests for SwingController.</summary> */
class TstSwingController : public QObject
{
    Q_OBJECT

    /**
     * <summary>Sets the gentlest, slowest, widest swing the settings allow.</summary>
     * <param name="c">The controller to shape. Must be at rest.</param>
     */
    static void makeSlowest(SwingController &c)
    {
        c.setProperty("periodMs", 2000.0);
        c.setProperty("damping", 0.02);
        c.setProperty("kickDegrees", 30.0);
        c.setProperty("maxDegrees", 45.0);
    }

    /**
     * <summary>Advances a controller in 16 ms steps.</summary>
     * <param name="c">The controller.</param>
     * <param name="ms">Total time to pass, in milliseconds.</param>
     * <returns>The largest drawn lean seen on the way, in degrees.</returns>
     */
    static double run(SwingController &c, double ms)
    {
        double largest = 0.0;
        for (double t = 0.0; t < ms; t += 16.0) {
            c.advance(16.0);
            largest = std::max(largest, std::abs(c.angle()));
        }
        return largest;
    }

private Q_SLOTS:
    /** <summary>A new controller is still and draws no lean.</summary> */
    void startsAtRest()
    {
        SwingController c;
        QVERIFY(c.atRest());
        QCOMPARE(c.angle(), 0.0);
    }

    /** <summary>At the default numbers a single push has settled by itself before the fade begins at four seconds.</summary> */
    void defaults_settleBeforeTheFade()
    {
        SwingController c;
        c.kick(1.0);
        QVERIFY(!c.atRest());
        run(c, 3900.0);
        QVERIFY(c.atRest());
        QCOMPARE(c.angle(), 0.0);
    }

    /** <summary>The slowest swing the settings allow is still moving, at full strength, just before four seconds.</summary> */
    void slowest_stillSwingingBeforeTheFade()
    {
        SwingController c;
        makeSlowest(c);
        c.kick(1.0);
        const double largest = run(c, 3900.0);
        QVERIFY(!c.atRest());
        QVERIFY(largest > 20.0);
    }

    /** <summary>Between four and six seconds the drawn lean shrinks, and at six the swing is stopped and at rest.</summary> */
    void slowest_fadesOutBySixSeconds()
    {
        SwingController c;
        makeSlowest(c);
        c.kick(1.0);
        run(c, 4000.0);
        QVERIFY(!c.atRest());
        const double early = run(c, 500.0);
        const double late = [&c] {
            run(c, 1000.0);
            return run(c, 300.0);
        }();
        QVERIFY(late < early);
        QVERIFY(late < 5.0);
        run(c, 400.0);
        QVERIFY(c.atRest());
        QCOMPARE(c.angle(), 0.0);
        // And it stays stopped: nothing restarts it but a push.
        run(c, 5000.0);
        QVERIFY(c.atRest());
    }

    /** <summary>A fresh push during the fade earns a fresh six seconds at full strength.</summary> */
    void pushDuringFade_restartsTheClock()
    {
        SwingController c;
        makeSlowest(c);
        c.kick(1.0);
        run(c, 5500.0);
        QVERIFY(!c.atRest());
        c.kick(1.0);
        const double largest = run(c, 3900.0);
        QVERIFY(!c.atRest());
        QVERIFY(largest > 20.0);
        run(c, 2200.0);
        QVERIFY(c.atRest());
    }

    /** <summary>Coming to rest is announced exactly once, and so is starting to move.</summary> */
    void restIsAnnouncedOnce()
    {
        SwingController c;
        makeSlowest(c);
        QSignalSpy rest(&c, &SwingController::atRestChanged);
        c.kick(1.0);
        QCOMPARE(rest.count(), 1);
        run(c, 6200.0);
        QVERIFY(c.atRest());
        QCOMPARE(rest.count(), 2);
    }

    /** <summary>New numbers given in mid swing are taken up only once the icon is still.</summary> */
    void numbersChangedMidSwing_waitForRest()
    {
        SwingController c;
        c.kick(1.0);
        run(c, 100.0);
        const double before = c.angle();
        c.setProperty("kickDegrees", 0.0);
        // The swing in the air is undisturbed by the change.
        QCOMPARE(c.angle(), before);
        run(c, 6200.0);
        QVERIFY(c.atRest());
        // Now the new number applies: a push of nothing moves nothing.
        c.kick(1.0);
        QVERIFY(c.atRest());
    }

    /** <summary>One advance never takes more than the longest step, so a long pause in drawing is not one great leap.</summary> */
    void longPause_isCapped()
    {
        SwingController a;
        SwingController b;
        a.kick(1.0);
        b.kick(1.0);
        a.advance(10000.0);
        b.advance(50.0);
        QCOMPARE(a.angle(), b.angle());
    }
};

QTEST_APPLESS_MAIN(TstSwingController)
#include "tst_swingcontroller.moc"
