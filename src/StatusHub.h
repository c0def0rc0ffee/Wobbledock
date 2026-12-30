/**
 * <summary>
 * Reads the live state behind the dock's own status icons (network, USB
 * devices, volume, Bluetooth, battery) and carries out clicks on them.
 * </summary>
 * <remarks>
 * One hub per program, like TrayHub, however many docks show the icons.
 * The network comes from NetworkManager, devices from UDisks, Bluetooth from
 * BlueZ and the battery from UPower, all on the system bus and all read
 * again only when they say something changed. The volume comes from the
 * sound server through its own pactl tool, since PulseAudio and PipeWire
 * have no bus interface; without pactl there is no volume icon. Nothing is
 * read until the first dock asks, and nothing is waited for. No call starts a
 * service that is not running: one that starts later is noticed then.
 *
 * What each state looks like is decided in StatusRules. A phone connected
 * for its files is not a drive to UDisks, so it does not bring up the
 * devices icon.
 * </remarks>
 */
#pragma once

#include "StatusRules.h"

#include <QDBusMessage>
#include <QElapsedTimer>
#include <QList>
#include <QMap>
#include <QObject>
#include <QPair>
#include <QPointer>
#include <QProcess>
#include <QStringList>
#include <QTimer>
#include <QVariantMap>

#include <functional>
#include <optional>

class QDBusServiceWatcher;

/** <summary>The program's one reader of status. Not seen by QML; TrayModel reads from it.</summary> */
class StatusHub : public QObject
{
    Q_OBJECT

public:
    /** <summary>A status icon and how it looks.</summary> */
    using Entry = QPair<Wobbledock::StatusRules::Kind, Wobbledock::StatusRules::Look>;

    /** <summary>The hub, made on first use.</summary> <returns>The one hub.</returns> */
    static StatusHub *instance();

    /** <summary>A model has started to show the icons. The first starts the reading.</summary> */
    void addUser();
    /** <summary>A model has stopped showing the icons. The last stops the reading and forgets the state.</summary> */
    void removeUser();
    /** <summary>The icons that show, in their order.</summary> <returns>Only those whose Look shows.</returns> */
    QList<Entry> shown() const;

    /**
     * <summary>A left click: opens Plasma's widget in a window, or closes it if it is the one open. On Cinnamon it opens the matching settings window instead.</summary>
     * <param name="kind">The icon.</param>
     * <remarks>At most one such window is open at a time, because plasmawindowed is a program that runs once and hands any later request to the first. Where it is missing the settings page opens instead.</remarks>
     */
    void open(Wobbledock::StatusRules::Kind kind);
    /** <summary>A right click: opens the icon's page of System Settings, or Cinnamon's own tool for it.</summary> <param name="kind">The icon.</param> */
    void openSettings(Wobbledock::StatusRules::Kind kind);
    /** <summary>A middle click: mutes or unmutes the volume. Nothing for any other icon.</summary> <param name="kind">The icon.</param> */
    void secondary(Wobbledock::StatusRules::Kind kind);
    /** <summary>A turn of the wheel: changes the volume. Nothing for any other icon.</summary> <param name="kind">The icon.</param> <param name="delta">The turn in 120ths of a notch; small turns add up.</param> */
    void scroll(Wobbledock::StatusRules::Kind kind, int delta);

Q_SIGNALS:
    /** <summary>An icon came, went or looks different.</summary> */
    void changed();

private Q_SLOTS:
    /** <summary>NetworkManager changed something.</summary> <param name="message">Its path says whether it concerns the connection in use.</param> */
    void networkPoked(const QDBusMessage &message);
    /** <summary>UPower changed the battery.</summary> <param name="message">Only its arrival matters.</param> */
    void batteryPoked(const QDBusMessage &message);
    /** <summary>UDisks changed a property.</summary> <param name="message">Left alone unless it is about a drive.</param> */
    void drivePoked(const QDBusMessage &message);
    /** <summary>UDisks gained or lost an object.</summary> <param name="message">Only its arrival matters.</param> */
    void drivesPoked(const QDBusMessage &message);
    /** <summary>BlueZ changed a property.</summary> <param name="message">Left alone unless it is the power, a connection or a name; signal strengths arrive many times a second during a search.</param> */
    void bluetoothPoked(const QDBusMessage &message);
    /** <summary>BlueZ gained or lost an object.</summary> <param name="message">Only its arrival matters.</param> */
    void adaptersPoked(const QDBusMessage &message);

private:
    /** <summary>Makes the hub; only instance() does.</summary> */
    StatusHub();
    /** <summary>Starts or stops listening to the system bus.</summary> <param name="on">True to listen.</param> */
    void listen(bool on);
    /**
     * <summary>Reads all of an interface's properties, without waiting.</summary>
     * <param name="service">The bus name.</param>
     * <param name="path">The object.</param>
     * <param name="interface">The interface.</param>
     * <param name="then">Called with the properties, or with an empty map when there was no answer. Not called once the hub has no users.</param>
     */
    void readAll(const QString &service, const QString &path, const QString &interface, std::function<void(const QVariantMap &)> then);
    /** <summary>Reads the network: the manager, then its main connection, then that connection's access point.</summary> */
    void readNetwork();
    /** <summary>Reads the battery.</summary> */
    void readBattery();
    /** <summary>Reads the drives.</summary> */
    void readDrives();
    /** <summary>Reads the Bluetooth adapters and devices.</summary> */
    void readBluetooth();

