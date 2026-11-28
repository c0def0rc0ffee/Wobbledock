/**
 * <summary>Unit tests for the rule for the list of docks in src/DockList.h.</summary>
 * <remarks>
 * Written from the rule for the list of docks (plan section 19.9) alone. Every
 * function in namespace DockList is pure and opens no file. Cases the rule is
 * silent on are deliberately not tested.
 * </remarks>
 */
#include <QtTest>

#include <QList>
#include <QString>
#include <QStringList>

#include "DockList.h"

namespace
{
/**
 * <summary>Builds a string list from a pipe separated string, so cases stay short.</summary>
 * <param name="pipes">Items separated by the vertical bar. An empty string gives an empty list.</param>
 * <returns>The list, with no trimming of items.</returns>
 */
QStringList L(const QString &pipes)
{
    return pipes.isEmpty() ? QStringList() : pipes.split(QLatin1Char('|'));
}

/**
 * <summary>Builds one placement.</summary>
 * <param name="name">The part's name.</param>
 * <param name="screen">The screen name.</param>
 * <param name="edge">The edge.</param>
 * <param name="mode">The mode word.</param>
 * <param name="depth">The depth in pixels.</param>
 * <returns>The placement.</returns>
 */
DockList::Placement P(const QString &name, const QString &screen, const QString &edge, const QString &mode, int depth)
{
    DockList::Placement p;
    p.name = name;
    p.screen = screen;
    p.edge = edge;
    p.mode = mode;
    p.depth = depth;
    return p;
}

/**
 * <summary>Reads the zone of every reservation into a plain list.</summary>
 * <param name="docks">The docks to ask about.</param>
 * <returns>The zones, in the order given.</returns>
 */
QList<int> zones(const QList<DockList::Placement> &docks)
{
    QList<int> out;
    const QList<DockList::Reservation> r = DockList::reservations(docks);
    for (const DockList::Reservation &x : r)
        out.append(x.zone);
    return out;
}
} // namespace

