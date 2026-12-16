/**
 * <summary>Specification tests for the dock's status icon rules, written from the written specification alone.</summary>
 * <remarks>
 * Covers when each icon shows, the icon names and tips for the network, devices,
 * volume, Bluetooth and battery, the reading of pactl output, the wheel
 * arithmetic, and the widget, settings page and key lookups. Awkward inputs and
 * boundaries are favoured over the common path.
 * </remarks>
 */
#include <QtTest>

#include "StatusRules.h"

using namespace Wobbledock::StatusRules;

/** <summary>Specification tests for the status icon rules.</summary> */
class TstSpecStatusRules : public QObject
{
    Q_OBJECT

    /**
     * <summary>Builds a connected Wi-Fi state.</summary>
     * <param name="strength">The signal, or -1 when unknown.</param>
     * <returns>A connected wireless state named "Home".</returns>
     */
    static NetworkState wifi(int strength)
    {
        NetworkState s;
        s.present = true;
        s.state = 70;
        s.type = QStringLiteral("802-11-wireless");
        s.name = QStringLiteral("Home");
        s.strength = strength;
        return s;
    }

    /**
     * <summary>Builds a connected wired state.</summary>
     * <returns>A connected Ethernet state named "Office".</returns>
     */
    static NetworkState wired()
    {
        NetworkState s;
        s.present = true;
        s.state = 70;
        s.type = QStringLiteral("802-3-ethernet");
        s.name = QStringLiteral("Office");
        return s;
    }

    /**
     * <summary>Builds a battery state.</summary>
     * <param name="percent">The charge.</param>
     * <param name="state">UPower's state.</param>
     * <returns>A present battery.</returns>
     */
    static BatteryState batt(double percent, int state)
    {
        BatteryState b;
        b.present = true;
        b.percent = percent;
        b.state = state;
        return b;
    }

    /**
     * <summary>Builds a volume state.</summary>
     * <param name="percent">The level.</param>
     * <param name="muted">Whether muted.</param>
     * <returns>A present volume state.</returns>
     */
    static VolumeState vol(int percent, bool muted = false)
    {
        VolumeState v;
        v.present = true;
        v.percent = percent;
        v.muted = muted;
        return v;
    }

private Q_SLOTS:
    /** <summary>Network does not show when NetworkManager is absent.</summary> */
    void networkAbsentHidden()
    {
        NetworkState s = wired();
        s.present = false;
        QVERIFY(!network(s).shows);
    }

    /** <summary>Volume does not show when the sound server is absent.</summary> */
    void volumeAbsentHidden()
    {
        VolumeState v = vol(50);
        v.present = false;
        QVERIFY(!volume(v).shows);
    }

    /** <summary>Bluetooth does not show without an adapter.</summary> */
    void bluetoothAbsentHidden()
    {
        BluetoothState b;
        b.powered = true;
        b.connected << QStringLiteral("Mouse");
        QVERIFY(!bluetooth(b).shows);
    }

    /** <summary>Battery does not show when absent.</summary> */
    void batteryAbsentHidden()
    {
        BatteryState b = batt(50, 2);
        b.present = false;
        QVERIFY(!battery(b).shows);
    }

    /** <summary>Devices does not show with nothing plugged in.</summary> */
    void devicesEmptyHidden()
    {
        QVERIFY(!devices(QStringList()).shows);
    }

    /** <summary>Network shows when disconnected, with the right tip and icon.</summary> */
    void networkDisconnected()
    {
        NetworkState s;
        s.present = true;
        s.state = 20;
        const Look l = network(s);
        QVERIFY(l.shows);
        QCOMPARE(l.tip, QStringLiteral("Not connected"));
        QCOMPARE(l.icon, QStringLiteral("network-unavailable"));
    }

    /** <summary>Network while connecting says Connecting and wears the available icon.</summary> */
    void networkConnecting()
    {
        NetworkState s;
        s.present = true;
        s.state = 40;
        const Look l = network(s);
        QVERIFY(l.shows);
        QCOMPARE(l.tip, QStringLiteral("Connecting"));
        QCOMPARE(l.icon, QStringLiteral("network-wired-available"));
    }

    /** <summary>Every state from 50 to 70 counts as connected, with the connection's name as tip.</summary> */
    void networkConnectedStatesRange()
    {
        for (int st : {50, 60, 70}) {
            NetworkState s = wired();
            s.state = st;
            const Look l = network(s);
            QVERIFY2(l.shows, "connected state shows");
            QCOMPARE(l.tip, QStringLiteral("Office"));
            QCOMPARE(l.icon, QStringLiteral("network-wired-activated"));
        }
    }

