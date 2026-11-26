/**
 * <summary>Implementation of the per icon swing element.</summary>
 * <remarks>See SwingController.h. No part of the motion is decided here.</remarks>
 */
#include "SwingController.h"

#include <algorithm>

SwingController::SwingController(QObject *parent)
    : QObject(parent)
    , m_swing(Wobbledock::SwingParams{m_periodMs, m_damping, m_kickDegrees, m_maxDegrees})
{
    connect(this, &SwingController::shapeChanged, this, [this] {
        m_stale = true;
        reshapeIfStill();
    });
}

void SwingController::reshapeIfStill()
{
    if (!m_stale || !m_swing.atRest()) {
        return;
    }
    m_stale = false;
    m_swing = Wobbledock::Swing(Wobbledock::SwingParams{m_periodMs, m_damping, m_kickDegrees, m_maxDegrees});
}

qreal SwingController::angle() const
{
    const double fade = std::clamp((fadeEndMs - m_sinceKickMs) / (fadeEndMs - fadeStartMs), 0.0, 1.0);
    return m_swing.angle() * fade;
}

void SwingController::kick(qreal direction)
{
    // Last chance to take up new numbers before the icon moves again.
    reshapeIfStill();
    const double angleBefore = angle();
    const bool restBefore = m_swing.atRest();
    m_swing.kick(direction);
    // A fresh push earns a fresh six seconds.
    m_sinceKickMs = 0.0;
    announce(angleBefore, restBefore);
}

void SwingController::advance(qreal dtMs)
{
    const double angleBefore = angle();
    const bool restBefore = m_swing.atRest();
    const double step = std::clamp<double>(dtMs, 0.0, longestStepMs);
    m_swing.advance(step);
    if (!m_swing.atRest()) {
        m_sinceKickMs += step;
        if (m_sinceKickMs >= fadeEndMs) {
            // Faded to nothing: stop it, so the icon stops asking for frames.
            m_swing = Wobbledock::Swing(Wobbledock::SwingParams{m_periodMs, m_damping, m_kickDegrees, m_maxDegrees});
            m_stale = false;
        }
    }
    announce(angleBefore, restBefore);
    reshapeIfStill();
}

void SwingController::announce(double angleBefore, bool restBefore)
{
    if (angle() != angleBefore) {
        Q_EMIT angleChanged();
    }
    if (m_swing.atRest() != restBefore) {
        Q_EMIT atRestChanged();
    }
}
