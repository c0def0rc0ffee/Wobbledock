/**
 * <summary>Implementation of the QML bridge to ZoomCurve.</summary>
 * <remarks>See DockLayout.h. The only decisions made here are when to fit and what "no pointer" means.</remarks>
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
    Q_EMIT layoutChanged();
}
