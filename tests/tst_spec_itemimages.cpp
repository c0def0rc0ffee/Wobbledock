/**
 * <summary>Specification tests for the ItemImages rules, written from the specification alone.</summary>
 * <remarks>
 * Covers the start button key, the three limits, cleanPath, cleanKey,
 * sanitise, pathFor and with. The rules read no disk, so nothing here touches
 * a file and the paths used are made up. Boundaries are tested exactly at,
 * one below and one above each limit.
 * </remarks>
 */
#include <QtTest>

#include "ItemImages.h"

/** <summary>Specification tests for the ItemImages namespace.</summary> */
class TstSpecItemImages : public QObject
{
    Q_OBJECT

    /**
     * <summary>Builds a list of valid entries.</summary>
     * <param name="count">How many entries to make.</param>
     * <returns>Entries "k0=/p/0" up to the count, each with its own key.</returns>
     */
    static QStringList numbered(int count)
    {
        QStringList out;
        for (int i = 0; i < count; ++i)
            out << QStringLiteral("k%1=/p/%1").arg(i);
        return out;
    }

private Q_SLOTS:
    /** <summary>The start button key is "wobbledock:start".</summary> */
    void startButtonKeyIsFixed()
    {
        QCOMPARE(ItemImages::startButtonKey(), QStringLiteral("wobbledock:start"));
    }

    /** <summary>The limits are 500 entries, 4096 characters of path and 1024 of key.</summary> */
    void limitsHaveTheirStatedValues()
    {
        QCOMPARE(ItemImages::maximumEntries, 500);
        QCOMPARE(ItemImages::maximumPathLength, 4096);
        QCOMPARE(ItemImages::maximumKeyLength, 1024);
    }

    /** <summary>The data for cleanPathResults.</summary> */
    void cleanPathResults_data()
    {
        QTest::addColumn<QString>("raw");
        QTest::addColumn<QString>("expected");
        QTest::newRow("plain absolute") << "/a/b.png" << "/a/b.png";
        QTest::newRow("ends trimmed") << "  /a/b.png \t" << "/a/b.png";
        QTest::newRow("dot and dotdot steps and doubled slashes") << "/a//b/../c/" << "/a/c";
        QTest::newRow("single dot step") << "/a/./b" << "/a/b";
        QTest::newRow("trailing slash") << "/a/b/" << "/a/b";
        QTest::newRow("empty") << "" << "";
        QTest::newRow("white space only") << "   \t " << "";
        QTest::newRow("relative") << "a/b.png" << "";
        QTest::newRow("relative dot") << "./a.png" << "";
        QTest::newRow("file address") << "file:///a/b.png" << "/a/b.png";
        QTest::newRow("file address upper case") << "FILE:///a/b.png" << "/a/b.png";
        QTest::newRow("file address mixed case") << "FiLe:///a/b.png" << "/a/b.png";
        QTest::newRow("file address trimmed") << "  file:///a/b.png  " << "/a/b.png";
        QTest::newRow("file address cleaned") << "file:///a//b/../c.png" << "/a/c.png";
        QTest::newRow("file address of another machine") << "file://otherhost/a/b.png" << "";
        QTest::newRow("http") << "http://example.invalid/a.png" << "";
        QTest::newRow("https") << "https://example.invalid/a.png" << "";
        QTest::newRow("qrc") << "qrc:/a.png" << "";
        QTest::newRow("ftp") << "ftp://example.invalid/a.png" << "";
        QTest::newRow("spaces kept") << "/a b/c d.png" << "/a b/c d.png";
        QTest::newRow("commas kept") << "/a,b/c,d.png" << "/a,b/c,d.png";
        QTest::newRow("equals kept") << "/a=b/c=d.png" << "/a=b/c=d.png";
        QTest::newRow("non ASCII kept") << QString::fromUtf8("/caf\xc3\xa9/\xc3\xbc\xc3\x9f.png") << QString::fromUtf8("/caf\xc3\xa9/\xc3\xbc\xc3\x9f.png");
        QTest::newRow("new line inside") << "/a\nb.png" << "";
        QTest::newRow("tab inside") << "/a\tb.png" << "";
        QTest::newRow("carriage return inside") << "/a\rb.png" << "";
        QTest::newRow("root alone") << "/" << "/";
    }
    /** <summary>cleanPath trims, converts file addresses, refuses other schemes and relative paths, and tidies steps.</summary> */
    void cleanPathResults()
    {
        QFETCH(QString, raw);
        QFETCH(QString, expected);
        QCOMPARE(ItemImages::cleanPath(raw), expected);
    }

