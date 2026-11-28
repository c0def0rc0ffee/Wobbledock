/**
 * <summary>Implementation of the menu's two power requests.</summary>
 * <remarks>See SessionActions.h. Nothing here acts on the machine; it asks the desktop to ask the user.</remarks>
 */
#include "SessionActions.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusReply>
#include <QStringList>

namespace {

/** <summary>The desktop's service that shows its own confirmation screens.</summary> */
const QString kService = QStringLiteral("org.kde.LogoutPrompt");

} // namespace

SessionActions::SessionActions(QObject *parent)
    : QObject(parent)
    , m_sender([](const Call &call) {
        // Sent and not waited for: what follows is between the user and the
        // desktop's own screen.
        const QDBusMessage message = QDBusMessage::createMethodCall(call.service, call.path, call.interface, call.method);
        return QDBusConnection::sessionBus().send(message);
    })
{
}

void SessionActions::setSender(Sender sender)
{
    m_sender = std::move(sender);
}

SessionActions::Call SessionActions::callFor(const QString &action)
{
    Call call;
    QString method;
    if (action == QLatin1String("restart")) {
        method = QStringLiteral("promptReboot");
    } else if (action == QLatin1String("shutDown")) {
        method = QStringLiteral("promptShutDown");
    } else {
        return call;
    }
    call.service = kService;
    call.path = QStringLiteral("/LogoutPrompt");
    call.interface = kService;
    call.method = method;
    return call;
}

bool SessionActions::sendingAllowed()
{
    return !qEnvironmentVariableIsSet("WOBBLEDOCK_NO_POWER");
}

void SessionActions::refresh()
{
    bool found = false;
    QDBusConnectionInterface *bus = QDBusConnection::sessionBus().interface();
    if (bus) {
        const QDBusReply<bool> running = bus->isServiceRegistered(kService);
        found = running.isValid() && running.value();
        if (!found) {
            // Asking for the names the session can start does not start any.
            const QDBusReply<QStringList> startable = bus->activatableServiceNames();
            found = startable.isValid() && startable.value().contains(kService);
        }
    }
    if (found != m_available) {
        m_available = found;
        Q_EMIT availableChanged();
    }
}

bool SessionActions::request(const QString &action)
{
    const Call call = callFor(action);
    if (!call.isValid()) {
        return false;
    }
    if (!sendingAllowed()) {
        qInfo("wobbledock: would have asked the desktop for its %s screen; not sent, because WOBBLEDOCK_NO_POWER is set",
              qPrintable(call.method));
        return false;
    }
    return m_sender ? m_sender(call) : false;
}
