/**
 * <summary>
 * Measures how long the dock takes between frames, so animation smoothness
 * is a number in JOURNAL.md and not an opinion.
 * </summary>
 * <remarks>
 * Only active when the environment variable WOBBLEDOCK_FRAMELOG is set. It
 * records the time between one frame reaching the screen and the next, and
 * prints a summary when asked. Gaps longer than a quarter of a second are
 * counted as idle time, not as slow frames, because the dock draws nothing
 * at all when nothing is moving.
 * </remarks>
 */
#pragma once

#include <QElapsedTimer>
#include <QList>
#include <QObject>

class QQuickWindow;

/** <summary>Collects frame intervals from one window and reports them.</summary> */
class FrameMeter : public QObject
{
    Q_OBJECT

public:
    /**
     * <summary>Starts listening to a window's frames.</summary>
     * <param name="window">The window to measure. Must outlive this object.</param>
     * <param name="parent">Usual QObject parent.</param>
     */
    explicit FrameMeter(QQuickWindow *window, QObject *parent = nullptr);

    /** <summary>Whether the environment asks for frame logging.</summary> */
    static bool wanted();

    /** <summary>Prints one "FRAMES" line: count, mean, median, 95th centile and worst interval in milliseconds.</summary> */
    void report() const;

private:
    /** <summary>Called once per frame shown. Stores the gap since the previous one.</summary> */
    void onFrameSwapped();

    QElapsedTimer m_timer;
    qint64 m_last = -1;
    QList<double> m_intervals;
    int m_idleGaps = 0;
};
