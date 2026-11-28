/**
 * <summary>Implementation of the QML bridge to ZoomCurve.</summary>
 * <remarks>See DockLayout.h. The only decisions made here are when to fit, what "no pointer" means, and when the row's room has to be worked out again.</remarks>
 */
#include "DockLayout.h"

#include "ZoomCurve.h"

#include <cmath>
#include <optional>

DockLayout::DockLayout(QObject *parent)
    : QObject(parent)
{
    connect(this, &DockLayout::inputsChanged, this, &DockLayout::recalculate);
    recalculate();
}

void DockLayout::recalculate()
{
    Wobbledock::ZoomParams params;
    params.count = m_count;
    params.base = m_base;
    params.max = m_max;
    params.gap = m_gap;
    params.spread = m_spread;
    if (m_available > 0.0) {
        params = Wobbledock::ZoomCurve::fitToWidth(params, m_available);
    }

    const std::optional<double> pointer = std::isfinite(m_pointer) ? std::optional<double>(m_pointer) : std::nullopt;
    const Wobbledock::ZoomLayout layout = Wobbledock::ZoomCurve::layout(params, pointer, m_engagement);

    m_sizes.clear();
    m_lefts.clear();
    m_sizes.reserve(static_cast<qsizetype>(layout.icons.size()));
    m_lefts.reserve(static_cast<qsizetype>(layout.icons.size()));
    qreal largest = params.base;
    for (const Wobbledock::IconPlacement &icon : layout.icons) {
        m_sizes.append(icon.size);
        m_lefts.append(icon.left);
        largest = std::max(largest, icon.size);
    }
    m_rowLeft = layout.left;
    m_rowWidth = layout.width;
    m_largest = largest;
    m_restingWidth = Wobbledock::ZoomCurve::restingWidth(params);
    m_effectiveBase = params.base;
    m_effectiveMax = std::max(params.max, params.base);
    // Only when the row itself has changed, never for the pointer alone.
    if (params.count != m_roomCount || params.base != m_roomBase || params.max != m_roomMax || params.gap != m_roomGap
        || params.spread != m_roomSpread) {
        m_roomCount = params.count;
        m_roomBase = params.base;
        m_roomMax = params.max;
        m_roomGap = params.gap;
        m_roomSpread = params.spread;
        m_room = Wobbledock::ZoomCurve::room(params);
    }
    m_start = Wobbledock::ZoomCurve::startAlong(m_surfaceWidth, m_restingWidth, m_position, m_room, m_clear);
    Q_EMIT layoutChanged();
}
