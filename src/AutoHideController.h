/**
 * <summary>
 * Connects the autohide rules to the running dock: QML tells it what the
 * pointer is doing, and it says whether the dock should be showing.
 * </summary>
 * <remarks>
 * All the decisions are made by Wobbledock::AutoHide, which is tested by
 * itself. This class adds only what that one deliberately leaves out: a
 * clock, and one timer that fires at the moment the rules say the answer
 * could change with no further input. It never polls.
 * </remarks>
 */
#pragma once

#include "AutoHide.h"

#include <QElapsedTimer>
#include <QObject>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

/**
 * <summary>
 * What QML uses for autohide: it sets the five input properties as the
 * pointer, the menu and a drag change, binds the two delays to the dock's
 * settings, and reads "showing".
 * </summary>
 * <remarks>
 * Setting any input asks the rules for a fresh answer at once. Nothing else
 * needs calling, except restart(), which begins the grace period again when
 * the dock is moved to another screen or edge.
 * </remarks>
 */
class AutoHideController : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    /** <summary>True only when the dock's mode is autohide. When false the dock always shows.</summary> */
    Q_PROPERTY(bool enabled MEMBER m_enabled NOTIFY inputsChanged)
    /** <summary>The pointer is over the visible dock.</summary> */
    Q_PROPERTY(bool pointerOverDock MEMBER m_pointerOverDock NOTIFY inputsChanged)
    /** <summary>The pointer is on the strip along the screen edge.</summary> */
    Q_PROPERTY(bool pointerOnEdge MEMBER m_pointerOnEdge NOTIFY inputsChanged)
    /** <summary>The right click menu is showing.</summary> */
    Q_PROPERTY(bool menuOpen MEMBER m_menuOpen NOTIFY inputsChanged)
    /** <summary>An icon is being dragged.</summary> */
    Q_PROPERTY(bool dragging MEMBER m_dragging NOTIFY inputsChanged)
    /** <summary>How long the pointer must rest on the edge before a hidden dock shows, in milliseconds. From the dock's settings; 150 until set.</summary> */
    Q_PROPERTY(int showDelay MEMBER m_showDelay NOTIFY inputsChanged)
    /** <summary>How long the dock must be out of use before it hides, in milliseconds. From the dock's settings; 600 until set.</summary> */
    Q_PROPERTY(int hideDelay MEMBER m_hideDelay NOTIFY inputsChanged)
    /** <summary>Whether the dock should be showing right now.</summary> */
    Q_PROPERTY(bool showing READ showing NOTIFY showingChanged)

public:
    /**
     * <summary>Creates a controller that is not enabled, so the dock shows.</summary>
     * <param name="parent">Usual QObject parent.</param>
     */
    explicit AutoHideController(QObject *parent = nullptr);

    bool showing() const { return m_showing; }

    /**
     * <summary>Begins again as if the dock had just appeared.</summary>
     * <remarks>
     * For when the surface is re-created on another screen or edge: the
     * dock shows for the grace period in its new place before hiding.
     * </remarks>
     */
    Q_INVOKABLE void restart();

Q_SIGNALS:
    /** <summary>Any input property changed.</summary> */
    void inputsChanged();
    /** <summary>The answer changed.</summary> */
    void showingChanged();

private:
    /** <summary>Asks the rules for the answer now, publishes it and sets the timer for the next deadline.</summary> */
    void evaluate();

    Wobbledock::AutoHide m_rules;
    QElapsedTimer m_clock;
    QTimer m_deadline;
    bool m_enabled = false;
    bool m_pointerOverDock = false;
    bool m_pointerOnEdge = false;
    bool m_menuOpen = false;
    bool m_dragging = false;
    int m_showDelay = static_cast<int>(Wobbledock::AutoHide::revealDelayMs);
    int m_hideDelay = static_cast<int>(Wobbledock::AutoHide::hideDelayMs);
    bool m_showing = true;
};
