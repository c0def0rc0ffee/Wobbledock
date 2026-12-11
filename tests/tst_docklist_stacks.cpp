/**
 * <summary>Tests for DockList::stacks and DockList::subtract, the rules for docks stacked on one edge.</summary>
 * <remarks>
 * Written from PLAN.md section 27. Stacks: same screen, same edge and some
 * shared length along it, passed on through a chain, and -1 for a dock in
 * no stack. Subtract: what is left covers exactly the area less the holes,
 * checked by area and by sampling points, and the pieces never overlap.
 * </remarks>
 */
#include <QtTest>

#include "DockList.h"

using DockList::StackPlace;

namespace {

/**
 * <summary>A dock on the given screen and edge, from start for length pixels.</summary>
 * <param name="screen">Screen name.</param>
 * <param name="edge">Edge word.</param>
 * <param name="start">Where it begins along the edge.</param>
 * <param name="length">How long it is.</param>
 * <returns>The place.</returns>
 */
StackPlace at(const char *screen, const char *edge, double start, double length)
{
    return StackPlace{QString::fromLatin1(screen), QString::fromLatin1(edge), start, length};
}

/**
 * <summary>The total area of some rectangles.</summary>
 * <param name="rects">The rectangles.</param>
 * <returns>The sum of width times height.</returns>
 */
double areaOf(const QList<QRectF> &rects)
{
    double total = 0;
    for (const QRectF &r : rects) {
        total += r.width() * r.height();
    }
    return total;
}

/**
 * <summary>How many of the rectangles hold the point, counting the left and top sides as inside and the right and bottom as outside.</summary>
 * <param name="rects">The rectangles.</param>
 * <param name="p">The point.</param>
 * <returns>The count.</returns>
 */
int holding(const QList<QRectF> &rects, const QPointF &p)
{
    int n = 0;
    for (const QRectF &r : rects) {
        if (p.x() >= r.left() && p.x() < r.right() && p.y() >= r.top() && p.y() < r.bottom()) {
            ++n;
        }
    }
    return n;
}

} // namespace

