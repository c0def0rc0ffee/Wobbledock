/**
 * <summary>Implementation of the status reader.</summary>
 * <remarks>See StatusHub.h. Everything sent to the bus or to pactl is sent without waiting, so a service that hangs can never hold up the dock.</remarks>
 */
#include "StatusHub.h"

#include "DesktopRules.h"

#include <QCoreApplication>
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMetaType>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QProcessEnvironment>
#include <QStandardPaths>

#include <csignal>
#include <sys/prctl.h>
#include <utility>

using namespace Wobbledock;
using StatusRules::Kind;

/** <summary>An object's interfaces and their properties, as ObjectManager gives them.</summary> */
using InterfaceMap = QMap<QString, QVariantMap>;
/** <summary>Every object of a service, as ObjectManager gives them.</summary> */
using ObjectMap = QMap<QDBusObjectPath, InterfaceMap>;
Q_DECLARE_METATYPE(InterfaceMap)
Q_DECLARE_METATYPE(ObjectMap)

namespace {

/** <summary>NetworkManager's bus name.</summary> */
const QString nmService = QStringLiteral("org.freedesktop.NetworkManager");
/** <summary>NetworkManager's main object.</summary> */
const QString nmPath = QStringLiteral("/org/freedesktop/NetworkManager");
/** <summary>UPower's bus name.</summary> */
const QString upowerService = QStringLiteral("org.freedesktop.UPower");
/** <summary>UPower's sum of every battery that powers the machine.</summary> */
const QString upowerPath = QStringLiteral("/org/freedesktop/UPower/devices/DisplayDevice");
/** <summary>UDisks's bus name.</summary> */
const QString udisksService = QStringLiteral("org.freedesktop.UDisks2");
/** <summary>UDisks's object manager.</summary> */
const QString udisksPath = QStringLiteral("/org/freedesktop/UDisks2");
/** <summary>UDisks's interface for a drive.</summary> */
const QString driveInterface = QStringLiteral("org.freedesktop.UDisks2.Drive");
/** <summary>BlueZ's bus name.</summary> */
const QString bluezService = QStringLiteral("org.bluez");
/** <summary>The standard properties interface.</summary> */
const QString propertiesInterface = QStringLiteral("org.freedesktop.DBus.Properties");
/** <summary>The standard object manager interface.</summary> */
const QString managerInterface = QStringLiteral("org.freedesktop.DBus.ObjectManager");
/** <summary>How long to wait before following the sound server again, in milliseconds, the first time.</summary> */
constexpr int firstFollowWait = 5000;
/** <summary>The longest such wait.</summary> */
constexpr int longestFollowWait = 60000;
/** <summary>What pactl calls the output in use.</summary> */
const QString defaultSink = QStringLiteral("@DEFAULT_SINK@");

/**
 * <summary>Reads every object a service offers, without waiting.</summary>
 * <param name="owner">Owns the call; nothing is called back once it is gone.</param>
 * <param name="service">The bus name.</param>
 * <param name="path">Its object manager.</param>
 * <param name="then">Called with the objects, none when there was no answer.</param>
 */
void readObjects(QObject *owner, const QString &service, const QString &path, std::function<void(const ObjectMap &)> then)
{
    QDBusMessage call = QDBusMessage::createMethodCall(service, path, managerInterface, QStringLiteral("GetManagedObjects"));
    call.setAutoStartService(false);
    auto *watch = new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(call), owner);
    QObject::connect(watch, &QDBusPendingCallWatcher::finished, owner, [then](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        const QDBusPendingReply<ObjectMap> reply = *w;
        then(reply.isValid() ? reply.value() : ObjectMap());
    });
}

/**
 * <summary>Makes a helper program end with the dock, even when the dock is stopped without quitting.</summary>
 * <param name="process">The helper, not yet started.</param>
 * <remarks>Without this pactl would wait for the next change of volume before it noticed that nobody is listening.</remarks>
 */
void endWithUs(QProcess *process)
{
    process->setChildProcessModifier([]() { ::prctl(PR_SET_PDEATHSIG, SIGTERM); });
}

/**
 * <summary>Whether two looks would draw and read the same.</summary>
 * <param name="a">One.</param>
 * <param name="b">The other.</param>
 * <returns>True when nothing differs.</returns>
 */
