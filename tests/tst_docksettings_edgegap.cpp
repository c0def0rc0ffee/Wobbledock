/**
 * <summary>Tests for the edgeDistance, showDelay and hideDelay keys of DockSettings.</summary>
 * <remarks>
 * Written from PLAN.md section 26. The three keys follow one rule, so each
 * test runs once per key from a table of its name, default and range: the
 * default, saving and reading back, clamping and rounding by the setter and
 * from a hand edited file, a value that is not a number, one announcement
 * per real change, what "Defaults" restores, and each dock's part of the
 * file keeping its own value. Keys are reached by property name so the
 * table drives every test. Expected values are plain literals so a changed
 * constant cannot agree with itself. The file watcher is never started, so
 * reload is called by hand.
 * </remarks>
 */
#include <QtTest>

#include "DockSettings.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>

#include <limits>

/** <summary>Tests for the three keys added in 3.6.0.</summary> */
class TstDockSettingsEdgeGap : public QObject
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

    /**
     * <summary>Reads a key's value through its property.</summary>
     * <param name="s">The settings object.</param>
     * <param name="key">The key, which is also the property's name.</param>
     * <returns>The value as a number.</returns>
     */
    static double get(const DockSettings &s, const QString &key) { return s.property(key.toLatin1().constData()).toDouble(); }

    /**
     * <summary>Sets a key through its property, which goes through the setter.</summary>
     * <param name="s">The settings object.</param>
     * <param name="key">The key.</param>
     * <param name="value">The value to hand the setter.</param>
     */
    static void set(DockSettings &s, const QString &key, double value) { QVERIFY(s.setProperty(key.toLatin1().constData(), value)); }

    /**
     * <summary>Finds a key's change signal, by the usual name.</summary>
     * <param name="s">The settings object.</param>
     * <param name="key">The key.</param>
     * <returns>The signal, for QSignalSpy.</returns>
     */
    static QMetaMethod changed(const DockSettings &s, const QString &key)
    {
        const QMetaObject *mo = s.metaObject();
        return mo->method(mo->indexOfSignal(QMetaObject::normalizedSignature((key + QStringLiteral("Changed()")).toLatin1().constData())));
    }

    /** <summary>The table every test runs over: key, default, lowest, highest.</summary> */
    static void keys()
    {
        QTest::addColumn<QString>("key");
        QTest::addColumn<double>("def");
        QTest::addColumn<double>("low");
        QTest::addColumn<double>("high");
        QTest::newRow("edgeDistance") << QStringLiteral("edgeDistance") << 6.0 << 0.0 << 200.0;
        QTest::newRow("showDelay") << QStringLiteral("showDelay") << 150.0 << 0.0 << 2000.0;
        QTest::newRow("hideDelay") << QStringLiteral("hideDelay") << 600.0 << 100.0 << 5000.0;
    }

