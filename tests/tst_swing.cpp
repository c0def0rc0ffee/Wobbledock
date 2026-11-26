/**
 * <summary>Tests for Wobbledock::Swing, written from PLAN.md section 12.3 alone.</summary>
 * <remarks>
 * Every expected value is worked out in the test from the formulas in that
 * section, using std maths, and never taken from the class under test. Peaks
 * and zero crossings are reached by advancing to the exact time the section
 * gives (acos(d) / wd, pi / wd, and half of 2 * pi / wd between peaks), never
 * by sampling and searching.
 *
 * Tolerance: "to within rounding" means a relative error of 1e-9. It is
 * measured against the larger of the expected size and a stated scale for the
 * quantity (the kick in degrees for an angle, the kick times w for a speed),
 * so that a value which should be zero is judged against the size of the
 * motion and not against zero itself. 1e-9 is about six orders of magnitude
 * above the rounding of a few hundred exp, sin and cos calls, and about six
 * below any plausible mistake in a formula. Where the section says "exactly"
 * and the arithmetic is a single product, 1e-12 is used for the product and
 * zero is compared with ==.
 *
 * "Freely" means neither the Limit rule nor the Rest rule acts. Every test
 * that relies on it uses a maxDegrees far above anything reached and angles
 * well clear of 0.05 degrees at the moments where Rest is checked.
 * </remarks>
 */
#include <QtTest>

#include "Swing.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <string>

using Wobbledock::Swing;
using Wobbledock::SwingParams;

namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr double kRel = 1e-9;
constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
constexpr double kInf = std::numeric_limits<double>::infinity();

/**
 * <summary>Angle and speed as the section's two state numbers.</summary>
 */
struct State {
    double a;
    double v;
};

/**
 * <summary>w = 2 * pi / periodMs, from the section's derived numbers.</summary>
 * <param name="p">The parameters.</param>
 * <returns>w in radians per millisecond.</returns>
 */
double wOf(const SwingParams &p) { return 2.0 * kPi / p.periodMs; }

/**
 * <summary>wd = w * sqrt(1 - damping * damping), from the section's derived numbers.</summary>
 * <param name="p">The parameters.</param>
 * <returns>wd in radians per millisecond.</returns>
 */
double wdOf(const SwingParams &p) { return wOf(p) * std::sqrt(1.0 - p.damping * p.damping); }

/**
 * <summary>The closed form of advance(), without the Limit and Rest rules.</summary>
 * <param name="p">The parameters.</param>
 * <param name="s">Angle and speed before.</param>
 * <param name="dt">Milliseconds to move on by, above zero.</param>
 * <returns>Angle and speed after, exactly as the formulas in the section give them.</returns>
 */
State closedForm(const SwingParams &p, State s, double dt)
{
    const double w = wOf(p);
    const double wd = wdOf(p);
    const double A = s.a;
    const double B = (s.v + p.damping * w * s.a) / wd;
    const double e = std::exp(-p.damping * w * dt);
    const double c = std::cos(wd * dt);
    const double sn = std::sin(wd * dt);
    return State{e * (A * c + B * sn),
                 e * ((B * wd - p.damping * w * A) * c - (A * wd + p.damping * w * B) * sn)};
}

/**
 * <summary>Says whether two numbers agree to within rounding, as defined in the file header.</summary>
 * <param name="actual">What the swing reported.</param>
 * <param name="expected">What the formulas give.</param>
 * <param name="scale">A size that the quantity is judged against when the expected value is near zero.</param>
 * <returns>True when the difference is at most 1e-9 of the larger of |expected| and scale.</returns>
 */
bool near(double actual, double expected, double scale)
{
    return std::fabs(actual - expected) <= kRel * std::max(std::fabs(expected), scale);
}

} // namespace

/** <summary>Checks an angle against a worked value, with a message that shows both.</summary> */
#define NEAR(actual, expected, scale)                                                                              \
    QVERIFY2(near((actual), (expected), (scale)),                                                                  \
             qPrintable(QStringLiteral("got %1, expected %2").arg((actual), 0, 'g', 17).arg((expected), 0, 'g', 17)))

/** <summary>Tests for Wobbledock::Swing: construction, kick, advance, the two rules and the closed form.</summary> */
class TstSwing : public QObject
{
    Q_OBJECT

private Q_SLOTS:

    /** <summary>State: a new swing is upright, still and at rest.</summary> */
    void newSwingIsUprightStillAndAtRest()
    {
        Swing s(SwingParams{1000.0, 0.1, 14.0, 100.0});
        QVERIFY(s.angle() == 0.0);
        QVERIFY(s.speed() == 0.0);
        QVERIFY(s.atRest());
    }

    /** <summary>kick: data for the size and sign of the push.</summary> */
    void kickChangesSpeedByKickTimesW_data()
    {
        QTest::addColumn<double>("direction");
        QTest::addColumn<double>("sign");
        QTest::newRow("one") << 1.0 << 1.0;
        QTest::newRow("small positive") << 0.001 << 1.0;
        QTest::newRow("large positive") << 1000.0 << 1.0;
        QTest::newRow("minus one") << -1.0 << -1.0;
        QTest::newRow("small negative") << -0.001 << -1.0;
        QTest::newRow("large negative") << -1000.0 << -1.0;
    }