bool sameLook(const StatusRules::Look &a, const StatusRules::Look &b)
{
    return a.shows == b.shows && a.icon == b.icon && a.title == b.title && a.tip == b.tip && a.attention == b.attention;
}

} // namespace

StatusHub *StatusHub::instance()
{
    // Owned by the application, so it goes when the program does.
    static QPointer<StatusHub> hub;
    if (!hub) {
        hub = new StatusHub();
        if (QCoreApplication::instance()) {
            hub->setParent(QCoreApplication::instance());
        }
    }
    return hub;
}

StatusHub::StatusHub()
    : QObject(nullptr)
{
    qDBusRegisterMetaType<InterfaceMap>();
    qDBusRegisterMetaType<ObjectMap>();
    for (QTimer *timer : {&m_networkTimer, &m_drivesTimer, &m_bluetoothTimer, &m_volumeTimer}) {
        timer->setSingleShot(true);
        timer->setInterval(150);
    }
    m_followTimer.setSingleShot(true);
    connect(&m_networkTimer, &QTimer::timeout, this, &StatusHub::readNetwork);
    connect(&m_drivesTimer, &QTimer::timeout, this, &StatusHub::readDrives);
    connect(&m_bluetoothTimer, &QTimer::timeout, this, &StatusHub::readBluetooth);
    connect(&m_volumeTimer, &QTimer::timeout, this, &StatusHub::readVolume);
    connect(&m_followTimer, &QTimer::timeout, this, &StatusHub::followVolume);
    // The helpers are stopped before the program's objects are taken apart.
    connect(QCoreApplication::instance(), &QCoreApplication::aboutToQuit, this, [this]() {
        m_users = 0;
        m_followTimer.stop();
        for (QProcess *process : {m_follow.data(), m_window.data()}) {
            if (process) {
                process->disconnect(this);
                process->kill();
                process->waitForFinished(500);
            }
        }
    });
}

void StatusHub::addUser()
{
    if (++m_users != 1) {
        return;
    }
    listen(true);
    readNetwork();
    readBattery();
    readDrives();
    readBluetooth();
    m_pactl = QStandardPaths::findExecutable(QStringLiteral("pactl"));
    if (m_pactl.isEmpty()) {
        qInfo("wobbledock: pactl is not installed, so the tray has no volume icon");
    } else {
        followVolume();
    }
}

void StatusHub::removeUser()
{
    if (m_users <= 0 || --m_users != 0) {
        return;
    }
    listen(false);
    for (QTimer *timer : {&m_networkTimer, &m_drivesTimer, &m_bluetoothTimer, &m_volumeTimer, &m_followTimer}) {
        timer->stop();
    }
    if (m_follow) {
        m_follow->disconnect(this);
        connect(m_follow, &QProcess::finished, m_follow, &QObject::deleteLater);
        m_follow->kill();
        m_follow = nullptr;
    }
    ++m_networkRead;
    m_networkPaths.clear();
    m_network = {};
    m_drives.clear();
    m_volume = {};
    m_bluetooth = {};
    m_battery = {};
    m_wheel = 0;
    m_volumeChange = 0;
    ++m_volumeRead;
    m_followWait = firstFollowWait;
    update();
}

QList<StatusHub::Entry> StatusHub::shown() const
{
    return m_entries;
}

void StatusHub::update()
{
    QList<Entry> next;
    const auto add = [&next](Kind kind, const StatusRules::Look &look) {
        if (look.shows) {
            next.append({kind, look});
        }
    };
    add(Kind::Network, StatusRules::network(m_network));
    add(Kind::Devices, StatusRules::devices(m_drives));
    add(Kind::Volume, StatusRules::volume(m_volume));
    add(Kind::Bluetooth, StatusRules::bluetooth(m_bluetooth));
    add(Kind::Battery, StatusRules::battery(m_battery));
    bool same = next.size() == m_entries.size();
    for (qsizetype i = 0; same && i < next.size(); ++i) {
        same = next.at(i).first == m_entries.at(i).first && sameLook(next.at(i).second, m_entries.at(i).second);
    }
    if (!same) {
        m_entries = next;
        Q_EMIT changed();
    }
}

// ----------------------------------------------------------------------
// The system bus
// ----------------------------------------------------------------------

