/**
 * <summary>
 * Implementation of the zoom mathematics declared in ZoomCurve.h.
 * </summary>
 * <remarks>
 * PLAN.md section 5.3 is the specification and every branch here maps to a
 * sentence in it. Standard library only, on purpose: the tests link this
 * file without Qt Quick.
 * </remarks>
 */
#include "ZoomCurve.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace Wobbledock {

namespace {

/**
 * <summary>The fall off curve: 1 under the pointer, 0 at the spread distance and beyond.</summary>
 * <param name="t">Distance from the pointer divided by the spread. Never negative.</param>
 * <returns>Cosine squared of a quarter turn scaled by t, or 0 when t is 1 or more.</returns>
 */
double fallOff(double t)
{
    if (t >= 1.0) {
        return 0.0;
    }
    const double c = std::cos(std::numbers::pi * t / 2.0);
    return c * c;
}

} // namespace

double ZoomCurve::restingWidth(const ZoomParams &params)
{
    if (params.count <= 0) {
        return 0.0;
    }
    return params.count * params.base + (params.count - 1) * params.gap;
}

double ZoomCurve::restingCentre(const ZoomParams &params, int index)
{
    return index * (params.base + params.gap) + params.base / 2.0;
}

ZoomLayout ZoomCurve::layout(const ZoomParams &params, std::optional<double> pointer, double engagement)
{
    ZoomLayout result;
    const int count = std::max(params.count, 0);
    if (count == 0) {
        return result;
    }

    const double base = params.base;
    const double max = std::max(params.max, base);
    // A value that is not a number fails both comparisons in clamp, so it is
    // caught first and treated as no engagement.
    const double engaged = std::isnan(engagement) ? 0.0 : std::clamp(engagement, 0.0, 1.0);
    const bool zooming = pointer.has_value() && std::isfinite(*pointer) && params.spread > 0.0 && engaged > 0.0 && max > base;

    result.icons.resize(count);
    double cursor = 0.0;
    for (int i = 0; i < count; ++i) {
        double size = base;
        if (zooming) {
            const double t = std::abs(restingCentre(params, i) - *pointer) / params.spread;
            size = base + (max - base) * engaged * fallOff(t);
        }
        result.icons[i].left = cursor;
        result.icons[i].size = size;
        cursor += size + params.gap;
    }
    result.width = cursor - params.gap;

    if (!zooming) {
        return result;
    }

    // Anchor: find where the point under the pointer has moved to in the
    // zoomed row laid out from zero, then slide the whole row back by the
    // difference.
    const double p = *pointer;
    const double resting = restingWidth(params);
    double shift = 0.0;
    if (p <= 0.0) {
        // Left of the row: the row's left end stays where it was.
        shift = 0.0;
    } else if (p >= resting) {
        // Right of the row: the row's right end stays where it was.
        shift = resting - result.width;
    } else {
        const double pitch = base + params.gap;
        const int k = std::clamp(static_cast<int>(std::floor(p / pitch)), 0, count - 1);
        const double within = p - k * pitch;
        double moved = result.icons[k].left;
        if (within <= base) {
            const double u = base > 0.0 ? within / base : 0.0;
            moved += u * result.icons[k].size;
        } else {
            // Over the gap after icon k. Gaps keep their width, so the
            // offset into the gap carries over unchanged.
            moved += result.icons[k].size + (within - base);
        }
        shift = p - moved;
    }

    for (IconPlacement &icon : result.icons) {
        icon.left += shift;
    }
    result.left = shift;
    return result;
}

ZoomParams ZoomCurve::fitToWidth(const ZoomParams &params, double available)
{
    if (params.count <= 0 || restingWidth(params) <= available) {
        return params;
    }

    ZoomParams fitted = params;
    const double ratio = params.base > 0.0 ? std::max(params.max, params.base) / params.base : 1.0;
    const double exact = (available - (params.count - 1) * params.gap) / params.count;
    // Never grow an icon to reach the floor: a base already under the floor
    // is left as it is.
    fitted.base = std::min(params.base, std::max(minimumBase, exact));
    fitted.max = fitted.base * ratio;
    return fitted;
}

double ZoomCurve::reach(const ZoomParams &params)
{
    if (params.count <= 0 || !(params.max > params.base) || !(params.spread > 0.0)) {
        return 0.0;
    }
    const double resting = restingWidth(params);
    double furthest = 0.0;
    for (double pointer = 0.0; pointer < resting; pointer += 1.0) {
        furthest = std::max(furthest, -layout(params, pointer, 1.0).left);
    }
    furthest = std::max(furthest, -layout(params, resting, 1.0).left);
    return std::ceil(furthest) + 1.0;
}

double ZoomCurve::room(const ZoomParams &params)
{
    if (params.count <= 0) {
        return 0.0;
    }
    return std::max(reach(params), std::ceil((params.base + params.gap) / 2.0));
}

double ZoomCurve::startAlong(double surfaceWidth, double restingWidth, double position, double room, double clear)
{
    const double lowest = clear + room;
    const double highest = surfaceWidth - restingWidth - clear - room;
    if (!(highest > lowest)) {
        return std::round((surfaceWidth - restingWidth) / 2.0);
    }
    const double along = std::clamp(position, 0.0, 100.0);
    if (along == 50.0) {
        // Said outright, so that no rounding of the sum can ever move a dock
        // that was left in the middle.
        return std::round((surfaceWidth - restingWidth) / 2.0);
    }
    return std::round(lowest + (highest - lowest) * along / 100.0);
}

} // namespace Wobbledock
