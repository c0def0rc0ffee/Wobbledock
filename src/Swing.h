/**
 * <summary>
 * The motion of one swinging icon: a damped pendulum that is pushed and
 * then settles.
 * </summary>
 * <remarks>
 * Pure C++ with no window, timer or clock of its own, so it can be tested by
 * itself: the caller says how much time has passed. PLAN.md section 12.3 is
 * the specification, and tests/tst_swing.cpp is written from that section
 * alone. The motion is worked out exactly, not stepped, so it does not
 * depend on the frame rate.
 * </remarks>
 */
#pragma once

namespace Wobbledock {

/**
 * <summary>The four numbers that shape a swing. All four must be given; there are no defaults here.</summary>
 * <remarks>
 * The defaults live with whoever makes the swing, so that the tests of the
 * motion never depend on how the dock happens to be tuned.
 * </remarks>
 */
struct SwingParams {
    /** <summary>Time for one full swing there and back with no damping, in milliseconds. Must be above zero.</summary> */
    double periodMs;
    /** <summary>How quickly it settles: 0 never settles, values near 1 barely swing. Must be 0 or more and below 1.</summary> */
    double damping;
    /** <summary>The lean one push from rest would reach with no damping, in degrees. Must not be negative.</summary> */
    double kickDegrees;
    /** <summary>The furthest it may ever lean, in degrees. Must not be negative.</summary> */
    double maxDegrees;
};

/**
 * <summary>One icon's swing: an angle and a speed, changed only by pushes and by time passing.</summary>
 * <remarks>
 * Starts upright and still. With parameters that make no sense it is inert:
 * nothing moves it and it always reports being at rest. Positive angles lean
 * to the right.
 * </remarks>
 */
class Swing
{
public:
    /**
     * <summary>Makes a swing that is upright and still.</summary>
     * <param name="params">Its shape. Checked once here; see the class remarks for what happens when it makes no sense.</param>
     */
    explicit Swing(const SwingParams &params);

    /**
     * <summary>Gives the swing a push.</summary>
     * <param name="direction">Above zero pushes to the right, below zero to the left. Only the sign matters. Zero, or a value that is not a finite number, does nothing.</param>
     * <remarks>Changes the speed, never the angle, and the speed is limited so that repeated pushes cannot build up without end.</remarks>
     */
    void kick(double direction);

    /**
     * <summary>Moves the swing on in time.</summary>
     * <param name="dtMs">Milliseconds to move on by. Zero, a negative value, or a value that is not a finite number does nothing.</param>
     * <remarks>
     * Works out the exact motion over the whole stretch, then applies three
     * corrections in a fixed order: the angle is held within the furthest
     * lean (and an outward speed zeroed there), the speed is held within the
     * furthest lean times w, and a swing that is nearly still is made
     * exactly still.
     * </remarks>
     */
    void advance(double dtMs);

    /** <summary>The lean now, in degrees, positive to the right.</summary> */
    double angle() const { return m_angle; }
    /** <summary>The angular speed now, in degrees per millisecond.</summary> */
    double speed() const { return m_speed; }
    /** <summary>True exactly when the angle and the speed are both zero.</summary> */
    bool atRest() const { return m_angle == 0.0 && m_speed == 0.0; }

private:
    SwingParams m_params;
    /** <summary>False when the parameters make no sense, which makes the swing inert.</summary> */
    bool m_valid = false;
    /** <summary>Two pi over the period.</summary> */
    double m_w = 0.0;
    /** <summary>The damped rate: w times the root of one minus damping squared.</summary> */
    double m_wd = 0.0;
    double m_angle = 0.0;
    double m_speed = 0.0;
};

} // namespace Wobbledock
