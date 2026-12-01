/**
 * <summary>Tests for TrayRules: reading a tray item's address, which items show, the byte order of an item's pictures, and cleaning a menu label.</summary>
 * <remarks>
 * The addresses are the forms seen on a real Plasma desktop on 30th November
 * 2026: a unique bus name with the usual path, one with an Ayatana path, and
 * a well known name alone. Pixel values are worked by hand in comments.
 * </remarks>
 */
#include <QtTest>

#include "TrayRules.h"

#include <QtEndian>

using namespace Wobbledock::TrayRules;

/** <summary>Tests for TrayRules.</summary> */
class TstTrayRules : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    /** <summary>The data for addresses.</summary> */
    void addresses_data()
    {
        QTest::addColumn<QString>("entry");
        QTest::addColumn<QString>("service");
        QTest::addColumn<QString>("path");
        QTest::newRow("unique name and usual path") << ":1.68/StatusNotifierItem" << ":1.68" << "/StatusNotifierItem";
        QTest::newRow("ayatana path") << ":1.58/org/ayatana/NotificationItem/remmina_icon" << ":1.58"
                                      << "/org/ayatana/NotificationItem/remmina_icon";
        QTest::newRow("well known name alone") << "org.kde.StatusNotifierItem-1234-1" << "org.kde.StatusNotifierItem-1234-1"
                                               << "/StatusNotifierItem";
        QTest::newRow("spaces round it") << "  :1.9/StatusNotifierItem \n" << ":1.9" << "/StatusNotifierItem";
        QTest::newRow("empty") << "" << "" << "";
        QTest::newRow("blank") << "   " << "" << "";
        QTest::newRow("path with no name") << "/StatusNotifierItem" << "" << "";
    }

    /** <summary>An entry of the watcher's list is split into a bus name and a path.</summary> */
    void addresses()
    {
        QFETCH(QString, entry);
        QFETCH(QString, service);
        QFETCH(QString, path);
        const ItemAddress a = addressOf(entry);
        QCOMPARE(a.service, service);
        if (!service.isEmpty())
            QCOMPARE(a.path, path);
    }

    /** <summary>The data for showing.</summary> */
    void showing_data()
    {
        QTest::addColumn<QString>("status");
        QTest::addColumn<bool>("shown");
        QTest::newRow("Active") << "Active" << true;
        QTest::newRow("NeedsAttention") << "NeedsAttention" << true;
        QTest::newRow("Passive") << "Passive" << false;
        QTest::newRow("passive lower case") << "passive" << false;
        QTest::newRow("Passive spaced") << " Passive " << false;
        QTest::newRow("empty") << "" << true;
        QTest::newRow("unknown") << "Sleeping" << true;
    }

    /** <summary>Only a Passive item is left out.</summary> */
    void showing()
    {
        QFETCH(QString, status);
        QFETCH(bool, shown);
        QCOMPARE(shows(status), shown);
    }

    /** <summary>One pixel sent as alpha 0x80, red 0x11, green 0x22, blue 0x33 becomes the value 0x80112233 in the machine's order.</summary> */
    void onePixel()
    {
        const QByteArray wire("\x80\x11\x22\x33", 4);
        const QByteArray out = hostOrderPixels(1, 1, wire);
        QCOMPARE(out.size(), 4);
        quint32 value = 0;
        memcpy(&value, out.constData(), 4);
        QCOMPARE(value, quint32(0x80112233));
    }

    /** <summary>Two by one: each pixel is turned on its own, in order.</summary> */
    void twoPixels()
    {
        const QByteArray wire("\xff\x00\x00\xff\x00\xff\x00\x00", 8);
        const QByteArray out = hostOrderPixels(2, 1, wire);
        QCOMPARE(out.size(), 8);
        quint32 values[2];
        memcpy(values, out.constData(), 8);
        // Opaque blue, then a fully clear pixel whose red is 0xff.
        QCOMPARE(values[0], quint32(0xff0000ff));
        QCOMPARE(values[1], quint32(0x00ff0000));
    }

    /** <summary>Too few bytes, or a size that is not positive, gives nothing; extra bytes are ignored.</summary> */
    void badPictures()
    {
        QVERIFY(hostOrderPixels(2, 2, QByteArray(15, 'x')).isEmpty());
        QVERIFY(hostOrderPixels(0, 4, QByteArray(64, 'x')).isEmpty());
        QVERIFY(hostOrderPixels(4, -1, QByteArray(64, 'x')).isEmpty());
        QCOMPARE(hostOrderPixels(1, 1, QByteArray(9, 'x')).size(), 4);
        // A size far too large for the bytes is refused, not allocated.
        QVERIFY(hostOrderPixels(100000, 100000, QByteArray(16, 'x')).isEmpty());
    }

    /** <summary>The data for labels.</summary> */
    void labels_data()
    {
        QTest::addColumn<QString>("label");
        QTest::addColumn<QString>("clean");
        QTest::newRow("no marks") << "Quit" << "Quit";
        QTest::newRow("one mark") << "_Quit" << "Quit";
        QTest::newRow("mark inside") << "Open _Quick Access" << "Open Quick Access";
        QTest::newRow("double is one") << "snake__case" << "snake_case";
        QTest::newRow("mark at end") << "Done_" << "Done";
        QTest::newRow("three") << "a___b" << "a_b";
        QTest::newRow("empty") << "" << "";
    }

    /** <summary>Shortcut marks are taken out and a doubled underscore kept as one.</summary> */
    void labels()
    {
        QFETCH(QString, label);
        QFETCH(QString, clean);
        QCOMPARE(cleanLabel(label), clean);
    }
};

QTEST_APPLESS_MAIN(TstTrayRules)
#include "tst_trayrules.moc"