    /** <summary>A connected network with no name says Connected.</summary> */
    void networkConnectedNoName()
    {
        NetworkState s = wired();
        s.name.clear();
        QCOMPARE(network(s).tip, QStringLiteral("Connected"));
    }

    /** <summary>Wi-Fi with a known signal adds the percentage to the tip.</summary> */
    void wifiTipHasSignal()
    {
        QCOMPARE(network(wifi(73)).tip, QStringLiteral("Home, 73%"));
    }

    /** <summary>Wi-Fi with an unknown signal adds no percentage.</summary> */
    void wifiUnknownSignalNoPercentInTip()
    {
        QCOMPARE(network(wifi(-1)).tip, QStringLiteral("Home"));
    }

    /** <summary>Wi-Fi signal rounds up to the next step of 20 and never goes below 20.</summary> */
    void wifiIconRoundsUpToStep()
    {
        const QList<QPair<int, QString>> cases = {
            {0, "20"}, {1, "20"}, {20, "20"}, {21, "40"}, {40, "40"}, {41, "60"},
            {60, "60"}, {61, "80"}, {80, "80"}, {81, "100"}, {99, "100"}, {100, "100"}};
        for (const auto &c : cases) {
            QCOMPARE(network(wifi(c.first)).icon, QStringLiteral("network-wireless-") + c.second);
        }
    }

    /** <summary>An unknown Wi-Fi signal draws as full strength.</summary> */
    void wifiUnknownSignalDrawsFull()
    {
        QCOMPARE(network(wifi(-1)).icon, QStringLiteral("network-wireless-100"));
    }

    /** <summary>A portal makes the icon network-limited and the tip ends with sign in needed.</summary> */
    void networkPortalWarns()
    {
        NetworkState s = wired();
        s.connectivity = 2;
        const Look l = network(s);
        QCOMPARE(l.icon, QStringLiteral("network-limited"));
        QVERIFY(l.tip.endsWith(QStringLiteral(", sign in needed")));
    }

    /** <summary>Limited connectivity makes the icon network-limited and the tip ends with no internet.</summary> */
    void networkLimitedWarns()
    {
        NetworkState s = wifi(90);
        s.connectivity = 3;
        const Look l = network(s);
        QCOMPARE(l.icon, QStringLiteral("network-limited"));
        QVERIFY(l.tip.endsWith(QStringLiteral(", no internet")));
    }

    /** <summary>Unknown connectivity raises no warning.</summary> */
    void networkUnknownConnectivityNoWarning()
    {
        NetworkState s = wired();
        s.connectivity = 0;
        const Look l = network(s);
        QCOMPARE(l.icon, QStringLiteral("network-wired-activated"));
        QCOMPARE(l.tip, QStringLiteral("Office"));
    }

    /** <summary>Devices tip joins names with a comma and a space and wears the notifier icon.</summary> */
    void devicesTipAndIcon()
    {
        const Look l = devices(QStringList() << QStringLiteral("Stick") << QStringLiteral("Card") << QStringLiteral("Disk"));
        QVERIFY(l.shows);
        QCOMPARE(l.tip, QStringLiteral("Stick, Card, Disk"));
        QCOMPARE(l.icon, QStringLiteral("device-notifier"));
    }

    /** <summary>A single device gives its bare name as tip.</summary> */
    void devicesSingleName()
    {
        QCOMPARE(devices(QStringList() << QStringLiteral("Stick")).tip, QStringLiteral("Stick"));
    }

    /** <summary>A removable drive with media counts.</summary> */
    void driveRemovableWithMediaCounts()
    {
        Drive d;
        d.removable = true;
        d.hasMedia = true;
        QVERIFY(isPluggedIn(d));
    }

    /** <summary>A fixed drive on USB with media counts.</summary> */
    void driveUsbWithMediaCounts()
    {
        Drive d;
        d.bus = QStringLiteral("usb");
        d.hasMedia = true;
        QVERIFY(isPluggedIn(d));
    }

    /** <summary>A fixed drive on sdio with media counts.</summary> */
    void driveSdioWithMediaCounts()
    {
        Drive d;
        d.bus = QStringLiteral("sdio");
        d.hasMedia = true;
        QVERIFY(isPluggedIn(d));
    }

