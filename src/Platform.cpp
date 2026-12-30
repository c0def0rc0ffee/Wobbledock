/**
 * <summary>Implementation of the facts about the running session: see Platform.h.</summary>
 */
#include "Platform.h"

#include "DesktopRules.h"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QGuiApplication>
#include <QQmlEngine>

#ifdef WOBBLEDOCK_HAVE_X11
#include "X11Tasks.h"
#endif

Platform::Platform(QObject *parent)
    : QObject(parent)
{
}

Platform *Platform::instance()
{
    // Owned by the application, so it outlives every engine.
    static Platform *one = new Platform(QCoreApplication::instance());
    return one;
}

Platform *Platform::create(QQmlEngine *, QJSEngine *)
{
    Platform *one = instance();
    QQmlEngine::setObjectOwnership(one, QQmlEngine::CppOwnership);
    return one;
}

bool Platform::wayland() const
{
    return QGuiApplication::platformName().startsWith(QLatin1String("wayland"));
}

bool Platform::x11() const
{
#ifdef WOBBLEDOCK_HAVE_X11
    return QGuiApplication::platformName() == QLatin1String("xcb");
#else
    return false;
#endif
}

QStringList Platform::desktopNames() const
{
    return Wobbledock::DesktopRules::desktopNames(qEnvironmentVariable("XDG_CURRENT_DESKTOP"));
}

bool Platform::kde() const
{
    // No desktop named at all is taken as Plasma, as before 3.5.0 and as the
    // start menu reads it.
    const QStringList names = desktopNames();
    return names.isEmpty() || Wobbledock::DesktopRules::isKde(names);
}

bool Platform::cinnamon() const
{
    return Wobbledock::DesktopRules::isCinnamon(desktopNames());
}

bool Platform::kdeTasks() const
{
#ifdef WOBBLEDOCK_HAVE_KDE_TASKS
    return !x11();
#else
    return false;
#endif
}

QString Platform::buildKind() const
{
#ifdef WOBBLEDOCK_BUILD_KIND_x11
    return QStringLiteral("x11");
#else
    return QStringLiteral("plasma");
#endif
}

bool Platform::hasService(const QString &service) const
{
    QDBusConnectionInterface *bus = QDBusConnection::sessionBus().interface();
    return bus && bus->isServiceRegistered(service).value();
}

QObject *Platform::newX11Tasks(QObject *parent) const
{
#ifdef WOBBLEDOCK_HAVE_X11
    if (x11()) {
        return new X11Tasks(parent);
    }
#endif
    Q_UNUSED(parent)
    return nullptr;
}