    /** <summary>kick: adds or subtracts kickDegrees * w to the speed, leaves the angle alone, and only the sign of the direction matters. Done from rest and from a moving, leaning swing.</summary> */
    void kickChangesSpeedByKickTimesW()
    {
        QFETCH(double, direction);
        QFETCH(double, sign);
        const SwingParams p{1000.0, 0.1, 14.0, 1000.0};
        const double w = wOf(p);

        Swing fromRest(p);
        fromRest.kick(direction);
        QVERIFY(fromRest.angle() == 0.0);
        QVERIFY(std::fabs(fromRest.speed() - sign * p.kickDegrees * w) <= 1e-12 * p.kickDegrees * w);

        Swing moving(p);
        moving.kick(1.0);
        moving.advance(125.0);
        const double angleBefore = moving.angle();
        const double speedBefore = moving.speed();
        QVERIFY(angleBefore != 0.0);
        moving.kick(direction);
        QVERIFY(moving.angle() == angleBefore);
        QVERIFY(std::fabs(moving.speed() - (speedBefore + sign * p.kickDegrees * w)) <= 1e-12 * p.kickDegrees * w);
    }

    /** <summary>kick: data for directions that do nothing.</summary> */
    void kickWithNoUsableDirectionDoesNothing_data()
    {
        QTest::addColumn<double>("direction");
        QTest::newRow("zero") << 0.0;
        QTest::newRow("negative zero") << -0.0;
        QTest::newRow("NaN") << kNaN;
        QTest::newRow("positive infinity") << kInf;
        QTest::newRow("negative infinity") << -kInf;
    }

    /** <summary>kick: a direction of zero, NaN or either infinity does nothing, from rest and while moving.</summary> */
    void kickWithNoUsableDirectionDoesNothing()
    {
        QFETCH(double, direction);
        const SwingParams p{1000.0, 0.1, 14.0, 1000.0};

        Swing fromRest(p);
        fromRest.kick(direction);
        QVERIFY(fromRest.angle() == 0.0);
        QVERIFY(fromRest.speed() == 0.0);
        QVERIFY(fromRest.atRest());

        Swing moving(p);
        moving.kick(1.0);
        moving.advance(125.0);
        const double a = moving.angle();
        const double v = moving.speed();
        moving.kick(direction);
        QVERIFY(moving.angle() == a);
        QVERIFY(moving.speed() == v);
    }

    /** <summary>kick, Speed limit: one kick above the limit leaves the speed at exactly maxDegrees * w, both ways; one below it is not limited.</summary> */
    void speedLimitAfterOneKick()
    {
        const SwingParams p{1000.0, 0.1, 50.0, 10.0};
        const double lim = p.maxDegrees * wOf(p);

        Swing right(p);
        right.kick(1.0);
        QVERIFY(std::fabs(right.speed() - lim) <= 1e-12 * lim);
        QVERIFY(right.angle() == 0.0);

        Swing left(p);
        left.kick(-1.0);
        QVERIFY(std::fabs(left.speed() + lim) <= 1e-12 * lim);
        QVERIFY(left.angle() == 0.0);

        const SwingParams under{1000.0, 0.1, 5.0, 10.0};
        Swing below(under);
        below.kick(1.0);
        QVERIFY(std::fabs(below.speed() - 5.0 * wOf(under)) <= 1e-12 * lim);
    }

    /** <summary>kick, Speed limit: however many kicks come at one moment, the speed never exceeds maxDegrees * w in size and the angle stays within maxDegrees, both ways and mixed.</summary> */
    void speedLimitAfterManyKicksAtOneMoment()
    {
        const SwingParams p{1000.0, 0.05, 14.0, 100.0};
        const double lim = p.maxDegrees * wOf(p);

        Swing right(p);
        for (int i = 0; i < 500; ++i) {
            right.kick(1.0);
            QVERIFY(std::fabs(right.speed()) <= lim);
            QVERIFY(right.angle() == 0.0);
        }
        QVERIFY(std::fabs(right.speed() - lim) <= 1e-12 * lim);

        Swing left(p);
        for (int i = 0; i < 500; ++i) {
            left.kick(-1.0);
            QVERIFY(std::fabs(left.speed()) <= lim);
        }
        QVERIFY(std::fabs(left.speed() + lim) <= 1e-12 * lim);

        Swing mixed(p);
        for (int i = 0; i < 500; ++i) {
            mixed.kick((i % 7 < 5) ? 1.0 : -1.0);
            QVERIFY(std::fabs(mixed.speed()) <= lim);
        }
        for (int i = 0; i < 4000; ++i) {
            mixed.advance(5.0);
            QVERIFY(std::fabs(mixed.angle()) <= p.maxDegrees);
            if (i % 50 == 0)
                mixed.kick((i % 100 == 0) ? 1.0 : -1.0);
            QVERIFY(std::fabs(mixed.speed()) <= lim);
        }
    }

