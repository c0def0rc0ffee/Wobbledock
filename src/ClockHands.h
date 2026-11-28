/**
 * <summary>
 * Where a clock's two hands point for a given time, and how long to wait
 * before looking at the time again. Arithmetic only: the time is handed in.
 * </summary>
 * <remarks>
 * PLAN.md section 21.5, rules B and C. Angles are in degrees, clockwise,
 * from straight up, and are always from 0 up to but not reaching 360. The
 * face has no second hand, so it changes once a minute; it looks at the
 * time more often than that only so that it is never long behind after the
 * machine has been asleep, during which Qt's timers are understood not to
 * count the time; that has not been tested here.
 * </remarks>
 */
#pragma once

namespace Wobbledock {

/** <summary>The arithmetic of a clock face with an hour hand and a minute hand.</summary> */
struct ClockHands {
    /**
     * <summary>Where the minute hand points.</summary>
     * <param name="minute">The minute. Any whole number; taken as its remainder on division by 60, made 0 to 59.</param>
     * <returns>Six degrees for each minute.</returns>
     */
    static double minuteAngle(int minute);

    /**
     * <summary>Where the hour hand points.</summary>
     * <param name="hour">The hour. Any whole number; taken on a twelve hour face, so 13 is 1 and -1 is 11.</param>
     * <param name="minute">The minute, taken as for the minute hand.</param>
     * <returns>Thirty degrees for each hour and half a degree for each minute past it.</returns>
     */
    static double hourAngle(int hour, int minute);

    /**
     * <summary>How long until the next whole minute.</summary>
     * <param name="millisecondsSinceEpoch">A moment, as thousandths of a second since the start of 1970.</param>
     * <returns>From 1 to 60000 thousandths of a second; 60000 when the moment is exactly on a minute.</returns>
     */
    static long long waitForNextMinute(long long millisecondsSinceEpoch);

    /**
     * <summary>How long until the clock should look at the time again.</summary>
     * <param name="millisecondsSinceEpoch">The moment of this look.</param>
     * <returns>The wait until the next whole minute, or 10000 if that is less: on every minute as it turns, and never more than ten seconds.</returns>
     */
    static long long waitForNextLook(long long millisecondsSinceEpoch);
};

} // namespace Wobbledock
