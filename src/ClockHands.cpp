/**
 * <summary>The hands of a clock face and when to look at the time: see ClockHands.h and PLAN.md section 21.5 rules B and C.</summary>
 */
#include "ClockHands.h"

#include <algorithm>

namespace Wobbledock {

namespace {

/**
 * <summary>The remainder of a division, made never negative.</summary>
 * <param name="value">Any whole number.</param>
 * <param name="by">What to divide by, above 0.</param>
 * <returns>From 0 to by - 1.</returns>
 */
long long wrapped(long long value, long long by)
{
    const long long rest = value % by;
    return rest < 0 ? rest + by : rest;
}

} // namespace

double ClockHands::minuteAngle(int minute)
{
    return static_cast<double>(wrapped(minute, 60)) * 6.0;
}

double ClockHands::hourAngle(int hour, int minute)
{
    return static_cast<double>(wrapped(hour, 12)) * 30.0 + static_cast<double>(wrapped(minute, 60)) * 0.5;
}

long long ClockHands::waitForNextMinute(long long millisecondsSinceEpoch)
{
    return 60000 - wrapped(millisecondsSinceEpoch, 60000);
}

long long ClockHands::waitForNextLook(long long millisecondsSinceEpoch)
{
    return std::min<long long>(10000, waitForNextMinute(millisecondsSinceEpoch));
}

} // namespace Wobbledock
