/**
 * <summary>Implementation of the menu's two power requests.</summary>
 * <remarks>See SessionActions.h. Nothing here acts on the machine; it asks the desktop to ask the user.</remarks>
 */
#include "SessionActions.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusReply>
#include <QProcess>
#include <QStandardPaths>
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
        if (!call.command.isEmpty()) {
            const QString program = QStandardPaths::findExecutable(call.command.first());
            return !program.isEmpty() && QProcess::startDetached(program, call.command.mid(1));
        }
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

QStringList SessionActions::cinnamonCommandFor(const QString &action)
{
    if (action == QLatin1String("restart")) {
        return {QStringLiteral("cinnamon-session-quit"), QStringLiteral("--reboot")};
    }
    if (action == QLatin1String("shutDown")) {
        return {QStringLiteral("cinnamon-session-quit"), QStringLiteral("--power-off")};
    }
    return {};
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
    // Cinnamon has no such service; its own tool shows its own screen.
    m_cinnamon = !found && qEnvironmentVariable("XDG_CURRENT_DESKTOP").split(QLatin1Char(':')).contains(QStringLiteral("X-Cinnamon"))
                 && !QStandardPaths::findExecutable(QStringLiteral("cinnamon-session-quit")).isEmpty();
    found = found || m_cinnamon;
    if (found != m_available) {
        m_available = found;
        Q_EMIT availableChanged();
    }
}

bool SessionActions::request(const QString &action)
{
    Call call;
    if (m_cinnamon) {
        call.command = cinnamonCommandFor(action);
    } else {
        call = callFor(action);
    }
    if (!call.isValid()) {
        return false;
    }
    if (!sendingAllowed()) {
        qInfo("wobbledock: would have asked the desktop for its %s screen; not sent, because WOBBLEDOCK_NO_POWER is set",
              qPrintable(call.command.isEmpty() ? call.method : call.command.join(QLatin1Char(' '))));
        return false;
    }
    return m_sender ? m_sender(call) : false;
}
