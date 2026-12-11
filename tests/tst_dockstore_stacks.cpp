/**
 * <summary>Tests for what DockStore shares between stacked docks: the edge, being held, and the areas a farther dock gives way to.</summary>
 * <remarks>
 * Written from PLAN.md section 27. Each test makes a store on a temporary
 * file with two docks on the top edge of one screen, says where they lie
 * along the edge and what they are doing, and asks the store what each
 * should hear. The file watcher is never started.
 * </remarks>
 */
#include <QtTest>

#include "DockSettings.h"
#include "DockStore.h"

#include <QSignalSpy>
#include <QTemporaryDir>

/** <summary>Tests for the stacked dock part of DockStore.</summary> */
class TstDockStoreStacks : public QObject
{
    Q_OBJECT

    /** <summary>A store with two docks on the top edge of screen "S", each reported there.</summary> */
    struct Two {
        QTemporaryDir tmp;
        DockStore store;
        DockSettings *a;
        DockSettings *b;
        /**
         * <summary>Sets both docks to hide on the top edge of "S" and reports where each sits.</summary>
         * <remarks>The settings file lives in a temporary folder, so no test touches the real one.</remarks>
         */
        Two()
            : store(tmp.filePath(QStringLiteral("rc")))
        {
            a = store.docks().at(0);
            b = qobject_cast<DockSettings *>(store.addDock());
            a->setEdge(QStringLiteral("top"));
            b->setEdge(QStringLiteral("top"));
            a->setMode(QStringLiteral("autohide"));
            b->setMode(QStringLiteral("autohide"));
            store.setPlacement(a, QStringLiteral("S"), 111);
            store.setPlacement(b, QStringLiteral("S"), 229);
        }
    };

private Q_SLOTS:
    /** <summary>Docks that overlap along the edge hear each other's edge touch, and a dock never hears its own.</summary> */
    void edgeIsShared()
    {
        Two t;
        t.store.setSpan(t.a, 800, 600);
        t.store.setSpan(t.b, 800, 600);
        QVERIFY(!t.store.stackOnEdge(t.a));
        t.store.setActivity(t.b, true, false, QRectF());
        QVERIFY(t.store.stackOnEdge(t.a));
        QVERIFY(!t.store.stackOnEdge(t.b));
        t.store.setActivity(t.b, false, false, QRectF());
        QVERIFY(!t.store.stackOnEdge(t.a));
    }

    /** <summary>Docks that overlap hear that another is held, and not their own hold.</summary> */
    void holdIsShared()
    {
        Two t;
        t.store.setSpan(t.a, 800, 600);
        t.store.setSpan(t.b, 900, 600);
        t.store.setActivity(t.a, false, true, QRectF(800, 0, 600, 111));
        QVERIFY(t.store.stackHeld(t.b));
        QVERIFY(!t.store.stackHeld(t.a));
    }

    /** <summary>Docks apart along the edge, on another edge, or on another screen share nothing.</summary> */
    void apartShareNothing()
    {
        Two t;
        t.store.setSpan(t.a, 0, 300);
        t.store.setSpan(t.b, 1000, 300);
        t.store.setActivity(t.b, true, true, QRectF(1000, 0, 300, 50));
        QVERIFY(!t.store.stackOnEdge(t.a));
        QVERIFY(!t.store.stackHeld(t.a));
        QVERIFY(t.store.stackCovers(t.a).isEmpty());

        t.store.setSpan(t.b, 0, 300);
        QVERIFY(t.store.stackOnEdge(t.a));
        t.b->setEdge(QStringLiteral("bottom"));
        QVERIFY(!t.store.stackOnEdge(t.a));
        t.b->setEdge(QStringLiteral("top"));
        QVERIFY(t.store.stackOnEdge(t.a));
        t.store.setPlacement(t.b, QStringLiteral("T"), 229);
        QVERIFY(!t.store.stackOnEdge(t.a));
    }

