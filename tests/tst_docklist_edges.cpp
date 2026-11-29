/**
 * <summary>Tests for the rule for reserved space (DockList::reservations) with the left and right edges.</summary>
 * <remarks>
 * Written from PLAN.md sections 19.9 and 22.7 alone. The rule: docks are
 * grouped by screen and edge together, compared exactly. In a group with no
 * "reserve" dock every answer is 0. In a group with one or more, the first
 * "reserve" dock in the order given gets the greatest depth among the group's
 * "reserve" docks, and every other dock in the group, whatever its mode, gets
 * -1. A depth below 1 counts as 1 for a dock that reserves. Section 22.7 adds
 * that the docks on the left edge of a screen form a group apart from those on
 * its right, top and bottom. Each expected zone is a plain literal worked in
 * the comment above its case.
 * </remarks>
 */
#include <QtTest>

#include <QList>
#include <QString>

#include "DockList.h"

namespace
{
/**
 * <summary>Builds one placement.</summary>
 * <param name="name">The part's name.</param>
 * <param name="screen">The screen name.</param>
 * <param name="edge">The edge.</param>
 * <param name="mode">The mode word.</param>
 * <param name="depth">The depth in pixels.</param>
 * <returns>The placement.</returns>
 */
DockList::Placement P(const char *name, const char *screen, const char *edge, const char *mode, int depth)
{
    DockList::Placement p;
    p.name = QString::fromLatin1(name);
    p.screen = QString::fromLatin1(screen);
    p.edge = QString::fromLatin1(edge);
    p.mode = QString::fromLatin1(mode);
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

/** <summary>Tests for the reserved space rule on every edge, left and right in particular.</summary> */
class TstDockListEdges : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    /**
     * <summary>The left edge of a screen is a group apart from its right, top and bottom.</summary>
     * <remarks>Four reserving docks on one screen, one per edge: no two share a group, so each is the first reserve dock of its own group and gets its own depth: 40, 60, 30, 20.</remarks>
     */
    void leftIsAGroupApartFromTheOtherEdges()
    {
        const QList<DockList::Placement> docks = {
            P("Dock", "S1", "left", "reserve", 40),
            P("Dock2", "S1", "right", "reserve", 60),
            P("Dock3", "S1", "top", "reserve", 30),
            P("Dock4", "S1", "bottom", "reserve", 20),
        };
        QCOMPARE(zones(docks), (QList<int>{40, 60, 30, 20}));
    }

    /**
     * <summary>Two reserving docks on the left edge of one screen share one reservation.</summary>
     * <remarks>One group. The first reserve dock is Dock, and it gets the greatest depth in the group, 70 (not its own 40). The other gets -1.</remarks>
     */
    void twoReservingDocksOnTheLeftEdge()
    {
        const QList<DockList::Placement> docks = {
            P("Dock", "S1", "left", "reserve", 40),
            P("Dock2", "S1", "left", "reserve", 70),
        };
        QCOMPARE(zones(docks), (QList<int>{70, -1}));
    }

    /**
     * <summary>When the first of two docks on a left edge is the deeper, it carries its own depth and the other gets -1.</summary>
     * <remarks>One group. First reserve dock Dock, greatest depth 90, so Dock gets 90 and Dock2 gets -1.</remarks>
     */
    void firstDeeperOnTheLeftEdge()
    {
        const QList<DockList::Placement> docks = {
            P("Dock", "S1", "left", "reserve", 90),
            P("Dock2", "S1", "left", "reserve", 50),
        };
        QCOMPARE(zones(docks), (QList<int>{90, -1}));
    }

    /**
     * <summary>One dock on the left and one on the right of the same screen each reserve their own depth.</summary>
     * <remarks>Two groups of one. Each is the first reserve dock of its group and gets its own depth: 50 and 80.</remarks>
     */
    void leftAndRightOfOneScreenAreSeparate()
    {
        const QList<DockList::Placement> docks = {
            P("Dock", "S1", "left", "reserve", 50),
            P("Dock2", "S1", "right", "reserve", 80),
        };
        QCOMPARE(zones(docks), (QList<int>{50, 80}));
    }

    /**
     * <summary>Two reserving docks on the right edge of one screen share one reservation, like the left.</summary>
     * <remarks>One group. First reserve dock Dock gets the greatest depth, 64. The other gets -1.</remarks>
     */
    void twoReservingDocksOnTheRightEdge()
    {
        const QList<DockList::Placement> docks = {
            P("Dock", "S1", "right", "reserve", 32),
            P("Dock2", "S1", "right", "reserve", 64),
        };
        QCOMPARE(zones(docks), (QList<int>{64, -1}));
    }

    /**
     * <summary>The left edge of one screen and the left edge of another are separate groups.</summary>
     * <remarks>Screens are part of the grouping key, so two groups of one. Each gets its own depth: 45 and 75.</remarks>
     */
    void leftOnTwoScreensIsSeparate()
    {
        const QList<DockList::Placement> docks = {
            P("Dock", "S1", "left", "reserve", 45),
            P("Dock2", "S2", "left", "reserve", 75),
        };
        QCOMPARE(zones(docks), (QList<int>{45, 75}));
    }

    /**
     * <summary>A front dock alone on a left edge gets 0.</summary>
     * <remarks>A group with no reserve dock: every answer is 0.</remarks>
     */
    void frontDockAloneOnALeftEdge()
    {
        QCOMPARE(zones({P("Dock", "S1", "left", "front", 60)}), (QList<int>{0}));
    }

    /**
     * <summary>An autohide dock alone on a right edge gets 0.</summary>
     * <remarks>A group with no reserve dock: every answer is 0.</remarks>
     */
    void autohideDockAloneOnARightEdge()
    {
        QCOMPARE(zones({P("Dock", "S1", "right", "autohide", 60)}), (QList<int>{0}));
    }

    /**
     * <summary>A reserve dock alone on a left edge reserves its own depth.</summary>
     * <remarks>A group of one reserve dock: it is the first reserve dock and the greatest depth is its own, 55.</remarks>
     */
    void reserveDockAloneOnALeftEdge()
    {
        QCOMPARE(zones({P("Dock", "S1", "left", "reserve", 55)}), (QList<int>{55}));
    }

    /**
     * <summary>A front dock and an autohide dock together on a left edge, with no reserve dock, both get 0.</summary>
     * <remarks>A group with no reserve dock: every answer is 0.</remarks>
     */
    void noReserveDockOnASharedLeftEdge()
    {
        const QList<DockList::Placement> docks = {
            P("Dock", "S1", "left", "front", 40),
            P("Dock2", "S1", "left", "autohide", 90),
        };
        QCOMPARE(zones(docks), (QList<int>{0, 0}));
    }

    /**
     * <summary>A front dock listed first on a left edge ignores reservations when a reserve dock shares the edge.</summary>
     * <remarks>One group with one reserve dock, Dock2. It is the first reserve dock and gets the greatest depth among reserve docks, 40 (the front dock's 90 does not count). Dock, whatever its mode, gets -1.</remarks>
     */
    void frontBeforeReserveOnALeftEdge()
    {
        const QList<DockList::Placement> docks = {
            P("Dock", "S1", "left", "front", 90),
            P("Dock2", "S1", "left", "reserve", 40),
        };
        QCOMPARE(zones(docks), (QList<int>{-1, 40}));
    }

    /**
     * <summary>A front dock on a left edge and a reserve dock on the right of the same screen do not affect each other.</summary>
     * <remarks>Two groups. The left group has no reserve dock, so 0. The right group has one reserve dock, which gets its own depth, 35.</remarks>
     */
    void frontOnLeftAndReserveOnRight()
    {
        const QList<DockList::Placement> docks = {
            P("Dock", "S1", "left", "front", 80),
            P("Dock2", "S1", "right", "reserve", 35),
        };
        QCOMPARE(zones(docks), (QList<int>{0, 35}));
    }

    /**
     * <summary>A mix of four docks on the four edges of one screen, in four different modes.</summary>
     * <remarks>Four groups of one. Left reserve gets its own depth, 40. Top front is a group with no reserve dock, so 0. Right autohide likewise 0. Bottom reserve gets its own depth, 30.</remarks>
     */
    void fourDocksOnFourEdges()
    {
        const QList<DockList::Placement> docks = {
            P("Dock", "S1", "left", "reserve", 40),
            P("Dock2", "S1", "top", "front", 50),
            P("Dock3", "S1", "right", "autohide", 60),
            P("Dock4", "S1", "bottom", "reserve", 30),
        };
        QCOMPARE(zones(docks), (QList<int>{40, 0, 0, 30}));
    }

    /**
     * <summary>Four docks on four edges, and a fifth sharing the left edge with the first.</summary>
     * <remarks>Left group: Dock (reserve 40) and Dock5 (front 70). Dock is the first reserve dock and gets the greatest reserve depth, 40. Dock5 gets -1. The top, right and bottom groups are of one each: top reserve 25 gets 25, right front gets 0, bottom reserve 35 gets 35. In the order given: 40, 25, 0, 35, -1.</remarks>
     */
    void fifthDockSharesTheLeftEdgeOfAMix()
    {
        const QList<DockList::Placement> docks = {
            P("Dock", "S1", "left", "reserve", 40),
            P("Dock2", "S1", "top", "reserve", 25),
            P("Dock3", "S1", "right", "front", 55),
            P("Dock4", "S1", "bottom", "reserve", 35),
            P("Dock5", "S1", "left", "front", 70),
        };
        QCOMPARE(zones(docks), (QList<int>{40, 25, 0, 35, -1}));
    }

    /**
     * <summary>The first reserve dock carries the reservation, not the first dock, on a left edge.</summary>
     * <remarks>One group of three. Dock is front, so it gets -1. Dock2 is the first reserve dock and gets the greatest reserve depth, 60. Dock3 is a later reserve dock and gets -1.</remarks>
     */
    void carrierIsTheFirstReserveDockOnALeftEdge()
    {
        const QList<DockList::Placement> docks = {
            P("Dock", "S1", "left", "front", 100),
            P("Dock2", "S1", "left", "reserve", 20),
            P("Dock3", "S1", "left", "reserve", 60),
        };
        QCOMPARE(zones(docks), (QList<int>{-1, 60, -1}));
    }

    /**
     * <summary>Edges are compared exactly, so "Left" is not the same group as "left".</summary>
     * <remarks>Two groups of one, as the grouping is by exact comparison. Each gets its own depth, 40 and 50.</remarks>
     */
    void edgeWordsAreComparedExactly()
    {
        const QList<DockList::Placement> docks = {
            P("Dock", "S1", "left", "reserve", 40),
            P("Dock2", "S1", "Left", "reserve", 50),
        };
        QCOMPARE(zones(docks), (QList<int>{40, 50}));
    }

    /** <summary>Supplies the four edge words, so one case can be run against each and the answers compared by literal.</summary> */
    void sameAnswersOnEveryEdge_data()
    {
        QTest::addColumn<QString>("edge");
        QTest::newRow("bottom") << QStringLiteral("bottom");
        QTest::newRow("top") << QStringLiteral("top");
        QTest::newRow("left") << QStringLiteral("left");
        QTest::newRow("right") << QStringLiteral("right");
    }

    /**
     * <summary>Two reserving docks and a front dock on one edge give the same answers on every edge.</summary>
     * <remarks>One group of three. Dock is the first reserve dock and gets the greatest reserve depth, 70. The others get -1. So 70, -1, -1 on each of the four edges.</remarks>
     */
    void sameAnswersOnEveryEdge()
    {
        QFETCH(QString, edge);
        const QByteArray e = edge.toLatin1();
        const QList<DockList::Placement> docks = {
            P("Dock", "S1", e.constData(), "reserve", 40),
            P("Dock2", "S1", e.constData(), "reserve", 70),
            P("Dock3", "S1", e.constData(), "front", 90),
        };
        QCOMPARE(zones(docks), (QList<int>{70, -1, -1}));
    }

    /** <summary>Supplies the four edge words for the group with no reserve dock.</summary> */
    void noReserveGroupOnEveryEdge_data() { sameAnswersOnEveryEdge_data(); }

    /**
     * <summary>A front dock and an autohide dock on one edge both get 0 on every edge.</summary>
     * <remarks>A group with no reserve dock: every answer is 0, on each of the four edges.</remarks>
     */
    void noReserveGroupOnEveryEdge()
    {
        QFETCH(QString, edge);
        const QByteArray e = edge.toLatin1();
        const QList<DockList::Placement> docks = {
            P("Dock", "S1", e.constData(), "front", 40),
            P("Dock2", "S1", e.constData(), "autohide", 70),
        };
        QCOMPARE(zones(docks), (QList<int>{0, 0}));
    }

    /** <summary>Supplies the four edge words for the depth below 1 case.</summary> */
    void depthBelowOneOnEveryEdge_data() { sameAnswersOnEveryEdge_data(); }

    /**
     * <summary>A depth below 1 counts as 1 for a dock that reserves, on every edge.</summary>
     * <remarks>One group. Dock reserves with depth 0 and Dock2 with depth -5, which both count as 1. The greatest is 1, carried by the first reserve dock, Dock. Dock2 gets -1. So 1, -1 on each edge.</remarks>
     */
    void depthBelowOneOnEveryEdge()
    {
        QFETCH(QString, edge);
        const QByteArray e = edge.toLatin1();
        const QList<DockList::Placement> docks = {
            P("Dock", "S1", e.constData(), "reserve", 0),
            P("Dock2", "S1", e.constData(), "reserve", -5),
        };
        QCOMPARE(zones(docks), (QList<int>{1, -1}));
    }

    /** <summary>Supplies the four edge words for the lone reserve dock with no depth.</summary> */
    void loneReserveWithNoDepthOnEveryEdge_data() { sameAnswersOnEveryEdge_data(); }

    /**
     * <summary>A lone reserve dock with depth 0 gets 1, on every edge.</summary>
     * <remarks>A group of one reserve dock whose depth below 1 counts as 1, so 1.</remarks>
     */
    void loneReserveWithNoDepthOnEveryEdge()
    {
        QFETCH(QString, edge);
        const QByteArray e = edge.toLatin1();
        QCOMPARE(zones({P("Dock", "S1", e.constData(), "reserve", 0)}), (QList<int>{1}));
    }

    /** <summary>Supplies the four edge words for the two screens case.</summary> */
    void twoScreensOnEveryEdge_data() { sameAnswersOnEveryEdge_data(); }

    /**
     * <summary>The same edge on two screens is two groups, on every edge.</summary>
     * <remarks>Two groups of one, each reserve dock getting its own depth, 30 and 90, on each of the four edges.</remarks>
     */
    void twoScreensOnEveryEdge()
    {
        QFETCH(QString, edge);
        const QByteArray e = edge.toLatin1();
        const QList<DockList::Placement> docks = {
            P("Dock", "S1", e.constData(), "reserve", 30),
            P("Dock2", "S2", e.constData(), "reserve", 90),
        };
        QCOMPARE(zones(docks), (QList<int>{30, 90}));
    }

    /**
     * <summary>One answer for each dock, in the order given, with docks of different edges interleaved.</summary>
     * <remarks>Left group: Dock (reserve 20) and Dock3 (reserve 80), so Dock gets 80 and Dock3 gets -1. Right group: Dock2 (reserve 10) alone, so 10. Left group on S2: Dock4 (front 50) alone, so 0. In order: 80, 10, -1, 0.</remarks>
     */
    void interleavedGroupsKeepTheOrderGiven()
    {
        const QList<DockList::Placement> docks = {
            P("Dock", "S1", "left", "reserve", 20),
            P("Dock2", "S1", "right", "reserve", 10),
            P("Dock3", "S1", "left", "reserve", 80),
            P("Dock4", "S2", "left", "front", 50),
        };
        QCOMPARE(zones(docks), (QList<int>{80, 10, -1, 0}));
    }

    /**
     * <summary>An autohide dock's depth is not counted in the reservation on a left edge.</summary>
     * <remarks>One group. Dock reserves with depth 20 and carries the reservation. Dock2 is autohide with depth 90, which does not keep its own space, so it is not counted: Dock gets 20, not 90, and Dock2 gets -1.</remarks>
     */
    void autohideDepthIsNotCountedOnALeftEdge()
    {
        const QList<DockList::Placement> docks = {
            P("Dock", "S1", "left", "reserve", 20),
            P("Dock2", "S1", "left", "autohide", 90),
        };
        QCOMPARE(zones(docks), (QList<int>{20, -1}));
    }
};

QTEST_APPLESS_MAIN(TstDockListEdges)
#include "tst_docklist_edges.moc"
