/**
 * <summary>Specification tests for the tray rules, written from the doc comments in TrayRules.h alone.</summary>
 * <remarks>
 * Covers how an entry of the watcher's list is split, which statuses show, the
 * byte order of a picture (alpha, red, green, blue on the wire into a 32 bit
 * value in the machine's order) and how a menu label is cleaned.
 * </remarks>
 */
#include <QtTest>

#include "TrayRules.h"

#include <cstring>

using namespace Wobbledock::TrayRules;

/** <summary>Specification tests for the tray rules.</summary> */
class TstSpecTrayRules : public QObject
{
    Q_OBJECT

    /**
     * <summary>Reads a result as 32 bit values in the machine's own order.</summary>
     * <param name="bytes">The converted pixels.</param>
     * <param name="index">Which pixel.</param>
     * <returns>That pixel as a number.</returns>
     */
    static quint32 pixelAt(const QByteArray &bytes, int index)
    {
        quint32 v = 0;
        std::memcpy(&v, bytes.constData() + index * 4, 4);
        return v;
    }

private Q_SLOTS:
    /** <summary>A bus name and path run together are split at the first slash.</summary> */
    void addressSplitsNameAndPath()
    {
        const ItemAddress a = addressOf(QStringLiteral(":1.95/org/ayatana/NotificationItem/x"));
        QCOMPARE(a.service, QStringLiteral(":1.95"));
        QCOMPARE(a.path, QStringLiteral("/org/ayatana/NotificationItem/x"));
    }

    /** <summary>A well known name with a path is split the same way.</summary> */
    void addressWellKnownNameWithPath()
    {
        const ItemAddress a = addressOf(QStringLiteral("org.kde.StatusNotifierItem-1234-1/StatusNotifierItem"));
        QCOMPARE(a.service, QStringLiteral("org.kde.StatusNotifierItem-1234-1"));
        QCOMPARE(a.path, QStringLiteral("/StatusNotifierItem"));
    }

    /** <summary>A bus name alone gets the specification's usual path.</summary> */
    void addressBusNameAloneGetsUsualPath()
    {
        const ItemAddress a = addressOf(QStringLiteral(":1.95"));
        QCOMPARE(a.service, QStringLiteral(":1.95"));
        QCOMPARE(a.path, QStringLiteral("/StatusNotifierItem"));
    }

    /** <summary>An empty entry, and entries of only blanks, give an empty service.</summary> */
    void addressEmptyAndBlankGiveEmptyService()
    {
        QVERIFY(addressOf(QString()).service.isEmpty());
        QVERIFY(addressOf(QStringLiteral("")).service.isEmpty());
        QVERIFY(addressOf(QStringLiteral(" ")).service.isEmpty());
        QVERIFY(addressOf(QStringLiteral("\t\n  ")).service.isEmpty());
    }

    /** <summary>A deep path keeps every segment, only the first slash divides.</summary> */
    void addressDeepPathKeptWhole()
    {
        const ItemAddress a = addressOf(QStringLiteral(":1.7/a/b/c/d"));
        QCOMPARE(a.service, QStringLiteral(":1.7"));
        QCOMPARE(a.path, QStringLiteral("/a/b/c/d"));
    }

    /** <summary>Only Passive is left out, in any letter case.</summary> */
    void onlyPassiveIsHidden()
    {
        QVERIFY(!shows(QStringLiteral("Passive")));
        QVERIFY(!shows(QStringLiteral("PASSIVE")));
        QVERIFY(!shows(QStringLiteral("pAsSiVe")));
        QVERIFY(shows(QStringLiteral("Active")));
        QVERIFY(shows(QStringLiteral("NeedsAttention")));
    }

    /** <summary>An empty or unknown status shows, so that an item which never says is not lost.</summary> */
    void emptyAndUnknownStatusShow()
    {
        QVERIFY(shows(QString()));
        QVERIFY(shows(QStringLiteral("")));
        QVERIFY(shows(QStringLiteral("Hibernating")));
        QVERIFY(shows(QStringLiteral("Passives")));
    }

