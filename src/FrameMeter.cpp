/**
 * <summary>Implementation of the frame interval meter.</summary>
 * <remarks>See FrameMeter.h for what counts as a frame and what counts as idle.</remarks>
 */
#include "FrameMeter.h"

#include "InputMask.h"

#include <QQuickWindow>

#include <algorithm>
#include <numeric>

namespace {
/** <summary>A gap longer than this is the dock sitting idle, not a slow frame.</summary> */
constexpr double idleThresholdMs = 250.0;
}

FrameMeter::FrameMeter(QQuickWindow *window, QObject *parent)
    : QObject(parent)
{
    m_timer.start();
    connect(window, &QQuickWindow::frameSwapped, this, &FrameMeter::onFrameSwapped, Qt::DirectConnection);
}

bool FrameMeter::wanted()
{
    return qEnvironmentVariableIsSet("WOBBLEDOCK_FRAMELOG");
}

void FrameMeter::onFrameSwapped()
{
    const qint64 now = m_timer.nsecsElapsed();
    if (m_last >= 0) {
        const double ms = (now - m_last) / 1.0e6;
        if (ms > idleThresholdMs) {
            ++m_idleGaps;
        } else {
            m_intervals.append(ms);
        }
    }
    m_last = now;
}

void FrameMeter::report() const
{
    if (m_intervals.isEmpty()) {
        qInfo("FRAMES count=0 idleGaps=%d maskUpdates=%d", m_idleGaps, InputMask::applyCount());
        return;
    }
    QList<double> sorted = m_intervals;
    std::sort(sorted.begin(), sorted.end());
    const double mean = std::accumulate(sorted.cbegin(), sorted.cend(), 0.0) / sorted.size();
    const double median = sorted.at(sorted.size() / 2);
    const double p95 = sorted.at(std::min<qsizetype>(sorted.size() - 1, sorted.size() * 95 / 100));
    const int over20 = static_cast<int>(std::count_if(sorted.cbegin(), sorted.cend(), [](double v) { return v > 20.0; }));
    qInfo("FRAMES count=%lld meanMs=%.2f medianMs=%.2f p95Ms=%.2f worstMs=%.2f over20Ms=%d idleGaps=%d maskUpdates=%d",
          static_cast<long long>(sorted.size()), mean, median, p95, sorted.last(), over20, m_idleGaps, InputMask::applyCount());
}