    /** <summary>data for advance values that do nothing.</summary> */
    void advanceWithNoUsableTimeDoesNothing_data()
    {
        QTest::addColumn<double>("dt");
        QTest::newRow("zero") << 0.0;
        QTest::newRow("negative") << -50.0;
        QTest::newRow("tiny negative") << -1e-12;
        QTest::newRow("NaN") << kNaN;
        QTest::newRow("positive infinity") << kInf;
        QTest::newRow("negative infinity") << -kInf;
    }

    /** <summary>advance: zero, a negative number, NaN and either infinity do nothing, from rest, while only kicked, and while swinging.</summary> */
    void advanceWithNoUsableTimeDoesNothing()
    {
        QFETCH(double, dt);
        const SwingParams p{1000.0, 0.1, 14.0, 1000.0};

        Swing rest(p);
        rest.advance(dt);
        QVERIFY(rest.angle() == 0.0 && rest.speed() == 0.0 && rest.atRest());

        Swing kicked(p);
        kicked.kick(1.0);
        const double v = kicked.speed();
        kicked.advance(dt);
        QVERIFY(kicked.angle() == 0.0);
        QVERIFY(kicked.speed() == v);

        Swing moving(p);
        moving.kick(1.0);
        moving.advance(125.0);
        const double a = moving.angle();
        const double sp = moving.speed();
        moving.advance(dt);
        QVERIFY(moving.angle() == a);
        QVERIFY(moving.speed() == sp);
    }

    /**
     * <summary>Closed form, hand worked case 1: period 1000, damping 0.1, kick 14, far away limit, from rest advanced 250 ms.</summary>
     * <remarks>
     * Hand working. w = 2 * pi / 1000 = 0.0062831853. sqrt(1 - 0.01) = 0.99498744,
     * so wd = 0.0062516905 and wd * 250 = 1.5629226 radians, which is
     * pi / 2 - 0.0078737, so c = cos = 0.0078735 and s = sin = 0.99996900.
     * e = exp(-0.1 * 0.0062831853 * 250) = exp(-0.15707963) = 0.85464.
     * From rest A = 0 and v0 = 14 * w = 0.087964594, so B = v0 / wd = 14 / 0.99498744 = 14.070523.
     * angle = e * B * s = 0.85464 * 14.070523 * 0.999969 = 12.0249, which is near 12.025.
     * speed = e * B * (wd * c - 0.1 * w * s) = 12.0249 * (0.000049224 - 0.00062831)
     * = 12.0249 * (-0.00057909) = -0.0069636, which is near -0.006964.
     * </remarks>
     */
    void closedFormHandWorkedFromRestDamped()
    {
        const SwingParams p{1000.0, 0.1, 14.0, 100000.0};
        Swing s(p);
        s.kick(1.0);
        s.advance(250.0);
        QVERIFY(std::fabs(s.angle() - 12.025) < 1e-3);
        QVERIFY(std::fabs(s.speed() - (-0.006964)) < 1e-6);
        const State ref = closedForm(p, State{0.0, 14.0 * wOf(p)}, 250.0);
        NEAR(s.angle(), ref.a, 14.0);
        NEAR(s.speed(), ref.v, 14.0 * wOf(p));
    }

    /**
     * <summary>Closed form, hand worked case 2: no damping, period 1000, kick 10, far away limit.</summary>
     * <remarks>
     * Hand working. With damping 0, e = 1, wd = w, B = v0 / w = 10, A = 0, so
     * angle = 10 * sin(w t) and speed = 10 * w * cos(w t) with w = 0.0062831853.
     * At 125 ms, w t = pi / 4: angle = 10 * 0.70710678 = 7.0710678 and speed = 0.062831853 * 0.70710678 = 0.044428829.
     * At 250 ms, w t = pi / 2: angle = 10 and speed = 0.
     * At 500 ms, w t = pi: angle = 0 and speed = -0.062831853.
     * At 750 ms, w t = 3 pi / 2: angle = -10 and speed = 0.
     * At 1000 ms, w t = 2 pi: angle = 0 and speed = 0.062831853.
     * </remarks>
     */
    void closedFormHandWorkedUndamped()
    {
        const SwingParams p{1000.0, 0.0, 10.0, 100000.0};
        const double v0 = 0.062831853;
        struct Row {
            double t, angle, speed;
        };
        const Row rows[] = {{125.0, 7.0710678, 0.044428829},
                            {250.0, 10.0, 0.0},
                            {500.0, 0.0, -v0},
                            {750.0, -10.0, 0.0},
                            {1000.0, 0.0, v0}};
        for (const Row &r : rows) {
            Swing s(p);
            s.kick(1.0);
            s.advance(r.t);
            QVERIFY2(std::fabs(s.angle() - r.angle) < 1e-6, qPrintable(QString::number(r.t)));
            QVERIFY2(std::fabs(s.speed() - r.speed) < 1e-8, qPrintable(QString::number(r.t)));
        }
    }