    /** <summary>An empty card reader does not count, however it is attached.</summary> */
    void driveWithoutMediaDoesNotCount()
    {
        Drive d;
        d.hasMedia = false;
        d.removable = true;
        d.bus = QStringLiteral("usb");
        QVERIFY(!isPluggedIn(d));
        d.bus = QStringLiteral("sdio");
        QVERIFY(!isPluggedIn(d));
    }

    /** <summary>The computer's own disk does not count.</summary> */
    void driveInternalDoesNotCount()
    {
        Drive d;
        d.hasMedia = true;
        QVERIFY(!isPluggedIn(d));
        d.bus = QStringLiteral("ata");
        QVERIFY(!isPluggedIn(d));
        d.bus = QStringLiteral("nvme");
        QVERIFY(!isPluggedIn(d));
    }

    /** <summary>Volume icon is muted when muted, even at full level.</summary> */
    void volumeMutedIcon()
    {
        const Look l = volume(vol(80, true));
        QCOMPARE(l.icon, QStringLiteral("audio-volume-muted"));
        QCOMPARE(l.tip, QStringLiteral("Muted"));
    }

    /** <summary>Volume icon is muted at 0 per cent and the tip is 0%.</summary> */
    void volumeZeroIsMutedIcon()
    {
        const Look l = volume(vol(0));
        QCOMPARE(l.icon, QStringLiteral("audio-volume-muted"));
        QCOMPARE(l.tip, QStringLiteral("0%"));
    }

    /** <summary>Volume icon steps at 33 and 66 per cent.</summary> */
    void volumeIconBoundaries()
    {
        QCOMPARE(volume(vol(1)).icon, QStringLiteral("audio-volume-low"));
        QCOMPARE(volume(vol(33)).icon, QStringLiteral("audio-volume-low"));
        QCOMPARE(volume(vol(34)).icon, QStringLiteral("audio-volume-medium"));
        QCOMPARE(volume(vol(66)).icon, QStringLiteral("audio-volume-medium"));
        QCOMPARE(volume(vol(67)).icon, QStringLiteral("audio-volume-high"));
        QCOMPARE(volume(vol(100)).icon, QStringLiteral("audio-volume-high"));
        QCOMPARE(volume(vol(150)).icon, QStringLiteral("audio-volume-high"));
    }

    /** <summary>Volume tip is the percentage, including over 100.</summary> */
    void volumeTipPercent()
    {
        QCOMPARE(volume(vol(42)).tip, QStringLiteral("42%"));
        QCOMPARE(volume(vol(130)).tip, QStringLiteral("130%"));
    }

    /** <summary>readVolume reads a single channel and the mute flag.</summary> */
    void readVolumeSingleChannel()
    {
        const VolumeState v = readVolume(
            QStringLiteral("Volume: mono: 39322 / 60% / -13.31 dB\n        balance 0.00\n"),
            QStringLiteral("Mute: no\n"));
        QVERIFY(v.present);
        QCOMPARE(v.percent, 60);
        QVERIFY(!v.muted);
    }

    /** <summary>readVolume takes the loudest of several channels, whichever side it is on.</summary> */
    void readVolumeLoudestChannel()
    {
        const QString left = QStringLiteral(
            "Volume: front-left: 65536 / 100% / 0.00 dB,   front-right: 32768 / 50% / -18.06 dB\n"
            "        balance -0.50\n");
        const QString right = QStringLiteral(
            "Volume: front-left: 19661 / 30% / -31.37 dB,   front-right: 45875 / 70% / -9.29 dB\n"
            "        balance 0.40\n");
        QCOMPARE(readVolume(left, QStringLiteral("Mute: no")).percent, 100);
        QCOMPARE(readVolume(right, QStringLiteral("Mute: no")).percent, 70);
    }

    /** <summary>readVolume reads a volume above 100 per cent.</summary> */
    void readVolumeAboveHundred()
    {
        const VolumeState v = readVolume(
            QStringLiteral("Volume: front-left: 98304 / 150% / 10.57 dB,   front-right: 98304 / 150% / 10.57 dB\n"),
            QStringLiteral("Mute: no\n"));
        QVERIFY(v.present);
        QCOMPARE(v.percent, 150);
    }

    /** <summary>readVolume reads Mute: yes as muted.</summary> */
    void readVolumeMuted()
    {
        const VolumeState v = readVolume(
            QStringLiteral("Volume: mono: 39322 / 60% / -13.31 dB\n"), QStringLiteral("Mute: yes\n"));
        QVERIFY(v.present);
        QVERIFY(v.muted);
    }

