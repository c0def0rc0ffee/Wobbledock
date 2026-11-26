/**
 * <summary>Tests that the settings file is watched, so an edit made in an editor takes effect while the dock runs.</summary>
 * <remarks>
 * Separate from tst_docksettings.cpp because a file watcher needs a running
 * application object and an event loop, which those tests do without. Two
 * ways of saving are covered, because editors differ: writing into the file
 * in place, and writing a new file and renaming it over the old one, which
 * silently drops a watch unless it is added again.
 * </remarks>
 */
#include <QtTest>

#include "DockSettings.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>

/** <summary>Tests for DockSettings::watchFile.</summary> */
class TstDockSettingsWatch : public QObject
{
    Q_OBJECT

    /**
     * <summary>Replaces the settings file the way many editors do: a new file renamed over the old one.</summary>
     * <param name="path">The settings file.</param>
     * <param name="body">Lines to put under the Dock group.</param>
     */
    static void replaceByRename(const QString &path, const QByteArray &body)
    {
        const QString fresh = path + QStringLiteral(".new");
        QFile f(fresh);
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
        f.write("[Dock]\n" + body);
        f.close();
        QCOMPARE(::rename(QFile::encodeName(fresh).constData(), QFile::encodeName(path).constData()), 0);
    }

private Q_SLOTS:
    /** <summary>Without watchFile, an outside edit changes nothing until reload is called.</summary> */
    void notWatching_editIsNotSeen()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        DockSettings s(path);
        QSignalSpy spy(&s, &DockSettings::baseSizeChanged);
        replaceByRename(path, "baseSize=64\n");
        QVERIFY(!spy.wait(400));
        QCOMPARE(s.baseSize(), 48.0);
    }

    /** <summary>With watchFile, an edit written into the file in place is picked up by itself.</summary> */
    void watching_inPlaceEditIsSeen()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        DockSettings s(path);
        s.watchFile();
        QSignalSpy spy(&s, &DockSettings::baseSizeChanged);
        {
            QFile f(path);
            QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
            f.write("[Dock]\nbaseSize=64\n");
        }
        QVERIFY(spy.wait(3000));
        QCOMPARE(s.baseSize(), 64.0);
    }

    /** <summary>A save by rename is picked up, and so is the next one after it, which proves the watch was added again.</summary> */
    void watching_survivesReplaceByRename()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        DockSettings s(path);
        s.watchFile();
        QSignalSpy spy(&s, &DockSettings::baseSizeChanged);
        replaceByRename(path, "baseSize=64\n");
        QVERIFY(spy.wait(3000));
        QCOMPARE(s.baseSize(), 64.0);
        // Not a sleep to paper over a race: Qt tells a changed file by size
        // and modification time, the two files here are the same size, and
        // without a pause they can carry the same timestamp. See the note
        // in DockSettings::reload.
        QTest::qWait(60);
        replaceByRename(path, "baseSize=80\n");
        QVERIFY(spy.wait(3000));
        QCOMPARE(s.baseSize(), 80.0);
    }

    /**
     * <summary>After a save by rename, a later edit written in place is still picked up.</summary>
     * <remarks>
     * This is the case that needs the file's own watch put back: an in
     * place edit does not change the folder, so the folder watch cannot
     * stand in for it.
     * </remarks>
     */
    void watching_inPlaceEditAfterRenameIsSeen()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        DockSettings s(path);
        s.watchFile();
        QSignalSpy spy(&s, &DockSettings::baseSizeChanged);
        replaceByRename(path, "baseSize=64\n");
        QVERIFY(spy.wait(3000));
        QTest::qWait(60);
        {
            QFile f(path);
            QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
            f.write("[Dock]\nbaseSize=100\n");
        }
        QVERIFY(spy.wait(3000));
        QCOMPARE(s.baseSize(), 100.0);
    }
};

QTEST_GUILESS_MAIN(TstDockSettingsWatch)
#include "tst_docksettings_watch.moc"