    /**
     * <summary>Closed form, hand worked case 3: a swing that already leans, which exercises the A and damping terms.</summary>
     * <remarks>
     * Hand working with damping 0, period 1000, kick 10. After 125 ms the state is
     * angle 7.0710678 and speed 0.044428829 (case 2). Advancing 125 ms more gives
     * A = 7.0710678, B = v0 / w = 7.0710678, wd = w, c = s = 0.70710678:
     * angle = A * c + B * s = 5 + 5 = 10 and speed = w * (B * c - A * s) = 0.
     * With damping the same state is advanced by the section's formulas in the test and compared.
     * </remarks>
     */
    void closedFormHandWorkedFromLeaningState()
    {
        const SwingParams p{1000.0, 0.0, 10.0, 100000.0};
        Swing s(p);
        s.kick(1.0);
        s.advance(125.0);
        s.advance(125.0);
        QVERIFY(std::fabs(s.angle() - 10.0) < 1e-6);
        QVERIFY(std::fabs(s.speed()) < 1e-8);

        const SwingParams d{800.0, 0.3, 12.0, 100000.0};
        Swing t(d);
        t.kick(1.0);
        t.advance(100.0);
        State st = closedForm(d, State{0.0, 12.0 * wOf(d)}, 100.0);
        NEAR(t.angle(), st.a, 12.0);
        NEAR(t.speed(), st.v, 12.0 * wOf(d));
        t.advance(170.0);
        st = closedForm(d, st, 170.0);
        NEAR(t.angle(), st.a, 12.0);
        NEAR(t.speed(), st.v, 12.0 * wOf(d));
    }

    /** <summary>data for the free motion tests: period, damping and kick, with a limit far above anything reached.</summary> */
    void freeMotion_data()
    {
        QTest::addColumn<double>("period");
        QTest::addColumn<double>("damping");
        QTest::addColumn<double>("kick");
        QTest::newRow("undamped") << 1000.0 << 0.0 << 14.0;
        QTest::newRow("light") << 1000.0 << 0.05 << 14.0;
        QTest::newRow("medium") << 600.0 << 0.1 << 20.0;
        QTest::newRow("heavy") << 1000.0 << 0.3 << 20.0;
        QTest::newRow("very heavy") << 400.0 << 0.9 << 20.0;
    }

    /** <summary>Cutting up time: while moving freely, advancing by 10 then 20 equals advancing once by 30, from rest and from a swing already moving.</summary> */
    void cuttingUpTime_data() { freeMotion_data(); }
    void cuttingUpTime()
    {
        QFETCH(double, period);
        QFETCH(double, damping);
        QFETCH(double, kick);
        const SwingParams p{period, damping, kick, 100000.0};
        const double w = wOf(p);

        Swing one(p), two(p);
        one.kick(1.0);
        two.kick(1.0);
        one.advance(30.0);
        two.advance(10.0);
        two.advance(20.0);
        NEAR(two.angle(), one.angle(), kick);
        NEAR(two.speed(), one.speed(), kick * w);

        Swing three(p), four(p);
        three.kick(-1.0);
        four.kick(-1.0);
        three.advance(80.0);
        four.advance(80.0);
        three.advance(30.0);
        four.advance(10.0);
        four.advance(20.0);
        NEAR(four.angle(), three.angle(), kick);
        NEAR(four.speed(), three.speed(), kick * w);
    }

    /**
     * <summary>Cutting up time stops holding once the Limit rule has acted.</summary>
     * <remarks>
     * Concrete case: period 1000, damping 0, kick 10, maxDegrees 10. Kick, advance 125 ms
     * (angle 7.07, speed 10 * w * cos(pi / 4)), then kick again, which takes the speed to the
     * limit 10 * w. The lean then follows 7.07 * cos(w t) + 10 * sin(w t), whose size reaches
     * 12.2 and so goes through the limit of 10. Advancing 200 in one go ends with the
     * angle clamped to 10, whereas advancing 100 (clamped to 10, speed zeroed) and then
     * 100 more starts the second part from rest at 10 and so ends at 10 * cos(0.2 * pi) = 8.09.
     * </remarks>
     */
    void cuttingUpTimeFailsOnceLimitHasActed()
    {
        const SwingParams p{1000.0, 0.0, 10.0, 10.0};
        auto prepare = [&p](Swing &s) {
            s.kick(1.0);
            s.advance(125.0);
            s.kick(1.0);
        };
        Swing whole(p), parts(p);
        prepare(whole);
        prepare(parts);
        whole.advance(200.0);
        parts.advance(100.0);
        parts.advance(100.0);
        QVERIFY(whole.angle() == 10.0);
        QVERIFY(std::fabs(parts.angle() - 10.0 * std::cos(0.2 * kPi)) < 1e-6);
        QVERIFY(std::fabs(whole.angle() - parts.angle()) > 1.0);
    }

