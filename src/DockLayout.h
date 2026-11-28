/**
 * <summary>
 * The bridge between QML and ZoomCurve: QML sets the row, the pointer and
 * where the row is to sit along its surface, and reads back each icon's
 * size and position and where the row starts.
 * </summary>
 * <remarks>
 * Holds no logic of its own beyond fitting the row to the space available,
 * calling ZoomCurve, and keeping the row's room from one call to the next so
 * that it is worked out only when the row changes; anything worth testing
 * belongs in ZoomCurve. The
 * layout is recalculated every time any one input changes, with no
 * batching. During a steady zoom only the pointer changes, so that is once
 * per frame; while the zoom is opening or closing the engagement changes as
 * well, so it is twice. Setting several inputs at once costs one
 * recalculation each.
 * </remarks>
 */
#pragma once

#include <QList>
#include <QObject>
#include <QtQml/qqmlregistration.h>

/**
 * <summary>A zoomable row of icons, exposed to QML as DockLayout.</summary>
 * <remarks>
 * Icon positions are in resting row coordinates, as in ZoomCurve: zero is
 * the left end of the row at rest. The one exception is start, which is
 * where that zero sits on the surface; the QML side adds it to the rest.
 * A pointer that is not a finite number means there is no pointer.
 * </remarks>
 */
class DockLayout : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    /** <summary>Number of icons.</summary> */
    Q_PROPERTY(int count MEMBER m_count NOTIFY inputsChanged)
    /** <summary>Configured icon size at rest. May be reduced to fit, see effectiveBase.</summary> */
    Q_PROPERTY(qreal baseSize MEMBER m_base NOTIFY inputsChanged)
    /** <summary>Configured icon size under the pointer.</summary> */
    Q_PROPERTY(qreal maxSize MEMBER m_max NOTIFY inputsChanged)
    /** <summary>Fixed space between icons.</summary> */
    Q_PROPERTY(qreal gap MEMBER m_gap NOTIFY inputsChanged)
    /** <summary>Distance from the pointer at which an icon is back at rest.</summary> */
    Q_PROPERTY(qreal spread MEMBER m_spread NOTIFY inputsChanged)
    /** <summary>Width the resting row may use. Zero or less switches fitting off.</summary> */
    Q_PROPERTY(qreal available MEMBER m_available NOTIFY inputsChanged)
    /** <summary>Pointer position along the row, in resting row coordinates. NaN for none.</summary> */
    Q_PROPERTY(qreal pointer MEMBER m_pointer NOTIFY inputsChanged)
    /** <summary>How far the zoom is engaged, 0 to 1. Animated by QML.</summary> */
    Q_PROPERTY(qreal engagement MEMBER m_engagement NOTIFY inputsChanged)

    /** <summary>Size of each icon, in order.</summary> */
    Q_PROPERTY(QList<qreal> sizes READ sizes NOTIFY layoutChanged)
    /** <summary>Left edge of each icon, in order.</summary> */
    Q_PROPERTY(QList<qreal> lefts READ lefts NOTIFY layoutChanged)
    /** <summary>Left edge of the whole row.</summary> */
    Q_PROPERTY(qreal rowLeft READ rowLeft NOTIFY layoutChanged)
    /** <summary>Width of the whole row as currently zoomed.</summary> */
    Q_PROPERTY(qreal rowWidth READ rowWidth NOTIFY layoutChanged)
    /** <summary>Size of the biggest icon right now. Equals effectiveBase at rest.</summary> */
    Q_PROPERTY(qreal largestSize READ largestSize NOTIFY layoutChanged)
    /** <summary>Width of the row at rest, after fitting.</summary> */
    Q_PROPERTY(qreal restingWidth READ restingWidth NOTIFY layoutChanged)
    /** <summary>Icon size at rest after fitting to the space available.</summary> */
    Q_PROPERTY(qreal effectiveBase READ effectiveBase NOTIFY layoutChanged)
    /** <summary>Icon size under the pointer after fitting.</summary> */
    Q_PROPERTY(qreal effectiveMax READ effectiveMax NOTIFY layoutChanged)
    /** <summary>Width of the surface the row sits on, in pixels. Used only to place the row along it.</summary> */
    Q_PROPERTY(qreal surfaceWidth MEMBER m_surfaceWidth NOTIFY inputsChanged)
    /** <summary>Where the row sits along the surface: 0 for the left end, 100 for the right, 50 for the middle.</summary> */
    Q_PROPERTY(qreal position MEMBER m_position NOTIFY inputsChanged)
    /** <summary>Clear screen always kept beyond the room at each end, in pixels.</summary> */
    Q_PROPERTY(qreal clear MEMBER m_clear NOTIFY inputsChanged)
    /** <summary>Where the left end of the resting row sits on the surface, a whole number of pixels: ZoomCurve::startAlong for the inputs above and the room below. The middle when position is 50.</summary> */
    Q_PROPERTY(qreal start READ start NOTIFY layoutChanged)
    /** <summary>Room the row needs kept at each end of it, so that neither the zoom nor a drag's gap runs off the screen. For the row after fitting; it does not change with the pointer.</summary> */
    Q_PROPERTY(qreal room READ room NOTIFY layoutChanged)