    /** <summary>A NUL character inside a path gives an empty result.</summary> */
    void cleanPathRefusesNul()
    {
        QString raw = QStringLiteral("/a");
        raw.append(QChar(0));
        raw.append(QStringLiteral("b.png"));
        QCOMPARE(ItemImages::cleanPath(raw), QString());
    }

    /** <summary>The path length limit: 4096 characters is kept, 4097 gives empty, 4095 is kept.</summary> */
    void cleanPathLengthBoundary()
    {
        const QString exact = QStringLiteral("/") + QString(ItemImages::maximumPathLength - 1, QLatin1Char('a'));
        QCOMPARE(exact.size(), 4096);
        QCOMPARE(ItemImages::cleanPath(exact), exact);
        const QString below = QStringLiteral("/") + QString(ItemImages::maximumPathLength - 2, QLatin1Char('a'));
        QCOMPARE(ItemImages::cleanPath(below), below);
        const QString above = QStringLiteral("/") + QString(ItemImages::maximumPathLength, QLatin1Char('a'));
        QCOMPARE(above.size(), 4097);
        QCOMPARE(ItemImages::cleanPath(above), QString());
    }

    /** <summary>The existence of the file is never checked: a path that cannot exist is still kept.</summary> */
    void cleanPathNeverChecksTheDisk()
    {
        QCOMPARE(ItemImages::cleanPath(QStringLiteral("/no/such/folder/for/this/picture.png")),
                 QStringLiteral("/no/such/folder/for/this/picture.png"));
    }

    /** <summary>The data for cleanKeyResults.</summary> */
    void cleanKeyResults_data()
    {
        QTest::addColumn<QString>("raw");
        QTest::addColumn<QString>("expected");
        QTest::newRow("plain") << "k" << "k";
        QTest::newRow("trimmed") << "  k \t" << "k";
        QTest::newRow("launcher address") << "applications:org.kde.dolphin.desktop" << "applications:org.kde.dolphin.desktop";
        QTest::newRow("file address key") << "file:///opt/x/y.desktop" << "file:///opt/x/y.desktop";
        QTest::newRow("equals alone") << "a=b" << "a=b";
        QTest::newRow("slash alone") << "a/b" << "a/b";
        QTest::newRow("slash then equals") << "a/=b" << "a/=b";
        QTest::newRow("empty") << "" << "";
        QTest::newRow("white space only") << "  \t " << "";
        QTest::newRow("equals slash") << "a=/b" << "";
        QTest::newRow("equals slash at the end") << "a=/" << "";
        QTest::newRow("equals slash alone") << "=/" << "";
        QTest::newRow("new line") << "a\nb" << "";
        QTest::newRow("tab inside") << "a\tb" << "";
        QTest::newRow("carriage return") << "a\rb" << "";
    }
    /** <summary>cleanKey trims, and refuses empty keys, control characters and the two characters "=/" together.</summary> */
    void cleanKeyResults()
    {
        QFETCH(QString, raw);
        QFETCH(QString, expected);
        QCOMPARE(ItemImages::cleanKey(raw), expected);
    }

    /** <summary>A NUL character inside a key gives an empty result.</summary> */
    void cleanKeyRefusesNul()
    {
        QString raw = QStringLiteral("a");
        raw.append(QChar(0));
        raw.append(QLatin1Char('b'));
        QCOMPARE(ItemImages::cleanKey(raw), QString());
    }

