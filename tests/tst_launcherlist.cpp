/**
 * <summary>Unit tests for the launcher list rules in src/LauncherList.h.</summary>
 * <remarks>
 * Written against the documented behaviour of defaults() and sanitise():
 * order kept, spaces trimmed, blanks, repeats and entries without a scheme
 * dropped, and an empty result left empty.
 * </remarks>
 */
#include <QtTest>

#include "LauncherList.h"

/** <summary>Tests for LauncherList.</summary> */
class TstLauncherList : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    /** <summary>A fresh install has some launchers, each one a valid address, with no repeats.</summary> */
    void defaults_areCleanAlready()
    {
        const QStringList d = LauncherList::defaults();
        QVERIFY(!d.isEmpty());
        QCOMPARE(LauncherList::sanitise(d), d);
    }

    /** <summary>Good entries pass through in the same order.</summary> */
    void sanitise_keepsOrder()
    {
        const QStringList in{QStringLiteral("applications:b.desktop"), QStringLiteral("applications:a.desktop"),
                             QStringLiteral("preferred://browser")};
        QCOMPARE(LauncherList::sanitise(in), in);
    }

    /** <summary>Surrounding spaces are removed, as a hand edited file often has them after commas.</summary> */
    void sanitise_trimsSpaces()
    {
        QCOMPARE(LauncherList::sanitise({QStringLiteral("  applications:a.desktop \t")}),
                 QStringList{QStringLiteral("applications:a.desktop")});
    }

    /** <summary>Blank entries are dropped.</summary> */
    void sanitise_dropsBlanks()
    {
        QCOMPARE(LauncherList::sanitise({QString(), QStringLiteral("   "), QStringLiteral("file:///x.desktop")}),
                 QStringList{QStringLiteral("file:///x.desktop")});
    }

    /** <summary>A repeated entry is kept once, in its first position, even when the repeat differs only by spaces.</summary> */
    void sanitise_dropsRepeatsFirstWins()
    {
        QCOMPARE(LauncherList::sanitise({QStringLiteral("applications:a.desktop"), QStringLiteral("applications:b.desktop"),
                                         QStringLiteral(" applications:a.desktop")}),
                 (QStringList{QStringLiteral("applications:a.desktop"), QStringLiteral("applications:b.desktop")}));
    }

    /** <summary>Entries with no scheme, or with nothing before the colon, are dropped.</summary> */
    void sanitise_dropsEntriesWithoutScheme()
    {
        QCOMPARE(LauncherList::sanitise({QStringLiteral("firefox"), QStringLiteral(":oops"), QStringLiteral("applications:a.desktop")}),
                 QStringList{QStringLiteral("applications:a.desktop")});
    }

    /** <summary>An empty list stays empty: the user may unpin everything.</summary> */
    void sanitise_emptyStaysEmpty()
    {
        QVERIFY(LauncherList::sanitise({}).isEmpty());
        QVERIFY(LauncherList::sanitise({QStringLiteral("junk")}).isEmpty());
    }
};

QTEST_APPLESS_MAIN(TstLauncherList)
#include "tst_launcherlist.moc"
