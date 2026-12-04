/**
 * <summary>The show desktop button's link to KWin: see ShowDesktop.h.</summary>
 */
#include "ShowDesktop.h"

#include "Platform.h"
#ifdef WOBBLEDOCK_HAVE_X11
#include "X11Atoms.h"
#endif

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
#ifdef WOBBLEDOCK_HAVE_X11
    if (Platform::instance()->x11()) {
        if (X11Atoms *x = X11Atoms::get()) {
            connect(x, &X11Atoms::propertyChanged, this, [this, x](uint32_t window, uint32_t atom) {
                if (m_running && m_ewmh && window == x->root() && x->atomName(atom) == "_NET_SHOWING_DESKTOP") {
                    readEwmh();
                }
            });
        }
    }
#endif
}

void DesktopToggle::readEwmh()
{
#ifdef WOBBLEDOCK_HAVE_X11
    if (X11Atoms *x = X11Atoms::get()) {
        const QList<uint32_t> value = x->cardinals(x->root(), "_NET_SHOWING_DESKTOP");
        takeShowing(!value.isEmpty() && value.first() != 0);
    }
#endif
}

void DesktopToggle::setRunning(bool running)
{
    if (running == m_running) {
        return;
    }
    m_running = running;
    // KWin's own interface where KWin runs; the X11 standard elsewhere on X11.
    m_ewmh = m_running && Platform::instance()->x11() && !Platform::instance()->hasService(kwinService);
    if (m_ewmh) {
        readEwmh();
        Q_EMIT runningChanged();
        return;
    }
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
    if (qEnvironmentVariableIsSet("WOBBLEDOCK_FRAMELOG")) {
        qInfo("SHOWDESKTOP toggle running=%d ewmh=%d showing=%d", int(m_running), int(m_ewmh), int(m_showing));
    }
    if (!m_running) {
        return;
    }
#ifdef WOBBLEDOCK_HAVE_X11
    if (m_ewmh) {
        if (X11Atoms *x = X11Atoms::get()) {
            x->sendToRoot(x->root(), "_NET_SHOWING_DESKTOP", {m_showing ? 0u : 1u});
        }
        return;
    }
#endif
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