    /** <summary>The key length limit: 1024 characters is kept, 1025 gives empty, 1023 is kept.</summary> */
    void cleanKeyLengthBoundary()
    {
        const QString exact(ItemImages::maximumKeyLength, QLatin1Char('k'));
        QCOMPARE(ItemImages::cleanKey(exact), exact);
        const QString below(ItemImages::maximumKeyLength - 1, QLatin1Char('k'));
        QCOMPARE(ItemImages::cleanKey(below), below);
        const QString above(ItemImages::maximumKeyLength + 1, QLatin1Char('k'));
        QCOMPARE(ItemImages::cleanKey(above), QString());
    }

    /** <summary>An empty list, and a list of one empty string, both sanitise to an empty list.</summary> */
    void sanitiseOfNothingIsNothing()
    {
        QVERIFY(ItemImages::sanitise(QStringList()).isEmpty());
        QVERIFY(ItemImages::sanitise(QStringList{QString()}).isEmpty());
    }

    /** <summary>Entries are rewritten in clean form with the ends trimmed and the path tidied.</summary> */
    void sanitiseRewritesEntriesCleanly()
    {
        QCOMPARE(ItemImages::sanitise(QStringList{QStringLiteral("  k=/a//b  ")}), QStringList{QStringLiteral("k=/a/b")});
        QCOMPARE(ItemImages::sanitise(QStringList{QStringLiteral("k=/a/../b/")}), QStringList{QStringLiteral("k=/b")});
    }

    /** <summary>An entry split at the first "=/" keeps an equals sign inside its path.</summary> */
    void sanitiseSplitsAtTheFirstEqualsSlash()
    {
        QCOMPARE(ItemImages::sanitise(QStringList{QStringLiteral("k=/a=/b")}), QStringList{QStringLiteral("k=/a=/b")});
        QCOMPARE(ItemImages::pathFor(QStringList{QStringLiteral("k=/a=/b")}, QStringLiteral("k")), QStringLiteral("/a=/b"));
    }

    /** <summary>A key may hold an equals sign or a slash apart from each other and still sanitise.</summary> */
    void sanitiseKeepsKeysWithLoneSeparators()
    {
        const QStringList in{QStringLiteral("a=b=/p"), QStringLiteral("c/d=/q")};
        QCOMPARE(ItemImages::sanitise(in), in);
    }

    /** <summary>The data for sanitiseDropsBadEntries.</summary> */
    void sanitiseDropsBadEntries_data()
    {
        QTest::addColumn<QString>("entry");
        QTest::newRow("no equals slash") << "k";
        QTest::newRow("equals but no slash") << "k=a/b";
        QTest::newRow("space before the slash") << "k= /a";
        QTest::newRow("empty key") << "=/a";
        QTest::newRow("blank key") << "  =/a";
        QTest::newRow("relative path") << "k=a";
        QTest::newRow("http path") << "k=http://example.invalid/a.png";
        QTest::newRow("control character in path") << "k=/a\tb";
        QTest::newRow("empty entry") << "";
    }
    /** <summary>An entry with no "=/", an empty key or a refused path is dropped.</summary> */
    void sanitiseDropsBadEntries()
    {
        QFETCH(QString, entry);
        QVERIFY2(ItemImages::sanitise(QStringList{entry}).isEmpty(), qPrintable(entry));
        const QStringList kept = ItemImages::sanitise(QStringList{QStringLiteral("good=/g"), entry, QStringLiteral("fine=/f")});
        QCOMPARE(kept, (QStringList{QStringLiteral("good=/g"), QStringLiteral("fine=/f")}));
    }

    /** <summary>An overlong path or key makes its entry drop.</summary> */
    void sanitiseDropsOverlongParts()
    {
        const QString longPath = QStringLiteral("/") + QString(ItemImages::maximumPathLength, QLatin1Char('a'));
        const QString longKey(ItemImages::maximumKeyLength + 1, QLatin1Char('k'));
        QVERIFY(ItemImages::sanitise(QStringList{QStringLiteral("k=") + longPath}).isEmpty());
        QVERIFY(ItemImages::sanitise(QStringList{longKey + QStringLiteral("=/p")}).isEmpty());
        const QString exactKey(ItemImages::maximumKeyLength, QLatin1Char('k'));
        QCOMPARE(ItemImages::sanitise(QStringList{exactKey + QStringLiteral("=/p")}).size(), 1);
    }