public:
    /**
     * <summary>Creates an empty row and wires every input to a recalculation.</summary>
     * <param name="parent">Usual QObject parent.</param>
     */
    explicit DockLayout(QObject *parent = nullptr);

    QList<qreal> sizes() const { return m_sizes; }
    QList<qreal> lefts() const { return m_lefts; }
    qreal rowLeft() const { return m_rowLeft; }
    qreal rowWidth() const { return m_rowWidth; }
    qreal largestSize() const { return m_largest; }
    qreal restingWidth() const { return m_restingWidth; }
    qreal effectiveBase() const { return m_effectiveBase; }
    qreal effectiveMax() const { return m_effectiveMax; }
    /** <summary>The room property's value.</summary> */
    qreal room() const { return m_room; }
    /** <summary>The start property's value.</summary> */
    qreal start() const { return m_start; }

Q_SIGNALS:
    /** <summary>Any input property changed.</summary> */
    void inputsChanged();
    /** <summary>The outputs were recalculated. One signal for all of them, so QML rebinds once.</summary> */
    void layoutChanged();

private:
    /** <summary>Fits the row, asks ZoomCurve for the layout and publishes it.</summary> */
    void recalculate();

    int m_count = 0;
    qreal m_base = 48.0;
    qreal m_max = 96.0;
    qreal m_gap = 8.0;
    qreal m_spread = 160.0;
    qreal m_available = 0.0;
    qreal m_pointer = qQNaN();
    qreal m_engagement = 0.0;

    QList<qreal> m_sizes;
    QList<qreal> m_lefts;
    qreal m_rowLeft = 0.0;
    qreal m_rowWidth = 0.0;
    qreal m_largest = 48.0;
    qreal m_restingWidth = 0.0;
    qreal m_effectiveBase = 48.0;
    qreal m_effectiveMax = 96.0;
    /** <summary>Room kept at each end of the row, for the row described by the five members below.</summary> */
    qreal m_room = 0.0;
    /** <summary>Width of the surface the row sits on.</summary> */
    qreal m_surfaceWidth = 0.0;
    /** <summary>Where the row sits along the surface, 0 to 100.</summary> */
    qreal m_position = 50.0;
    /** <summary>Clear screen kept beyond the room at each end.</summary> */
    qreal m_clear = 0.0;
    /** <summary>Where the resting row starts on the surface.</summary> */
    qreal m_start = 0.0;
    /**
     * <summary>The count of the row the room was last worked out for; -1 before the first time.</summary>
     * <remarks>With the four members below it says which row m_room belongs to. Working the room out lays the row out once for every pixel of its width, far too much to do on every frame, and the pointer does not change it.</remarks>
     */
    int m_roomCount = -1;
    /** <summary>That row's base size.</summary> */
    qreal m_roomBase = 0.0;
    /** <summary>That row's largest size.</summary> */
    qreal m_roomMax = 0.0;
    /** <summary>That row's gap.</summary> */
    qreal m_roomGap = 0.0;
    /** <summary>That row's spread.</summary> */
    qreal m_roomSpread = 0.0;
};
