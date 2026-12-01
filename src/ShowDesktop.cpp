/**
 * <summary>The show desktop button's link to KWin: see ShowDesktop.h.</summary>
 */
#include "ShowDesktop.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusVariant>

namespace {

/** <summary>KWin's bus name.</summary> */
const QString kwinService = QStringLiteral("org.kde.KWin");
/** <summary>KWin's object.</summary> */
const QString kwinPath = QStringLiteral("/KWin");
/** <summary>KWin's interface on that object.</summary> */
const QString kwinInterface = QStringLiteral("org.kde.KWin");

} // namespace

DesktopToggle::DesktopToggle(QObject *parent)
    : QObject(parent)
{
}

void DesktopToggle::setRunning(bool running)
{
    if (running == m_running) {
        return;
    }
    m_running = running;
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (m_running) {
        bus.connect(kwinService, kwinPath, kwinInterface, QStringLiteral("showingDesktopChanged"), this, SLOT(takeShowing(bool)));
        readState();
    } else {
        bus.disconnect(kwinService, kwinPath, kwinInterface, QStringLiteral("showingDesktopChanged"), this, SLOT(takeShowing(bool)));
    }
    Q_EMIT runningChanged();
}

void DesktopToggle::toggle()
{
    if (!m_running) {
        return;
    }
    QDBusMessage call = QDBusMessage::createMethodCall(kwinService, kwinPath, kwinInterface, QStringLiteral("showDesktop"));
    call << !m_showing;
    auto *watch = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(call), this);
    connect(watch, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
        if (w->isError() && !m_warned) {
            m_warned = true;
            qWarning("wobbledock: the window manager did not take the request to show the desktop; only KWin is supported");
        }
        w->deleteLater();
    });
}

void DesktopToggle::takeShowing(bool showing)
{
    if (showing == m_showing) {
        return;
    }
    m_showing = showing;
    Q_EMIT showingChanged();
}

void DesktopToggle::readState()
{
    QDBusMessage call = QDBusMessage::createMethodCall(kwinService, kwinPath, QStringLiteral("org.freedesktop.DBus.Properties"),
                                                       QStringLiteral("Get"));
    call << kwinInterface << QStringLiteral("showingDesktop");
    auto *watch = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(call), this);
    connect(watch, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
        const QDBusPendingReply<QDBusVariant> reply = *w;
        if (reply.isValid()) {
            takeShowing(reply.value().variant().toBool());
        } else if (!m_warned) {
            m_warned = true;
            qWarning("wobbledock: could not ask the window manager whether the desktop is showing; only KWin is supported");
        }
        w->deleteLater();
    });
}
