/**
 * <summary>Implementation of the autohide rules.</summary>
 * <remarks>Every step maps to a numbered rule in PLAN.md section 11.4, in the order given there. The two delays are the caller's since 3.6.0 (section 26).</remarks>
 */
#include "AutoHide.h"

#include <algorithm>

namespace Wobbledock {

AutoHideResult AutoHide::update(const AutoHideInputs &inputs, long long nowMs)
{
    // Time never goes backwards.
    const long long now = m_hasTime ? std::max(nowMs, m_time) : nowMs;
    m_time = now;
    m_hasTime = true;

    // Rule 1.
    if (!inputs.enabled) {
        m_wasEnabled = false;
        m_showing = true;
        m_quietSince.reset();
        m_edgeSince.reset();
        return {true, std::nullopt};
    }
    if (!m_wasEnabled) {
        // A start: the first enabled call, or enabled again after not being.
        m_wasEnabled = true;
        m_start = now;
        m_showing = true;
    }

    // The two delays the caller sets, from the dock's settings since 3.6.0.
    const long long showDelay = std::max(0LL, inputs.showDelayMs);
    const long long hideDelay = std::max(0LL, inputs.hideDelayMs);

    const bool held = inputs.pointerOverDock || inputs.menuOpen || inputs.dragging;
    const bool active = held || inputs.pointerOnEdge;

    // The runs are tracked on every call, in grace or not.
    if (active) {
        m_quietSince.reset();
    } else if (!m_quietSince) {
        m_quietSince = now;
    }
    if (!inputs.pointerOnEdge) {
        m_edgeSince.reset();
    } else if (!m_edgeSince) {
        m_edgeSince = now;
    }

    const long long graceEnd = m_start + graceMs;
    if (now < graceEnd) {
        // Rule 2.
        m_showing = true;
    } else if (!m_showing) {
        // Rules 3 and 4.
        if (held || (inputs.pointerOnEdge && now - *m_edgeSince >= showDelay)) {
            m_showing = true;
        }
    } else if (!active && now - std::max(*m_quietSince, graceEnd) >= hideDelay) {
        // Rule 5.
        m_showing = false;
    }

    AutoHideResult result;
    result.showing = m_showing;
    if (m_showing && !active) {
        result.deadline = std::max(*m_quietSince, graceEnd) + hideDelay;
    } else if (!m_showing && inputs.pointerOnEdge) {
        result.deadline = *m_edgeSince + showDelay;
    }
    if (result.deadline && *result.deadline < now) {
        result.deadline = now;
    }
    return result;
}

} // namespace Wobbledock