/** <summary>Tests for the stack rules.</summary> */
class TstDockListStacks : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    /** <summary>Two docks over the same stretch of the same edge are one stack, named by the first.</summary> */
    void twoOverlapping_areOneStack()
    {
        const QList<int> s = DockList::stacks({at("A", "top", 800, 600), at("A", "top", 700, 800)});
        QCOMPARE(s, (QList<int>{0, 0}));
    }

    /** <summary>A single dock, or none, is in no stack.</summary> */
    void alone_isMinusOne()
    {
        QCOMPARE(DockList::stacks({at("A", "top", 0, 500)}), QList<int>{-1});
        QCOMPARE(DockList::stacks({}), QList<int>{});
    }

    /** <summary>Another screen, another edge, or no shared length keeps docks apart.</summary> */
    void apart_data()
    {
        QTest::addColumn<QString>("screen");
        QTest::addColumn<QString>("edge");
        QTest::addColumn<double>("start");
        QTest::addColumn<double>("length");
        QTest::newRow("other screen") << "B" << "top" << 800.0 << 600.0;
        QTest::newRow("other edge") << "A" << "bottom" << 800.0 << 600.0;
        QTest::newRow("end to end after") << "A" << "top" << 1400.0 << 300.0;
        QTest::newRow("end to end before") << "A" << "top" << 500.0 << 300.0;
        QTest::newRow("far away") << "A" << "top" << 3000.0 << 300.0;
        QTest::newRow("no length") << "A" << "top" << 900.0 << 0.0;
    }
    void apart()
    {
        QFETCH(QString, screen);
        QFETCH(QString, edge);
        QFETCH(double, start);
        QFETCH(double, length);
        const QList<int> s = DockList::stacks({at("A", "top", 800, 600), StackPlace{screen, edge, start, length}});
        QCOMPARE(s, (QList<int>{-1, -1}));
    }

    /** <summary>One pixel of shared length is enough.</summary> */
    void onePixel_isEnough()
    {
        QCOMPARE(DockList::stacks({at("A", "top", 800, 600), at("A", "top", 1399, 300)}), (QList<int>{0, 0}));
    }

    /** <summary>Overlap is passed along a chain, whatever order the docks come in, and the stack is named by its first dock in the list.</summary> */
    void chain_isOneStack()
    {
        // 0 and 2 do not touch; 1 joins them.
        QCOMPARE(DockList::stacks({at("A", "top", 0, 100), at("A", "top", 150, 100), at("A", "top", 50, 150)}),
                 (QList<int>{0, 0, 0}));
        // The joining dock first, and an unrelated dock in the middle.
        QCOMPARE(DockList::stacks({at("A", "top", 50, 150), at("A", "left", 0, 100), at("A", "top", 0, 100), at("A", "top", 150, 100)}),
                 (QList<int>{0, -1, 0, 0}));
    }

    /** <summary>Two separate stacks on one edge stay separate, each named by its own first dock.</summary> */
    void twoStacks()
    {
        QCOMPARE(DockList::stacks({at("A", "top", 0, 100), at("A", "top", 1000, 100), at("A", "top", 50, 100), at("A", "top", 1050, 100)}),
                 (QList<int>{0, 1, 0, 1}));
    }

    /** <summary>No holes, or holes that miss, leave the area whole.</summary> */
    void subtract_nothingTaken()
    {
        const QRectF area(10, 10, 100, 50);
        QCOMPARE(DockList::subtract(area, {}), QList<QRectF>{area});
        QCOMPARE(DockList::subtract(area, {QRectF(200, 200, 10, 10), QRectF(10, 60, 100, 5), QRectF(20, 20, 0, 10)}), QList<QRectF>{area});
    }

    /** <summary>An area with no size gives nothing; a hole covering it all leaves nothing.</summary> */
    void subtract_nothingLeft()
    {
        QVERIFY(DockList::subtract(QRectF(0, 0, 0, 10), {}).isEmpty());
        QVERIFY(DockList::subtract(QRectF(10, 10, 100, 50), {QRectF(0, 0, 500, 500)}).isEmpty());
    }

    /** <summary>A hole in the middle leaves a frame: right area, no overlaps, nothing inside the hole, everything else covered.</summary> */
    void subtract_middle()
    {
        const QRectF area(0, 0, 100, 100);
        const QRectF hole(30, 40, 20, 10);
        const QList<QRectF> left = DockList::subtract(area, {hole});
        QCOMPARE(areaOf(left), 100.0 * 100.0 - 20.0 * 10.0);
        for (int x = 0; x < 100; x += 5) {
            for (int y = 0; y < 100; y += 5) {
                const QPointF p(x + 0.5, y + 0.5);
                QCOMPARE(holding(left, p), hole.contains(p) ? 0 : 1);
            }
        }
    }

    /** <summary>The stacked docks' case: a nearer dock's rectangle, reaching the edge, taken from a farther dock's rectangle that also reaches the edge.</summary> */
    void subtract_stackedDock()
    {
        // Edge at y = 0. The farther dock reaches from the edge to 250 and
        // is 800 long; the nearer covers 0 to 111 over 900 to 1500.
        const QList<QRectF> left = DockList::subtract(QRectF(700, 0, 800, 250), {QRectF(900, 0, 600, 111)});
        QCOMPARE(areaOf(left), 800.0 * 250.0 - 600.0 * 111.0);
        QCOMPARE(holding(left, QPointF(1000, 50)), 0);
        QCOMPARE(holding(left, QPointF(1000, 200)), 1);
        QCOMPARE(holding(left, QPointF(750, 50)), 1);
        QCOMPARE(holding(left, QPointF(750, 1)), 1);
    }

    /** <summary>edgeFlip: a top frame dock is unchanged; a bottom frame dock measures from its foot; the move is its own reverse; docks of different depths agree on a rectangle the same distance from the edge.</summary> */
    void edgeFlip_frames()
    {
        const QRectF r(700, 20, 300, 111);
        QCOMPARE(DockList::edgeFlip(r, true, 400), r);
        QCOMPARE(DockList::edgeFlip(r, false, 400), QRectF(700, 400 - 20 - 111, 300, 111));
        QCOMPARE(DockList::edgeFlip(DockList::edgeFlip(r, false, 400), false, 400), r);
        // A strip touching the edge of a 250 deep and of a 600 deep bottom dock.
        QCOMPARE(DockList::edgeFlip(QRectF(0, 250 - 50, 10, 50), false, 250), QRectF(0, 0, 10, 50));
        QCOMPARE(DockList::edgeFlip(QRectF(0, 600 - 50, 10, 50), false, 600), QRectF(0, 0, 10, 50));
    }

    /** <summary>Overlapping holes are taken once: the area left is right and nothing is counted twice.</summary> */
    void subtract_overlappingHoles()
    {
        const QList<QRectF> left = DockList::subtract(QRectF(0, 0, 100, 100), {QRectF(0, 0, 60, 60), QRectF(40, 40, 60, 60)});
        QCOMPARE(areaOf(left), 100.0 * 100.0 - (60.0 * 60.0 * 2 - 20.0 * 20.0));
        QCOMPARE(holding(left, QPointF(80, 20)), 1);
        QCOMPARE(holding(left, QPointF(20, 80)), 1);
        QCOMPARE(holding(left, QPointF(50, 50)), 0);
    }
};

QTEST_APPLESS_MAIN(TstDockListStacks)
#include "tst_docklist_stacks.moc"