    /** <summary>Pixels arrive as alpha, red, green, blue and leave as the 32 bit value 0xAARRGGBB, so each colour lands in its own byte of the number.</summary> */
    void pixelByteOrderIsAlphaRedGreenBlue()
    {
        const QByteArray wire("\x01\x02\x03\x04", 4);
        const QByteArray out = hostOrderPixels(1, 1, wire);
        QCOMPARE(out.size(), 4);
        QCOMPARE(pixelAt(out, 0), quint32(0x01020304));
    }

    /** <summary>A 2 by 2 picture keeps its pixels in order.</summary> */
    void fourPixelsKeepTheirOrder()
    {
        const QByteArray wire("\xff\x01\x00\x00"
                              "\xff\x00\x02\x00"
                              "\xff\x00\x00\x03"
                              "\x00\x04\x04\x04",
                              16);
        const QByteArray out = hostOrderPixels(2, 2, wire);
        QCOMPARE(out.size(), 16);
        QCOMPARE(pixelAt(out, 0), quint32(0xff010000));
        QCOMPARE(pixelAt(out, 1), quint32(0xff000200));
        QCOMPARE(pixelAt(out, 2), quint32(0xff000003));
        QCOMPARE(pixelAt(out, 3), quint32(0x00040404));
    }

    /** <summary>A picture that is not square uses width times height pixels and no more.</summary> */
    void notSquareUsesWidthTimesHeight()
    {
        const QByteArray wire(3 * 2 * 4, '\x7f');
        QCOMPARE(hostOrderPixels(3, 2, wire).size(), 24);
        QCOMPARE(hostOrderPixels(2, 3, wire).size(), 24);
    }

    /** <summary>Bytes beyond the size are ignored: the result is only the pixels the size needs.</summary> */
    void extraBytesAreIgnored()
    {
        const QByteArray wire("\x11\x22\x33\x44\x55\x66\x77\x88\x99", 9);
        const QByteArray out = hostOrderPixels(1, 1, wire);
        QCOMPARE(out.size(), 4);
        QCOMPARE(pixelAt(out, 0), quint32(0x11223344));
    }

    /** <summary>Exactly the bytes needed are enough; one fewer gives nothing.</summary> */
    void exactBytesEnoughOneFewerIsNot()
    {
        QCOMPARE(hostOrderPixels(2, 1, QByteArray(8, 'a')).size(), 8);
        QVERIFY(hostOrderPixels(2, 1, QByteArray(7, 'a')).isEmpty());
        QVERIFY(hostOrderPixels(1, 1, QByteArray()).isEmpty());
    }

    /** <summary>A width or height that is nought or below gives nothing, whatever the bytes.</summary> */
    void nonPositiveSizesGiveNothing()
    {
        const QByteArray plenty(256, 'a');
        QVERIFY(hostOrderPixels(0, 0, plenty).isEmpty());
        QVERIFY(hostOrderPixels(-1, 4, plenty).isEmpty());
        QVERIFY(hostOrderPixels(4, 0, plenty).isEmpty());
        QVERIFY(hostOrderPixels(-2, -2, plenty).isEmpty());
    }

    /** <summary>A label with no underscore is unchanged, and so is one that is empty.</summary> */
    void labelWithoutMarksUnchanged()
    {
        QCOMPARE(cleanLabel(QStringLiteral("Open window")), QStringLiteral("Open window"));
        QCOMPARE(cleanLabel(QString()), QString());
    }

    /** <summary>A single underscore marks the shortcut letter and is taken out.</summary> */
    void singleUnderscoreRemoved()
    {
        QCOMPARE(cleanLabel(QStringLiteral("_File")), QStringLiteral("File"));
        QCOMPARE(cleanLabel(QStringLiteral("Sa_ve as")), QStringLiteral("Save as"));
    }

    /** <summary>Two underscores stand for one.</summary> */
    void doubleUnderscoreBecomesOne()
    {
        QCOMPARE(cleanLabel(QStringLiteral("a__b")), QStringLiteral("a_b"));
        QCOMPARE(cleanLabel(QStringLiteral("__init__")), QStringLiteral("_init_"));
    }

    /** <summary>A mark and a doubled underscore in the same label are each dealt with.</summary> */
    void markAndDoubleTogether()
    {
        QCOMPARE(cleanLabel(QStringLiteral("_Open my__file")), QStringLiteral("Open my_file"));
    }
};

QTEST_APPLESS_MAIN(TstSpecTrayRules)
#include "tst_spec_trayrules.moc"
