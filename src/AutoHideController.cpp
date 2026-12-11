/**
 * <summary>Implementation of the autohide controller.</summary>
 * <remarks>See AutoHideController.h. No decision is made here.</remarks>
 */
#include "AutoHideController.h"

#include <algorithm>

AutoHideController::AutoHideController(QObject *parent)
    : QObject(parent)
{
    m_clock.start();
    m_deadline.setSingleShot(true);
    // Precise, because the delays are short enough for a coarse timer's
    // slack to be felt.
    m_deadline.setTimerType(Qt::PreciseTimer);
    connect(&m_deadline, &QTimer::timeout, this, &AutoHideController::evaluate);
    connect(this, &AutoHideController::inputsChanged, this, &AutoHideController::evaluate);
}

void AutoHideController::restart()
{
    m_rules = Wobbledock::AutoHide();
    evaluate();
}

void AutoHideController::evaluate()
{
    Wobbledock::AutoHideInputs inputs;
    inputs.enabled = m_enabled;
    inputs.pointerOverDock = m_pointerOverDock;
    inputs.pointerOnEdge = m_pointerOnEdge;
    inputs.menuOpen = m_menuOpen;
    inputs.dragging = m_dragging;
    inputs.showDelayMs = m_showDelay;
    inputs.hideDelayMs = m_hideDelay;

    const long long now = m_clock.elapsed();
    const Wobbledock::AutoHideResult result = m_rules.update(inputs, now);

    if (result.deadline) {
        m_deadline.start(static_cast<int>(std::max<long long>(0, *result.deadline - now)));
    } else {
        m_deadline.stop();
    }
    if (result.showing != m_showing) {
        m_showing = result.showing;
        Q_EMIT showingChanged();
    }
}
