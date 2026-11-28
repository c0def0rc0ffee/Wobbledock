/**
 * <summary>Tests for DockStore, the owner of the settings file when there can be several docks.</summary>
 * <remarks>
 * Written from PLAN.md sections 19.8 and 19.9. Every test works on a file of
 * its own in a temporary folder; nothing of the machine it runs on is read
 * or written. Files are written byte by byte, as a person with an editor or
 * an older version of the program would leave them. The file watcher is
 * never started, so reload is called by hand.
 * </remarks>
 */
#include <QtTest>

#include "DockStore.h"

#include <QFile>
#include <QPointer>
#include <QRegularExpression>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>

#include <unistd.h>

/** <summary>Tests for DockStore.</summary> */
class TstDockStore : public QObject
{
    Q_OBJECT

    /**
     * <summary>Writes a file's whole text.</summary>
     * <param name="path">The file.</param>
     * <param name="text">Its text.</param>
     */
    static void write(const QString &path, const QByteArray &text)
    {
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
        f.write(text);
        f.close();
    }

    /**
     * <summary>Reads a file's whole text.</summary>
     * <param name="path">The file.</param>
     * <returns>Its bytes, or the word unreadable.</returns>
     */
    static QByteArray read(const QString &path)
    {
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly))
            return QByteArray("unreadable");
        return f.readAll();
    }

    /**
     * <summary>The names of the parts a settings file holds.</summary>
     * <param name="path">The file.</param>
     * <returns>The part names, sorted.</returns>
     */
    static QStringList parts(const QString &path)
    {
        QStringList groups = QSettings(path, QSettings::IniFormat).childGroups();
        groups.sort();
        return groups;
    }

    /** <summary>A settings file as version 2.3.0 leaves it: one dock, not the defaults, and a part that is nobody's.</summary> */
    static QByteArray oldFile()
    {
        return "[Dock]\nbaseSize=40\nedge=top\nlaunchers=applications:editor.desktop, applications:viewer.desktop\n"
               "mode=front\nshowRunning=false\nstartWithSession=false\n\n[SomethingElse]\nkept=yes\n";
    }