/** <summary>Tests for the rule for the list of docks.</summary> */
class TstDockList : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    /** <summary>Names that are a dock's part give their number.</summary> */
    void number_validNames_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<int>("expected");
        QTest::newRow("first") << "Dock" << 1;
        QTest::newRow("two") << "Dock2" << 2;
        QTest::newRow("nine") << "Dock9" << 9;
        QTest::newRow("ten") << "Dock10" << 10;
        QTest::newRow("multi digit") << "Dock123" << 123;
        QTest::newRow("ends in zero") << "Dock20" << 20;
        QTest::newRow("hundred") << "Dock100" << 100;
    }
    /** <summary>number gives 1 for Dock and N for DockN.</summary> */
    void number_validNames()
    {
        QFETCH(QString, name);
        QFETCH(int, expected);
        QCOMPARE(DockList::number(name), expected);
    }

    /** <summary>Names that are not a dock's part give 0.</summary> */
    void number_notAPart_data()
    {
        QTest::addColumn<QString>("name");
        QTest::newRow("Dock1") << "Dock1";
        QTest::newRow("Dock0") << "Dock0";
        QTest::newRow("Dock02") << "Dock02";
        QTest::newRow("Dock002") << "Dock002";
        QTest::newRow("lower case") << "dock2";
        QTest::newRow("lower case first") << "dock";
        QTest::newRow("upper case") << "DOCK2";
        QTest::newRow("space inside") << "Dock 2";
        QTest::newRow("trailing letter") << "Dock2a";
        QTest::newRow("empty") << "";
        QTest::newRow("other word") << "General";
        QTest::newRow("Docks") << "Docks";
        QTest::newRow("prefix only with letter") << "DockA";
        QTest::newRow("number only") << "2";
        QTest::newRow("Dock10 with trailing letter") << "Dock10x";
        QTest::newRow("Dock00") << "Dock00";
    }
    /** <summary>number gives 0 for anything that is not a dock's part.</summary> */
    void number_notAPart()
    {
        QFETCH(QString, name);
        QCOMPARE(DockList::number(name), 0);
    }

    /** <summary>nameFor gives Dock for 1 and DockN for 2 and up.</summary> */
    void nameFor_validNumbers_data()
    {
        QTest::addColumn<int>("number");
        QTest::addColumn<QString>("expected");
        QTest::newRow("one") << 1 << "Dock";
        QTest::newRow("two") << 2 << "Dock2";
        QTest::newRow("ten") << 10 << "Dock10";
        QTest::newRow("large") << 12345 << "Dock12345";
    }
    /** <summary>nameFor builds the part's name from the number.</summary> */
    void nameFor_validNumbers()
    {
        QFETCH(int, number);
        QFETCH(QString, expected);
        QCOMPARE(DockList::nameFor(number), expected);
    }

    /** <summary>nameFor is empty for anything below 1.</summary> */
    void nameFor_belowOne_data()
    {
        QTest::addColumn<int>("number");
        QTest::newRow("zero") << 0;
        QTest::newRow("minus one") << -1;
        QTest::newRow("large negative") << -500;
    }
    /** <summary>nameFor gives an empty name below 1.</summary> */
    void nameFor_belowOne()
    {
        QFETCH(int, number);
        QVERIFY(DockList::nameFor(number).isEmpty());
    }

    /** <summary>nameFor gives back the name that number was read from.</summary> */
    void nameFor_roundTripsFromNumber()
    {
        const QStringList names = L(QStringLiteral("Dock|Dock2|Dock3|Dock9|Dock10|Dock11|Dock99|Dock100|Dock4096"));
        for (const QString &n : names)
            QCOMPARE(DockList::nameFor(DockList::number(n)), n);
    }

    /** <summary>number gives back the number nameFor was given, for 1 up.</summary> */
    void number_roundTripsFromNameFor()
    {
        for (int i = 1; i <= 120; ++i)
            QCOMPARE(DockList::number(DockList::nameFor(i)), i);
    }

    /** <summary>inUse cuts the spaces round each item.</summary> */
    void inUse_cutsSpaces()
    {
        QCOMPARE(DockList::inUse(L(QStringLiteral("  Dock |Dock2  | Dock3"))), L(QStringLiteral("Dock|Dock2|Dock3")));
    }

    /** <summary>inUse drops items that are not a dock's part, after cutting spaces.</summary> */
    void inUse_dropsInvalidItems()
    {
        QCOMPARE(DockList::inUse(L(QStringLiteral("Dock|Dock1|dock2|Dock02|Dock 2|Dock2a|Dock3"))), L(QStringLiteral("Dock|Dock3")));
        QCOMPARE(DockList::inUse(L(QStringLiteral("Dock2|General|Dock4"))), L(QStringLiteral("Dock2|Dock4")));
    }

    /** <summary>inUse drops an empty item inside the list.</summary> */
    void inUse_dropsEmptyAndBlankItems()
    {
        QCOMPARE(DockList::inUse(L(QStringLiteral("Dock2||   |Dock3"))), L(QStringLiteral("Dock2|Dock3")));
    }

    /** <summary>inUse drops a repeat and keeps the first.</summary> */
    void inUse_dropsRepeatsKeepingFirst()
    {
        QCOMPARE(DockList::inUse(L(QStringLiteral("Dock3|Dock2|Dock3|Dock2|Dock"))), L(QStringLiteral("Dock3|Dock2|Dock")));
        QCOMPARE(DockList::inUse(L(QStringLiteral("Dock2| Dock2 |Dock2"))), L(QStringLiteral("Dock2")));
    }

    /** <summary>inUse keeps the order given, which is not the numeric order.</summary> */
    void inUse_keepsOrder()
    {
        QCOMPARE(DockList::inUse(L(QStringLiteral("Dock10|Dock3|Dock|Dock2"))), L(QStringLiteral("Dock10|Dock3|Dock|Dock2")));
    }

    /** <summary>inUse gives Dock alone when nothing was listed.</summary> */
    void inUse_emptyGivesDock()
    {
        QCOMPARE(DockList::inUse(QStringList()), L(QStringLiteral("Dock")));
    }

    /** <summary>inUse gives Dock alone when every item was invalid.</summary> */
    void inUse_onlyInvalidGivesDock()
    {
        QCOMPARE(DockList::inUse(L(QStringLiteral("Dock1|Dock0|junk|"))), L(QStringLiteral("Dock")));
        QCOMPARE(DockList::inUse(L(QStringLiteral("   "))), L(QStringLiteral("Dock")));
    }

    /** <summary>inUse keeps a listed part though the function is told of no file.</summary> */
    void inUse_keepsPartNotInAnyFile()
    {
        QCOMPARE(DockList::inUse(L(QStringLiteral("Dock7"))), L(QStringLiteral("Dock7")));
        QCOMPARE(DockList::inUse(L(QStringLiteral("Dock8|Dock5"))), L(QStringLiteral("Dock8|Dock5")));
    }

    /** <summary>inUse does not add Dock when the list is valid without it.</summary> */
    void inUse_doesNotAddDockWhenSomethingRemains()
    {
        QCOMPARE(DockList::inUse(L(QStringLiteral("Dock2"))), L(QStringLiteral("Dock2")));
    }

    /** <summary>toAdd gives back the lowest numbered kept part that is not in use.</summary> */
    void toAdd_lowestKeptPart()
    {
        QCOMPARE(DockList::toAdd(L(QStringLiteral("Dock")), L(QStringLiteral("Dock|Dock4|Dock3|Dock6"))), QStringLiteral("Dock3"));
        QCOMPARE(DockList::toAdd(L(QStringLiteral("Dock|Dock2")), L(QStringLiteral("Dock10|Dock9|Dock2|Dock"))), QStringLiteral("Dock9"));
    }

    /** <summary>toAdd compares numbers, not text, so Dock10 is above Dock9.</summary> */
    void toAdd_comparesNumbersNotText()
    {
        QCOMPARE(DockList::toAdd(L(QStringLiteral("Dock")), L(QStringLiteral("Dock10|Dock9"))), QStringLiteral("Dock9"));
        QCOMPARE(DockList::toAdd(L(QStringLiteral("Dock")), L(QStringLiteral("Dock2|Dock10"))), QStringLiteral("Dock2"));
    }

    /** <summary>toAdd gives Dock itself when the first dock was removed and kept.</summary> */
    void toAdd_dockItselfWhenRemovedAndKept()
    {
        QCOMPARE(DockList::toAdd(L(QStringLiteral("Dock2")), L(QStringLiteral("Dock|Dock2"))), QStringLiteral("Dock"));
        QCOMPARE(DockList::toAdd(L(QStringLiteral("Dock3|Dock2")), L(QStringLiteral("Dock3|Dock2|Dock"))), QStringLiteral("Dock"));
    }

    /** <summary>toAdd ignores parts of the file that are not docks' parts.</summary> */
    void toAdd_ignoresPartsThatAreNotDocks()
    {
        QCOMPARE(DockList::toAdd(L(QStringLiteral("Dock")), L(QStringLiteral("General|Docks|Dock1|Dock0|dock2|Dock02|Dock2a|Dock 2"))),
                 QStringLiteral("Dock2"));
        QCOMPARE(DockList::toAdd(L(QStringLiteral("Dock")), L(QStringLiteral("Dock1|Dock02|Dock3"))), QStringLiteral("Dock3"));
    }

    /** <summary>toAdd gives one more than the highest in use when no part is kept.</summary> */
    void toAdd_oneMoreThanHighestInUse()
    {
        QCOMPARE(DockList::toAdd(L(QStringLiteral("Dock")), QStringList()), QStringLiteral("Dock2"));
        QCOMPARE(DockList::toAdd(L(QStringLiteral("Dock|Dock2|Dock3")), L(QStringLiteral("Dock|Dock2|Dock3"))), QStringLiteral("Dock4"));
        QCOMPARE(DockList::toAdd(L(QStringLiteral("Dock9|Dock")), L(QStringLiteral("General"))), QStringLiteral("Dock10"));
    }

    /** <summary>toAdd leaves gaps in the numbering alone when counting upward.</summary> */
    void toAdd_gapsInNumbering()
    {
        QCOMPARE(DockList::toAdd(L(QStringLiteral("Dock|Dock5")), L(QStringLiteral("Dock|Dock5"))), QStringLiteral("Dock6"));
        QCOMPARE(DockList::toAdd(L(QStringLiteral("Dock|Dock2|Dock4")), L(QStringLiteral("Dock|Dock2|Dock4"))), QStringLiteral("Dock5"));
    }

    /** <summary>toAdd with a part in use that is not in the file counts that part.</summary> */
    void toAdd_inUseNotInFile()
    {
        QCOMPARE(DockList::toAdd(L(QStringLiteral("Dock|Dock7")), QStringList()), QStringLiteral("Dock8"));
        QCOMPARE(DockList::toAdd(L(QStringLiteral("Dock|Dock7")), L(QStringLiteral("Dock"))), QStringLiteral("Dock8"));
    }

    /** <summary>toAdd counts a kept part above every dock in use when it is the highest.</summary> */
    void toAdd_keptPartAboveInUseIsTakenFirst()
    {
        QCOMPARE(DockList::toAdd(L(QStringLiteral("Dock|Dock2")), L(QStringLiteral("Dock|Dock2|Dock8"))), QStringLiteral("Dock8"));
    }

    /** <summary>toAdd never gives a part that is in use.</summary> */
    void toAdd_neverGivesAPartInUse()
    {
        const QStringList use = L(QStringLiteral("Dock|Dock2|Dock3"));
        const QString got = DockList::toAdd(use, L(QStringLiteral("Dock|Dock2|Dock3")));
        QVERIFY(!use.contains(got));
    }

    /** <summary>mayRemove is true when the name is in use and it is not the only one.</summary> */
    void mayRemove_inUseAndNotOnly()
    {
        QVERIFY(DockList::mayRemove(L(QStringLiteral("Dock|Dock2")), QStringLiteral("Dock2")));
        QVERIFY(DockList::mayRemove(L(QStringLiteral("Dock|Dock2")), QStringLiteral("Dock")));
        QVERIFY(DockList::mayRemove(L(QStringLiteral("Dock3|Dock|Dock2")), QStringLiteral("Dock3")));
    }

    /** <summary>mayRemove is false for the only dock.</summary> */
    void mayRemove_falseForOnlyDock()
    {
        QVERIFY(!DockList::mayRemove(L(QStringLiteral("Dock")), QStringLiteral("Dock")));
        QVERIFY(!DockList::mayRemove(L(QStringLiteral("Dock4")), QStringLiteral("Dock4")));
    }

    /** <summary>mayRemove is false for a name that is not in use.</summary> */
    void mayRemove_falseWhenNotInUse()
    {
        QVERIFY(!DockList::mayRemove(L(QStringLiteral("Dock|Dock2")), QStringLiteral("Dock3")));
        QVERIFY(!DockList::mayRemove(L(QStringLiteral("Dock|Dock2")), QString()));
        QVERIFY(!DockList::mayRemove(L(QStringLiteral("Dock|Dock2")), QStringLiteral("dock2")));
        QVERIFY(!DockList::mayRemove(L(QStringLiteral("Dock")), QStringLiteral("Dock2")));
    }

    /** <summary>without takes the dock out and keeps the order.</summary> */
    void without_removesAndKeepsOrder()
    {
        QCOMPARE(DockList::without(L(QStringLiteral("Dock3|Dock|Dock2")), QStringLiteral("Dock")), L(QStringLiteral("Dock3|Dock2")));
        QCOMPARE(DockList::without(L(QStringLiteral("Dock3|Dock|Dock2")), QStringLiteral("Dock3")), L(QStringLiteral("Dock|Dock2")));
        QCOMPARE(DockList::without(L(QStringLiteral("Dock3|Dock|Dock2")), QStringLiteral("Dock2")), L(QStringLiteral("Dock3|Dock")));
    }

    /** <summary>without leaves the list unchanged for the only dock.</summary> */
    void without_unchangedForOnlyDock()
    {
        QCOMPARE(DockList::without(L(QStringLiteral("Dock")), QStringLiteral("Dock")), L(QStringLiteral("Dock")));
        QCOMPARE(DockList::without(L(QStringLiteral("Dock5")), QStringLiteral("Dock5")), L(QStringLiteral("Dock5")));
    }

    /** <summary>without leaves the list unchanged for a name not in use.</summary> */
    void without_unchangedWhenNotInUse()
    {
        QCOMPARE(DockList::without(L(QStringLiteral("Dock|Dock2")), QStringLiteral("Dock9")), L(QStringLiteral("Dock|Dock2")));
        QCOMPARE(DockList::without(L(QStringLiteral("Dock|Dock2")), QString()), L(QStringLiteral("Dock|Dock2")));
    }

    /** <summary>withAdded puts the new dock at the end.</summary> */
    void withAdded_putsAtEnd()
    {
        QCOMPARE(DockList::withAdded(L(QStringLiteral("Dock3|Dock")), QStringLiteral("Dock2")), L(QStringLiteral("Dock3|Dock|Dock2")));
        QCOMPARE(DockList::withAdded(L(QStringLiteral("Dock")), QStringLiteral("Dock10")), L(QStringLiteral("Dock|Dock10")));
    }

    /** <summary>withAdded leaves the list unchanged when the name is not a dock's part.</summary> */
    void withAdded_unchangedWhenNotAPart()
    {
        const QStringList base = L(QStringLiteral("Dock|Dock2"));
        QCOMPARE(DockList::withAdded(base, QStringLiteral("Dock1")), base);
        QCOMPARE(DockList::withAdded(base, QStringLiteral("dock3")), base);
        QCOMPARE(DockList::withAdded(base, QStringLiteral("Dock03")), base);
        QCOMPARE(DockList::withAdded(base, QStringLiteral("General")), base);
        QCOMPARE(DockList::withAdded(base, QString()), base);
    }

    /** <summary>withAdded leaves the list unchanged when the name is already in use.</summary> */
    void withAdded_unchangedWhenInUse()
    {
        const QStringList base = L(QStringLiteral("Dock3|Dock|Dock2"));
        QCOMPARE(DockList::withAdded(base, QStringLiteral("Dock")), base);
        QCOMPARE(DockList::withAdded(base, QStringLiteral("Dock3")), base);
    }

    /** <summary>reservations gives an empty answer for no docks.</summary> */
    void reservations_emptyList()
    {
        QVERIFY(DockList::reservations(QList<DockList::Placement>()).isEmpty());
    }

    /** <summary>reservations gives one answer for each dock, in the order given.</summary> */
    void reservations_oneAnswerPerDockInOrder()
    {
        const QList<DockList::Placement> docks = {
            P("Dock", "SCREEN-A", "bottom", "front", 50),
            P("Dock2", "SCREEN-A", "top", "reserve", 40),
            P("Dock3", "SCREEN-B", "top", "autohide", 30),
        };
        QCOMPARE(DockList::reservations(docks).size(), 3);
        QCOMPARE(zones(docks), (QList<int>{0, 40, 0}));
    }

    /** <summary>A lone dock in each mode gets 0, its depth, or 0 as the mode decides.</summary> */
    void reservations_singleDockEachMode()
    {
        QCOMPARE(zones({P("Dock", "SCREEN-A", "bottom", "reserve", 64)}), (QList<int>{64}));
        QCOMPARE(zones({P("Dock", "SCREEN-A", "bottom", "front", 64)}), (QList<int>{0}));
        QCOMPARE(zones({P("Dock", "SCREEN-A", "bottom", "autohide", 64)}), (QList<int>{0}));
    }

    /** <summary>A group with no reserve dock gives 0 to every dock.</summary> */
    void reservations_groupWithNoReserveDock()
    {
        const QList<DockList::Placement> docks = {
            P("Dock", "SCREEN-A", "bottom", "front", 70),
            P("Dock2", "SCREEN-A", "bottom", "autohide", 20),
            P("Dock3", "SCREEN-A", "bottom", "front", 5),
        };
        QCOMPARE(zones(docks), (QList<int>{0, 0, 0}));
    }

    /** <summary>A group with one reserve dock gives it its depth and the others minus one.</summary> */
    void reservations_groupWithOneReserveDock()
    {
        const QList<DockList::Placement> docks = {
            P("Dock", "SCREEN-A", "bottom", "front", 70),
            P("Dock2", "SCREEN-A", "bottom", "reserve", 48),
            P("Dock3", "SCREEN-A", "bottom", "autohide", 20),
        };
        QCOMPARE(zones(docks), (QList<int>{-1, 48, -1}));
    }

    /** <summary>With several reserve docks the first carries, with the greatest depth, even when a later one is deeper.</summary> */
    void reservations_firstReserveCarriesGreatestDepth()
    {
        const QList<DockList::Placement> docks = {
            P("Dock", "SCREEN-A", "bottom", "reserve", 30),
            P("Dock2", "SCREEN-A", "bottom", "reserve", 90),
            P("Dock3", "SCREEN-A", "bottom", "reserve", 60),
        };
        QCOMPARE(zones(docks), (QList<int>{90, -1, -1}));
    }

    /** <summary>The carrier is the first reserve dock, not the first dock of the group.</summary> */
    void reservations_carrierIsFirstReserveNotFirstDock()
    {
        const QList<DockList::Placement> docks = {
            P("Dock", "SCREEN-A", "bottom", "front", 500),
            P("Dock2", "SCREEN-A", "bottom", "reserve", 20),
            P("Dock3", "SCREEN-A", "bottom", "reserve", 45),
        };
        QCOMPARE(zones(docks), (QList<int>{-1, 45, -1}));
    }

    /** <summary>A deeper dock that does not reserve is never counted in the depth.</summary> */
    void reservations_nonReserveDepthNotCounted()
    {
        const QList<DockList::Placement> docks = {
            P("Dock", "SCREEN-A", "bottom", "reserve", 30),
            P("Dock2", "SCREEN-A", "bottom", "front", 400),
            P("Dock3", "SCREEN-A", "bottom", "autohide", 800),
        };
        QCOMPARE(zones(docks), (QList<int>{30, -1, -1}));
    }

    /** <summary>When the first reserve dock is the deepest it keeps its own depth.</summary> */
    void reservations_firstReserveAlreadyDeepest()
    {
        const QList<DockList::Placement> docks = {
            P("Dock", "SCREEN-A", "left", "reserve", 100),
            P("Dock2", "SCREEN-A", "left", "reserve", 10),
        };
        QCOMPARE(zones(docks), (QList<int>{100, -1}));
    }

    /** <summary>A dock of the same screen on another edge is in another group.</summary> */
    void reservations_sameScreenOtherEdgeIsSeparate()
    {
        const QList<DockList::Placement> docks = {
            P("Dock", "SCREEN-A", "bottom", "reserve", 40),
            P("Dock2", "SCREEN-A", "top", "front", 40),
            P("Dock3", "SCREEN-A", "top", "reserve", 25),
        };
        QCOMPARE(zones(docks), (QList<int>{40, -1, 25}));
    }

    /** <summary>A dock of another screen on the same edge is in another group.</summary> */
    void reservations_otherScreenSameEdgeIsSeparate()
    {
        const QList<DockList::Placement> docks = {
            P("Dock", "SCREEN-A", "bottom", "reserve", 40),
            P("Dock2", "SCREEN-B", "bottom", "reserve", 55),
            P("Dock3", "SCREEN-B", "bottom", "front", 10),
        };
        QCOMPARE(zones(docks), (QList<int>{40, 55, -1}));
    }

    /** <summary>Groups are compared exactly, so names that differ only in case are separate.</summary> */
    void reservations_caseDifferenceIsSeparate()
    {
        const QList<DockList::Placement> docks = {
            P("Dock", "SCREEN-A", "bottom", "reserve", 40),
            P("Dock2", "screen-a", "bottom", "reserve", 55),
            P("Dock3", "SCREEN-A", "Bottom", "reserve", 66),
        };
        QCOMPARE(zones(docks), (QList<int>{40, 55, 66}));
    }

    /** <summary>A depth below 1 counts as 1 for a dock that reserves.</summary> */
    void reservations_depthBelowOneCountsAsOne()
    {
        QCOMPARE(zones({P("Dock", "SCREEN-A", "bottom", "reserve", 0)}), (QList<int>{1}));
        QCOMPARE(zones({P("Dock", "SCREEN-A", "bottom", "reserve", -20)}), (QList<int>{1}));
        QCOMPARE(zones({P("Dock", "SCREEN-A", "bottom", "reserve", 1)}), (QList<int>{1}));
    }

    /** <summary>A shallow reserve dock is lifted to 1 before the greatest is taken.</summary> */
    void reservations_depthBelowOneInGroup()
    {
        const QList<DockList::Placement> docks = {
            P("Dock", "SCREEN-A", "bottom", "reserve", 0),
            P("Dock2", "SCREEN-A", "bottom", "reserve", -5),
        };
        QCOMPARE(zones(docks), (QList<int>{1, -1}));
    }

    /** <summary>A depth below 1 on a dock that does not reserve gives 0 as its mode decides.</summary> */
    void reservations_depthBelowOneNonReserve()
    {
        QCOMPARE(zones({P("Dock", "SCREEN-A", "bottom", "front", 0)}), (QList<int>{0}));
        QCOMPARE(zones({P("Dock", "SCREEN-A", "bottom", "autohide", -3)}), (QList<int>{0}));
    }

    /** <summary>Several groups interleaved in the list are each answered on their own, in the order given.</summary> */
    void reservations_interleavedGroups()
    {
        const QList<DockList::Placement> docks = {
            P("Dock", "SCREEN-A", "bottom", "front", 10),
            P("Dock2", "SCREEN-B", "top", "reserve", 20),
            P("Dock3", "SCREEN-A", "bottom", "reserve", 30),
            P("Dock4", "SCREEN-C", "left", "autohide", 40),
            P("Dock5", "SCREEN-B", "top", "reserve", 50),
            P("Dock6", "SCREEN-A", "bottom", "reserve", 60),
            P("Dock7", "SCREEN-C", "left", "front", 70),
        };
        QCOMPARE(zones(docks), (QList<int>{-1, 50, 60, 0, -1, -1, 0}));
    }

    /** <summary>runningChoice gives all for the words that mean yes, in any case.</summary> */
    void runningChoice_yesWords_data()
    {
        QTest::addColumn<QString>("raw");
        QTest::newRow("true") << "true";
        QTest::newRow("True") << "True";
        QTest::newRow("TRUE") << "TRUE";
        QTest::newRow("tRuE") << "tRuE";
        QTest::newRow("yes") << "yes";
        QTest::newRow("Yes") << "Yes";
        QTest::newRow("YES") << "YES";
        QTest::newRow("on") << "on";
        QTest::newRow("On") << "On";
        QTest::newRow("ON") << "ON";
        QTest::newRow("one") << "1";
    }
    /** <summary>The yes words give all whatever the fallback.</summary> */
    void runningChoice_yesWords()
    {
        QFETCH(QString, raw);
        QCOMPARE(DockList::runningChoice(raw, QStringLiteral("none")), QStringLiteral("all"));
        QCOMPARE(DockList::runningChoice(raw, QStringLiteral("screen")), QStringLiteral("all"));
    }

    /** <summary>runningChoice gives none for the words that mean no, in any case.</summary> */
    void runningChoice_noWords_data()
    {
        QTest::addColumn<QString>("raw");
        QTest::newRow("false") << "false";
        QTest::newRow("False") << "False";
        QTest::newRow("FALSE") << "FALSE";
        QTest::newRow("fAlSe") << "fAlSe";
        QTest::newRow("no") << "no";
        QTest::newRow("No") << "No";
        QTest::newRow("NO") << "NO";
        QTest::newRow("off") << "off";
        QTest::newRow("Off") << "Off";
        QTest::newRow("OFF") << "OFF";
        QTest::newRow("zero") << "0";
    }
    /** <summary>The no words give none whatever the fallback.</summary> */
    void runningChoice_noWords()
    {
        QFETCH(QString, raw);
        QCOMPARE(DockList::runningChoice(raw, QStringLiteral("all")), QStringLiteral("none"));
        QCOMPARE(DockList::runningChoice(raw, QStringLiteral("screen")), QStringLiteral("none"));
    }

    /** <summary>runningChoice gives screen for screen, in any case.</summary> */
    void runningChoice_screenWord_data()
    {
        QTest::addColumn<QString>("raw");
        QTest::newRow("screen") << "screen";
        QTest::newRow("Screen") << "Screen";
        QTest::newRow("SCREEN") << "SCREEN";
        QTest::newRow("sCrEeN") << "sCrEeN";
    }
    /** <summary>The word screen gives screen whatever the fallback.</summary> */
    void runningChoice_screenWord()
    {
        QFETCH(QString, raw);
        QCOMPARE(DockList::runningChoice(raw, QStringLiteral("all")), QStringLiteral("screen"));
        QCOMPARE(DockList::runningChoice(raw, QStringLiteral("none")), QStringLiteral("screen"));
    }

    /** <summary>runningChoice cuts the spaces round the value.</summary> */
    void runningChoice_spacesCut()
    {
        QCOMPARE(DockList::runningChoice(QStringLiteral("  true "), QStringLiteral("none")), QStringLiteral("all"));
        QCOMPARE(DockList::runningChoice(QStringLiteral(" YES"), QStringLiteral("none")), QStringLiteral("all"));
        QCOMPARE(DockList::runningChoice(QStringLiteral("on  "), QStringLiteral("none")), QStringLiteral("all"));
        QCOMPARE(DockList::runningChoice(QStringLiteral(" 1 "), QStringLiteral("none")), QStringLiteral("all"));
        QCOMPARE(DockList::runningChoice(QStringLiteral("  false "), QStringLiteral("all")), QStringLiteral("none"));
        QCOMPARE(DockList::runningChoice(QStringLiteral(" No"), QStringLiteral("all")), QStringLiteral("none"));
        QCOMPARE(DockList::runningChoice(QStringLiteral("OFF  "), QStringLiteral("all")), QStringLiteral("none"));
        QCOMPARE(DockList::runningChoice(QStringLiteral(" 0 "), QStringLiteral("all")), QStringLiteral("none"));
        QCOMPARE(DockList::runningChoice(QStringLiteral("  screen "), QStringLiteral("all")), QStringLiteral("screen"));
        QCOMPARE(DockList::runningChoice(QStringLiteral(" SCREEN"), QStringLiteral("none")), QStringLiteral("screen"));
    }

    /** <summary>Anything else, an empty value included, gives the fallback.</summary> */
    void runningChoice_otherGivesFallback_data()
    {
        QTest::addColumn<QString>("raw");
        QTest::newRow("empty") << "";
        QTest::newRow("spaces only") << "   ";
        QTest::newRow("maybe") << "maybe";
        QTest::newRow("two") << "2";
        QTest::newRow("minus one") << "-1";
        QTest::newRow("zero zero") << "00";
        QTest::newRow("truee") << "truee";
        QTest::newRow("y") << "y";
        QTest::newRow("n") << "n";
        QTest::newRow("screens") << "screens";
        QTest::newRow("all word") << "all";
        QTest::newRow("none word") << "none";
        QTest::newRow("space inside") << "tr ue";
        QTest::newRow("two words") << "yes please";
    }
    /** <summary>An unknown value gives whichever fallback was passed.</summary> */
    void runningChoice_otherGivesFallback()
    {
        QFETCH(QString, raw);
        const QStringList fallbacks = L(QStringLiteral("all|none|screen"));
        for (const QString &f : fallbacks)
            QCOMPARE(DockList::runningChoice(raw, f), f);
    }

    /** <summary>needsCopyAside is true only when the file exists, has no Docks part and no copy exists.</summary> */
    void needsCopyAside_allCombinations_data()
    {
        QTest::addColumn<bool>("fileExists");
        QTest::addColumn<bool>("hasDocksPart");
        QTest::addColumn<bool>("copyExists");
        QTest::addColumn<bool>("expected");
        QTest::newRow("000") << false << false << false << false;
        QTest::newRow("001") << false << false << true << false;
        QTest::newRow("010") << false << true << false << false;
        QTest::newRow("011") << false << true << true << false;
        QTest::newRow("100") << true << false << false << true;
        QTest::newRow("101") << true << false << true << false;
        QTest::newRow("110") << true << true << false << false;
        QTest::newRow("111") << true << true << true << false;
    }
    /** <summary>All eight combinations of the three inputs.</summary> */
    void needsCopyAside_allCombinations()
    {
        QFETCH(bool, fileExists);
        QFETCH(bool, hasDocksPart);
        QFETCH(bool, copyExists);
        QFETCH(bool, expected);
        QCOMPARE(DockList::needsCopyAside(fileExists, hasDocksPart, copyExists), expected);
    }

    // The tests from here on were added after the suite was audited by
    // breaking the rule on purpose: the first two close gaps it found, the
    // rest pin down points the rule is silent on and the code settles.

    /** <summary>Of a repeated name it is the first appearance that stays, which shows when the repeat would otherwise change the order.</summary> */
    void auditFirstRepeatStaysNotTheLast()
    {
        QCOMPARE(DockList::inUse({QStringLiteral("Dock2"), QStringLiteral("Dock3"), QStringLiteral("Dock2")}),
                 (QStringList{QStringLiteral("Dock2"), QStringLiteral("Dock3")}));
    }

    /** <summary>The first dock can be added back to a list that lacks it, at the end like any other.</summary> */
    void auditFirstDockCanBeAddedBack()
    {
        QCOMPARE(DockList::withAdded({QStringLiteral("Dock2")}, QStringLiteral("Dock")),
                 (QStringList{QStringLiteral("Dock2"), QStringLiteral("Dock")}));
    }

    /** <summary>As built: a name with spaces round it, a sign, or digits that are not the plain ten, is no dock's part; only the list of docks in use has its spaces cut.</summary> */
    void asBuiltOddNamesAreNotParts()
    {
        for (const QString &name : {QStringLiteral(" Dock"), QStringLiteral("Dock "), QStringLiteral(" Dock2"), QStringLiteral("Dock2 "),
                                    QStringLiteral("Dock+2"), QStringLiteral("Dock-2"), QStringLiteral("Dock\t2"),
                                    QString::fromUtf8("Dock\xd9\xa2"), QString::fromUtf8("Dock\xef\xbc\x92")}) {
            QCOMPARE(DockList::number(name), 0);
        }
        QVERIFY(!DockList::mayRemove({QStringLiteral("Dock"), QStringLiteral("Dock2")}, QStringLiteral(" Dock2 ")));
        QCOMPARE(DockList::withAdded({QStringLiteral("Dock")}, QStringLiteral(" Dock2 ")), QStringList{QStringLiteral("Dock")});
    }

    /** <summary>As built: the largest number a dock can have is the largest whole number the program counts in; anything longer is no dock's part, and no dock can be added beyond it.</summary> */
    void asBuiltTheLargestNumber()
    {
        QCOMPARE(DockList::number(QStringLiteral("Dock2147483647")), 2147483647);
        QCOMPARE(DockList::number(QStringLiteral("Dock2147483648")), 0);
        QCOMPARE(DockList::number(QStringLiteral("Dock99999999999999999999")), 0);
        QVERIFY(DockList::toAdd({QStringLiteral("Dock2147483647")}, {}).isEmpty());
    }

    /** <summary>As built: with no dock in use at all, which the list of docks in use never gives, the dock to add is the first.</summary> */
    void asBuiltNothingInUse()
    {
        QCOMPARE(DockList::toAdd({}, {}), QStringLiteral("Dock"));
        QCOMPARE(DockList::toAdd({}, {QStringLiteral("Dock3")}), QStringLiteral("Dock3"));
        QVERIFY(!DockList::mayRemove({}, QStringLiteral("Dock")));
        QCOMPARE(DockList::withAdded({}, QStringLiteral("Dock2")), QStringList{QStringLiteral("Dock2")});
    }

    /** <summary>As built: the mode word is matched exactly; "Reserve" in another case, a padded word and an unknown word do not reserve, and beside a dock that does they are told to ignore reservations like any other.</summary> */
    void asBuiltModeWordIsExact()
    {
        for (const QString &mode : {QStringLiteral("Reserve"), QStringLiteral("RESERVE"), QStringLiteral(" reserve"), QStringLiteral("nonsense"), QString()}) {
            DockList::Placement alone{QStringLiteral("Dock"), QStringLiteral("SCREEN-A"), QStringLiteral("top"), mode, 60};
            QCOMPARE(DockList::reservations({alone}).at(0).zone, 0);
            DockList::Placement carrier{QStringLiteral("Dock2"), QStringLiteral("SCREEN-A"), QStringLiteral("top"), QStringLiteral("reserve"), 40};
            const QList<DockList::Reservation> both = DockList::reservations({alone, carrier});
            QCOMPARE(both.at(0).zone, -1);
            QCOMPARE(both.at(1).zone, 40);
        }
    }

    /** <summary>As built: docks with no screen named and no edge named are one group like any other, and an empty screen is not the same as a named one.</summary> */
    void asBuiltEmptyScreenAndEdge()
    {
        DockList::Placement a{QStringLiteral("Dock"), QString(), QString(), QStringLiteral("reserve"), 50};
        DockList::Placement b{QStringLiteral("Dock2"), QString(), QString(), QStringLiteral("front"), 70};
        DockList::Placement c{QStringLiteral("Dock3"), QStringLiteral("SCREEN-A"), QString(), QStringLiteral("front"), 70};
        const QList<DockList::Reservation> out = DockList::reservations({a, b, c});
        QCOMPARE(out.at(0).zone, 50);
        QCOMPARE(out.at(1).zone, -1);
        QCOMPARE(out.at(2).zone, 0);
    }

    /** <summary>As built: the running choice has every kind of white space round the word cut, tabs and line ends included.</summary> */
    void asBuiltRunningChoiceCutsAllWhiteSpace()
    {
        QCOMPARE(DockList::runningChoice(QStringLiteral("\tyes\t"), QStringLiteral("none")), QStringLiteral("all"));
        QCOMPARE(DockList::runningChoice(QStringLiteral("\nscreen\r\n"), QStringLiteral("none")), QStringLiteral("screen"));
    }
};

QTEST_APPLESS_MAIN(TstDockList)
#include "tst_docklist.moc"