    /** <summary>First peak: kicked once from rest and moving freely, the angle at acos(d) / wd is kick * exp(-d * acos(d) / sqrt(1 - d * d)), the speed is then zero, and it is higher than a little before or after. With d of 0 it is kickDegrees, with d above 0 it is less.</summary> */
    void firstPeakTimeAndHeight_data() { freeMotion_data(); }
    void firstPeakTimeAndHeight()
    {
        QFETCH(double, period);
        QFETCH(double, damping);
        QFETCH(double, kick);
        const SwingParams p{period, damping, kick, 100000.0};
        const double w = wOf(p);
        const double wd = wdOf(p);
        const double tPeak = std::acos(damping) / wd;
        const double height = kick * std::exp(-damping * std::acos(damping) / std::sqrt(1.0 - damping * damping));

        Swing s(p);
        s.kick(1.0);
        s.advance(tPeak);
        NEAR(s.angle(), height, kick);
        NEAR(s.speed(), 0.0, kick * w);
        if (damping == 0.0)
            NEAR(s.angle(), kick, kick);
        else
            QVERIFY(s.angle() < kick);

        Swing before(p), after(p);
        before.kick(1.0);
        after.kick(1.0);
        before.advance(tPeak - 5.0);
        after.advance(tPeak + 5.0);
        QVERIFY(before.angle() < s.angle());
        QVERIFY(after.angle() < s.angle());
    }

    /** <summary>First return: kicked once from rest and moving freely, the angle is next zero at pi / wd, with the speed then at exp(-d * pi / sqrt(1 - d * d)) of the kick speed, pointing back.</summary> */
    void firstReturn_data()
    {
        // The very heavy row of freeMotion_data is left out: its speed at the return is below 0.05 * w, so Rest would act and the motion would not be free.
        QTest::addColumn<double>("period");
        QTest::addColumn<double>("damping");
        QTest::addColumn<double>("kick");
        QTest::newRow("undamped") << 1000.0 << 0.0 << 14.0;
        QTest::newRow("light") << 1000.0 << 0.05 << 14.0;
        QTest::newRow("medium") << 600.0 << 0.1 << 20.0;
        QTest::newRow("heavy") << 1000.0 << 0.3 << 20.0;
    }
    void firstReturn()
    {
        QFETCH(double, period);
        QFETCH(double, damping);
        QFETCH(double, kick);
        const SwingParams p{period, damping, kick, 100000.0};
        const double w = wOf(p);
        const double tReturn = kPi / wdOf(p);

        Swing s(p);
        s.kick(1.0);
        s.advance(tReturn);
        NEAR(s.angle(), 0.0, kick);
        const double expectedSpeed = -kick * w * std::exp(-kPi * damping / std::sqrt(1.0 - damping * damping));
        NEAR(s.speed(), expectedSpeed, kick * w);
        QVERIFY(!s.atRest());

        Swing mirror(p);
        mirror.kick(-1.0);
        mirror.advance(tReturn);
        NEAR(mirror.angle(), 0.0, kick);
        NEAR(mirror.speed(), -expectedSpeed, kick * w);
    }

    /** <summary>data for the peaks test: only dampings where four peaks stay well above 0.05 degrees.</summary> */
    void shrinking_data()
    {
        QTest::addColumn<double>("damping");
        QTest::newRow("0.05") << 0.05;
        QTest::newRow("0.1") << 0.1;
        QTest::newRow("0.3") << 0.3;
    }

    /** <summary>Shrinking: moving freely, each peak is on the opposite side, half of 2 * pi / wd later, and smaller by exp(-pi * d / sqrt(1 - d * d)).</summary> */
    void shrinking()
    {
        QFETCH(double, damping);
        const SwingParams p{1000.0, damping, 20.0, 100000.0};
        const double w = wOf(p);
        const double wd = wdOf(p);
        const double factor = std::exp(-kPi * damping / std::sqrt(1.0 - damping * damping));
        const double half = 0.5 * (2.0 * kPi / wd);
        double expected = p.kickDegrees * std::exp(-damping * std::acos(damping) / std::sqrt(1.0 - damping * damping));

        Swing s(p);
        s.kick(1.0);
        s.advance(std::acos(damping) / wd);
        double previous = 0.0;
        for (int k = 0; k < 4; ++k) {
            NEAR(s.angle(), expected, p.kickDegrees);
            NEAR(s.speed(), 0.0, p.kickDegrees * w);
            QVERIFY(std::fabs(expected) > 0.1);
            if (k > 0) {
                QVERIFY((s.angle() > 0.0) != (previous > 0.0));
                NEAR(std::fabs(s.angle()), std::fabs(previous) * factor, p.kickDegrees);
            }
            previous = s.angle();
            expected = -expected * factor;
            s.advance(half);
        }
    }

    /** <summary>Never settling: with damping 0 and kick of 1 or more, the peaks stay at kickDegrees and atRest() is never true.</summary> */
    void neverSettlingAtDampingZero_data()
    {
        QTest::addColumn<double>("kick");
        QTest::newRow("one") << 1.0;
        QTest::newRow("fourteen") << 14.0;
        QTest::newRow("forty") << 40.0;
    }
    void neverSettlingAtDampingZero()
    {
        QFETCH(double, kick);
        const SwingParams p{1000.0, 0.0, kick, 100000.0};
        const double w = wOf(p);
        const double half = kPi / wdOf(p);

        Swing s(p);
        s.kick(1.0);
        QVERIFY(!s.atRest());
        s.advance(std::acos(0.0) / wdOf(p));
        double sign = 1.0;
        for (int k = 0; k < 40; ++k) {
            NEAR(s.angle(), sign * kick, kick);
            NEAR(s.speed(), 0.0, kick * w);
            QVERIFY(!s.atRest());
            sign = -sign;
            s.advance(half);
        }
        for (int i = 0; i < 2000; ++i) {
            s.advance(10.0);
            QVERIFY(!s.atRest());
        }
    }

