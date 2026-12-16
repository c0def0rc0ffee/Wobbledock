/**
 * <summary>Tests for the 3.3.0 keys of DockSettings: the glow and the hop under the pointer, the clock's style and date, and the show desktop button, the system tray and the notifications bell with their places.</summary>
 * <remarks>
 * Each key is tested through the settings object's own property system by
 * name, so one data table covers all ten: the default on a fresh file,
 * saving and reading back through a fresh object, one announcement per real
 * change and none for no change, the cleaning of a hand edited value, and
 * reload. Then what Defaults does to them: the two effects go back to off,
 * every docklet key is left alone. Every test works in its own temporary
 * folder.
 * </remarks>
 */
#include <QtTest>

#include "DockSettings.h"

#include <QFile>
#include <QMetaProperty>
#include <QSignalSpy>
#include <QTemporaryDir>

/** <summary>Tests for the 3.3.0 keys of DockSettings.</summary> */
class TstDockSettingsDocklets : public QObject
{
    Q_OBJECT

    /**
     * <summary>Writes the settings file with one Dock group.</summary>
     * <param name="path">The settings file.</param>
     * <param name="body">Lines under the group, each ending in a newline.</param>
     */
    static void writeFile(const QString &path, const QByteArray &body)
    {
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
        f.write("[Dock]\n" + body);
    }

    /**
     * <summary>The table every key test runs over.</summary>
     * <remarks>Columns: the key, its default, a different value to set, and a hand written value with the value it must be read as.</remarks>
     */
    static void keyTable()
    {
        QTest::addColumn<QString>("key");
        QTest::addColumn<QVariant>("fallback");
        QTest::addColumn<QVariant>("other");
        QTest::addColumn<QByteArray>("written");
        QTest::addColumn<QVariant>("readAs");
        QTest::newRow("hoverGlow") << "hoverGlow" << QVariant(false) << QVariant(true) << QByteArray("YES") << QVariant(true);
        QTest::newRow("hoverBounce") << "hoverBounce" << QVariant(false) << QVariant(true) << QByteArray(" on ") << QVariant(true);
        QTest::newRow("clockStyle") << "clockStyle" << QVariant(QStringLiteral("analogue")) << QVariant(QStringLiteral("digital"))
                                    << QByteArray("Digital") << QVariant(QStringLiteral("digital"));
        QTest::newRow("clockStyle wide") << "clockStyle" << QVariant(QStringLiteral("analogue")) << QVariant(QStringLiteral("wide"))
                                         << QByteArray(" Wide ") << QVariant(QStringLiteral("wide"));
        QTest::newRow("clockStyle extrawide") << "clockStyle" << QVariant(QStringLiteral("analogue")) << QVariant(QStringLiteral("extrawide"))
                                              << QByteArray("ExtraWide") << QVariant(QStringLiteral("extrawide"));
        QTest::newRow("clockStyle unknown") << "clockStyle" << QVariant(QStringLiteral("analogue")) << QVariant(QStringLiteral("digital"))
                                            << QByteArray("sundial") << QVariant(QStringLiteral("analogue"));
        QTest::newRow("clockDate") << "clockDate" << QVariant(true) << QVariant(false) << QByteArray("0") << QVariant(false);
        QTest::newRow("clockDate junk") << "clockDate" << QVariant(true) << QVariant(false) << QByteArray("maybe") << QVariant(true);
        QTest::newRow("showDesktopButton") << "showDesktopButton" << QVariant(false) << QVariant(true) << QByteArray("true") << QVariant(true);
        QTest::newRow("desktopPlace") << "desktopPlace" << QVariant(QStringLiteral("right")) << QVariant(QStringLiteral("left"))
                                      << QByteArray("LEFT") << QVariant(QStringLiteral("left"));
        QTest::newRow("showTray") << "showTray" << QVariant(false) << QVariant(true) << QByteArray("1") << QVariant(true);
        QTest::newRow("trayStatus") << "trayStatus" << QVariant(true) << QVariant(false) << QByteArray("no") << QVariant(false);
        QTest::newRow("trayPlace") << "trayPlace" << QVariant(QStringLiteral("right")) << QVariant(QStringLiteral("left"))
                                   << QByteArray("middle") << QVariant(QStringLiteral("right"));
        QTest::newRow("showNotifications") << "showNotifications" << QVariant(false) << QVariant(true) << QByteArray("On")
                                           << QVariant(true);
        QTest::newRow("notificationsPlace") << "notificationsPlace" << QVariant(QStringLiteral("right")) << QVariant(QStringLiteral("left"))
                                            << QByteArray("left") << QVariant(QStringLiteral("left"));
    }

    /**
     * <summary>The change signal of a property, for a spy.</summary>
     * <param name="s">The settings object.</param>
     * <param name="key">The property's name.</param>
     * <returns>The signal's method, invalid if there is none.</returns>
     */
    static QMetaMethod notifierOf(const DockSettings &s, const QString &key)
    {
        const QMetaObject *mo = s.metaObject();
        return mo->property(mo->indexOfProperty(key.toLatin1().constData())).notifySignal();
    }

private Q_SLOTS:
    /** <summary>The data for defaultOnAFreshFile.</summary> */
    void defaultOnAFreshFile_data() { keyTable(); }
    /** <summary>A fresh file gives each key its default.</summary> */
    void defaultOnAFreshFile()
    {
        QFETCH(QString, key);
        QFETCH(QVariant, fallback);
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        QCOMPARE(s.property(key.toLatin1().constData()), fallback);
    }