void StatusHub::listen(bool on)
{
    QDBusConnection bus = QDBusConnection::systemBus();
    const QString changedSignal = QStringLiteral("PropertiesChanged");
    const QString added = QStringLiteral("InterfacesAdded");
    const QString removed = QStringLiteral("InterfacesRemoved");
    // An empty path hears every object of the service.
    if (on) {
        bus.connect(nmService, QString(), propertiesInterface, changedSignal, this, SLOT(networkPoked(QDBusMessage)));
        bus.connect(upowerService, upowerPath, propertiesInterface, changedSignal, this, SLOT(batteryPoked(QDBusMessage)));
        bus.connect(udisksService, QString(), propertiesInterface, changedSignal, this, SLOT(drivePoked(QDBusMessage)));
        bus.connect(udisksService, udisksPath, managerInterface, added, this, SLOT(drivesPoked(QDBusMessage)));
        bus.connect(udisksService, udisksPath, managerInterface, removed, this, SLOT(drivesPoked(QDBusMessage)));
        bus.connect(bluezService, QString(), propertiesInterface, changedSignal, this, SLOT(bluetoothPoked(QDBusMessage)));
        bus.connect(bluezService, QStringLiteral("/"), managerInterface, added, this, SLOT(adaptersPoked(QDBusMessage)));
        bus.connect(bluezService, QStringLiteral("/"), managerInterface, removed, this, SLOT(adaptersPoked(QDBusMessage)));
        m_watch = new QDBusServiceWatcher(this);
        m_watch->setConnection(bus);
        m_watch->setWatchMode(QDBusServiceWatcher::WatchForOwnerChange);
        m_watch->setWatchedServices({nmService, upowerService, udisksService, bluezService});
        connect(m_watch, &QDBusServiceWatcher::serviceOwnerChanged, this,
                [this](const QString &service, const QString &, const QString &owner) {
                    const bool up = !owner.isEmpty();
                    if (service == nmService) {
                        ++m_networkRead;
                        m_network = {};
                        up ? readNetwork() : update();
                    } else if (service == upowerService) {
                        m_battery = {};
                        up ? readBattery() : update();
                    } else if (service == udisksService) {
                        m_drives.clear();
                        up ? readDrives() : update();
                    } else if (service == bluezService) {
                        m_bluetooth = {};
                        up ? readBluetooth() : update();
                    }
                });
        return;
    }
    bus.disconnect(nmService, QString(), propertiesInterface, changedSignal, this, SLOT(networkPoked(QDBusMessage)));
    bus.disconnect(upowerService, upowerPath, propertiesInterface, changedSignal, this, SLOT(batteryPoked(QDBusMessage)));
    bus.disconnect(udisksService, QString(), propertiesInterface, changedSignal, this, SLOT(drivePoked(QDBusMessage)));
    bus.disconnect(udisksService, udisksPath, managerInterface, added, this, SLOT(drivesPoked(QDBusMessage)));
    bus.disconnect(udisksService, udisksPath, managerInterface, removed, this, SLOT(drivesPoked(QDBusMessage)));
    bus.disconnect(bluezService, QString(), propertiesInterface, changedSignal, this, SLOT(bluetoothPoked(QDBusMessage)));
    bus.disconnect(bluezService, QStringLiteral("/"), managerInterface, added, this, SLOT(adaptersPoked(QDBusMessage)));
    bus.disconnect(bluezService, QStringLiteral("/"), managerInterface, removed, this, SLOT(adaptersPoked(QDBusMessage)));
    delete m_watch;
    m_watch = nullptr;
}

void StatusHub::readAll(const QString &service, const QString &path, const QString &interface,
                        std::function<void(const QVariantMap &)> then)
{
    QDBusMessage get = QDBusMessage::createMethodCall(service, path, propertiesInterface, QStringLiteral("GetAll"));
    get << interface;
    // Asking must never start a service somebody has stopped or does without.
    get.setAutoStartService(false);
    auto *watch = new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(get), this);
    connect(watch, &QDBusPendingCallWatcher::finished, this, [this, then](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        if (m_users > 0) {
            const QDBusPendingReply<QVariantMap> reply = *w;
            then(reply.isValid() ? reply.value() : QVariantMap());
        }
    });
}

void StatusHub::networkPoked(const QDBusMessage &message)
{
    // Every access point in range reports its signal; only ours matters.
    // The timer is left running if it is, so a steady stream cannot hold a
    // read off for ever.
    if ((message.path() == nmPath || m_networkPaths.contains(message.path())) && !m_networkTimer.isActive()) {
        m_networkTimer.start();
    }
}