    /** <summary>Always settling: with any damping above 0, a swing left alone is at rest after a finite time, and rest means both numbers exactly zero.</summary> */
    void alwaysSettlingAboveDampingZero_data()
    {
        QTest::addColumn<double>("damping");
        QTest::newRow("0.001") << 0.001;
        QTest::newRow("0.05") << 0.05;
        QTest::newRow("0.5") << 0.5;
        QTest::newRow("0.9") << 0.9;
        QTest::newRow("0.99") << 0.99;
    }
    void alwaysSettlingAboveDampingZero()
    {
        QFETCH(double, damping);
        const SwingParams p{1000.0, damping, 14.0, 100000.0};
        Swing s(p);
        s.kick(1.0);
        bool settled = false;
        for (int i = 0; i < 2000000 && !settled; ++i) {
            s.advance(10.0);
            settled = s.atRest();
        }
        QVERIFY(settled);
        QVERIFY(s.angle() == 0.0);
        QVERIFY(s.speed() == 0.0);
    }

    /** <summary>Double kick: two kicks the same way at one moment from rest give the speed of one kick of twice the strength, within the limit.</summary> */
    void doubleKick()
    {
        const SwingParams single{1000.0, 0.1, 14.0, 1000.0};
        const SwingParams twice{1000.0, 0.1, 28.0, 1000.0};
        for (double dir : {1.0, -1.0}) {
            Swing a(single), b(twice);
            a.kick(dir);
            a.kick(dir);
            b.kick(dir);
            QVERIFY(std::fabs(a.speed() - b.speed()) <= 1e-12 * std::fabs(b.speed()));
            QVERIFY(a.angle() == 0.0);
            QVERIFY(std::fabs(a.speed() - dir * 28.0 * wOf(single)) <= 1e-12 * 28.0 * wOf(single));
            a.advance(200.0);
            b.advance(200.0);
            NEAR(a.angle(), b.angle(), 28.0);
        }
    }

    /** <summary>Cancelling: from rest, a kick one way and then the other at the same moment leaves it exactly at rest, in either order.</summary> */
    void cancellingFromRest()
    {
        for (double first : {1.0, -1.0}) {
            Swing s(SwingParams{1000.0, 0.1, 14.0, 1000.0});
            s.kick(first);
            QVERIFY(!s.atRest());
            s.kick(-first);
            QVERIFY(s.angle() == 0.0);
            QVERIFY(s.speed() == 0.0);
            QVERIFY(s.atRest());
        }
    }

    /** <summary>Limit rule, outward speed: an angle above maxDegrees becomes maxDegrees and a positive speed becomes exactly zero; mirrored on the left.</summary> */
    void limitOutwardSpeedBecomesZero()
    {
        const SwingParams p{1000.0, 0.0, 10.0, 10.0};
        for (double dir : {1.0, -1.0}) {
            Swing s(p);
            s.kick(dir);
            s.advance(125.0);
            s.kick(dir);
            s.advance(100.0);
            QVERIFY(s.angle() == dir * 10.0);
            QVERIFY(s.speed() == 0.0);
        }
    }

    /** <summary>Limit rule, inward speed: an angle above maxDegrees becomes maxDegrees and a speed pointing back inward is kept, equal to the closed form speed; mirrored on the left.</summary> */
    void limitInwardSpeedIsKept()
    {
        const SwingParams p{1000.0, 0.0, 10.0, 10.0};
        const double w = wOf(p);
        for (double dir : {1.0, -1.0}) {
            Swing s(p);
            s.kick(dir);
            s.advance(125.0);
            s.kick(dir);
            const State kicked{s.angle(), s.speed()};
            const State open = closedForm(p, kicked, 200.0);
            QVERIFY(std::fabs(open.a) > 10.0);
            QVERIFY(open.v * dir < 0.0);
            s.advance(200.0);
            QVERIFY(s.angle() == dir * 10.0);
            NEAR(s.speed(), open.v, 10.0 * w);
            QVERIFY(s.speed() * dir < 0.0);
        }
    }

    /** <summary>Limit rule, exactly at the limit: an angle equal to maxDegrees is left alone, so an outward speed is not zeroed.</summary> */
    void limitAngleExactlyAtLimitIsLeftAlone()
    {
        const SwingParams p{1000.0, 0.0, 10.0, 10.0};
        const double lim = p.maxDegrees * wOf(p);
        for (double dir : {1.0, -1.0}) {
            Swing s(p);
            s.kick(dir);
            s.advance(125.0);
            s.kick(dir);
            s.advance(100.0);
            QVERIFY(s.angle() == dir * 10.0);
            QVERIFY(s.speed() == 0.0);
            s.kick(dir);
            QVERIFY(s.angle() == dir * 10.0);
            // A step so small that the angle cannot change at all in double precision: it stays exactly on the limit.
            s.advance(1e-20);
            QVERIFY(s.angle() == dir * 10.0);
            QVERIFY(s.speed() * dir > 0.0);
            QVERIFY(std::fabs(s.speed() - dir * lim) <= 1e-9 * lim);
        }
    }