private Q_SLOTS:
    /** <summary>With no file there is one dock, the first, with the defaults; the file is made, without a list of docks and without a copy aside.</summary> */
    void freshStartIsOneDock()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        DockStore store(path);
        QCOMPARE(store.inUse(), QStringList{QStringLiteral("Dock")});
        QCOMPARE(store.docks().size(), 1);
        QCOMPARE(store.docks().at(0)->part(), QStringLiteral("Dock"));
        QCOMPARE(store.docks().at(0)->number(), 1);
        QCOMPARE(store.docks().at(0)->baseSize(), 48.0);
        QVERIFY(!store.docks().at(0)->launchers().isEmpty());
        QCOMPARE(store.docks().at(0)->running(), QStringLiteral("all"));
        QVERIFY(store.writable());
        QCOMPARE(store.startWithSession(), true);
        QCOMPARE(parts(path), QStringList{QStringLiteral("Dock")});
        QVERIFY(!QFile::exists(DockStore::copyAsidePath(path)));
    }

    /** <summary>A file from before several docks is read as it stands, copied aside byte for byte before anything is written, and left without a list of docks.</summary> */
    void oldFileIsReadAndCopiedAside()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        write(path, oldFile());
        DockStore store(path);
        QCOMPARE(DockStore::copyAsidePath(path), path + QStringLiteral(".before-3.0.0"));
        QCOMPARE(read(DockStore::copyAsidePath(path)), oldFile());
        QCOMPARE(store.inUse(), QStringList{QStringLiteral("Dock")});
        const DockSettings *dock = store.docks().at(0);
        QCOMPARE(dock->baseSize(), 40.0);
        QCOMPARE(dock->edge(), QStringLiteral("top"));
        QCOMPARE(dock->mode(), QStringLiteral("front"));
        QCOMPARE(dock->running(), QStringLiteral("none"));
        QCOMPARE(dock->launchers(), (QStringList{QStringLiteral("applications:editor.desktop"), QStringLiteral("applications:viewer.desktop")}));
        QCOMPARE(store.startWithSession(), false);
        // Nothing new: the same two parts, no list, and the other part untouched.
        QCOMPARE(parts(path), (QStringList{QStringLiteral("Dock"), QStringLiteral("SomethingElse")}));
        QSettings after(path, QSettings::IniFormat);
        QCOMPARE(after.value(QStringLiteral("SomethingElse/kept")).toString(), QStringLiteral("yes"));
        QCOMPARE(after.value(QStringLiteral("Dock/startWithSession")).toBool(), false);
    }

    /** <summary>The copy aside is made once and never over an earlier one.</summary> */
    void copyAsideIsNeverOverwritten()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        write(path, oldFile());
        {
            DockStore first(path);
            first.docks().at(0)->setBaseSize(100);
        }
        const QByteArray changed = read(path);
        QVERIFY(changed != oldFile());
        {
            DockStore second(path);
        }
        QCOMPARE(read(DockStore::copyAsidePath(path)), oldFile());
    }

    /** <summary>When the copy aside cannot be made, nothing is written to the file by that run, whatever is asked of the store or its dock.</summary> */
    void noCopyMeansNoWriting()
    {
        if (::geteuid() == 0)
            QSKIP("An administrator can write to a folder marked read only, so the copy cannot be made to fail.");
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString folder = tmp.filePath(QStringLiteral("locked"));
        QVERIFY(QDir().mkpath(folder));
        const QString path = folder + QStringLiteral("/rc");
        write(path, oldFile());
        QVERIFY(QFile::setPermissions(folder, QFileDevice::ReadOwner | QFileDevice::ExeOwner));
        QTest::ignoreMessage(QtWarningMsg, "wobbledock: the settings file could not be copied aside, so it is not written this time");
        {
            DockStore store(path);
            QVERIFY(!store.writable());
            QCOMPARE(store.docks().size(), 1);
            QCOMPARE(store.docks().at(0)->baseSize(), 40.0);
            store.docks().at(0)->setBaseSize(100);
            store.docks().at(0)->setLaunchers({});
            store.setStartWithSession(true);
            QVERIFY(store.addDock() == nullptr);
            QVERIFY(!store.removeDock(store.docks().at(0)));
        }
        QVERIFY(QFile::setPermissions(folder, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner));
        QCOMPARE(read(path), oldFile());
        QVERIFY(!QFile::exists(DockStore::copyAsidePath(path)));
    }

    /** <summary>Adding a dock makes "Dock2": the defaults, nothing pinned, its own screen's running applications, on the edge the first dock is not on; the list is then written.</summary> */
    void addingADock()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        DockStore store(path);
        QSignalSpy changed(&store, &DockStore::docksChanged);
        auto *added = qobject_cast<DockSettings *>(store.addDock());
        QVERIFY(added);
        QCOMPARE(changed.count(), 1);
        QCOMPARE(store.inUse(), (QStringList{QStringLiteral("Dock"), QStringLiteral("Dock2")}));
        QCOMPARE(added->part(), QStringLiteral("Dock2"));
        QCOMPARE(added->number(), 2);
        QVERIFY(added->launchers().isEmpty());
        QCOMPARE(added->running(), QStringLiteral("screen"));
        QCOMPARE(added->baseSize(), 48.0);
        // The first dock is on the bottom edge by default, so the new one goes on top.
        QCOMPARE(store.docks().at(0)->edge(), QStringLiteral("bottom"));
        QCOMPARE(added->edge(), QStringLiteral("top"));
        QCOMPARE(parts(path), (QStringList{QStringLiteral("Dock"), QStringLiteral("Dock2"), QStringLiteral("Docks")}));
        QCOMPARE(QSettings(path, QSettings::IniFormat).value(QStringLiteral("Docks/inUse")).toStringList(),
                 (QStringList{QStringLiteral("Dock"), QStringLiteral("Dock2")}));
        // A third goes on the top edge as well: the bottom edge is still the first dock's.
        auto *third = qobject_cast<DockSettings *>(store.addDock());
        QVERIFY(third);
        QCOMPARE(third->part(), QStringLiteral("Dock3"));
        QCOMPARE(third->edge(), QStringLiteral("top"));
    }

    /** <summary>With the first dock moved to the top edge, a new dock stays on the bottom edge.</summary> */
    void newDockTakesTheFreeEdge()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockStore store(tmp.filePath(QStringLiteral("rc")));
        store.docks().at(0)->setEdge(QStringLiteral("top"));
        auto *added = qobject_cast<DockSettings *>(store.addDock());
        QVERIFY(added);
        QCOMPARE(added->edge(), QStringLiteral("bottom"));
    }

    /** <summary>Each dock's values are its own: changing one changes nothing in the other, in the objects or in the file.</summary> */
    void docksAreIndependent()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        {
            DockStore store(path);
            auto *second = qobject_cast<DockSettings *>(store.addDock());
            QVERIFY(second);
            DockSettings *first = store.docks().at(0);
            const QStringList firstPins = first->launchers();
            second->setBaseSize(72);
            second->setLaunchers({QStringLiteral("applications:paint.desktop")});
            second->setMode(QStringLiteral("autohide"));
            second->setShowStartButton(false);
            QCOMPARE(first->baseSize(), 48.0);
            QCOMPARE(first->launchers(), firstPins);
            QCOMPARE(first->mode(), QStringLiteral("reserve"));
            QCOMPARE(first->showStartButton(), true);
            first->setBaseSize(32);
            QCOMPARE(second->baseSize(), 72.0);
        }
        DockStore again(path);
        QCOMPARE(again.docks().size(), 2);
        QCOMPARE(again.docks().at(0)->baseSize(), 32.0);
        QCOMPARE(again.docks().at(1)->baseSize(), 72.0);
        QCOMPARE(again.docks().at(1)->launchers(), QStringList{QStringLiteral("applications:paint.desktop")});
        QCOMPARE(again.docks().at(1)->mode(), QStringLiteral("autohide"));
        QCOMPARE(again.docks().at(1)->showStartButton(), false);
    }

    /** <summary>Removing a dock takes it out of use and leaves its part in the file; adding a dock then brings it back as it was. The only dock cannot be removed.</summary> */
    void removingKeepsThePartAndAddingBringsItBack()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        DockStore store(path);
        QVERIFY(!store.mayRemove(store.docks().at(0)));
        QVERIFY(!store.removeDock(store.docks().at(0)));
        auto *second = qobject_cast<DockSettings *>(store.addDock());
        QVERIFY(second);
        second->setBaseSize(80);
        second->setLaunchers({QStringLiteral("applications:paint.desktop")});
        QVERIFY(store.mayRemove(second));
        QSignalSpy changed(&store, &DockStore::docksChanged);
        QVERIFY(store.removeDock(second));
        QCOMPARE(changed.count(), 1);
        QCOMPARE(store.inUse(), QStringList{QStringLiteral("Dock")});
        QVERIFY(parts(path).contains(QStringLiteral("Dock2")));
        QCOMPARE(QSettings(path, QSettings::IniFormat).value(QStringLiteral("Docks/inUse")).toStringList(), QStringList{QStringLiteral("Dock")});
        auto *back = qobject_cast<DockSettings *>(store.addDock());
        QVERIFY(back);
        QCOMPARE(back->part(), QStringLiteral("Dock2"));
        QCOMPARE(back->baseSize(), 80.0);
        QCOMPARE(back->launchers(), QStringList{QStringLiteral("applications:paint.desktop")});
        // An object that is not this store's, or nothing at all, is refused.
        QObject stranger;
        QVERIFY(!store.mayRemove(&stranger));
        QVERIFY(!store.removeDock(nullptr));
    }

    /** <summary>The first dock can be removed when there is another; its part stays, an older version can still read it, and adding brings it back first.</summary> */
    void theFirstDockCanBeRemovedAndComesBackFirst()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        write(path, oldFile());
        DockStore store(path);
        QVERIFY(store.addDock());
        QVERIFY(store.removeDock(store.docks().at(0)));
        QCOMPARE(store.inUse(), QStringList{QStringLiteral("Dock2")});
        // What a version from before several docks would see: its own part, as it left it.
        DockSettings old(path);
        QCOMPARE(old.baseSize(), 40.0);
        QCOMPARE(old.edge(), QStringLiteral("top"));
        auto *back = qobject_cast<DockSettings *>(store.addDock());
        QVERIFY(back);
        QCOMPARE(back->part(), QStringLiteral("Dock"));
        QCOMPARE(back->baseSize(), 40.0);
        QCOMPARE(store.inUse(), (QStringList{QStringLiteral("Dock2"), QStringLiteral("Dock")}));
    }

    /** <summary>A list written by hand: a part that is not there gets the defaults, names that are no dock's are dropped, repeats are dropped, and the order is the list's.</summary> */
    void handWrittenList()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        write(path, "[Dock]\nbaseSize=40\n\n[Dock3]\nbaseSize=64\n\n[Docks]\ninUse=Dock3, Nonsense, Dock9, Dock3, Dock\n");
        DockStore store(path);
        QCOMPARE(store.inUse(), (QStringList{QStringLiteral("Dock3"), QStringLiteral("Dock9"), QStringLiteral("Dock")}));
        QCOMPARE(store.docks().at(0)->baseSize(), 64.0);
        QCOMPARE(store.docks().at(1)->baseSize(), 48.0);
        QVERIFY(store.docks().at(1)->launchers().isEmpty());
        QCOMPARE(store.docks().at(2)->baseSize(), 40.0);
        // It already lists its docks, so it is not a file from before and is not copied aside.
        QVERIFY(!QFile::exists(DockStore::copyAsidePath(path)));
    }

    /** <summary>A list that names no dock at all still gives one dock, the first.</summary> */
    void emptyListStillGivesOneDock()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        write(path, "[Dock]\nbaseSize=40\n\n[Docks]\ninUse=Nonsense\n");
        DockStore store(path);
        QCOMPARE(store.inUse(), QStringList{QStringLiteral("Dock")});
        QCOMPARE(store.docks().at(0)->baseSize(), 40.0);
    }

    /** <summary>"Start with the session" is the store's: it is kept where it always was, written by the store, and carried out on the autostart entry; a dock's own settings leave both alone.</summary> */
    void startWithSessionBelongsToTheStore()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        const QString entry = tmp.filePath(QStringLiteral("autostart/wobbledock.desktop"));
        DockStore store(path, entry, QStringLiteral("/opt/example/wobbledock"));
        QCOMPARE(store.startWithSession(), true);
        QVERIFY(read(entry).contains("Hidden=false"));
        QVERIFY(read(entry).contains("Exec=/opt/example/wobbledock"));
        QSignalSpy changed(&store, &DockStore::startWithSessionChanged);
        store.setStartWithSession(false);
        store.setStartWithSession(false);
        QCOMPARE(changed.count(), 1);
        QVERIFY(read(entry).contains("Hidden=true"));
        QCOMPARE(QSettings(path, QSettings::IniFormat).value(QStringLiteral("Dock/startWithSession")).toBool(), false);
        // Changing a dock, and adding one, does not put it back.
        store.docks().at(0)->setBaseSize(60);
        QVERIFY(store.addDock());
        QVERIFY(read(entry).contains("Hidden=true"));
        QCOMPARE(QSettings(path, QSettings::IniFormat).value(QStringLiteral("Dock/startWithSession")).toBool(), false);
        QVERIFY(!QSettings(path, QSettings::IniFormat).contains(QStringLiteral("Dock2/startWithSession")));
        DockStore again(path, entry, QStringLiteral("/opt/example/wobbledock"));
        QCOMPARE(again.startWithSession(), false);
    }

    /** <summary>Reading the file again follows a list edited by hand: a dock newly listed appears, one no longer listed goes, the order follows, and values changed in a part are taken up.</summary> */
    void reloadFollowsTheFile()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        write(path, "[Dock]\nbaseSize=40\n\n[Dock2]\nbaseSize=64\n\n[Docks]\ninUse=Dock, Dock2\n");
        DockStore store(path);
        QCOMPARE(store.docks().size(), 2);
        QSignalSpy changed(&store, &DockStore::docksChanged);
        // The program's own state read back changes nothing.
        store.reload();
        QCOMPARE(changed.count(), 0);

        write(path, "[Dock]\nbaseSize=44\nstartWithSession=false\n\n[Dock2]\nbaseSize=64\n\n[Dock3]\nbaseSize=96\n\n[Docks]\ninUse=Dock3, Dock\n");
        store.reload();
        QCOMPARE(changed.count(), 1);
        QCOMPARE(store.inUse(), (QStringList{QStringLiteral("Dock3"), QStringLiteral("Dock")}));
        QCOMPARE(store.docks().at(0)->baseSize(), 96.0);
        QCOMPARE(store.docks().at(1)->baseSize(), 44.0);
        QCOMPARE(store.startWithSession(), false);
        QVERIFY(parts(path).contains(QStringLiteral("Dock2")));
    }

    /** <summary>The three choices for running applications are kept in the file in a form an older version reads, and come back as set.</summary> */
    void runningChoiceRoundTrip()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        {
            DockStore store(path);
            DockSettings *first = store.docks().at(0);
            QSignalSpy running(first, &DockSettings::runningChanged);
            QSignalSpy shown(first, &DockSettings::showRunningChanged);
            first->setRunning(QStringLiteral("screen"));
            QCOMPARE(first->running(), QStringLiteral("screen"));
            QCOMPARE(first->showRunning(), true);
            QCOMPARE(running.count(), 1);
            QCOMPARE(shown.count(), 0);
            QCOMPARE(QSettings(path, QSettings::IniFormat).value(QStringLiteral("Dock/showRunning")).toString(), QStringLiteral("screen"));
            first->setRunning(QStringLiteral("none"));
            QCOMPARE(first->showRunning(), false);
            QCOMPARE(shown.count(), 1);
            QCOMPARE(QSettings(path, QSettings::IniFormat).value(QStringLiteral("Dock/showRunning")).toString(), QStringLiteral("false"));
            first->setRunning(QStringLiteral("nonsense"));
            QCOMPARE(first->running(), QStringLiteral("none"));
            first->setRunning(QStringLiteral("all"));
            QCOMPARE(QSettings(path, QSettings::IniFormat).value(QStringLiteral("Dock/showRunning")).toString(), QStringLiteral("true"));
            // The older on and off switch still works, and goes back to the dock's own starting choice.
            first->setShowRunning(false);
            QCOMPARE(first->running(), QStringLiteral("none"));
            first->setShowRunning(true);
            QCOMPARE(first->running(), QStringLiteral("all"));
            auto *second = qobject_cast<DockSettings *>(store.addDock());
            QVERIFY(second);
            second->setShowRunning(false);
            second->setShowRunning(true);
            QCOMPARE(second->running(), QStringLiteral("screen"));
            second->setRunning(QStringLiteral("all"));
            second->resetSizesAndPlacement();
            QCOMPARE(second->running(), QStringLiteral("screen"));
        }
        DockStore again(path);
        QCOMPARE(again.docks().at(0)->running(), QStringLiteral("all"));
        QCOMPARE(again.docks().at(1)->running(), QStringLiteral("screen"));
    }

    /** <summary>The objects handed to QML are the same docks, in the same order.</summary> */
    void objectsForQmlMatch()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockStore store(tmp.filePath(QStringLiteral("rc")));
        QVERIFY(store.addDock());
        const QList<QObject *> objects = store.dockObjects();
        QCOMPARE(objects.size(), 2);
        QCOMPARE(objects.at(0), static_cast<QObject *>(store.docks().at(0)));
        QCOMPARE(objects.at(1), static_cast<QObject *>(store.docks().at(1)));
    }

    /** <summary>Every dock's settings object shows the store's one "start with the session", and a change made through any of them is carried out once, by the store, for all.</summary> */
    void startWithSessionThroughAnyDock()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        const QString entry = tmp.filePath(QStringLiteral("autostart/wobbledock.desktop"));
        write(path, "[Dock]\nstartWithSession=false\n\n[Docks]\ninUse=Dock, Dock2\n");
        DockStore store(path, entry, QStringLiteral("/opt/example/wobbledock"));
        DockSettings *first = store.docks().at(0);
        DockSettings *second = store.docks().at(1);
        QCOMPARE(first->startWithSession(), false);
        QCOMPARE(second->startWithSession(), false);
        // Off and never written: there is no entry to switch off.
        QVERIFY(!QFile::exists(entry));
        QSignalSpy changed(&store, &DockStore::startWithSessionChanged);
        second->setStartWithSession(true);
        QCOMPARE(changed.count(), 1);
        QCOMPARE(store.startWithSession(), true);
        QCOMPARE(first->startWithSession(), true);
        QVERIFY(read(entry).contains("Hidden=false"));
        QCOMPARE(QSettings(path, QSettings::IniFormat).value(QStringLiteral("Dock/startWithSession")).toBool(), true);
        QVERIFY(!QSettings(path, QSettings::IniFormat).contains(QStringLiteral("Dock2/startWithSession")));
        store.setStartWithSession(false);
        QCOMPARE(first->startWithSession(), false);
        QCOMPARE(second->startWithSession(), false);
        QVERIFY(read(entry).contains("Hidden=true"));
        // A dock added later shows the same value.
        auto *third = qobject_cast<DockSettings *>(store.addDock());
        QVERIFY(third);
        QCOMPARE(third->startWithSession(), false);
    }

    // The tests from here on were added after the store was attacked: each
    // names a fault that was found by trying it on scratch files.

    /** <summary>A dock taken out of use, by removing it or by a hand edit of the list, keeps its settings object alive, and the same object comes back if the dock is added again.</summary> */
    void objectsOutliveTheirDock()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        write(path, "[Dock]\nbaseSize=40\n\n[Dock2]\nbaseSize=64\n\n[Docks]\ninUse=Dock, Dock2\n");
        DockStore store(path);
        QPointer<DockSettings> first = store.docks().at(0);
        QPointer<DockSettings> second = store.docks().at(1);
        // The first dock is dropped from the list by hand.
        write(path, "[Dock]\nbaseSize=40\n\n[Dock2]\nbaseSize=64\n\n[Docks]\ninUse=Dock2\n");
        store.reload();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QCOMPARE(store.inUse(), QStringList{QStringLiteral("Dock2")});
        QVERIFY(!first.isNull());
        QCOMPARE(first->baseSize(), 40.0);
        // Added again, it is the very same object.
        QCOMPARE(store.addDock(), static_cast<QObject *>(first.data()));
        QVERIFY(store.removeDock(second));
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QVERIFY(!second.isNull());
    }

    /** <summary>If the file is deleted while the program runs, it is put back whole: every dock in use, the list, and "start with the session".</summary> */
    void aDeletedFileIsPutBackWhole()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        {
            DockStore store(path);
            auto *second = qobject_cast<DockSettings *>(store.addDock());
            QVERIFY(second);
            second->setBaseSize(72);
            second->setLaunchers({QStringLiteral("applications:paint.desktop")});
            store.setStartWithSession(false);
            QVERIFY(QFile::remove(path));
            store.reload();
            QVERIFY(QFile::exists(path));
            // A change to one dock afterwards leaves the other in the file.
            store.docks().at(0)->setEdge(QStringLiteral("top"));
        }
        DockStore again(path);
        QCOMPARE(again.inUse(), (QStringList{QStringLiteral("Dock"), QStringLiteral("Dock2")}));
        QCOMPARE(again.docks().at(0)->edge(), QStringLiteral("top"));
        QCOMPARE(again.docks().at(1)->baseSize(), 72.0);
        QCOMPARE(again.docks().at(1)->launchers(), QStringList{QStringLiteral("applications:paint.desktop")});
        QCOMPARE(again.startWithSession(), false);
    }

    /** <summary>Something at the copy's name that is not a file is not a copy: the copy is then tried, fails, and nothing is written.</summary> */
    void aFolderAtTheCopyNameIsNotACopy()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        write(path, oldFile());
        QVERIFY(QDir().mkpath(DockStore::copyAsidePath(path)));
        QTest::ignoreMessage(QtWarningMsg, "wobbledock: the settings file could not be copied aside, so it is not written this time");
        {
            DockStore store(path);
            QVERIFY(!store.writable());
            store.docks().at(0)->setBaseSize(100);
            QVERIFY(store.addDock() == nullptr);
        }
        QCOMPARE(read(path), oldFile());
    }

    /** <summary>A dock that could not be saved is not added: with the file read only, adding fails, says so, and leaves one dock.</summary> */
    void addingFailsWhenTheListCannotBeSaved()
    {
        if (::geteuid() == 0)
            QSKIP("An administrator can write to a file marked read only.");
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString folder = tmp.filePath(QStringLiteral("locked"));
        QVERIFY(QDir().mkpath(folder));
        const QString path = folder + QStringLiteral("/rc");
        // It already lists its docks, so no copy aside is called for.
        write(path, "[Dock]\nbaseSize=40\n\n[Dock2]\nbaseSize=64\n\n[Docks]\ninUse=Dock, Dock2\n");
        const QByteArray before = read(path);
        QVERIFY(QFile::setPermissions(path, QFileDevice::ReadOwner));
        QVERIFY(QFile::setPermissions(folder, QFileDevice::ReadOwner | QFileDevice::ExeOwner));
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("wobbledock: the settings could not be saved.*")));
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("wobbledock: the settings could not be saved.*")));
        {
            DockStore store(path);
            QCOMPARE(store.docks().size(), 2);
            QSignalSpy changed(&store, &DockStore::docksChanged);
            QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("wobbledock: the settings could not be saved.*")));
            QTest::ignoreMessage(QtWarningMsg, "wobbledock: the list of docks could not be saved");
            QVERIFY(store.addDock() == nullptr);
            QCOMPARE(store.docks().size(), 2);
            QTest::ignoreMessage(QtWarningMsg, "wobbledock: the list of docks could not be saved");
            QVERIFY(!store.removeDock(store.docks().at(1)));
            QCOMPARE(store.inUse(), (QStringList{QStringLiteral("Dock"), QStringLiteral("Dock2")}));
            QCOMPARE(changed.count(), 0);
        }
        QVERIFY(QFile::setPermissions(folder, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner));
        QVERIFY(QFile::setPermissions(path, QFileDevice::ReadOwner | QFileDevice::WriteOwner));
        QCOMPARE(read(path), before);
    }

    /** <summary>With the file not to be written, the autostart entry is left alone too, and no dock may be removed.</summary> */
    void notWritableLeavesTheAutostartEntryAlone()
    {
        if (::geteuid() == 0)
            QSKIP("An administrator can write to a folder marked read only, so the copy cannot be made to fail.");
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString folder = tmp.filePath(QStringLiteral("locked"));
        const QString entry = tmp.filePath(QStringLiteral("autostart/wobbledock.desktop"));
        QVERIFY(QDir().mkpath(folder));
        const QString path = folder + QStringLiteral("/rc");
        write(path, "[Dock]\nstartWithSession=true\n\n[Dock2]\nbaseSize=64\n");
        QVERIFY(QFile::setPermissions(folder, QFileDevice::ReadOwner | QFileDevice::ExeOwner));
        QTest::ignoreMessage(QtWarningMsg, "wobbledock: the settings file could not be copied aside, so it is not written this time");
        {
            DockStore store(path, entry, QStringLiteral("/opt/example/wobbledock"));
            QVERIFY(!store.writable());
            store.setStartWithSession(false);
            store.docks().at(0)->setStartWithSession(true);
            QVERIFY(!store.mayRemove(store.docks().at(0)));
        }
        QVERIFY(QFile::setPermissions(folder, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner));
        QVERIFY(!QFile::exists(entry));
    }

    /** <summary>What the store does to an old file is, byte for byte, what the version before several docks did to it at every start.</summary> */
    void oldFileIsRewrittenExactlyAsBefore()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QByteArray messy = "# a note\r\n[Dock]\r\nbaseSize=999\r\nedge=top\r\nlaunchers=\r\nunknownKey=kept\r\nstartWithSession=false\r\n\r\n"
                                 "[SomethingElse]\r\nx=1\r\n";
        const QString oldWay = tmp.filePath(QStringLiteral("old"));
        const QString newWay = tmp.filePath(QStringLiteral("new"));
        write(oldWay, messy);
        write(newWay, messy);
        {
            DockSettings before(oldWay);
        }
        {
            DockStore store(newWay);
            QVERIFY(store.docks().at(0)->launchers().isEmpty());
            QCOMPARE(store.docks().at(0)->baseSize(), 128.0);
        }
        QCOMPARE(read(newWay), read(oldWay));
        QCOMPARE(read(DockStore::copyAsidePath(newWay)), messy);
    }

    /** <summary>The three choices read from a file by their own names, as well as by the older yes and no.</summary> */
    void runningChoiceByNameInTheFile()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        write(path, "[Dock]\nshowRunning=none\n\n[Dock2]\nshowRunning=all\n\n[Dock3]\nshowRunning=Screen\n\n[Docks]\ninUse=Dock, Dock2, Dock3\n");
        DockStore store(path);
        QCOMPARE(store.docks().at(0)->running(), QStringLiteral("none"));
        QCOMPARE(store.docks().at(1)->running(), QStringLiteral("all"));
        QCOMPARE(store.docks().at(2)->running(), QStringLiteral("screen"));
    }

    /** <summary>One dock is told what it always was: its own depth when it keeps its own space, nothing otherwise (PLAN.md section 19.10).</summary> */
    void zoneOfASingleDock()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockStore store(tmp.filePath(QStringLiteral("rc")));
        DockSettings *dock = store.docks().at(0);
        QCOMPARE(dock->mode(), QStringLiteral("reserve"));
        QSignalSpy zones(&store, &DockStore::zonesChanged);
        store.setPlacement(dock, QStringLiteral("SCREEN-A"), 70);
        QCOMPARE(store.zoneFor(dock), 70);
        QCOMPARE(zones.count(), 1);
        // The same again announces nothing.
        store.setPlacement(dock, QStringLiteral("SCREEN-A"), 70);
        QCOMPARE(zones.count(), 1);
        dock->setMode(QStringLiteral("front"));
        QCOMPARE(store.zoneFor(dock), 0);
        dock->setMode(QStringLiteral("autohide"));
        QCOMPARE(store.zoneFor(dock), 0);
        dock->setMode(QStringLiteral("reserve"));
        QCOMPARE(store.zoneFor(dock), 70);
        QObject stranger;
        QCOMPARE(store.zoneFor(&stranger), 0);
        QCOMPARE(store.zoneFor(nullptr), 0);
    }

    /** <summary>Two docks on one edge of one screen: the first that keeps its own space carries the reservation, as deep as the deepest such dock, and the other is told to ignore reservations; apart, each is as it would be alone.</summary> */
    void zonesOfDocksSharingAnEdge()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockStore store(tmp.filePath(QStringLiteral("rc")));
        DockSettings *first = store.docks().at(0);
        auto *second = qobject_cast<DockSettings *>(store.addDock());
        QVERIFY(second);
        // The new dock went to the other edge: each stands alone, and each
        // keeps its own space, as a dock does unless told otherwise.
        store.setPlacement(first, QStringLiteral("SCREEN-A"), 60);
        store.setPlacement(second, QStringLiteral("SCREEN-A"), 90);
        QCOMPARE(store.zoneFor(first), 60);
        QCOMPARE(store.zoneFor(second), 90);
        // Brought onto the same edge, in front: it sits beside the first.
        QSignalSpy zones(&store, &DockStore::zonesChanged);
        second->setMode(QStringLiteral("front"));
        second->setEdge(first->edge());
        QVERIFY(zones.count() >= 1);
        QCOMPARE(store.zoneFor(first), 60);
        QCOMPARE(store.zoneFor(second), -1);
        // Keeping its own space as well, and deeper: the first carries the deeper reservation.
        second->setMode(QStringLiteral("reserve"));
        QCOMPARE(store.zoneFor(first), 90);
        QCOMPARE(store.zoneFor(second), -1);
        // The first stops reserving: the second now carries its own.
        first->setMode(QStringLiteral("autohide"));
        QCOMPARE(store.zoneFor(first), -1);
        QCOMPARE(store.zoneFor(second), 90);
        // On another screen, the same edge is not shared.
        store.setPlacement(second, QStringLiteral("SCREEN-B"), 90);
        QCOMPARE(store.zoneFor(first), 0);
        QCOMPARE(store.zoneFor(second), 90);
    }

    /** <summary>A dock set to "the desktop's first screen" and one set to that screen by name share it once their windows report the real screen.</summary> */
    void zonesGoByTheRealScreen()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockStore store(tmp.filePath(QStringLiteral("rc")));
        DockSettings *first = store.docks().at(0);
        auto *second = qobject_cast<DockSettings *>(store.addDock());
        QVERIFY(second);
        second->setEdge(first->edge());
        second->setMode(QStringLiteral("front"));
        second->setScreen(QStringLiteral("SCREEN-A"));
        // Before any window has reported, the settings' names stand in, and they differ.
        QCOMPARE(store.zoneFor(second), 0);
        store.setPlacement(first, QStringLiteral("SCREEN-A"), 60);
        store.setPlacement(second, QStringLiteral("SCREEN-A"), 60);
        QCOMPARE(store.zoneFor(first), 60);
        QCOMPARE(store.zoneFor(second), -1);
    }

    /** <summary>Removing a dock changes what its neighbour on the edge is told.</summary> */
    void zonesFollowAddingAndRemoving()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockStore store(tmp.filePath(QStringLiteral("rc")));
        DockSettings *first = store.docks().at(0);
        first->setMode(QStringLiteral("front"));
        auto *second = qobject_cast<DockSettings *>(store.addDock());
        QVERIFY(second);
        second->setEdge(first->edge());
        store.setPlacement(first, QStringLiteral("SCREEN-A"), 60);
        store.setPlacement(second, QStringLiteral("SCREEN-A"), 80);
        QCOMPARE(second->mode(), QStringLiteral("reserve"));
        QCOMPARE(store.zoneFor(first), -1);
        QCOMPARE(store.zoneFor(second), 80);
        QVERIFY(store.removeDock(second));
        QCOMPARE(store.zoneFor(first), 0);
        QCOMPARE(store.zoneFor(second), 0);
    }
};

QTEST_GUILESS_MAIN(TstDockStore)
#include "tst_dockstore.moc"
