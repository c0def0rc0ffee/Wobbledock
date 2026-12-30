/**
 * <summary>Specification tests for the Cinnamon click commands and desktop check, written from the written specification alone.</summary>
 * <remarks>
 * Covers every status icon's left and right click commands in order, and that
 * Cinnamon is recognised only by the exact name "X-Cinnamon".
 * </remarks>
 */
#include <QtTest>

#include "DesktopRules.h"
#include "StatusRules.h"

using Wobbledock::StatusRules::Kind;
using Wobbledock::StatusRules::cinnamonCommands;
using Wobbledock::DesktopRules::desktopNames;
using Wobbledock::DesktopRules::isCinnamon;

/** <summary>Specification tests for Cinnamon's commands and detection.</summary> */
class TstSpecCinnamon : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    /** <summary>Supplies each icon and click with its commands.</summary> */
    void commands_data()
    {
        QTest::addColumn<int>("kind");
        QTest::addColumn<bool>("settings");
        QTest::addColumn<QStringList>("expected");

        /** <summary>Adds one row.</summary> <param name="name">Row name.</param> <param name="kind">The icon.</param> <param name="settings">True for a right click.</param> <param name="expected">Commands joined with "|", words with spaces.</param> */
        const auto row = [](const char *name, Kind kind, bool settings, const char *expected) {
            QTest::newRow(name) << static_cast<int>(kind) << settings
                                << QString::fromLatin1(expected).split(QLatin1Char('|'));
        };

        row("network left", Kind::Network, false, "cinnamon-settings network|nm-connection-editor");
        row("devices left", Kind::Devices, false, "nemo computer:///|xdg-open computer:///");
        row("volume left", Kind::Volume, false, "cinnamon-settings sound|pavucontrol");
        row("bluetooth left", Kind::Bluetooth, false, "blueman-manager|blueberry");
        row("battery left", Kind::Battery, false, "cinnamon-settings power");
        row("network right", Kind::Network, true, "nm-connection-editor|cinnamon-settings network");
        row("devices right", Kind::Devices, true, "gnome-disks|nemo computer:///");
        row("volume right", Kind::Volume, true, "pavucontrol|cinnamon-settings sound");
        row("bluetooth right", Kind::Bluetooth, true, "blueman-manager|blueberry");
        row("battery right", Kind::Battery, true, "cinnamon-settings power");
    }

    /** <summary>Each click gives exactly its commands, each a program and separate arguments, in order.</summary> */
    void commands()
    {
        QFETCH(int, kind);
        QFETCH(bool, settings);
        QFETCH(QStringList, expected);

        QList<QStringList> wanted;
        for (const QString &command : std::as_const(expected))
            wanted << command.split(QLatin1Char(' '));
        QCOMPARE(cinnamonCommands(static_cast<Kind>(kind), settings), wanted);
    }

    /** <summary>Supplies name lists and whether each is Cinnamon.</summary> */
    void cinnamon_data()
    {
        QTest::addColumn<QStringList>("names");
        QTest::addColumn<bool>("expected");
        QTest::newRow("exact") << QStringList{QStringLiteral("X-Cinnamon")} << true;
        QTest::newRow("second name") << QStringList{QStringLiteral("ubuntu"), QStringLiteral("X-Cinnamon")} << true;
        QTest::newRow("none") << QStringList() << false;
        QTest::newRow("no prefix") << QStringList{QStringLiteral("Cinnamon")} << false;
        QTest::newRow("small letters") << QStringList{QStringLiteral("x-cinnamon")} << false;
        QTest::newRow("capitals") << QStringList{QStringLiteral("X-CINNAMON")} << false;
        QTest::newRow("trailing space") << QStringList{QStringLiteral("X-Cinnamon ")} << false;
        QTest::newRow("longer") << QStringList{QStringLiteral("X-Cinnamon-Extra")} << false;
        QTest::newRow("unsplit") << QStringList{QStringLiteral("ubuntu:X-Cinnamon")} << false;
        QTest::newRow("empty name") << QStringList{QString()} << false;
        QTest::newRow("kde") << QStringList{QStringLiteral("KDE")} << false;
    }

    /** <summary>Cinnamon is any name equal to "X-Cinnamon", compared exactly.</summary> */
    void cinnamon()
    {
        QFETCH(QStringList, names);
        QFETCH(bool, expected);
        QCOMPARE(isCinnamon(names), expected);
    }

    /** <summary>The variable's value, split into names, is recognised.</summary> */
    void cinnamonFromVariable()
    {
        QVERIFY(isCinnamon(desktopNames(QStringLiteral("X-Cinnamon"))));
        QVERIFY(isCinnamon(desktopNames(QStringLiteral(" ubuntu : X-Cinnamon :"))));
        QVERIFY(!isCinnamon(desktopNames(QString())));
    }
};

QTEST_APPLESS_MAIN(TstSpecCinnamon)
#include "tst_spec_cinnamon.moc"
