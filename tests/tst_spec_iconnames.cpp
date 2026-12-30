/**
 * <summary>Specification tests for the icon name alternatives, written from the written specification alone.</summary>
 * <remarks>
 * Covers every listed name with its exact list in order, the word chosen for
 * each wireless strength and battery level, and names that must give nothing:
 * near misses, wrong case, stray spaces, bad numbers and non ASCII digits.
 * </remarks>
 */
#include <QtTest>

#include "IconNames.h"

using Wobbledock::IconNames::alternatives;

/** <summary>Specification tests for the icon name alternatives.</summary> */
class TstSpecIconNames : public QObject
{
    Q_OBJECT

    /**
     * <summary>Splits a space separated list of names.</summary>
     * <param name="text">The names; no icon name holds a space.</param>
     * <returns>The names in order.</returns>
     */
    static QStringList list(const char *text)
    {
        return QString::fromLatin1(text).split(QLatin1Char(' '), Qt::SkipEmptyParts);
    }

private Q_SLOTS:
    /** <summary>Supplies every fixed name with its list.</summary> */
    void fixedNames_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<QStringList>("expected");

        /** <summary>Adds one row.</summary> <param name="name">The name asked for.</param> <param name="expected">Its alternatives, space separated.</param> */
        const auto row = [](const char *name, const char *expected) {
            QTest::newRow(name) << QString::fromLatin1(name) << list(expected);
        };