    /** <summary>Starts the sound server's stream of changes. Started again after it ends, as it does when the sound server restarts: five seconds later at first, then twice as long each time up to a minute while there is no sound server to be had.</summary> */
    void followVolume();
    /** <summary>Asks for the volume and then for the mute.</summary> */
    void readVolume();
    /** <summary>Runs pactl once, in the C locale so that its answer can be read.</summary> <param name="arguments">Its arguments.</param> <param name="then">Called with what it printed, or with nothing when it failed or had not finished after three seconds.</param> */
    void runPactl(const QStringList &arguments, std::function<void(const QString &)> then);
    /** <summary>Sends the change of volume asked for so far, one at a time so that they cannot overtake each other. Sent as a difference, which keeps the balance between the channels.</summary> */
    void sendVolume();
    /**
     * <summary>Opens Cinnamon's own window for an icon, when the desktop is Cinnamon.</summary>
     * <param name="kind">The icon.</param>
     * <param name="settings">True for a right click.</param>
     * <returns>True on Cinnamon, whether or not anything could be opened, since Plasma's windows are no use there. False on any other desktop.</returns>
     */
    bool openOnCinnamon(Wobbledock::StatusRules::Kind kind, bool settings);
    /** <summary>Starts the widget window for an icon.</summary> <param name="kind">The icon.</param> */
    void startWindow(Wobbledock::StatusRules::Kind kind);

    /** <summary>Works out the looks again and says so if any changed.</summary> */
    void update();

    /** <summary>How many models are in use.</summary> */
    int m_users = 0;
    /** <summary>The looks as last announced.</summary> */
    QList<Entry> m_entries;
    /** <summary>The state of the network.</summary> */
    Wobbledock::StatusRules::NetworkState m_network;
    /** <summary>The names of the drives plugged in.</summary> */
    QStringList m_drives;
    /** <summary>The state of the sound output.</summary> */
    Wobbledock::StatusRules::VolumeState m_volume;
    /** <summary>The state of Bluetooth.</summary> */
    Wobbledock::StatusRules::BluetoothState m_bluetooth;
    /** <summary>The state of the battery.</summary> */
    Wobbledock::StatusRules::BatteryState m_battery;

    /** <summary>The objects the network was last read from; changes to others are left alone.</summary> */
    QStringList m_networkPaths;
    /** <summary>Counts reads of the network, so that a late answer to an older one is dropped.</summary> */
    int m_networkRead = 0;
    /** <summary>Gathers bursts of changes to the network into one read.</summary> */
    QTimer m_networkTimer;
    /** <summary>The same for drives.</summary> */
    QTimer m_drivesTimer;
    /** <summary>The same for Bluetooth.</summary> */
    QTimer m_bluetoothTimer;
    /** <summary>The same for the volume.</summary> */
    QTimer m_volumeTimer;
    /** <summary>Starts the stream of volume changes again after it ended.</summary> */
    QTimer m_followTimer;
    /** <summary>Follows the four services as they start and stop.</summary> */
    QDBusServiceWatcher *m_watch = nullptr;

    /** <summary>Where pactl is. Empty when it is not installed.</summary> */
    QString m_pactl;
    /** <summary>The stream of volume changes, while it runs.</summary> */
    QPointer<QProcess> m_follow;
    /** <summary>Wheel turns not yet worth a whole notch.</summary> */
    int m_wheel = 0;
    /** <summary>The change of volume waiting to be sent, in per cent. 0 for none.</summary> */
    int m_volumeChange = 0;
    /** <summary>Counts reads of the volume, so that an answer from before a turn of the wheel is dropped.</summary> */
    int m_volumeRead = 0;
    /** <summary>How long to wait before following the sound server again, in milliseconds.</summary> */
    int m_followWait = 5000;
    /** <summary>When the stream of volume changes was last started.</summary> */
    QElapsedTimer m_followed;
    /** <summary>Whether a change of volume is on its way.</summary> */
    bool m_sendingVolume = false;

    /** <summary>The widget window, while it is open.</summary> */
    QPointer<QProcess> m_window;
    /** <summary>Which icon the window is for.</summary> */
    Wobbledock::StatusRules::Kind m_windowKind = Wobbledock::StatusRules::Kind::Network;
    /** <summary>Which icon's window to open once the one closing has gone. The last click wins.</summary> */
    std::optional<Wobbledock::StatusRules::Kind> m_nextWindow;
};