    /** <summary>The farther dock gives way to the nearer one's area while that shows; the nearer gives way to nothing.</summary> */
    void fartherGivesWay()
    {
        Two t;
        t.a->setEdgeDistance(0);
        t.b->setEdgeDistance(118);
        t.store.setSpan(t.a, 800, 600);
        t.store.setSpan(t.b, 800, 600);
        const QRectF nearArea(800, 0, 600, 111);
        t.store.setActivity(t.a, false, false, nearArea);
        t.store.setActivity(t.b, false, false, QRectF(800, 0, 600, 229));
        QCOMPARE(t.store.stackCovers(t.b), QVariantList{nearArea});
        QVERIFY(t.store.stackCovers(t.a).isEmpty());
        // A hidden nearer dock covers nothing.
        t.store.setActivity(t.a, false, false, QRectF());
        QVERIFY(t.store.stackCovers(t.b).isEmpty());
    }

    /** <summary>Moving the distances round swings which dock gives way, and on a tie the earlier dock in the list is the nearer.</summary> */
    void nearerFollowsDistance()
    {
        Two t;
        t.store.setSpan(t.a, 800, 600);
        t.store.setSpan(t.b, 800, 600);
        t.store.setActivity(t.a, false, false, QRectF(800, 0, 600, 100));
        t.store.setActivity(t.b, false, false, QRectF(800, 0, 600, 200));
        t.a->setEdgeDistance(150);
        t.b->setEdgeDistance(0);
        QVERIFY(t.store.stackCovers(t.b).isEmpty());
        QCOMPARE(t.store.stackCovers(t.a).size(), 1);
        t.a->setEdgeDistance(0);
        QCOMPARE(t.store.stackCovers(t.b).size(), 1);
        QVERIFY(t.store.stackCovers(t.a).isEmpty());
    }

    /** <summary>The revision goes up on a real change for a stacked dock, and not on a repeat or for a dock alone.</summary> */
    void revisionAnnounces()
    {
        Two t;
        t.store.setSpan(t.a, 0, 300);
        t.store.setSpan(t.b, 1000, 300);
        QSignalSpy spy(&t.store, &DockStore::stacksChanged);
        t.store.setActivity(t.a, true, false, QRectF());
        QCOMPARE(spy.count(), 0);
        t.store.setSpan(t.b, 100, 300);
        QCOMPARE(spy.count(), 1);
        const int before = t.store.stackRevision();
        t.store.setActivity(t.a, true, true, QRectF());
        QCOMPARE(spy.count(), 2);
        QVERIFY(t.store.stackRevision() > before);
        t.store.setActivity(t.a, true, true, QRectF());
        QCOMPARE(spy.count(), 2);
    }

    /** <summary>A dock taken out of use forgets what it was doing, so that, added again, it does not hold its old neighbours up.</summary> */
    void removedDockForgets()
    {
        Two t;
        t.store.setSpan(t.a, 800, 600);
        t.store.setSpan(t.b, 800, 600);
        t.store.setActivity(t.b, true, true, QRectF(800, 0, 600, 50));
        QVERIFY(t.store.stackHeld(t.a));
        QVERIFY(t.store.removeDock(t.b));
        QVERIFY(!t.store.stackHeld(t.a));
        auto *again = qobject_cast<DockSettings *>(t.store.addDock());
        QCOMPARE(again, t.b);
        again->setEdge(QStringLiteral("top"));
        t.store.setPlacement(again, QStringLiteral("S"), 229);
        t.store.setSpan(again, 800, 600);
        QVERIFY(!t.store.stackHeld(t.a));
        QVERIFY(!t.store.stackOnEdge(t.a));
    }

    /** <summary>subtract hands DockList::subtract's answer to QML and passes over anything that is not a rectangle.</summary> */
    void subtractForQml()
    {
        QTemporaryDir tmp;
        DockStore store(tmp.filePath(QStringLiteral("rc")));
        const QVariantList left = store.subtract(QRectF(0, 0, 100, 10), {QRectF(0, 0, 50, 10), QStringLiteral("nonsense")});
        QCOMPARE(left, QVariantList{QRectF(50, 0, 50, 10)});
    }
};

QTEST_APPLESS_MAIN(TstDockStoreStacks)
#include "tst_dockstore_stacks.moc"
