/**
 * <summary>
 * The rules that decide whether an autohiding dock should be showing.
 * </summary>
 * <remarks>
 * Pure C++ with no window, timer or clock of its own, so it can be tested by
 * itself: the caller says what is happening and what time it is. PLAN.md
 * section 11.4 is the specification, and tests/tst_autohide.cpp is written
 * from that section alone. The caller's part is to call update whenever an
 * input changes and whenever the deadline last returned arrives.
 * </remarks>
 */
#pragma once

#include <optional>

namespace Wobbledock {

/** <summary>What is happening at the moment of a call. Taken to stay so until the next call.</summary> */
struct AutoHideInputs {
    /** <summary>True only when the dock's mode is autohide. When false the dock always shows.</summary> */
    bool enabled = false;
    /** <summary>The pointer is over the visible dock.</summary> */
    bool pointerOverDock = false;
    /** <summary>The pointer is on the strip along the screen edge where the hidden dock waits.</summary> */
    bool pointerOnEdge = false;
    /** <summary>The right click menu is showing.</summary> */
    bool menuOpen = false;
    /** <summary>An icon is being dragged.</summary> */
    bool dragging = false;
    /**
     * <summary>How long the pointer must rest on the edge before a hidden dock shows, in milliseconds.</summary>
     * <remarks>
     * Since 3.6.0 a setting of the dock, so it is an input and not a
     * constant. Read afresh at every call and timed from the start of the
     * present run on the edge, so a change during a wait moves that wait's
     * end. Below zero counts as zero. Defaults to revealDelayMs.
     * </remarks>
     */
    long long showDelayMs = 150;
    /**
     * <summary>How long the dock must be out of use before it hides, in milliseconds.</summary>
     * <remarks>A setting since 3.6.0, read afresh at every call as showDelayMs is. Below zero counts as zero. Defaults to hideDelayMs.</remarks>
     */
    long long hideDelayMs = 600;
};

/** <summary>The answer to one call.</summary> */
struct AutoHideResult {
    /** <summary>Whether the dock should be showing.</summary> */
    bool showing = true;
    /**
     * <summary>
     * The time, in the caller's milliseconds, at which the answer would
     * change if no input changed. Empty when it would never change by
     * itself.
     * </summary>
     */
    std::optional<long long> deadline;
};

/**
 * <summary>The autohide state machine. One object per dock surface.</summary>
 * <remarks>
 * Before any call the dock counts as showing. Time never goes backwards: a
 * call with an earlier time than the one before is treated as happening at
 * the same moment as the one before.
 * </remarks>
 */
class AutoHide
{
public:
    /** <summary>How long the dock shows after a start before the hiding rules apply, in milliseconds.</summary> */
    static constexpr long long graceMs = 1500;
    /** <summary>How long the dock must be out of use before it hides, in milliseconds, unless the caller says otherwise.</summary> */
    static constexpr long long hideDelayMs = 600;
    /** <summary>How long the pointer must rest on the edge before a hidden dock shows, in milliseconds, unless the caller says otherwise.</summary> */
    static constexpr long long revealDelayMs = 150;

    /**
     * <summary>Takes the current inputs and time, and says whether the dock should be showing.</summary>
     * <param name="inputs">What is happening now.</param>
     * <param name="nowMs">The time now, in milliseconds on any clock that does not jump.</param>
     * <returns>Whether to show, and when to call again if nothing changes first.</returns>
     */
    AutoHideResult update(const AutoHideInputs &inputs, long long nowMs);

private:
    bool m_hasTime = false;
    long long m_time = 0;
    bool m_wasEnabled = false;
    long long m_start = 0;
    bool m_showing = true;
    std::optional<long long> m_quietSince;
    std::optional<long long> m_edgeSince;
};

} // namespace Wobbledock
