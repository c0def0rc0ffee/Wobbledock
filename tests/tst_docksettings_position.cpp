/**
 * <summary>Tests for the position key of DockSettings.</summary>
 * <remarks>
 * Written from PLAN.md section 20.5 alone: the default of 50, saving and
 * reading back, one announcement per real change, the setter cleaning its
 * input, a hand edited file, what "Defaults" restores, and each part of one
 * file keeping its own value. Every test works in its own temporary folder
 * and reads what was stored through a fresh DockSettings on the same path.
 * The file watcher is never started, so reload is called by hand. Expected
 * values are plain literals so a changed constant cannot agree with itself.
 * </remarks>
 */
#include <QtTest>

#include "DockSettings.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>

#include <limits>

/** <summary>Tests for the position key of DockSettings.</summary> */
class TstDockSettingsPosition : public QObject
{
    Q_OBJECT

    /**
     * <summary>Writes the settings file the way an editor would, with the group line first.</summary>
     * <param name="path">The settings file.</param>
     * <param name="body">Lines to put under the Dock group, each ending in a newline.</param>
     */
    static void writeFile(const QString &path, const QByteArray &body)
    {
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
        f.write("[Dock]\n" + body);
        f.close();
    }

private Q_SLOTS:
    /** <summary>A fresh file gives a position of 50, the middle.</summary> */
    void defaultIsFifty()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        QCOMPARE(s.position(), 50.0);
    }

    /** <summary>A file that has other keys but no position reads as 50.</summary> */
    void missingKeyIsFifty()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        writeFile(path, "baseSize=48\n");
        DockSettings s(path);
        QCOMPARE(s.position(), 50.0);
    }

    /** <summary>A value that is set is saved and read back by a fresh object.</summary> */
    void savedAndReadBack()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        {
            DockSettings s(path);
            s.setPosition(23);
        }
        DockSettings again(path);
        QCOMPARE(again.position(), 23.0);
    }

    /** <summary>The changed signal fires once per real change and not at all for the same value.</summary> */
    void signalOncePerChange()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        QSignalSpy spy(&s, &DockSettings::positionChanged);
        s.setPosition(50);
        QCOMPARE(spy.count(), 0);
        s.setPosition(10);
        QCOMPARE(spy.count(), 1);
        s.setPosition(10);
        QCOMPARE(spy.count(), 1);
        s.setPosition(90);
        QCOMPARE(spy.count(), 2);
    }

    /** <summary>A value that cleans to the one already held is not a change and announces nothing.</summary> */
    void signalNoneWhenCleanedValueIsSame()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        s.setPosition(100);
        QSignalSpy spy(&s, &DockSettings::positionChanged);
        s.setPosition(250);
        s.setPosition(99.6);
        QCOMPARE(spy.count(), 0);
        QCOMPARE(s.position(), 100.0);
    }

    /** <summary>The setter pulls a value outside 0 to 100 to the nearer end.</summary> */
    void setterPullsIn()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        s.setPosition(-20);
        QCOMPARE(s.position(), 0.0);
        s.setPosition(250);
        QCOMPARE(s.position(), 100.0);
        s.setPosition(0);
        QCOMPARE(s.position(), 0.0);
        s.setPosition(100);
        QCOMPARE(s.position(), 100.0);
    }

    /** <summary>The setter rounds a fraction to the nearest whole number.</summary> */
    void setterRoundsFractions()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        s.setPosition(33.4);
        QCOMPARE(s.position(), 33.0);
        s.setPosition(33.6);
        QCOMPARE(s.position(), 34.0);
    }

    /** <summary>A value that is not finite becomes 50.</summary> */
    void setterNotFiniteIsFifty()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        s.setPosition(10);
        s.setPosition(std::numeric_limits<qreal>::quiet_NaN());
        QCOMPARE(s.position(), 50.0);
        s.setPosition(10);
        s.setPosition(std::numeric_limits<qreal>::infinity());
        QCOMPARE(s.position(), 50.0);
        s.setPosition(10);
        s.setPosition(-std::numeric_limits<qreal>::infinity());
        QCOMPARE(s.position(), 50.0);
    }

    /** <summary>A hand edited file: out of range is pulled in, a fraction is rounded, and nonsense is 50, on first read and after reload.</summary> */
    void handEditedFile()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        writeFile(path, "position=400\n");
        DockSettings s(path);
        QCOMPARE(s.position(), 100.0);

        writeFile(path, "position=-5\n");
        s.reload();
        QCOMPARE(s.position(), 0.0);

        writeFile(path, "position=12.4\n");
        s.reload();
        QCOMPARE(s.position(), 12.0);

        // Written a character longer than the line before it on purpose: the
        // settings library takes a file of the same size, changed within the
        // same millisecond, for one it has already read.
        writeFile(path, "position=12.60\n");
        s.reload();
        QCOMPARE(s.position(), 13.0);

        writeFile(path, "position=left\n");
        s.reload();
        QCOMPARE(s.position(), 50.0);
    }

    /** <summary>A reload that finds a different value announces it once.</summary> */
    void reloadAnnounces()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        writeFile(path, "position=20\n");
        DockSettings s(path);
        QSignalSpy spy(&s, &DockSettings::positionChanged);
        writeFile(path, "position=70\n");
        s.reload();
        QCOMPARE(spy.count(), 1);
        QCOMPARE(s.position(), 70.0);
    }

    /** <summary>"Defaults" puts 50 back in the object and in the file.</summary> */
    void resetPutsFiftyBack()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        DockSettings s(path);
        s.setPosition(5);
        s.resetSizesAndPlacement();
        QCOMPARE(s.position(), 50.0);
        DockSettings again(path);
        QCOMPARE(again.position(), 50.0);
    }

    /** <summary>Each dock keeps its own position: setting one part of the file leaves another part's alone.</summary> */
    void positionIsPerDock()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        {
            DockSettings first(path, QStringLiteral("Dock"), true, nullptr);
            DockSettings second(path, QStringLiteral("Dock2"), true, nullptr);
            first.setPosition(15);
            second.setPosition(85);
        }
        DockSettings first(path, QStringLiteral("Dock"), true, nullptr);
        DockSettings second(path, QStringLiteral("Dock2"), true, nullptr);
        QCOMPARE(first.position(), 15.0);
        QCOMPARE(second.position(), 85.0);
    }

    /** <summary>A reload that finds the same position announces nothing, even though something else in the file changed.</summary> */
    void reloadSameValueIsSilent()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        writeFile(path, "position=20\n");
        DockSettings s(path);
        QSignalSpy spy(&s, &DockSettings::positionChanged);
        writeFile(path, "position=20\nbaseSize=50\n");
        s.reload();
        QCOMPARE(spy.count(), 0);
        QCOMPARE(s.position(), 20.0);
    }
};

QTEST_APPLESS_MAIN(TstDockSettingsPosition)
#include "tst_docksettings_position.moc"