    /** <summary>The order of first appearance is kept.</summary> */
    void sanitiseKeepsOrder()
    {
        const QStringList in{QStringLiteral("c=/3"), QStringLiteral("a=/1"), QStringLiteral("b=/2")};
        QCOMPARE(ItemImages::sanitise(in), in);
    }

    /** <summary>A second entry for a key already seen is dropped and the first wins.</summary> */
    void sanitiseFirstDuplicateWins()
    {
        const QStringList in{QStringLiteral("k=/first"), QStringLiteral("o=/other"), QStringLiteral("k=/second")};
        QCOMPARE(ItemImages::sanitise(in), (QStringList{QStringLiteral("k=/first"), QStringLiteral("o=/other")}));
    }

    /** <summary>Keys are compared after cleaning, so a key that differs only by case is a different key.</summary> */
    void sanitiseKeysAreCaseSensitive()
    {
        const QStringList in{QStringLiteral("K=/1"), QStringLiteral("k=/2")};
        QCOMPARE(ItemImages::sanitise(in), in);
    }

    /** <summary>The entry cap: 499 and 500 entries are all kept, 501 drops the last.</summary> */
    void sanitiseCapsAtFiveHundred()
    {
        QCOMPARE(ItemImages::sanitise(numbered(499)).size(), 499);
        QCOMPARE(ItemImages::sanitise(numbered(500)).size(), 500);
        const QStringList over = ItemImages::sanitise(numbered(501));
        QCOMPARE(over.size(), 500);
        QCOMPARE(over.last(), QStringLiteral("k499=/p/499"));
        QCOMPARE(ItemImages::sanitise(numbered(2000)).size(), 500);
    }

    /** <summary>Dropped entries and duplicates do not count toward the 500, only kept entries do.</summary> */
    void sanitiseCapCountsKeptEntriesOnly()
    {
        QStringList in;
        for (int i = 0; i < 20; ++i)
            in << QStringLiteral("bad%1").arg(i);
        in << numbered(500);
        in << QStringLiteral("k0=/dup");
        in << QStringLiteral("extra=/e");
        const QStringList out = ItemImages::sanitise(in);
        QCOMPARE(out.size(), 500);
        QCOMPARE(out.first(), QStringLiteral("k0=/p/0"));
        QCOMPARE(out.last(), QStringLiteral("k499=/p/499"));
    }

    /** <summary>pathFor finds the clean path of a key.</summary> */
    void pathForFindsAKey()
    {
        const QStringList in{QStringLiteral("a=/1"), QStringLiteral("b=/2")};
        QCOMPARE(ItemImages::pathFor(in, QStringLiteral("a")), QStringLiteral("/1"));
        QCOMPARE(ItemImages::pathFor(in, QStringLiteral("b")), QStringLiteral("/2"));
    }

    /** <summary>pathFor gives an empty string for a missing key, an empty list and a refused key.</summary> */
    void pathForMissingAndRefused()
    {
        const QStringList in{QStringLiteral("a=/1")};
        QCOMPARE(ItemImages::pathFor(in, QStringLiteral("zzz")), QString());
        QCOMPARE(ItemImages::pathFor(QStringList(), QStringLiteral("a")), QString());
        QCOMPARE(ItemImages::pathFor(in, QString()), QString());
        QCOMPARE(ItemImages::pathFor(in, QStringLiteral("a=/1")), QString());
    }

    /** <summary>pathFor works on an unclean list and returns the cleaned path.</summary> */
    void pathForWorksOnAnUncleanList()
    {
        const QStringList in{QStringLiteral("junk"), QStringLiteral("k=/a//b/../c/")};
        QCOMPARE(ItemImages::pathFor(in, QStringLiteral("k")), QStringLiteral("/a/c"));
    }

