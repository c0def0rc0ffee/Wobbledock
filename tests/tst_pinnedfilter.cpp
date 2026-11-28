/**
 * <summary>Unit tests for PinnedFilter, which leaves out applications that are running but not pinned.</summary>
 * <remarks>
 * Written from PLAN.md section 16.10 and the contract in src/PinnedFilter.h.
 * The desktop's window list is stood in for by a small model with the same
 * two role names, the same "launcherPosition" question and the same
 * "launcherListChanged" signal. No display is needed.
 * </remarks>
 */
#include <QtTest>

#include "PinnedFilter.h"

#include <QSignalSpy>
#include <QStandardItemModel>
#include <QUrl>

/** <summary>A stand in for the window list: rows with a launcher flag and a launcher address, and a list of pinned addresses.</summary> */
class FakeTasks : public QStandardItemModel
{
    Q_OBJECT

public:
    /** <summary>The role numbers, chosen to be nothing like the real ones so nothing can pass by a number matching.</summary> */
    enum Roles { IsLauncher = Qt::UserRole + 40, LauncherUrlWithoutIcon = Qt::UserRole + 7 };

    /** <summary>The role names the filter looks for.</summary> */
    QHash<int, QByteArray> roleNames() const override
    {
        return {{IsLauncher, "IsLauncher"}, {LauncherUrlWithoutIcon, "LauncherUrlWithoutIcon"}};
    }

    /**
     * <summary>Adds one row.</summary>
     * <param name="address">The row's launcher address, or empty for a window that has none.</param>
     * <param name="bareLauncher">True for a launcher with no window.</param>
     */
    void add(const QString &address, bool bareLauncher)
    {
        auto *item = new QStandardItem;
        item->setData(bareLauncher, IsLauncher);
        item->setData(address.isEmpty() ? QUrl() : QUrl(address), LauncherUrlWithoutIcon);
        appendRow(item);
    }

    /**
     * <summary>Replaces the pinned addresses and announces it, as the window list does.</summary>
     * <param name="addresses">The pinned launcher addresses.</param>
     */
    void setPinned(const QStringList &addresses)
    {
        m_pinned = addresses;
        Q_EMIT launcherListChanged();
    }

    /**
     * <summary>Where an address is in the pinned list.</summary>
     * <param name="url">A launcher address.</param>
     * <returns>Its position, or -1 when it is not pinned.</returns>
     */
    Q_INVOKABLE int launcherPosition(const QUrl &url) const { return m_pinned.indexOf(url.toString()); }

Q_SIGNALS:
    /** <summary>The pinned addresses changed.</summary> */
    void launcherListChanged();

private:
    QStringList m_pinned;
};

/** <summary>Tests for PinnedFilter.</summary> */
class TstPinnedFilter : public QObject
{
    Q_OBJECT

    /**
     * <summary>Fills a model with five rows: a bare launcher, a pinned running application, two unpinned running ones (one with no address) and another bare launcher.</summary>
     * <param name="tasks">The model to fill.</param>
     */
    static void fill(FakeTasks &tasks)
    {
        tasks.add(QStringLiteral("applications:files.desktop"), true);   // 0 launcher
        tasks.add(QStringLiteral("applications:editor.desktop"), false); // 1 running, pinned
        tasks.add(QStringLiteral("applications:player.desktop"), false); // 2 running, not pinned
        tasks.add(QString(), false);                                     // 3 running, no address
        tasks.add(QStringLiteral("applications:viewer.desktop"), true);  // 4 launcher
        tasks.setPinned({QStringLiteral("applications:files.desktop"), QStringLiteral("applications:editor.desktop"),
                         QStringLiteral("applications:viewer.desktop")});
    }

private Q_SLOTS:
    /** <summary>With the switch as it starts, every row passes in the source's order.</summary> */
    void everyRowPassesByDefault()
    {
        FakeTasks tasks;
        fill(tasks);
        PinnedFilter filter;
        filter.setSourceModel(&tasks);
        QCOMPARE(filter.pinnedOnly(), false);
        QCOMPARE(filter.count(), 5);
        for (int i = 0; i < 5; ++i)
            QCOMPARE(filter.sourceRow(i), i);
    }

    /** <summary>Pinned only: bare launchers and pinned running applications stay, unpinned running ones go, order kept.</summary> */
    void pinnedOnlyLeavesOutUnpinnedRunning()
    {
        FakeTasks tasks;
        fill(tasks);
        PinnedFilter filter;
        filter.setSourceModel(&tasks);
        QSignalSpy counts(&filter, &PinnedFilter::countChanged);
        filter.setPinnedOnly(true);
        QCOMPARE(filter.count(), 3);
        QCOMPARE(filter.sourceRow(0), 0);
        QCOMPARE(filter.sourceRow(1), 1);
        QCOMPARE(filter.sourceRow(2), 4);
        QVERIFY(counts.count() >= 1);
        filter.setPinnedOnly(false);
        QCOMPARE(filter.count(), 5);
    }

