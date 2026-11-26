/**
 * <summary>
 * Gives one icon its swing in QML: QML pushes it and tells it how much time
 * has passed, and reads the angle to draw.
 * </summary>
 * <remarks>
 * All the motion is Wobbledock::Swing, which is tested by itself. This class
 * adds only what that one deliberately leaves out: somewhere to hold the
 * four numbers, which come from the settings (PLAN.md section 12.11) and
 * are taken up the next time the icon is still; a cap on the time given in
 * one go, so that a pause in drawing does not arrive as one great leap; and
 * a fade that brings any swing to rest within a fixed time of its last
 * push, however gently it has been set to settle. It has no timer; the icon
 * advances it once per drawn frame while it is moving.
 * </remarks>
 */
#pragma once

#include "Swing.h"

#include <QObject>
#include <QtQml/qqmlregistration.h>

/** <summary>One icon's swing, exposed to QML as SwingController.</summary> */
class SwingController : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    /** <summary>Time for one full swing with no damping, in milliseconds. From the settings.</summary> */
    Q_PROPERTY(qreal periodMs MEMBER m_periodMs NOTIFY shapeChanged)
    /** <summary>How soon it settles. From the settings.</summary> */
    Q_PROPERTY(qreal damping MEMBER m_damping NOTIFY shapeChanged)
    /** <summary>The lean one push would reach with no damping, in degrees. From the settings.</summary> */
    Q_PROPERTY(qreal kickDegrees MEMBER m_kickDegrees NOTIFY shapeChanged)
    /** <summary>The furthest it may ever lean, in degrees. From the settings.</summary> */
    Q_PROPERTY(qreal maxDegrees MEMBER m_maxDegrees NOTIFY shapeChanged)
    /** <summary>The lean to draw now, in degrees, positive to the right.</summary> */
    Q_PROPERTY(qreal angle READ angle NOTIFY angleChanged)
    /** <summary>True while the icon is upright and still. The icon stops asking for frames when this is true.</summary> */
    Q_PROPERTY(bool atRest READ atRest NOTIFY atRestChanged)

public:
    /** <summary>Longest stretch of time taken in one advance, in milliseconds.</summary> */
    static constexpr double longestStepMs = 50.0;
    /** <summary>How long after its last push a swing is drawn at full strength, in milliseconds.</summary> */
    static constexpr double fadeStartMs = 4000.0;
    /**
     * <summary>How long after its last push a swing is brought to rest, in milliseconds.</summary>
     * <remarks>
     * With gentle settling and a slow swing the motion itself can go on for
     * well over a minute. Decoration that keeps moving that long after the
     * pointer has gone is a nuisance to some people and a real problem for
     * others, so between fadeStartMs and this the drawn lean is eased down
     * to nothing and the swing is then stopped. At the default settings a
     * swing has settled by itself long before the fade begins.
     * </remarks>
     */
    static constexpr double fadeEndMs = 6000.0;

    /**
     * <summary>Makes a swing at rest. Its four numbers are set from QML, which takes them from the settings.</summary>
     * <param name="parent">Usual QObject parent.</param>
     */
    explicit SwingController(QObject *parent = nullptr);

    /**
     * <summary>The lean to draw: the swing's own angle, eased towards zero once the fade has begun.</summary>
     */
    qreal angle() const;
    bool atRest() const { return m_swing.atRest(); }

    /**
     * <summary>Pushes the icon.</summary>
     * <param name="direction">Above zero pushes to the right, below zero to the left.</param>
     */
    Q_INVOKABLE void kick(qreal direction);

    /**
     * <summary>Moves the swing on by the time since the last drawn frame.</summary>
     * <param name="dtMs">Milliseconds since the previous frame. Anything above longestStepMs is taken as longestStepMs.</param>
     */
    Q_INVOKABLE void advance(qreal dtMs);

Q_SIGNALS:
    /** <summary>The angle to draw changed.</summary> */
    void angleChanged();
    /** <summary>The icon started or stopped moving.</summary> */
    void atRestChanged();
    /** <summary>One of the four numbers changed.</summary> */
    void shapeChanged();

private:
    /** <summary>Announces whichever of the angle and the rest state changed since the given values.</summary> */
    void announce(double angleBefore, bool restBefore);

    /**
     * <summary>Takes up changed numbers, but only while the icon is still.</summary>
     * <remarks>
     * A swing cannot change shape in mid air without a jump, so a change is
     * held until the icon is next at rest. Called when a number changes and
     * again whenever the icon comes to rest.
     * </remarks>
     */
    void reshapeIfStill();

    // Placeholders only, equal to the settings' defaults, in case the element
    // is ever used without being bound. In the dock every one of these is
    // bound to the settings object by DockIcon.qml.
    qreal m_periodMs = 700.0;
    qreal m_damping = 0.18;
    qreal m_kickDegrees = 14.0;
    qreal m_maxDegrees = 16.0;
    /** <summary>True when the numbers have changed since the swing was last made from them.</summary> */
    bool m_stale = false;
    /** <summary>Milliseconds of motion since the last push. Drives the fade.</summary> */
    double m_sinceKickMs = 0.0;
    Wobbledock::Swing m_swing;
};