        row("start-here-kde", "linuxmint-logo-ring linuxmint-logo start-here start-here-symbolic cinnamon-symbolic");
        row("applications-all", "start-here-symbolic applications-other");
        row("notifications", "xsi-notifications-symbolic preferences-system-notifications-symbolic "
                             "preferences-desktop-notification-bell preferences-desktop-notification");
        row("notifications-disabled", "xsi-notifications-disabled-symbolic notifications-disabled-symbolic");
        row("network-wired-activated", "network-wired");
        row("network-wired-available", "network-wired");
        row("network-unavailable", "network-offline network-wired-disconnected network-error");
        row("network-limited", "network-error network-offline");
        row("device-notifier", "drive-removable-media-usb drive-removable-media media-removable");
        row("network-bluetooth", "bluetooth bluetooth-symbolic");
        row("network-bluetooth-activated", "bluetooth-active bluetooth bluetooth-active-symbolic");
    }

    /** <summary>Each fixed name has exactly its listed alternatives, best first.</summary> */
    void fixedNames()
    {
        QFETCH(QString, name);
        QFETCH(QStringList, expected);
        QCOMPARE(alternatives(name), expected);
    }

    /** <summary>Supplies the listed wireless strengths.</summary> */
    void wirelessStrengths_data()
    {
        QTest::addColumn<int>("strength");
        QTest::addColumn<QString>("word");
        QTest::newRow("20") << 20 << QStringLiteral("weak");
        QTest::newRow("40") << 40 << QStringLiteral("ok");
        QTest::newRow("60") << 60 << QStringLiteral("good");
        QTest::newRow("80") << 80 << QStringLiteral("excellent");
        QTest::newRow("100") << 100 << QStringLiteral("excellent");
    }

    /** <summary>Each listed wireless strength maps to its signal word.</summary> */
    void wirelessStrengths()
    {
        QFETCH(int, strength);
        QFETCH(QString, word);
        const QStringList expected{QStringLiteral("network-wireless-signal-%1-symbolic").arg(word),
                                   QStringLiteral("network-wireless-signal-%1").arg(word),
                                   QStringLiteral("network-wireless")};
        QCOMPARE(alternatives(QStringLiteral("network-wireless-%1").arg(strength)), expected);
    }

    /** <summary>Supplies every battery level from 000 to 100.</summary> */
    void batteryLevels_data()
    {
        QTest::addColumn<QString>("digits");
        QTest::addColumn<int>("level");
        QTest::addColumn<QString>("word");
        const char *words[] = {"caution", "caution", "low", "low", "good", "good", "good", "good", "full", "full", "full"};
        for (int i = 0; i <= 10; ++i) {
            const QString digits = QStringLiteral("%1").arg(i * 10, 3, 10, QLatin1Char('0'));
            QTest::newRow(qPrintable(digits)) << digits << i * 10 << QString::fromLatin1(words[i]);
        }
    }

    /** <summary>A battery not charging gives the level name then the word name.</summary> */
    void batteryLevels()
    {
        QFETCH(QString, digits);
        QFETCH(int, level);
        QFETCH(QString, word);
        const QStringList expected{QStringLiteral("battery-level-%1-symbolic").arg(level),
                                   QStringLiteral("battery-%1").arg(word)};
        QCOMPARE(alternatives(QStringLiteral("battery-%1").arg(digits)), expected);
    }

    /** <summary>Supplies every charging battery level, the same rows as the levels.</summary> */
    void chargingLevels_data()
    {
        batteryLevels_data();
    }

    /** <summary>A charging battery gives the charging names, with "charged" at 100.</summary> */
    void chargingLevels()
    {
        QFETCH(QString, digits);
        QFETCH(int, level);
        QFETCH(QString, word);
        const QString first = level == 100 ? QStringLiteral("battery-level-100-charged-symbolic")
                                           : QStringLiteral("battery-level-%1-charging-symbolic").arg(level);
        const QStringList expected{first, QStringLiteral("battery-%1-charging").arg(word)};
        QCOMPARE(alternatives(QStringLiteral("battery-%1-charging").arg(digits)), expected);
    }

    /** <summary>Supplies names that are not listed.</summary> */
    void unlisted_data()
    {
        QTest::addColumn<QString>("name");

        /** <summary>Adds one row.</summary> <param name="name">A name that must give nothing.</param> */
        const auto row = [](const char *name) { QTest::newRow(name) << QString::fromUtf8(name); };

        QTest::newRow("empty") << QString();
        row("firefox");
        row("org.kde.dolphin");
        row("start-here");
        row("network-wired");
        row("network-offline");
        row("network-wireless");
        row("START-HERE-KDE");
        row("Notifications");
        row(" notifications");
        row("notifications ");
        row("notifications\n");
        row("notifications-symbolic");
        row("network-wireless-0");
        row("network-wireless-10");
        row("network-wireless-30");
        row("network-wireless-50");
        row("network-wireless-120");
        row("network-wireless--20");
        row("network-wireless-020");
        row("network-wireless-");
        row("network-wireless-20 ");
        row("network-wireless-20-symbolic");
        row("battery");
        row("battery-");
        row("battery-0");
        row("battery-50");
        row("battery-0050");
        row("battery-005");
        row("battery-055");
        row("battery-101");
        row("battery-110");
        row("battery-200");
        row("battery--10");
        row("battery-+10");
        row("battery-abc");
        row("battery-full");
        row("battery-050-discharging");
        row("battery-050-Charging");
        row("battery-050-charging-symbolic");
        row("battery-50-charging");
        row("battery-110-charging");
        row("battery-charging");
        row("Battery-050");
        row("battery-050 ");
        row("\xef\xbc\x90\xef\xbc\x95\xef\xbc\x90");
        row("battery-\xef\xbc\x90\xef\xbc\x95\xef\xbc\x90");
    }

    /** <summary>A name that is not listed has no alternatives.</summary> */
    void unlisted()
    {
        QFETCH(QString, name);
        QCOMPARE(alternatives(name), QStringList());
    }

    /** <summary>A listed name followed by an embedded NUL is not the listed name.</summary> */
    void embeddedNulIsNotTheName()
    {
        QString name = QStringLiteral("notifications");
        name.append(QChar(u'\0'));
        QVERIFY(alternatives(name).isEmpty());
    }

    /** <summary>No listed name appears in its own list.</summary> */
    void neverItself()
    {
        QStringList names = list("start-here-kde applications-all notifications notifications-disabled "
                                 "network-wired-activated network-wired-available network-unavailable "
                                 "network-limited device-notifier network-bluetooth network-bluetooth-activated");
        for (int n = 20; n <= 100; n += 20)
            names << QStringLiteral("network-wireless-%1").arg(n);
        for (int n = 0; n <= 100; n += 10) {
            const QString digits = QStringLiteral("%1").arg(n, 3, 10, QLatin1Char('0'));
            names << QStringLiteral("battery-") + digits << QStringLiteral("battery-") + digits + QStringLiteral("-charging");
        }
        for (const QString &name : std::as_const(names)) {
            const QStringList got = alternatives(name);
            QVERIFY2(!got.isEmpty(), qPrintable(name));
            QVERIFY2(!got.contains(name), qPrintable(name));
        }
    }
};

QTEST_APPLESS_MAIN(TstSpecIconNames)
#include "tst_spec_iconnames.moc"