    /** <summary>readVolume reports not present when there is no percentage, for empty and junk input.</summary> */
    void readVolumeNoPercentNotPresent()
    {
        QVERIFY(!readVolume(QString(), QString()).present);
        QVERIFY(!readVolume(QStringLiteral("Failure: Connection refused\n"), QStringLiteral("Mute: no\n")).present);
        QVERIFY(!readVolume(QStringLiteral("Volume: front-left: 100 / x% / 0 dB\n"), QStringLiteral("Mute: no\n")).present);
    }

    /** <summary>A notch up adds 5 and a notch down takes 5.</summary> */
    void wheelFiveANotch()
    {
        QCOMPARE(volumeAfter(50, 1), 55);
        QCOMPARE(volumeAfter(50, -1), 45);
        QCOMPARE(volumeAfter(50, 3), 65);
        QCOMPARE(volumeAfter(50, -3), 35);
    }

    /** <summary>The wheel never goes below 0.</summary> */
    void wheelFloorsAtZero()
    {
        QCOMPARE(volumeAfter(3, -1), 0);
        QCOMPARE(volumeAfter(0, -1), 0);
        QCOMPARE(volumeAfter(50, -100), 0);
    }

    /** <summary>The wheel never raises past 100.</summary> */
    void wheelCapsAtHundred()
    {
        QCOMPARE(volumeAfter(98, 1), 100);
        QCOMPARE(volumeAfter(100, 1), 100);
        QCOMPARE(volumeAfter(95, 1), 100);
        QCOMPARE(volumeAfter(50, 100), 100);
    }

    /** <summary>A volume above 100 is not pulled down by turning up.</summary> */
    void wheelKeepsOverHundredWhenTurnedUp()
    {
        QCOMPARE(volumeAfter(120, 1), 120);
        QCOMPARE(volumeAfter(101, 1), 101);
        QCOMPARE(volumeAfter(120, 4), 120);
    }

    /** <summary>A volume above 100 goes down 5 a notch normally.</summary> */
    void wheelLowersOverHundred()
    {
        QCOMPARE(volumeAfter(120, -1), 115);
        QCOMPARE(volumeAfter(103, -1), 98);
    }

    /** <summary>Bluetooth with an adapter that is unpowered says Off whatever is listed as connected.</summary> */
    void bluetoothOff()
    {
        BluetoothState b;
        b.present = true;
        b.powered = false;
        b.connected << QStringLiteral("Mouse");
        const Look l = bluetooth(b);
        QVERIFY(l.shows);
        QCOMPARE(l.tip, QStringLiteral("Off"));
        QCOMPARE(l.icon, QStringLiteral("network-bluetooth"));
    }

    /** <summary>Bluetooth with connected devices lists them and wears the activated icon.</summary> */
    void bluetoothConnected()
    {
        BluetoothState b;
        b.present = true;
        b.powered = true;
        b.connected << QStringLiteral("Mouse") << QStringLiteral("Keyboard");
        const Look l = bluetooth(b);
        QCOMPARE(l.tip, QStringLiteral("Mouse, Keyboard"));
        QCOMPARE(l.icon, QStringLiteral("network-bluetooth-activated"));
    }

    /** <summary>Bluetooth powered with nothing connected says so and wears the plain icon.</summary> */
    void bluetoothOnNothingConnected()
    {
        BluetoothState b;
        b.present = true;
        b.powered = true;
        const Look l = bluetooth(b);
        QVERIFY(l.shows);
        QCOMPARE(l.tip, QStringLiteral("On, nothing connected"));
        QCOMPARE(l.icon, QStringLiteral("network-bluetooth"));
    }

    /** <summary>Battery icon rounds to the nearest ten with three digits.</summary> */
    void batteryIconNearestTen()
    {
        QCOMPARE(battery(batt(0, 2)).icon, QStringLiteral("battery-000"));
        QCOMPARE(battery(batt(4, 2)).icon, QStringLiteral("battery-000"));
        QCOMPARE(battery(batt(6, 2)).icon, QStringLiteral("battery-010"));
        QCOMPARE(battery(batt(54, 2)).icon, QStringLiteral("battery-050"));
        QCOMPARE(battery(batt(56, 2)).icon, QStringLiteral("battery-060"));
        QCOMPARE(battery(batt(96, 2)).icon, QStringLiteral("battery-100"));
        QCOMPARE(battery(batt(100, 2)).icon, QStringLiteral("battery-100"));
    }

