/**
 * <summary>Implementation of the swing motion.</summary>
 * <remarks>Each step maps to a sentence of PLAN.md section 12.3, in the order given there.</remarks>
 */
#include "Swing.h"

#include <cmath>
#include <numbers>

namespace Wobbledock {

namespace {
/** <summary>Below this lean, in degrees, and a matching speed, a swing counts as still.</summary> */
constexpr double restDegrees = 0.05;
}

Swing::Swing(const SwingParams &params)
    : m_params(params)
{
    const bool finite = std::isfinite(params.periodMs) && std::isfinite(params.damping) && std::isfinite(params.kickDegrees)
        && std::isfinite(params.maxDegrees);
    m_valid = finite && params.periodMs > 0.0 && params.damping >= 0.0 && params.damping < 1.0 && params.kickDegrees >= 0.0
        && params.maxDegrees >= 0.0;
    if (m_valid) {
        m_w = 2.0 * std::numbers::pi / params.periodMs;
        m_wd = m_w * std::sqrt(1.0 - params.damping * params.damping);
    }
}

void Swing::kick(double direction)
{
    if (!m_valid || !std::isfinite(direction) || direction == 0.0) {
        return;
    }
    const double push = m_params.kickDegrees * m_w;
    m_speed += direction > 0.0 ? push : -push;

    const double fastest = m_params.maxDegrees * m_w;
    if (m_speed > fastest) {
        m_speed = fastest;
    } else if (m_speed < -fastest) {
        m_speed = -fastest;
    }
}

void Swing::advance(double dtMs)
{
    if (!m_valid || !std::isfinite(dtMs) || dtMs <= 0.0) {
        return;
    }
    if (atRest()) {
        return;
    }

    // The exact motion of a damped pendulum over dtMs, as written out in
    // PLAN.md section 12.3, using the plan's own letters: d is the damping,
    // a is A (the angle before), b is B, e is the decay over the step, and c
    // and s are the cosine and sine of the damped rate times the step. The
    // speed line is the derivative of the angle line. Nothing is stepped or
    // approximated, which is why the result does not depend on frame rate.
    const double d = m_params.damping;
    const double a = m_angle;
    const double b = (m_speed + d * m_w * a) / m_wd;
    const double e = std::exp(-d * m_w * dtMs);
    const double c = std::cos(m_wd * dtMs);
    const double s = std::sin(m_wd * dtMs);
    m_angle = e * (a * c + b * s);
    m_speed = e * ((b * m_wd - d * m_w * a) * c - (a * m_wd + d * m_w * b) * s);

    // Three corrections follow, and their order is part of the rules: limit,
    // then speed, then rest.

    // Limit: an angle past the furthest lean is put back on it. The speed is
    // zeroed only if it still points outwards; a swing already on its way
    // back keeps its speed. An angle exactly on the limit is not touched.
    if (m_angle > m_params.maxDegrees) {
        m_angle = m_params.maxDegrees;
        if (m_speed > 0.0) {
            m_speed = 0.0;
        }
    } else if (m_angle < -m_params.maxDegrees) {
        m_angle = -m_params.maxDegrees;
        if (m_speed < 0.0) {
            m_speed = 0.0;
        }
    }

    // Speed: held within the furthest lean times w, the same limit kick
    // applies, so that it holds at every moment and not only after a push.
    const double fastest = m_params.maxDegrees * m_w;
    if (m_speed > fastest) {
        m_speed = fastest;
    } else if (m_speed < -fastest) {
        m_speed = -fastest;
    }

    // Rest: both must be small, an angle under 0.05 degrees and a speed under
    // 0.05 times w. A swing passing through upright at speed is not at rest.
    // Both are then made exactly zero, which is what atRest looks for.
    if (std::abs(m_angle) < restDegrees && std::abs(m_speed) < restDegrees * m_w) {
        m_angle = 0.0;
        m_speed = 0.0;
    }
}

} // namespace Wobbledock
