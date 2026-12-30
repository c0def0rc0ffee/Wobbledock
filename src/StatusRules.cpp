/**
 * <summary>The status icons' rules that need no desktop: see StatusRules.h.</summary>
 */
#include "StatusRules.h"

#include <QCoreApplication>
#include <QRegularExpression>
#include <QtMath>

namespace Wobbledock::StatusRules {

namespace {

/** <summary>Translates a string of this file.</summary> <param name="text">The English.</param> <returns>The translation, or the English.</returns> */
QString tr(const char *text)
{
    return QCoreApplication::translate("StatusRules", text);
}

/** <summary>The Wi-Fi icon for a signal.</summary> <param name="strength">0 to 100, or -1 when not known, which is drawn as full rather than as no signal.</param> <returns>The icon's name, in steps of 20 from 20.</returns> */
QString wifiIcon(int strength)
{
    const int step = strength < 0 ? 100 : qBound(20, (strength + 19) / 20 * 20, 100);
    return QStringLiteral("network-wireless-%1").arg(step);
}

} // namespace

Look network(const NetworkState &s)
{
    Look look;
    look.shows = s.present;
    look.title = tr("Network");
    if (s.state == 40) {
        look.icon = QStringLiteral("network-wired-available");
        look.tip = tr("Connecting");
        return look;
    }
    if (s.state < 50) {
        look.icon = QStringLiteral("network-unavailable");
        look.tip = tr("Not connected");
        return look;
    }
    const bool wifi = s.type == QLatin1String("802-11-wireless");
    look.icon = wifi ? wifiIcon(s.strength) : QStringLiteral("network-wired-activated");
    look.tip = s.name.isEmpty() ? tr("Connected") : s.name;
    if (wifi && s.strength >= 0) {
        look.tip += QStringLiteral(", %1%").arg(s.strength);
    }
    if (s.connectivity == 2 || s.connectivity == 3) {
        look.icon = QStringLiteral("network-limited");
        look.tip += QStringLiteral(", ") + (s.connectivity == 2 ? tr("sign in needed") : tr("no internet"));
    }
    return look;
}

Look devices(const QStringList &names)
{
    Look look;
    look.shows = !names.isEmpty();
    look.icon = QStringLiteral("device-notifier");
    look.title = tr("Disks and devices");
    look.tip = names.join(QStringLiteral(", "));
    return look;
}

Look volume(const VolumeState &s)
{
    Look look;
    look.shows = s.present;
    look.title = tr("Volume");
    look.tip = s.muted ? tr("Muted") : QStringLiteral("%1%").arg(s.percent);
    if (s.muted || s.percent <= 0) {
        look.icon = QStringLiteral("audio-volume-muted");
    } else if (s.percent <= 33) {
        look.icon = QStringLiteral("audio-volume-low");
    } else if (s.percent <= 66) {
        look.icon = QStringLiteral("audio-volume-medium");
    } else {
        look.icon = QStringLiteral("audio-volume-high");
    }
    return look;
}

Look bluetooth(const BluetoothState &s)
{
    Look look;
    look.shows = s.present;
    look.title = tr("Bluetooth");
    const bool linked = s.powered && !s.connected.isEmpty();
    look.icon = linked ? QStringLiteral("network-bluetooth-activated") : QStringLiteral("network-bluetooth");
    look.tip = !s.powered ? tr("Off") : linked ? s.connected.join(QStringLiteral(", ")) : tr("On, nothing connected");
    return look;
}

Look battery(const BatteryState &s)
{
    Look look;
    look.shows = s.present;
    look.title = tr("Battery");
    const double percent = qBound(0.0, s.percent, 100.0);
    const int step = qRound(percent / 10.0) * 10;
    const bool charging = s.state == 1 || s.state == 4 || s.state == 5;
    look.icon = QStringLiteral("battery-%1").arg(step, 3, 10, QLatin1Char('0'));
    if (charging) {
        look.icon += QStringLiteral("-charging");
    }
    look.tip = QStringLiteral("%1%").arg(qRound(percent));
    if (s.state == 1) {
        look.tip += QStringLiteral(", ") + tr("charging");
    } else if (s.state == 4) {
        look.tip += QStringLiteral(", ") + tr("full");
    }
    look.attention = s.present && !charging && percent <= 10.0;
    return look;
}

bool isPluggedIn(const Drive &d)
{
    return d.hasMedia && (d.removable || d.bus == QLatin1String("usb") || d.bus == QLatin1String("sdio"));
}

VolumeState readVolume(const QString &volume, const QString &mute)
{
    VolumeState s;
    static const QRegularExpression number(QStringLiteral("(\\d+)%"));
    auto found = number.globalMatch(volume);
    while (found.hasNext()) {
        s.percent = qMax(s.percent, found.next().captured(1).toInt());
        s.present = true;
    }
    s.muted = mute.contains(QLatin1String("yes"), Qt::CaseInsensitive);
    return s;
}

int volumeAfter(int percent, int notches)
{
    return qBound(0, percent + notches * 5, qMax(100, percent));
}

QString widgetFor(Kind kind)
{
    switch (kind) {
    case Kind::Network:
        return QStringLiteral("org.kde.plasma.networkmanagement");
    case Kind::Devices:
        return QStringLiteral("org.kde.plasma.devicenotifier");
    case Kind::Volume:
        return QStringLiteral("org.kde.plasma.volume");
    case Kind::Bluetooth:
        return QStringLiteral("org.kde.plasma.bluetooth");
    case Kind::Battery:
        return QStringLiteral("org.kde.plasma.battery");
    }
    return {};
}

QString settingsPageFor(Kind kind)
{
    switch (kind) {
    case Kind::Network:
        return QStringLiteral("kcm_networkmanagement");
    case Kind::Devices:
        return QStringLiteral("kcm_device_automounter");
    case Kind::Volume:
        return QStringLiteral("kcm_pulseaudio");
    case Kind::Bluetooth:
        return QStringLiteral("kcm_bluetooth");
    case Kind::Battery:
        return QStringLiteral("kcm_powerdevilprofilesconfig");
    }
    return {};
}

QList<QStringList> cinnamonCommands(Kind kind, bool settings)
{
    const QStringList networkSettings{QStringLiteral("cinnamon-settings"), QStringLiteral("network")};
    const QStringList connections{QStringLiteral("nm-connection-editor")};
    const QStringList computer{QStringLiteral("nemo"), QStringLiteral("computer:///")};
    const QStringList soundSettings{QStringLiteral("cinnamon-settings"), QStringLiteral("sound")};
    const QStringList mixer{QStringLiteral("pavucontrol")};
    switch (kind) {
    case Kind::Network:
        return settings ? QList<QStringList>{connections, networkSettings} : QList<QStringList>{networkSettings, connections};
    case Kind::Devices:
        return settings ? QList<QStringList>{{QStringLiteral("gnome-disks")}, computer}
                        : QList<QStringList>{computer, {QStringLiteral("xdg-open"), QStringLiteral("computer:///")}};
    case Kind::Volume:
        return settings ? QList<QStringList>{mixer, soundSettings} : QList<QStringList>{soundSettings, mixer};
    case Kind::Bluetooth:
        return {{QStringLiteral("blueman-manager")}, {QStringLiteral("blueberry")}};
    case Kind::Battery:
        return {{QStringLiteral("cinnamon-settings"), QStringLiteral("power")}};
    }
    return {};
}

QString keyFor(Kind kind)
{
    switch (kind) {
    case Kind::Network:
        return QStringLiteral("status/network");
    case Kind::Devices:
        return QStringLiteral("status/devices");
    case Kind::Volume:
        return QStringLiteral("status/volume");
    case Kind::Bluetooth:
        return QStringLiteral("status/bluetooth");
    case Kind::Battery:
        return QStringLiteral("status/battery");
    }
    return {};
}

} // namespace Wobbledock::StatusRules