    /** <summary>Rest rule: when the angle is below 0.05 degrees and the speed below 0.05 * w in size, both become exactly zero.</summary> */
    void restWhenBothSmall()
    {
        const SwingParams p{1000.0, 0.0, 0.01, 100.0};
        for (double dir : {1.0, -1.0}) {
            Swing s(p);
            s.kick(dir);
            QVERIFY(!s.atRest());
            s.advance(10.0);
            QVERIFY(s.angle() == 0.0);
            QVERIFY(s.speed() == 0.0);
            QVERIFY(s.atRest());
        }
    }

    /** <summary>Rest rule, speed condition: a small angle with a speed of 0.05 * w or more is not rest.</summary> */
    void notRestWhenAngleSmallButSpeedLarge()
    {
        const SwingParams p{1000.0, 0.0, 0.06, 100.0};
        const double w = wOf(p);
        for (double dir : {1.0, -1.0}) {
            Swing s(p);
            s.kick(dir);
            s.advance(1.0);
            QVERIFY(std::fabs(s.angle()) < 0.05);
            QVERIFY(std::fabs(s.speed()) >= 0.05 * w);
            QVERIFY(!s.atRest());
            QVERIFY(s.speed() != 0.0);
            QVERIFY(s.angle() != 0.0);
        }
    }

    /** <summary>Rest rule, angle condition: a large angle with a small speed is not rest.</summary> */
    void notRestWhenSpeedSmallButAngleLarge()
    {
        const SwingParams p{1000.0, 0.0, 10.0, 100000.0};
        Swing s(p);
        s.kick(1.0);
        s.advance(250.0);
        QVERIFY(std::fabs(s.angle()) > 0.05);
        QVERIFY(std::fabs(s.speed()) < 0.05 * wOf(p));
        QVERIFY(!s.atRest());
    }

    /** <summary>Rest rule: a swing is not put to rest as it crosses upright at speed, checked at every millisecond step across and beyond the crossing, damped and undamped.</summary> */
    void notRestWhenCrossingUprightAtSpeed()
    {
        for (double d : {0.0, 0.1}) {
            const SwingParams p{1000.0, d, 10.0, 100000.0};
            Swing s(p);
            s.kick(1.0);
            for (int ms = 1; ms <= 1000; ++ms) {
                s.advance(1.0);
                QVERIFY2(!s.atRest(), qPrintable(QStringLiteral("damping %1 at %2 ms").arg(d).arg(ms)));
            }
            Swing exact(p);
            exact.kick(1.0);
            exact.advance(kPi / wdOf(p));
            QVERIFY(std::fabs(exact.angle()) < 1e-6);
            QVERIFY(!exact.atRest());
        }
    }

    /** <summary>Rest: advancing a swing at rest leaves it at rest, before any push and after settling, and a push still works afterwards.</summary> */
    void advancingARestingSwingKeepsItAtRest()
    {
        const SwingParams p{1000.0, 0.3, 14.0, 100.0};
        Swing s(p);
        for (double dt : {1.0, 16.0, 1000.0, 1e9}) {
            s.advance(dt);
            QVERIFY(s.angle() == 0.0 && s.speed() == 0.0 && s.atRest());
        }
        s.kick(1.0);
        for (int i = 0; i < 100000 && !s.atRest(); ++i)
            s.advance(10.0);
        QVERIFY(s.atRest());
        s.advance(500.0);
        QVERIFY(s.angle() == 0.0 && s.speed() == 0.0 && s.atRest());
        s.kick(-1.0);
        QVERIFY(s.speed() < 0.0);
    }

    /** <summary>data for parameters that make no sense: each row breaks exactly one field of a good set (1000, 0.1, 14, 100).</summary> */
    void nonsenseParametersAreInert_data()
    {
        QTest::addColumn<double>("period");
        QTest::addColumn<double>("damping");
        QTest::addColumn<double>("kick");
        QTest::addColumn<double>("max");
        QTest::newRow("period zero") << 0.0 << 0.1 << 14.0 << 100.0;
        QTest::newRow("period negative") << -1000.0 << 0.1 << 14.0 << 100.0;
        QTest::newRow("damping negative") << 1000.0 << -0.1 << 14.0 << 100.0;
        QTest::newRow("damping tiny negative") << 1000.0 << -1e-9 << 14.0 << 100.0;
        QTest::newRow("damping exactly one") << 1000.0 << 1.0 << 14.0 << 100.0;
        QTest::newRow("damping above one") << 1000.0 << 1.5 << 14.0 << 100.0;
        QTest::newRow("kick negative") << 1000.0 << 0.1 << -14.0 << 100.0;
        QTest::newRow("max negative") << 1000.0 << 0.1 << 14.0 << -100.0;
        const struct {
            const char *name;
            double value;
        } bad[] = {{"NaN", kNaN}, {"positive infinity", kInf}, {"negative infinity", -kInf}};
        for (const auto &b : bad) {
            QTest::newRow(qPrintable(QStringLiteral("period %1").arg(b.name))) << b.value << 0.1 << 14.0 << 100.0;
            QTest::newRow(qPrintable(QStringLiteral("damping %1").arg(b.name))) << 1000.0 << b.value << 14.0 << 100.0;
            QTest::newRow(qPrintable(QStringLiteral("kick %1").arg(b.name))) << 1000.0 << 0.1 << b.value << 100.0;
            QTest::newRow(qPrintable(QStringLiteral("max %1").arg(b.name))) << 1000.0 << 0.1 << 14.0 << b.value;
        }
    }

