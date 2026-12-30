/**
 * <summary>
 * The rules of the dock's own status icons, which need no desktop to check:
 * for the network, USB devices, the volume, Bluetooth and the battery, when
 * each shows, which icon it wears, what it says and what a click opens.
 * </summary>
 * <remarks>
 * Plasma's network, device, volume, Bluetooth and battery icons are widgets
 * inside its own panel. They never register with the tray's watcher, so no
 * other tray host can show them, and the dock draws its own instead.
 * StatusHub reads the state from the system; everything decided from it is
 * here, with Qt Core only, so it is tested on its own. The icon names are
 * ones Breeze has; IconNames.h has what other themes call them.
 * </remarks>
 */
#pragma once

#include <QList>
#include <QString>
#include <QStringList>

namespace Wobbledock::StatusRules {

/** <summary>The status icons, in the order they stand on the dock.</summary> */
enum class Kind {
    /** <summary>The network connection.</summary> */
    Network,
    /** <summary>USB sticks and other removable drives.</summary> */
    Devices,
    /** <summary>The default sound output.</summary> */
    Volume,
    /** <summary>Bluetooth.</summary> */
    Bluetooth,
    /** <summary>The battery.</summary> */
    Battery
};

/** <summary>How one status icon looks just now.</summary> */
struct Look {
    /** <summary>Whether it has a slot on the dock at all.</summary> */
    bool shows = false;
    /** <summary>The icon's theme name.</summary> */
    QString icon;
    /** <summary>What it is, for a screen reader.</summary> */
    QString title;
    /** <summary>Its state in words.</summary> */
    QString tip;
    /** <summary>Whether it asks for attention, which puts the active mark on it.</summary> */
    bool attention = false;
};

/** <summary>What is known of the network, in NetworkManager's own numbers.</summary> */
struct NetworkState {
    /** <summary>Whether NetworkManager answered. Without it there is no icon.</summary> */
    bool present = false;
    /** <summary>NetworkManager's State: 40 is connecting, 50 to 70 are connected.</summary> */
    int state = 0;
    /** <summary>NetworkManager's Connectivity: 2 is a sign in page in the way, 3 is limited. 0 is unknown and says nothing.</summary> */
    int connectivity = 0;
    /** <summary>The main connection's type, such as "802-11-wireless" or "802-3-ethernet". Empty when there is none.</summary> */
    QString type;
    /** <summary>The main connection's name.</summary> */
    QString name;
    /** <summary>Wi-Fi signal, 0 to 100, or -1 when not known.</summary> */
    int strength = -1;
};

/** <summary>What is known of the default sound output.</summary> */
struct VolumeState {
    /** <summary>Whether the sound server answered.</summary> */
    bool present = false;
    /** <summary>The loudest channel, in per cent. May be over 100.</summary> */
    int percent = 0;
    /** <summary>Whether it is muted.</summary> */
    bool muted = false;
};

/** <summary>What is known of Bluetooth.</summary> */
struct BluetoothState {
    /** <summary>Whether the machine has an adapter.</summary> */
    bool present = false;
    /** <summary>Whether any adapter is switched on.</summary> */
    bool powered = false;
    /** <summary>The names of the devices connected.</summary> */
    QStringList connected;
};

/** <summary>What is known of the battery, in UPower's own numbers.</summary> */
struct BatteryState {
    /** <summary>Whether the machine has a battery that powers it.</summary> */
    bool present = false;
    /** <summary>Charge, 0 to 100.</summary> */
    double percent = 0;
    /** <summary>UPower's State: 1 charging, 2 discharging, 3 empty, 4 full, 5 waiting to charge, 6 waiting to discharge.</summary> */
    int state = 0;
};

/** <summary>One drive, as UDisks describes it.</summary> */
struct Drive {
    /** <summary>How it is connected, such as "usb" or "sdio". Empty for most built in drives.</summary> */
    QString bus;
    /** <summary>Whether the drive or what is in it can be taken out.</summary> */
    bool removable = false;
    /** <summary>Whether there is anything in it. A card reader with no card has none.</summary> */
    bool hasMedia = false;
};

/** <summary>The network icon.</summary> <param name="s">The state.</param> <returns>How it looks. Shows whenever NetworkManager runs, connected or not.</returns> */
Look network(const NetworkState &s);
/** <summary>The devices icon.</summary> <param name="names">The names of the drives plugged in.</param> <returns>How it looks. Shows only while there is at least one.</returns> */
Look devices(const QStringList &names);
/** <summary>The volume icon.</summary> <param name="s">The state.</param> <returns>How it looks.</returns> */
Look volume(const VolumeState &s);
/** <summary>The Bluetooth icon.</summary> <param name="s">The state.</param> <returns>How it looks. Shows whenever there is an adapter, on or off.</returns> */
Look bluetooth(const BluetoothState &s);
/** <summary>The battery icon.</summary> <param name="s">The state.</param> <returns>How it looks. Asks for attention at 10 per cent or less while not charging.</returns> */
Look battery(const BatteryState &s);

/** <summary>Whether a drive belongs under the devices icon.</summary> <param name="d">The drive.</param> <returns>True for a drive with something in it that is removable or on USB or a card slot.</returns> */
bool isPluggedIn(const Drive &d);

/**
 * <summary>Reads the sound server's answers about its default output.</summary>
 * <param name="volume">What `pactl get-sink-volume` printed, in the C locale.</param>
 * <param name="mute">What `pactl get-sink-mute` printed, in the C locale.</param>
 * <returns>The state, with present false when no percentage could be read.</returns>
 */
VolumeState readVolume(const QString &volume, const QString &mute);
/**
 * <summary>The volume after a turn of the wheel.</summary>
 * <param name="percent">The volume now.</param>
 * <param name="notches">Notches turned, above 0 for louder.</param>
 * <returns>Five per cent a notch, never below 0. Never raised past 100, but a volume already past it is left where it is rather than pulled down.</returns>
 */
int volumeAfter(int percent, int notches);

/** <summary>The Plasma widget a click opens in a window of its own.</summary> <param name="kind">The icon.</param> <returns>The widget's id.</returns> */
QString widgetFor(Kind kind);
/** <summary>The System Settings page a right click opens, and a left click where the widget cannot be opened.</summary> <param name="kind">The icon.</param> <returns>The page's name.</returns> */
QString settingsPageFor(Kind kind);
/**
 * <summary>What a click opens on Cinnamon, which has no window of its own for one of its panel's icons.</summary>
 * <param name="kind">The icon.</param>
 * <param name="settings">False for a left click, true for a right click.</param>
 * <returns>
 * The commands to try in order, each a program and its arguments; the first
 * whose program is installed is started. Left click: network
 * "cinnamon-settings network", "nm-connection-editor"; devices
 * "nemo computer:///", "xdg-open computer:///"; volume
 * "cinnamon-settings sound", "pavucontrol"; Bluetooth "blueman-manager",
 * "blueberry"; battery "cinnamon-settings power". Right click: network
 * "nm-connection-editor", "cinnamon-settings network"; devices
 * "gnome-disks", "nemo computer:///"; volume "pavucontrol",
 * "cinnamon-settings sound"; Bluetooth and battery as for a left click.
 * </returns>
 */
QList<QStringList> cinnamonCommands(Kind kind, bool settings);
/** <summary>The icon's key among the tray's rows.</summary> <param name="kind">The icon.</param> <returns>Such as "status/network". No real tray item can have it, since a bus name always holds a dot or a colon.</returns> */
QString keyFor(Kind kind);

} // namespace Wobbledock::StatusRules