    /** <summary>The data for savedAndReadBack.</summary> */
    void savedAndReadBack_data() { keyTable(); }
    /** <summary>A value set through the property is saved and read back by a fresh object.</summary> */
    void savedAndReadBack()
    {
        QFETCH(QString, key);
        QFETCH(QVariant, other);
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        {
            DockSettings s(path);
            QVERIFY(s.setProperty(key.toLatin1().constData(), other));
        }
        DockSettings again(path);
        QCOMPARE(again.property(key.toLatin1().constData()), other);
    }

    /** <summary>The data for oneSignalPerChange.</summary> */
    void oneSignalPerChange_data() { keyTable(); }
    /** <summary>Setting a new value announces it once; setting the same again announces nothing.</summary> */
    void oneSignalPerChange()
    {
        QFETCH(QString, key);
        QFETCH(QVariant, other);
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        const QMetaMethod signal = notifierOf(s, key);
        QVERIFY(signal.isValid());
        QSignalSpy spy(&s, signal);
        s.setProperty(key.toLatin1().constData(), other);
        s.setProperty(key.toLatin1().constData(), other);
        QCOMPARE(spy.count(), 1);
    }

    /** <summary>The data for handWrittenValueIsCleaned.</summary> */
    void handWrittenValueIsCleaned_data() { keyTable(); }
    /** <summary>A hand written value is read by the file's rules: yes and no words in any case and with spaces, choices in any case, anything else the default.</summary> */
    void handWrittenValueIsCleaned()
    {
        QFETCH(QString, key);
        QFETCH(QByteArray, written);
        QFETCH(QVariant, readAs);
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        writeFile(path, key.toLatin1() + "=" + written + "\n");
        DockSettings s(path);
        QCOMPARE(s.property(key.toLatin1().constData()), readAs);
    }

    /** <summary>The data for reloadAnnouncesOnce.</summary> */
    void reloadAnnouncesOnce_data() { keyTable(); }
    /** <summary>An edit to the file read by reload changes the value and announces it once.</summary> */
    void reloadAnnouncesOnce()
    {
        QFETCH(QString, key);
        QFETCH(QVariant, other);
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        DockSettings s(path);
        QSignalSpy spy(&s, notifierOf(s, key));
        const QByteArray text = other.typeId() == QMetaType::Bool ? QByteArray(other.toBool() ? "true" : "false") : other.toString().toLatin1();
        writeFile(path, key.toLatin1() + "=" + text + "\n# a longer file than the one the dock wrote, so the change is seen\n"
                            + QByteArray(400, '#') + "\n");
        s.reload();
        QCOMPARE(s.property(key.toLatin1().constData()), other);
        QCOMPARE(spy.count(), 1);
    }

    /** <summary>Defaults puts the glow and the hop back to off.</summary> */
    void resetSwitchesTheEffectsOff()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        s.setHoverGlow(true);
        s.setHoverBounce(true);
        s.resetSizesAndPlacement();
        QCOMPARE(s.hoverGlow(), false);
        QCOMPARE(s.hoverBounce(), false);
    }

    /** <summary>Defaults leaves every docklet key as it was.</summary> */
    void resetLeavesTheDockletsAlone()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        s.setClockStyle(QStringLiteral("digital"));
        s.setClockDate(false);
        s.setShowDesktopButton(true);
        s.setDesktopPlace(QStringLiteral("left"));
        s.setShowTray(true);
        s.setTrayPlace(QStringLiteral("left"));
        s.setShowNotifications(true);
        s.setNotificationsPlace(QStringLiteral("left"));
        s.resetSizesAndPlacement();
        QCOMPARE(s.clockStyle(), QStringLiteral("digital"));
        QCOMPARE(s.clockDate(), false);
        QCOMPARE(s.showDesktopButton(), true);
        QCOMPARE(s.desktopPlace(), QStringLiteral("left"));
        QCOMPARE(s.showTray(), true);
        QCOMPARE(s.trayPlace(), QStringLiteral("left"));
        QCOMPARE(s.showNotifications(), true);
        QCOMPARE(s.notificationsPlace(), QStringLiteral("left"));
    }

    /** <summary>A second dock's part of the file keeps its own docklets.</summary> */
    void partsKeepTheirOwnValues()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        {
            DockSettings first(path, QStringLiteral("Dock"), true, nullptr);
            DockSettings second(path, QStringLiteral("Dock2"), true, nullptr);
            first.setShowTray(true);
            second.setShowNotifications(true);
            second.setTrayPlace(QStringLiteral("left"));
        }
        DockSettings first(path, QStringLiteral("Dock"), true, nullptr);
        DockSettings second(path, QStringLiteral("Dock2"), true, nullptr);
        QCOMPARE(first.showTray(), true);
        QCOMPARE(first.showNotifications(), false);
        QCOMPARE(first.trayPlace(), QStringLiteral("right"));
        QCOMPARE(second.showTray(), false);
        QCOMPARE(second.showNotifications(), true);
        QCOMPARE(second.trayPlace(), QStringLiteral("left"));
    }
};

QTEST_APPLESS_MAIN(TstDockSettingsDocklets)
#include "tst_docksettings_docklets.moc"