    /** <summary>Parameters that make no sense: the swing is inert, so kick and advance do nothing, the angle and speed stay zero and atRest stays true.</summary> */
    void nonsenseParametersAreInert()
    {
        QFETCH(double, period);
        QFETCH(double, damping);
        QFETCH(double, kick);
        QFETCH(double, max);
        Swing s(SwingParams{period, damping, kick, max});
        QVERIFY(s.atRest());
        s.kick(1.0);
        QVERIFY(s.angle() == 0.0 && s.speed() == 0.0 && s.atRest());
        s.kick(-1.0);
        QVERIFY(s.angle() == 0.0 && s.speed() == 0.0 && s.atRest());
        s.advance(100.0);
        QVERIFY(s.angle() == 0.0 && s.speed() == 0.0 && s.atRest());
        s.kick(1000.0);
        s.advance(1.0);
        s.advance(250.0);
        QVERIFY(s.angle() == 0.0 && s.speed() == 0.0 && s.atRest());
    }

    /** <summary>data for valid sets that must not be inert.</summary> */
    void validParametersMove_data()
    {
        QTest::addColumn<double>("period");
        QTest::addColumn<double>("damping");
        QTest::addColumn<double>("kick");
        QTest::addColumn<double>("max");
        QTest::newRow("baseline") << 1000.0 << 0.1 << 14.0 << 100.0;
        QTest::newRow("damping exactly zero") << 1000.0 << 0.0 << 14.0 << 100.0;
        QTest::newRow("damping just below one") << 1000.0 << 0.999 << 14.0 << 100.0;
        QTest::newRow("tiny period") << 0.5 << 0.1 << 14.0 << 100.0;
    }

    /** <summary>Valid edges: damping of exactly 0, damping just below 1 and an ordinary set are not inert, so a kick sets it moving and advance moves it.</summary> */
    void validParametersMove()
    {
        QFETCH(double, period);
        QFETCH(double, damping);
        QFETCH(double, kick);
        QFETCH(double, max);
        const SwingParams p{period, damping, kick, max};
        Swing s(p);
        s.kick(1.0);
        QVERIFY(s.speed() > 0.0);
        QVERIFY(!s.atRest());
        s.advance(0.1 * period);
        QVERIFY(s.angle() > 0.0);
    }

    /** <summary>Valid edge: kickDegrees of 0 is valid, and a kick adds nothing, so the swing stays at rest through kick and advance.</summary> */
    void kickDegreesZeroKicksNothing()
    {
        Swing s(SwingParams{1000.0, 0.1, 0.0, 100.0});
        s.kick(1.0);
        s.kick(-1.0);
        QVERIFY(s.speed() == 0.0);
        s.advance(100.0);
        QVERIFY(s.angle() == 0.0 && s.speed() == 0.0 && s.atRest());
    }

    /** <summary>Valid edge: maxDegrees of 0 is valid, and since the speed limit is then 0 * w a kick leaves the speed at zero, so the swing stays at rest.</summary> */
    void maxDegreesZeroKeepsSpeedAtZero()
    {
        Swing s(SwingParams{1000.0, 0.1, 14.0, 0.0});
        s.kick(1.0);
        QVERIFY(s.speed() == 0.0);
        s.kick(-1.0);
        QVERIFY(s.speed() == 0.0);
        QVERIFY(s.angle() == 0.0);
        s.advance(100.0);
        QVERIFY(s.angle() == 0.0 && s.speed() == 0.0 && s.atRest());
    }

    /** <summary>Speed limit: the angle never goes beyond maxDegrees however the swing is kicked and advanced, with a small limit and a large kick so the limit is active throughout.</summary> */
    void angleNeverBeyondMaxDegrees()
    {
        const SwingParams p{1000.0, 0.02, 30.0, 12.0};
        const double lim = p.maxDegrees * wOf(p);
        Swing s(p);
        for (int i = 0; i < 20000; ++i) {
            if (i % 37 == 0)
                s.kick((i % 74 == 0) ? 1.0 : -1.0);
            if (i % 211 == 0) {
                s.kick(1.0);
                s.kick(1.0);
            }
            QVERIFY(std::fabs(s.speed()) <= lim);
            s.advance(7.0);
            QVERIFY(std::fabs(s.angle()) <= p.maxDegrees);
        }
    }
};

QTEST_APPLESS_MAIN(TstSwing)
#include "tst_swing.moc"