    /** <summary>The charging suffix goes on for states 1, 4 and 5 only.</summary> */
    void batteryChargingSuffixByState()
    {
        for (int st : {1, 4, 5}) {
            QCOMPARE(battery(batt(56, st)).icon, QStringLiteral("battery-060-charging"));
        }
        for (int st : {2, 3, 6}) {
            QCOMPARE(battery(batt(56, st)).icon, QStringLiteral("battery-060"));
        }
    }

    /** <summary>Battery tip is the percentage, with charging for 1 and full for 4.</summary> */
    void batteryTips()
    {
        QCOMPARE(battery(batt(56, 2)).tip, QStringLiteral("56%"));
        QCOMPARE(battery(batt(56, 1)).tip, QStringLiteral("56%, charging"));
        QCOMPARE(battery(batt(100, 4)).tip, QStringLiteral("100%, full"));
        QCOMPARE(battery(batt(56, 5)).tip, QStringLiteral("56%"));
        QCOMPARE(battery(batt(56, 6)).tip, QStringLiteral("56%"));
    }

    /** <summary>Battery asks for attention at 10 per cent or less while discharging, not above.</summary> */
    void batteryAttentionBoundary()
    {
        QVERIFY(battery(batt(10, 2)).attention);
        QVERIFY(battery(batt(0, 3)).attention);
        QVERIFY(battery(batt(1, 2)).attention);
        QVERIFY(!battery(batt(11, 2)).attention);
        QVERIFY(!battery(batt(50, 2)).attention);
    }

    /** <summary>Battery asks for no attention while charging, however low.</summary> */
    void batteryNoAttentionWhileCharging()
    {
        QVERIFY(!battery(batt(5, 1)).attention);
        QVERIFY(!battery(batt(0, 1)).attention);
    }

    /** <summary>An absent battery never asks for attention.</summary> */
    void batteryAbsentNoAttention()
    {
        BatteryState b = batt(2, 2);
        b.present = false;
        QVERIFY(!battery(b).attention);
    }

    /** <summary>Percentages below 0 are held to 0.</summary> */
    void batteryClampsLow()
    {
        const Look l = battery(batt(-5, 2));
        QCOMPARE(l.icon, QStringLiteral("battery-000"));
        QCOMPARE(l.tip, QStringLiteral("0%"));
    }

    /** <summary>Percentages above 100 are held to 100.</summary> */
    void batteryClampsHigh()
    {
        const Look l = battery(batt(150, 2));
        QCOMPARE(l.icon, QStringLiteral("battery-100"));
        QCOMPARE(l.tip, QStringLiteral("100%"));
    }

    /** <summary>Plasma widget ids are the ones named.</summary> */
    void widgetIds()
    {
        QCOMPARE(widgetFor(Kind::Network), QStringLiteral("org.kde.plasma.networkmanagement"));
        QCOMPARE(widgetFor(Kind::Devices), QStringLiteral("org.kde.plasma.devicenotifier"));
        QCOMPARE(widgetFor(Kind::Volume), QStringLiteral("org.kde.plasma.volume"));
        QCOMPARE(widgetFor(Kind::Bluetooth), QStringLiteral("org.kde.plasma.bluetooth"));
        QCOMPARE(widgetFor(Kind::Battery), QStringLiteral("org.kde.plasma.battery"));
    }

    /** <summary>Every kind has a non empty kcm_ settings page.</summary> */
    void settingsPagesNonEmpty()
    {
        for (Kind k : {Kind::Network, Kind::Devices, Kind::Volume, Kind::Bluetooth, Kind::Battery}) {
            const QString p = settingsPageFor(k);
            QVERIFY(!p.isEmpty());
            QVERIFY2(p.startsWith(QStringLiteral("kcm_")), qPrintable(p));
            QVERIFY(p.size() > 4);
        }
    }

    /** <summary>Keys start with status/ and are unique per kind.</summary> */
    void keysPrefixedAndUnique()
    {
        QSet<QString> seen;
        for (Kind k : {Kind::Network, Kind::Devices, Kind::Volume, Kind::Bluetooth, Kind::Battery}) {
            const QString key = keyFor(k);
            QVERIFY2(key.startsWith(QStringLiteral("status/")), qPrintable(key));
            QVERIFY(key.size() > 7);
            QVERIFY2(!seen.contains(key), qPrintable(key));
            seen.insert(key);
        }
        QCOMPARE(seen.size(), 5);
    }
};

QTEST_GUILESS_MAIN(TstSpecStatusRules)
#include "tst_spec_statusrules.moc"