void StatusHub::readNetwork()
{
    const int number = ++m_networkRead;
    readAll(nmService, nmPath, nmService, [this, number](const QVariantMap &manager) {
        if (number != m_networkRead) {
            return;
        }
        StatusRules::NetworkState s;
        s.present = !manager.isEmpty();
        s.state = manager.value(QStringLiteral("State")).toInt();
        s.connectivity = manager.value(QStringLiteral("Connectivity")).toInt();
        const QString active = manager.value(QStringLiteral("PrimaryConnection")).value<QDBusObjectPath>().path();
        m_networkPaths.clear();
        if (active.size() < 2) {
            m_network = s;
            update();
            return;
        }
        m_networkPaths.append(active);
        readAll(nmService, active, nmService + QStringLiteral(".Connection.Active"), [this, number, s](const QVariantMap &connection) {
            if (number != m_networkRead) {
                return;
            }
            StatusRules::NetworkState named = s;
            named.type = connection.value(QStringLiteral("Type")).toString();
            named.name = connection.value(QStringLiteral("Id")).toString();
            const QString point = connection.value(QStringLiteral("SpecificObject")).value<QDBusObjectPath>().path();
            if (named.type != QLatin1String("802-11-wireless") || point.size() < 2) {
                m_network = named;
                update();
                return;
            }
            m_networkPaths.append(point);
            readAll(nmService, point, nmService + QStringLiteral(".AccessPoint"), [this, number, named](const QVariantMap &access) {
                if (number != m_networkRead) {
                    return;
                }
                m_network = named;
                // A byte, which toInt reads as a number.
                m_network.strength = access.contains(QStringLiteral("Strength")) ? access.value(QStringLiteral("Strength")).toInt() : -1;
                update();
            });
        });
    });
}

void StatusHub::batteryPoked(const QDBusMessage &message)
{
    Q_UNUSED(message)
    readBattery();
}

void StatusHub::readBattery()
{
    readAll(upowerService, upowerPath, QStringLiteral("org.freedesktop.UPower.Device"), [this](const QVariantMap &device) {
        m_battery = {};
        // Type 2 is a battery; a desktop on a UPS says 3.
        m_battery.present = device.value(QStringLiteral("IsPresent")).toBool() && device.value(QStringLiteral("Type")).toInt() == 2;
        m_battery.percent = device.value(QStringLiteral("Percentage")).toDouble();
        m_battery.state = device.value(QStringLiteral("State")).toInt();
        update();
    });
}

void StatusHub::drivePoked(const QDBusMessage &message)
{
    if (message.arguments().value(0).toString() == driveInterface) {
        drivesPoked(message);
    }
}

void StatusHub::drivesPoked(const QDBusMessage &message)
{
    Q_UNUSED(message)
    if (!m_drivesTimer.isActive()) {
        m_drivesTimer.start();
    }
}

void StatusHub::readDrives()
{
    readObjects(this, udisksService, udisksPath, [this](const ObjectMap &objects) {
        if (m_users <= 0) {
            return;
        }
        m_drives.clear();
        for (const InterfaceMap &interfaces : objects) {
            const QVariantMap p = interfaces.value(driveInterface);
            StatusRules::Drive drive;
            drive.bus = p.value(QStringLiteral("ConnectionBus")).toString();
            drive.removable = p.value(QStringLiteral("Removable")).toBool() || p.value(QStringLiteral("MediaRemovable")).toBool();
            drive.hasMedia = p.value(QStringLiteral("MediaAvailable")).toBool();
            if (!StatusRules::isPluggedIn(drive)) {
                continue;
            }
            const QString name = (p.value(QStringLiteral("Vendor")).toString() + QLatin1Char(' ')
                                  + p.value(QStringLiteral("Model")).toString()).simplified();
            m_drives.append(name.isEmpty() ? tr("Removable drive") : name);
        }
        update();
    });
}

void StatusHub::bluetoothPoked(const QDBusMessage &message)
{
    if (message.arguments().size() < 2) {
        return;
    }
    const QVariantMap what = qdbus_cast<QVariantMap>(message.arguments().at(1));
    for (const char *name : {"Powered", "Connected", "Alias"}) {
        if (what.contains(QLatin1String(name))) {
            adaptersPoked(message);
            return;
        }
    }
}

void StatusHub::adaptersPoked(const QDBusMessage &message)
{
    Q_UNUSED(message)
    if (!m_bluetoothTimer.isActive()) {
        m_bluetoothTimer.start();
    }
}

