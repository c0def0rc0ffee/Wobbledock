/**
 * <summary>Tests for StatusRules: when each of the dock's own status icons shows, which icon it wears, what it says and how the volume is read and changed.</summary>
 * <remarks>The pactl answers are the forms PipeWire's and PulseAudio's pactl print in the C locale. State numbers are NetworkManager's and UPower's own.</remarks>
 */
#include <QtTest>

#include "StatusRules.h"

using namespace Wobbledock::StatusRules;

/** <summary>Tests for StatusRules.</summary> */
class TstStatusRules : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    /** <summary>The data for networkLooks.</summary> */
    void networkLooks_data()
    {
        QTest::addColumn<int>("state");
        QTest::addColumn<int>("connectivity");
        QTest::addColumn<QString>("type");
        QTest::addColumn<int>("strength");
        QTest::addColumn<QString>("icon");
        QTest::addColumn<QString>("tip");
        const QString wifi = QStringLiteral("802-11-wireless");
        const QString wired = QStringLiteral("802-3-ethernet");
        QTest::newRow("wired") << 70 << 4 << wired << -1 << "network-wired-activated" << "Home";
        QTest::newRow("wifi full") << 70 << 4 << wifi << 100 << "network-wireless-100" << "Home, 100%";
        QTest::newRow("wifi 81 rounds up") << 70 << 4 << wifi << 81 << "network-wireless-100" << "Home, 81%";
        QTest::newRow("wifi 80") << 70 << 4 << wifi << 80 << "network-wireless-80" << "Home, 80%";
        QTest::newRow("wifi weakest") << 70 << 4 << wifi << 0 << "network-wireless-20" << "Home, 0%";
        QTest::newRow("wifi strength unknown") << 70 << 4 << wifi << -1 << "network-wireless-100" << "Home";
        QTest::newRow("no internet") << 60 << 3 << wifi << 80 << "network-limited" << "Home, 80%, no internet";
        QTest::newRow("sign in page") << 60 << 2 << wired << -1 << "network-limited" << "Home, sign in needed";
        QTest::newRow("connectivity unknown") << 70 << 0 << wired << -1 << "network-wired-activated" << "Home";
        QTest::newRow("connecting") << 40 << 1 << QString() << -1 << "network-wired-available" << "Connecting";
        QTest::newRow("disconnected") << 20 << 1 << QString() << -1 << "network-unavailable" << "Not connected";
    }
    /** <summary>The network icon follows the connection.</summary> */
    void networkLooks()
    {
        QFETCH(int, state);
        QFETCH(int, connectivity);
        QFETCH(QString, type);
        QFETCH(int, strength);
        NetworkState s{true, state, connectivity, type, QStringLiteral("Home"), strength};
        const Look look = network(s);
        QVERIFY(look.shows);
        QTEST(look.icon, "icon");
        QTEST(look.tip, "tip");
    }

    /** <summary>Nothing shows for a service that is missing or hardware that is not there.</summary> */
    void absentMeansNoIcon()
    {
        QVERIFY(!network({}).shows);
        QVERIFY(!devices({}).shows);
        QVERIFY(!volume({}).shows);
        QVERIFY(!bluetooth({}).shows);
        QVERIFY(!battery({}).shows);
        QVERIFY(!battery({}).attention);
    }

    /** <summary>The devices icon names what is plugged in.</summary> */
    void devicesNamed()
    {
        const Look look = devices({QStringLiteral("Stick"), QStringLiteral("Card")});
        QVERIFY(look.shows);
        QCOMPARE(look.tip, QStringLiteral("Stick, Card"));
    }

    /** <summary>Which drives count as plugged in.</summary> */
    void drives()
    {
        QVERIFY(isPluggedIn({QStringLiteral("usb"), true, true}));
        // A USB hard disk usually says it is not removable.
        QVERIFY(isPluggedIn({QStringLiteral("usb"), false, true}));
        QVERIFY(isPluggedIn({QStringLiteral("sdio"), false, true}));
        // A disc in a built in drive.
        QVERIFY(isPluggedIn({QString(), true, true}));
        // A card reader with no card.
        QVERIFY(!isPluggedIn({QStringLiteral("usb"), true, false}));
        // The machine's own disk.
        QVERIFY(!isPluggedIn({QString(), false, true}));
    }

    /** <summary>The data for volumeLooks.</summary> */
    void volumeLooks_data()
    {
        QTest::addColumn<int>("percent");
        QTest::addColumn<bool>("muted");
        QTest::addColumn<QString>("icon");
        QTest::addColumn<QString>("tip");
        QTest::newRow("nought") << 0 << false << "audio-volume-muted" << "0%";
        QTest::newRow("low") << 33 << false << "audio-volume-low" << "33%";
        QTest::newRow("medium") << 34 << false << "audio-volume-medium" << "34%";
        QTest::newRow("high") << 67 << false << "audio-volume-high" << "67%";
        QTest::newRow("over") << 130 << false << "audio-volume-high" << "130%";
        QTest::newRow("muted") << 70 << true << "audio-volume-muted" << "Muted";
    }
    /** <summary>The volume icon follows the volume.</summary> */
    void volumeLooks()
    {
        QFETCH(int, percent);
        QFETCH(bool, muted);
        const Look look = volume({true, percent, muted});
        QTEST(look.icon, "icon");
        QTEST(look.tip, "tip");
    }

    /** <summary>The sound server's answers are read, the loudest channel winning.</summary> */
    void volumeRead()
    {
        const VolumeState s = readVolume(
            QStringLiteral("Volume: front-left: 26214 /  40% / -23.88 dB,   front-right: 32768 /  50% / -18.06 dB\n        balance 0.20\n"),
            QStringLiteral("Mute: no\n"));
        QVERIFY(s.present);
        QCOMPARE(s.percent, 50);
        QVERIFY(!s.muted);
        QVERIFY(readVolume(QStringLiteral("Volume: mono: 0 / 0% / -inf dB"), QStringLiteral("Mute: yes\n")).muted);
        QVERIFY(!readVolume(QString(), QString()).present);
        QVERIFY(!readVolume(QStringLiteral("Connection failure: Connection refused"), QString()).present);
    }

    /** <summary>The wheel stops at nought and at 100, and never pulls a louder volume down.</summary> */
    void volumeWheel()
    {
        QCOMPARE(volumeAfter(50, 1), 55);
        QCOMPARE(volumeAfter(50, -2), 40);
        QCOMPARE(volumeAfter(98, 1), 100);
        QCOMPARE(volumeAfter(3, -1), 0);
        QCOMPARE(volumeAfter(130, 1), 130);
        QCOMPARE(volumeAfter(130, -1), 125);
    }

    /** <summary>Bluetooth off, on and connected.</summary> */
    void bluetoothLooks()
    {
        const QStringList one{QStringLiteral("Headphones")};
        QCOMPARE(bluetooth({true, false, {}}).tip, QStringLiteral("Off"));
        QCOMPARE(bluetooth({true, true, {}}).icon, QStringLiteral("network-bluetooth"));
        QCOMPARE(bluetooth({true, true, one}).icon, QStringLiteral("network-bluetooth-activated"));
        QCOMPARE(bluetooth({true, true, one}).tip, QStringLiteral("Headphones"));
        // A device left listed as connected by an adapter that was switched off.
        QCOMPARE(bluetooth({true, false, one}).tip, QStringLiteral("Off"));
    }

    /** <summary>The data for batteryLooks.</summary> */
    void batteryLooks_data()
    {
        QTest::addColumn<double>("percent");
        QTest::addColumn<int>("state");
        QTest::addColumn<QString>("icon");
        QTest::addColumn<QString>("tip");
        QTest::addColumn<bool>("attention");
        QTest::newRow("full") << 100.0 << 4 << "battery-100-charging" << "100%, full" << false;
        QTest::newRow("charging") << 42.0 << 1 << "battery-040-charging" << "42%, charging" << false;
        QTest::newRow("discharging") << 78.0 << 2 << "battery-080" << "78%" << false;
        QTest::newRow("eleven") << 11.0 << 2 << "battery-010" << "11%" << false;
        QTest::newRow("low") << 10.0 << 2 << "battery-010" << "10%" << true;
        QTest::newRow("low but charging") << 5.0 << 1 << "battery-010-charging" << "5%, charging" << false;
        QTest::newRow("empty") << 0.0 << 3 << "battery-000" << "0%" << true;
        QTest::newRow("nonsense") << 140.0 << 2 << "battery-100" << "100%" << false;
    }
    /** <summary>The battery icon follows the charge, and asks for attention when low.</summary> */
    void batteryLooks()
    {
        QFETCH(double, percent);
        QFETCH(int, state);
        const Look look = battery({true, percent, state});
        QTEST(look.icon, "icon");
        QTEST(look.tip, "tip");
        QTEST(look.attention, "attention");
    }

    /** <summary>Every icon has a widget, a settings page and a key of its own.</summary> */
    void everyKindIsComplete()
    {
        QStringList keys;
        for (Kind kind : {Kind::Network, Kind::Devices, Kind::Volume, Kind::Bluetooth, Kind::Battery}) {
            QVERIFY(widgetFor(kind).startsWith(QLatin1String("org.kde.plasma.")));
            QVERIFY(settingsPageFor(kind).startsWith(QLatin1String("kcm_")));
            QVERIFY(!keys.contains(keyFor(kind)));
            keys.append(keyFor(kind));
        }
    }
};

QTEST_GUILESS_MAIN(TstStatusRules)
#include "tst_statusrules.moc"
