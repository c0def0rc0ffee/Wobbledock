/**
 * <summary>Implementation of the hand over of a dock's window to its screen follower.</summary>
 * <remarks>See Surfaces.h.</remarks>
 */
#include "Surfaces.h"

#include "DockSettings.h"
#include "ScreenFollower.h"

#include <QQuickWindow>

Surfaces::Surfaces(QObject *parent)
    : QObject(parent)
{
}

void Surfaces::attach(QObject *window, QObject *settings)
{
    auto *quickWindow = qobject_cast<QQuickWindow *>(window);
    auto *dock = qobject_cast<DockSettings *>(settings);
    if (!quickWindow || !dock) {
        return;
    }
    // The window's child: it ends when the window does.
    auto *follower = new ScreenFollower(quickWindow, quickWindow);
    follower->setPreferredScreen(dock->screen());
    connect(dock, &DockSettings::screenChanged, follower, [follower, dock] {
        follower->setPreferredScreen(dock->screen());
    });
    // The surface's anchors follow the edge setting by themselves, but a
    // layer shell surface cannot be re-anchored while it exists.
    connect(dock, &DockSettings::edgeChanged, follower, &ScreenFollower::recreate);
    // Windows that have gone are forgotten, so the list does not grow with
    // every dock added and removed.
    m_windows.removeAll(QPointer<QQuickWindow>());
    m_windows.append(quickWindow);
}

QQuickWindow *Surfaces::first() const
{
    for (const QPointer<QQuickWindow> &window : m_windows) {
        if (window) {
            return window;
        }
    }
    return nullptr;
}