private Q_SLOTS:
    /** <summary>The constants and the read only range properties are what section 26 says.</summary> */
    void constantsArePinned()
    {
        QCOMPARE(DockSettings::defaultEdgeDistance, 6.0);
        QCOMPARE(DockSettings::minimumEdgeDistance, 0.0);
        QCOMPARE(DockSettings::maximumEdgeDistance, 200.0);
        QCOMPARE(DockSettings::defaultShowDelay, 150.0);
        QCOMPARE(DockSettings::minimumShowDelay, 0.0);
        QCOMPARE(DockSettings::maximumShowDelay, 2000.0);
        QCOMPARE(DockSettings::defaultHideDelay, 600.0);
        QCOMPARE(DockSettings::minimumHideDelay, 100.0);
        QCOMPARE(DockSettings::maximumHideDelay, 5000.0);
    }

    void rangeProperties_data() { keys(); }
    /** <summary>QML reads the range from the Minimum and Maximum properties.</summary> */
    void rangeProperties()
    {
        QFETCH(QString, key);
        QFETCH(double, low);
        QFETCH(double, high);
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        QCOMPARE(s.property((key + QStringLiteral("Minimum")).toLatin1().constData()).toDouble(), low);
        QCOMPARE(s.property((key + QStringLiteral("Maximum")).toLatin1().constData()).toDouble(), high);
    }

    void defaults_data() { keys(); }
    /** <summary>A fresh file, and a file without the key, give the default: what the dock did before 3.6.0.</summary> */
    void defaults()
    {
        QFETCH(QString, key);
        QFETCH(double, def);
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        {
            DockSettings s(tmp.filePath(QStringLiteral("fresh")));
            QCOMPARE(get(s, key), def);
        }
        const QString path = tmp.filePath(QStringLiteral("rc"));
        writeFile(path, "baseSize=48\nposition=30\n");
        DockSettings s(path);
        QCOMPARE(get(s, key), def);
    }

    void savedAndReadBack_data() { keys(); }
    /** <summary>A value set is saved at once and read back by a fresh object.</summary> */
    void savedAndReadBack()
    {
        QFETCH(QString, key);
        QFETCH(double, high);
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        {
            DockSettings s(path);
            set(s, key, high - 1);
        }
        DockSettings again(path);
        QCOMPARE(get(again, key), high - 1);
    }

    void setterCleans_data() { keys(); }
    /** <summary>The setter pulls a value outside the range to the nearer end, rounds a fraction, and takes a value that is not finite as the default.</summary> */
    void setterCleans()
    {
        QFETCH(QString, key);
        QFETCH(double, def);
        QFETCH(double, low);
        QFETCH(double, high);
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        set(s, key, low - 50);
        QCOMPARE(get(s, key), low);
        set(s, key, high + 50);
        QCOMPARE(get(s, key), high);
        set(s, key, low + 10.4);
        QCOMPARE(get(s, key), low + 10);
        set(s, key, low + 10.6);
        QCOMPARE(get(s, key), low + 11);
        set(s, key, std::numeric_limits<double>::quiet_NaN());
        QCOMPARE(get(s, key), def);
        set(s, key, low + 10);
        set(s, key, std::numeric_limits<double>::infinity());
        QCOMPARE(get(s, key), def);
    }

    void signalOncePerChange_data() { keys(); }
    /** <summary>The change signal fires once per real change, and not for the value already held or one that cleans to it.</summary> */
    void signalOncePerChange()
    {
        QFETCH(QString, key);
        QFETCH(double, def);
        QFETCH(double, high);
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        QSignalSpy spy(&s, changed(s, key));
        QVERIFY(spy.isValid());
        set(s, key, def);
        QCOMPARE(spy.count(), 0);
        set(s, key, high);
        QCOMPARE(spy.count(), 1);
        set(s, key, high + 1000);
        set(s, key, high - 0.4);
        QCOMPARE(spy.count(), 1);
    }

    void handEditedFile_data() { keys(); }
    /** <summary>A hand edited file is cleaned as the setter cleans, on first read and after reload, and a reload announces a real change once.</summary> */
    void handEditedFile()
    {
        QFETCH(QString, key);
        QFETCH(double, def);
        QFETCH(double, low);
        QFETCH(double, high);
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QByteArray k = key.toLatin1();
        const QString path = tmp.filePath(QStringLiteral("rc"));
        writeFile(path, k + "=99999\n");
        DockSettings s(path);
        QCOMPARE(get(s, key), high);

        QSignalSpy spy(&s, changed(s, key));
        writeFile(path, k + "=-5\n");
        s.reload();
        QCOMPARE(get(s, key), low);
        QCOMPARE(spy.count(), 1);

        // Each line a different length from the one before: the settings
        // library takes a file of the same size, rewritten within the same
        // millisecond, for one it has already read (docs/GOTCHAS.md 63).
        writeFile(path, k + "=120.6\n");
        s.reload();
        QCOMPARE(get(s, key), 121.0);

        writeFile(path, k + "=lots\n");
        s.reload();
        QCOMPARE(get(s, key), def);

        writeFile(path, k + "=lots\nbaseSize=50\n");
        spy.clear();
        s.reload();
        QCOMPARE(spy.count(), 0);
    }

    void resetPutsDefaultBack_data() { keys(); }
    /** <summary>"Defaults" puts the default back in the object and in the file.</summary> */
    void resetPutsDefaultBack()
    {
        QFETCH(QString, key);
        QFETCH(double, def);
        QFETCH(double, high);
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        DockSettings s(path);
        set(s, key, high);
        s.resetSizesAndPlacement();
        QCOMPARE(get(s, key), def);
        DockSettings again(path);
        QCOMPARE(get(again, key), def);
    }

    void perDock_data() { keys(); }
    /** <summary>Each dock keeps its own value: setting one part of the file leaves another part's alone.</summary> */
    void perDock()
    {
        QFETCH(QString, key);
        QFETCH(double, low);
        QFETCH(double, high);
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        {
            DockSettings first(path, QStringLiteral("Dock"), true, nullptr);
            DockSettings second(path, QStringLiteral("Dock2"), true, nullptr);
            set(first, key, low + 1);
            set(second, key, high - 1);
        }
        DockSettings first(path, QStringLiteral("Dock"), true, nullptr);
        DockSettings second(path, QStringLiteral("Dock2"), true, nullptr);
        QCOMPARE(get(first, key), low + 1);
        QCOMPARE(get(second, key), high - 1);
    }
};

QTEST_APPLESS_MAIN(TstDockSettingsEdgeGap)
#include "tst_docksettings_edgegap.moc"