    /** <summary>Pinning a running application brings its row back; unpinning takes it away again.</summary> */
    void followsThePinnedList()
    {
        FakeTasks tasks;
        fill(tasks);
        PinnedFilter filter;
        filter.setSourceModel(&tasks);
        filter.setPinnedOnly(true);
        QCOMPARE(filter.count(), 3);
        tasks.setPinned({QStringLiteral("applications:files.desktop"), QStringLiteral("applications:editor.desktop"),
                         QStringLiteral("applications:viewer.desktop"), QStringLiteral("applications:player.desktop")});
        QCOMPARE(filter.count(), 4);
        QCOMPARE(filter.sourceRow(2), 2);
        tasks.setPinned({QStringLiteral("applications:files.desktop")});
        // The other bare launcher row is still a launcher row, so it stays.
        QCOMPARE(filter.count(), 2);
        QCOMPARE(filter.sourceRow(1), 4);
    }

    /** <summary>A row that arrives or leaves in the source is followed.</summary> */
    void followsRowsComingAndGoing()
    {
        FakeTasks tasks;
        fill(tasks);
        PinnedFilter filter;
        filter.setSourceModel(&tasks);
        filter.setPinnedOnly(true);
        QSignalSpy counts(&filter, &PinnedFilter::countChanged);
        tasks.add(QStringLiteral("applications:mail.desktop"), false); // running, not pinned
        QCOMPARE(filter.count(), 3);
        tasks.add(QStringLiteral("applications:notes.desktop"), true); // a launcher
        QCOMPARE(filter.count(), 4);
        QCOMPARE(counts.count(), 1);
        tasks.removeRow(0);
        QCOMPARE(filter.count(), 3);
        QCOMPARE(filter.sourceRow(0), 0);
    }

    /** <summary>A row number that does not exist maps to -1.</summary> */
    void sourceRowOutOfRange()
    {
        FakeTasks tasks;
        fill(tasks);
        PinnedFilter filter;
        filter.setSourceModel(&tasks);
        QCOMPARE(filter.sourceRow(-1), -1);
        QCOMPARE(filter.sourceRow(5), -1);
    }

    /** <summary>A place between shown rows maps to the source row it stands before, and the place after the last to one past the last shown row.</summary> */
    void sourcePlaceMapsGaps()
    {
        FakeTasks tasks;
        fill(tasks);
        PinnedFilter filter;
        filter.setSourceModel(&tasks);
        filter.setPinnedOnly(true); // shown rows are source rows 0, 1 and 4
        QCOMPARE(filter.sourcePlace(0), 0);
        QCOMPARE(filter.sourcePlace(1), 1);
        QCOMPARE(filter.sourcePlace(2), 4);
        QCOMPARE(filter.sourcePlace(3), 5);
        QCOMPARE(filter.sourcePlace(99), 5);
        QCOMPARE(filter.sourcePlace(-3), 0);
    }

    /** <summary>With no rows at all, every place is 0.</summary> */
    void sourcePlaceWithNoRows()
    {
        FakeTasks tasks;
        PinnedFilter filter;
        filter.setSourceModel(&tasks);
        filter.setPinnedOnly(true);
        QCOMPARE(filter.count(), 0);
        QCOMPARE(filter.sourcePlace(0), 0);
        QCOMPARE(filter.sourcePlace(4), 0);
    }

    /** <summary>A source without the role names is not understood, so nothing is hidden.</summary> */
    void unknownSourceHidesNothing()
    {
        QStandardItemModel plain;
        plain.appendRow(new QStandardItem(QStringLiteral("one")));
        plain.appendRow(new QStandardItem(QStringLiteral("two")));
        PinnedFilter filter;
        filter.setSourceModel(&plain);
        filter.setPinnedOnly(true);
        QCOMPARE(filter.count(), 2);
    }

    /** <summary>A row whose launcher address or launcher flag changes later, with no pin or unpin, is looked at again.</summary> */
    void followsARowChangingItsAddress()
    {
        FakeTasks tasks;
        fill(tasks);
        PinnedFilter filter;
        filter.setSourceModel(&tasks);
        filter.setPinnedOnly(true);
        QCOMPARE(filter.count(), 3);
        // The window with no address turns out to belong to a pinned application.
        tasks.item(3)->setData(QUrl(QStringLiteral("applications:viewer.desktop")), FakeTasks::LauncherUrlWithoutIcon);
        QCOMPARE(filter.count(), 4);
        QCOMPARE(filter.sourceRow(2), 3);
        // And a pinned running application changes to one that is not pinned.
        tasks.item(1)->setData(QUrl(QStringLiteral("applications:other.desktop")), FakeTasks::LauncherUrlWithoutIcon);
        QCOMPARE(filter.count(), 3);
        // An unpinned window becomes a bare launcher row.
        tasks.item(2)->setData(true, FakeTasks::IsLauncher);
        QCOMPARE(filter.count(), 4);
    }
};

QTEST_APPLESS_MAIN(TstPinnedFilter)
#include "tst_pinnedfilter.moc"