    /** <summary>pathFor uses the first valid entry, skipping an invalid earlier one.</summary> */
    void pathForUsesTheFirstValidEntry()
    {
        const QStringList in{QStringLiteral("k=relative"), QStringLiteral("k=/good"), QStringLiteral("k=/later")};
        QCOMPARE(ItemImages::pathFor(in, QStringLiteral("k")), QStringLiteral("/good"));
        const QStringList two{QStringLiteral("k=/one"), QStringLiteral("k=/two")};
        QCOMPARE(ItemImages::pathFor(two, QStringLiteral("k")), QStringLiteral("/one"));
    }

    /** <summary>Keys match exactly and with case, and a prefix of another key does not match it in either direction.</summary> */
    void pathForPrefixKeyTrap()
    {
        const QStringList in{QStringLiteral("app2=/two"), QStringLiteral("app=/one")};
        QCOMPARE(ItemImages::pathFor(in, QStringLiteral("app")), QStringLiteral("/one"));
        QCOMPARE(ItemImages::pathFor(in, QStringLiteral("app2")), QStringLiteral("/two"));
        const QStringList onlyLong{QStringLiteral("app2=/two")};
        QCOMPARE(ItemImages::pathFor(onlyLong, QStringLiteral("app")), QString());
        const QStringList onlyShort{QStringLiteral("app=/one")};
        QCOMPARE(ItemImages::pathFor(onlyShort, QStringLiteral("app2")), QString());
        QCOMPARE(ItemImages::pathFor(onlyShort, QStringLiteral("APP")), QString());
        QCOMPARE(ItemImages::pathFor(onlyShort, QStringLiteral("ap")), QString());
    }

    /** <summary>with appends a new key at the end.</summary> */
    void withAppendsANewKey()
    {
        const QStringList in{QStringLiteral("a=/1")};
        QCOMPARE(ItemImages::with(in, QStringLiteral("b"), QStringLiteral("/2")), (QStringList{QStringLiteral("a=/1"), QStringLiteral("b=/2")}));
        QCOMPARE(ItemImages::with(QStringList(), QStringLiteral("b"), QStringLiteral("/2")), QStringList{QStringLiteral("b=/2")});
    }

    /** <summary>with replaces an existing key's entry in place, keeping its position.</summary> */
    void withReplacesInPlace()
    {
        const QStringList in{QStringLiteral("a=/1"), QStringLiteral("b=/2"), QStringLiteral("c=/3")};
        QCOMPARE(ItemImages::with(in, QStringLiteral("b"), QStringLiteral("/new")),
                 (QStringList{QStringLiteral("a=/1"), QStringLiteral("b=/new"), QStringLiteral("c=/3")}));
        QCOMPARE(ItemImages::with(in, QStringLiteral("a"), QStringLiteral("/new")),
                 (QStringList{QStringLiteral("a=/new"), QStringLiteral("b=/2"), QStringLiteral("c=/3")}));
        QCOMPARE(ItemImages::with(in, QStringLiteral("c"), QStringLiteral("/new")),
                 (QStringList{QStringLiteral("a=/1"), QStringLiteral("b=/2"), QStringLiteral("c=/new")}));
    }

    /** <summary>An empty path removes the key's entry and leaves the others untouched.</summary> */
    void withEmptyPathRemoves()
    {
        const QStringList in{QStringLiteral("a=/1"), QStringLiteral("b=/2"), QStringLiteral("c=/3")};
        QCOMPARE(ItemImages::with(in, QStringLiteral("b"), QString()), (QStringList{QStringLiteral("a=/1"), QStringLiteral("c=/3")}));
        QCOMPARE(ItemImages::with(in, QStringLiteral("b"), QStringLiteral("   ")), (QStringList{QStringLiteral("a=/1"), QStringLiteral("c=/3")}));
    }

    /** <summary>A path cleanPath refuses also removes the key's entry.</summary> */
    void withRefusedPathRemoves()
    {
        const QStringList in{QStringLiteral("a=/1"), QStringLiteral("b=/2")};
        QCOMPARE(ItemImages::with(in, QStringLiteral("a"), QStringLiteral("relative.png")), QStringList{QStringLiteral("b=/2")});
        QCOMPARE(ItemImages::with(in, QStringLiteral("a"), QStringLiteral("http://example.invalid/a.png")), QStringList{QStringLiteral("b=/2")});
    }

