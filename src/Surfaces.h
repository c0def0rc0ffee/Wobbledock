/**
 * <summary>
 * Gives each dock's window what QML cannot make for it: a screen follower of
 * its own, which puts the window on the screen its dock's settings name and
 * moves it when they change.
 * </summary>
 * <remarks>
 * PLAN.md section 19.10. There is one window for each dock in use, made and
 * taken away by Root.qml as docks are added and removed. Each window calls
 * attach() once, as it is made. The follower is the window's child, so it
 * ends with the window and nothing is left behind when a dock goes.
 * </remarks>
 */
#pragma once

#include <QList>
#include <QObject>
#include <QPointer>

class QQuickWindow;

/**
 * <summary>What QML calls to hand a dock's window over to a screen follower.</summary>
 * <remarks>Also remembers the windows it was given, in order, so that the options used for measuring and for pictures can act on the first.</remarks>
 */
class Surfaces : public QObject
{
    Q_OBJECT

public:
    /**
     * <summary>Creates the object with no windows yet.</summary>
     * <param name="parent">Usual QObject parent.</param>
     */
    explicit Surfaces(QObject *parent = nullptr);

    /**
     * <summary>Puts a dock's window in the care of a screen follower of its own.</summary>
     * <param name="window">The dock's window, made hidden; the follower shows it once it knows the screen.</param>
     * <param name="settings">The dock's settings object, whose screen and edge the follower obeys.</param>
     * <remarks>
     * The follower places the window on the settings' screen, places it
     * again when that setting changes, and makes the surface again when the
     * edge changes, since a layer shell surface cannot be anchored afresh
     * while it exists. Called with anything that is not a window and a
     * dock's settings, it does nothing.
     * </remarks>
     */
    Q_INVOKABLE void attach(QObject *window, QObject *settings);

    /**
     * <summary>The first dock's window that is still there.</summary>
     * <returns>The window, or null when there is none.</returns>
     */
    QQuickWindow *first() const;

private:
    /** <summary>Every window handed over, in order. An entry goes null when its window is destroyed.</summary> */
    QList<QPointer<QQuickWindow>> m_windows;
};