void StatusHub::readBluetooth()
{
    readObjects(this, bluezService, QStringLiteral("/"), [this](const ObjectMap &objects) {
        if (m_users <= 0) {
            return;
        }
        m_bluetooth = {};
        for (const InterfaceMap &interfaces : objects) {
            const auto adapter = interfaces.constFind(QStringLiteral("org.bluez.Adapter1"));
            if (adapter != interfaces.constEnd()) {
                m_bluetooth.present = true;
                m_bluetooth.powered = m_bluetooth.powered || adapter->value(QStringLiteral("Powered")).toBool();
            }
            const QVariantMap device = interfaces.value(QStringLiteral("org.bluez.Device1"));
            if (device.value(QStringLiteral("Connected")).toBool()) {
                m_bluetooth.connected.append(device.value(QStringLiteral("Alias")).toString());
            }
        }
        update();
    });
}

// ----------------------------------------------------------------------
// The volume
// ----------------------------------------------------------------------

void StatusHub::runPactl(const QStringList &arguments, std::function<void(const QString &)> then)
{
    auto *process = new QProcess(this);
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.insert(QStringLiteral("LC_ALL"), QStringLiteral("C"));
    process->setProcessEnvironment(environment);
    connect(process, &QProcess::finished, this, [process, then](int code, QProcess::ExitStatus status) {
        process->deleteLater();
        const bool ok = status == QProcess::NormalExit && code == 0;
        then(ok ? QString::fromUtf8(process->readAllStandardOutput()) : QString());
    });
    connect(process, &QProcess::errorOccurred, this, [process, then](QProcess::ProcessError error) {
        // The only error after which finished never comes.
        if (error == QProcess::FailedToStart) {
            process->deleteLater();
            then(QString());
        }
    });
    // A sound server that hangs must not hold the volume icon for good.
    QTimer::singleShot(3000, process, &QProcess::kill);
    process->start(m_pactl, arguments);
}

void StatusHub::followVolume()
{
    if (m_users <= 0 || m_follow) {
        return;
    }
    auto *process = new QProcess(this);
    m_follow = process;
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.insert(QStringLiteral("LC_ALL"), QStringLiteral("C"));
    process->setProcessEnvironment(environment);
    process->setStandardErrorFile(QProcess::nullDevice());
    endWithUs(process);
    connect(process, &QProcess::readyReadStandardOutput, this, [this, process]() {
        // "Event 'change' on sink #58", and "on server" when another output
        // becomes the one in use. Our own questions raise client events,
        // which must not be answered with another question.
        while (process->canReadLine()) {
            const QByteArray line = process->readLine();
            if ((line.contains(" on sink #") || line.contains(" on server")) && !m_volumeTimer.isActive()) {
                m_volumeTimer.start();
            }
        }
    });
    const auto ended = [this, process]() {
        process->deleteLater();
        if (m_follow == process) {
            m_follow = nullptr;
        }
        m_volume = {};
        update();
        if (m_users > 0) {
            // A stream that lived was a real one, so the wait starts afresh.
            const bool lived = m_followed.elapsed() > 10000;
            m_followWait = lived ? firstFollowWait : m_followWait;
            m_followTimer.start(m_followWait);
            m_followWait = qMin(m_followWait * 2, longestFollowWait);
        }
    };
    connect(process, &QProcess::finished, this, ended);
    connect(process, &QProcess::errorOccurred, this, [ended](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            ended();
        }
    });
    m_followed.start();
    process->start(m_pactl, {QStringLiteral("subscribe")});
    readVolume();
}

void StatusHub::readVolume()
{
    const int number = ++m_volumeRead;
    runPactl({QStringLiteral("get-sink-volume"), defaultSink}, [this, number](const QString &volume) {
        if (volume.isEmpty() || number != m_volumeRead) {
            return;
        }
        runPactl({QStringLiteral("get-sink-mute"), defaultSink}, [this, volume, number](const QString &mute) {
            // While a change is on its way the answer is already out of date.
            if (m_users > 0 && !m_sendingVolume && number == m_volumeRead) {
                m_volume = StatusRules::readVolume(volume, mute);
                update();
            }
        });
    });
}

