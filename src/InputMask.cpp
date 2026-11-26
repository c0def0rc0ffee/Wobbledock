/**
 * <summary>Implementation of the input region helper.</summary>
 * <remarks>See InputMask.h for why the region matters and why an empty list is ignored.</remarks>
 */
#include "InputMask.h"

#include <QRectF>

namespace {
/** <summary>Running total of masks sent to the compositor, for the frame meter's report.</summary> */
int s_applyCount = 0;
}

InputMask::InputMask(QObject *parent)
    : QObject(parent)
{
}

void InputMask::setWindow(QQuickWindow *window)
{
    if (m_window == window) {
        return;
    }
    m_window = window;
    m_lastRegion = QRegion();
    Q_EMIT windowChanged();
    apply();
}

void InputMask::setRects(const QVariantList &rects)
{
    if (m_rects == rects) {
        return;
    }
    m_rects = rects;
    Q_EMIT rectsChanged();
    apply();
}

int InputMask::applyCount()
{
    return s_applyCount;
}

void InputMask::apply()
{
    if (!m_window || m_rects.isEmpty()) {
        return;
    }

    QRegion region;
    for (const QVariant &value : std::as_const(m_rects)) {
        const QRect rect = value.toRectF().toAlignedRect();
        if (rect.isValid()) {
            region += rect;
        }
    }
    if (region.isEmpty() || region == m_lastRegion) {
        return;
    }

    m_lastRegion = region;
    m_window->setMask(region);
    ++s_applyCount;
}