    /** <summary>Clearing a key that has no entry is not an error and changes nothing.</summary> */
    void withClearingAMissingKeyIsQuiet()
    {
        const QStringList in{QStringLiteral("a=/1")};
        QCOMPARE(ItemImages::with(in, QStringLiteral("zzz"), QString()), in);
        QCOMPARE(ItemImages::with(QStringList(), QStringLiteral("zzz"), QString()), QStringList());
    }

    /** <summary>A key cleanKey refuses leaves the list as it was, apart from the sanitising.</summary> */
    void withRefusedKeyOnlySanitises()
    {
        const QStringList in{QStringLiteral("junk"), QStringLiteral("a=/x//y"), QStringLiteral("a=/dup")};
        const QStringList expected{QStringLiteral("a=/x/y")};
        QCOMPARE(ItemImages::with(in, QStringLiteral("bad=/key"), QStringLiteral("/z")), expected);
        QCOMPARE(ItemImages::with(in, QString(), QStringLiteral("/z")), expected);
        QCOMPARE(ItemImages::with(in, QStringLiteral("bad=/key"), QString()), expected);
    }

    /** <summary>A path given as a file address is stored as the plain path.</summary> */
    void withStoresAFileAddressAsAPlainPath()
    {
        QCOMPARE(ItemImages::with(QStringList(), QStringLiteral("k"), QStringLiteral("file:///a//b.png")), QStringList{QStringLiteral("k=/a/b.png")});
        QCOMPARE(ItemImages::with(QStringList{QStringLiteral("k=/old")}, QStringLiteral("k"), QStringLiteral("FILE:///new.png")),
                 QStringList{QStringLiteral("k=/new.png")});
    }

    /** <summary>The result of with is the sanitised list, so unclean entries in the input are cleaned.</summary> */
    void withReturnsASanitisedList()
    {
        const QStringList in{QStringLiteral(" a=/1//2 "), QStringLiteral("bad")};
        QCOMPARE(ItemImages::with(in, QStringLiteral("b"), QStringLiteral("/3")), (QStringList{QStringLiteral("a=/1/2"), QStringLiteral("b=/3")}));
    }

    /** <summary>With a full list of 500, a new key adds nothing, but replacing and removing still work.</summary> */
    void withFullListRules()
    {
        const QStringList full = numbered(ItemImages::maximumEntries);
        QCOMPARE(ItemImages::with(full, QStringLiteral("brandnew"), QStringLiteral("/n")), full);

        const QStringList replaced = ItemImages::with(full, QStringLiteral("k250"), QStringLiteral("/changed"));
        QCOMPARE(replaced.size(), 500);
        QCOMPARE(replaced.at(250), QStringLiteral("k250=/changed"));

        const QStringList removed = ItemImages::with(full, QStringLiteral("k250"), QString());
        QCOMPARE(removed.size(), 499);

        const QStringList refilled = ItemImages::with(removed, QStringLiteral("brandnew"), QStringLiteral("/n"));
        QCOMPARE(refilled.size(), 500);
        QCOMPARE(refilled.last(), QStringLiteral("brandnew=/n"));
    }

    /** <summary>With 499 entries a new key is still added, bringing the list to 500.</summary> */
    void withOneBelowTheCapAdds()
    {
        const QStringList nearly = numbered(ItemImages::maximumEntries - 1);
        const QStringList out = ItemImages::with(nearly, QStringLiteral("brandnew"), QStringLiteral("/n"));
        QCOMPARE(out.size(), 500);
        QCOMPARE(out.last(), QStringLiteral("brandnew=/n"));
    }

    /** <summary>Setting a key and then reading it back with pathFor round trips, including a path with spaces, commas and equals signs.</summary> */
    void withThenPathForRoundTrips()
    {
        const QString path = QStringLiteral("/my pics/a,b=c.png");
        const QStringList list = ItemImages::with(QStringList(), ItemImages::startButtonKey(), path);
        QCOMPARE(ItemImages::pathFor(list, ItemImages::startButtonKey()), path);
    }
};

QTEST_APPLESS_MAIN(TstSpecItemImages)
#include "tst_spec_itemimages.moc"