void StatusHub::sendVolume()
{
    if (m_sendingVolume || m_volumeChange == 0) {
        return;
    }
    m_sendingVolume = true;
    const QString change = (m_volumeChange > 0 ? QStringLiteral("+%1%") : QStringLiteral("%1%")).arg(m_volumeChange);
    m_volumeChange = 0;
    runPactl({QStringLiteral("set-sink-volume"), defaultSink, change}, [this](const QString &) {
        m_sendingVolume = false;
        if (m_volumeChange != 0) {
            sendVolume();
        } else if (m_users > 0) {
            m_volumeTimer.start();
        }
    });
}

void StatusHub::scroll(Kind kind, int delta)
{
    if (kind != Kind::Volume || !m_volume.present) {
        return;
    }
    // A turn the other way starts afresh.
    if ((m_wheel > 0) != (delta > 0)) {
        m_wheel = 0;
    }
    m_wheel += delta;
    const int notches = m_wheel / 120;
    if (notches == 0) {
        return;
    }
    m_wheel -= notches * 120;
    // Shown at once, so that quick turns add up without waiting for answers.
    const int after = StatusRules::volumeAfter(m_volume.percent, notches);
    m_volumeChange += after - m_volume.percent;
    m_volume.percent = after;
    ++m_volumeRead;
    if (notches > 0 && m_volume.muted) {
        // Turning it up is asking to hear it.
        m_volume.muted = false;
        runPactl({QStringLiteral("set-sink-mute"), defaultSink, QStringLiteral("0")}, [](const QString &) {});
    }
    update();
    sendVolume();
}

void StatusHub::secondary(Kind kind)
{
    if (kind == Kind::Volume && m_volume.present) {
        runPactl({QStringLiteral("set-sink-mute"), defaultSink, QStringLiteral("toggle")}, [](const QString &) {});
    }
}

// ----------------------------------------------------------------------
// Clicks
// ----------------------------------------------------------------------

bool StatusHub::openOnCinnamon(Kind kind, bool settings)
{
    if (!DesktopRules::isCinnamon(DesktopRules::desktopNames(qEnvironmentVariable("XDG_CURRENT_DESKTOP")))) {
        return false;
    }
    const QList<QStringList> commands = StatusRules::cinnamonCommands(kind, settings);
    for (const QStringList &command : commands) {
        const QString program = QStandardPaths::findExecutable(command.first());
        if (!program.isEmpty() && QProcess::startDetached(program, command.mid(1))) {
            return true;
        }
    }
    qWarning("wobbledock: nothing installed here can open that icon's settings");
    return true;
}

void StatusHub::open(Kind kind)
{
    if (openOnCinnamon(kind, false)) {
        return;
    }
    if (!m_window) {
        startWindow(kind);
        return;
    }
    // Only once the first is gone: a second copy would hand its request to the
    // first and leave. A click on the icon whose window is closing for another
    // asks for neither.
    if (kind == m_windowKind) {
        m_nextWindow.reset();
    } else {
        m_nextWindow = kind;
    }
    m_window->terminate();
    QTimer::singleShot(2000, m_window, &QProcess::kill);
}

void StatusHub::startWindow(Kind kind)
{
    const QString program = QStandardPaths::findExecutable(QStringLiteral("plasmawindowed"));
    if (program.isEmpty()) {
        openSettings(kind);
        return;
    }
    auto *process = new QProcess(this);
    m_window = process;
    m_windowKind = kind;
    process->setStandardOutputFile(QProcess::nullDevice());
    process->setStandardErrorFile(QProcess::nullDevice());
    endWithUs(process);
    const auto ended = [this, process]() {
        process->deleteLater();
        if (m_window == process) {
            m_window = nullptr;
        }
    };
    connect(process, &QProcess::finished, this, [this, ended]() {
        ended();
        if (const auto next = std::exchange(m_nextWindow, std::nullopt); next && !m_window) {
            startWindow(*next);
        }
    });
    connect(process, &QProcess::errorOccurred, this, [this, ended, kind](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            ended();
            openSettings(kind);
        }
    });
    process->start(program, {StatusRules::widgetFor(kind)});
}

void StatusHub::openSettings(Kind kind)
{
    if (openOnCinnamon(kind, true)) {
        return;
    }
    const QString program = QStandardPaths::findExecutable(QStringLiteral("systemsettings"));
    if (program.isEmpty() || !QProcess::startDetached(program, {StatusRules::settingsPageFor(kind)})) {
        qWarning("wobbledock: System Settings could not be opened");
    }
}
