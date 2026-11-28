/**
 * <summary>Tests for the backgroundOpacity, showRunning and showStartButton keys of DockSettings.</summary>
 * <remarks>
 * Written from PLAN.md sections 16.10 and 17.8: the default of each, saving and
 * reading back, a number outside its range pulled in, a hand edited file,
 * and what "Defaults" restores. Every test works in its own temporary
 * folder, and what was stored is read back through a fresh DockSettings on
 * the same path. The file watcher is never started, so reload is called by
 * hand. Expected defaults are written as plain literals so a changed
 * constant cannot pass by agreeing with itself.
 * </remarks>
 */
#include <QtTest>

#include "DockSettings.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>

#include <limits>

/** <summary>Tests for the two appearance keys of DockSettings.</summary> */
class TstDockSettingsAppearance : public QObject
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
    /** <summary>A fresh install has the strip at 72 per cent and running applications shown, which is how the dock was before these were settings.</summary> */
    void defaults()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        QCOMPARE(s.backgroundOpacity(), 72.0);
        QCOMPARE(s.showRunning(), true);
    }

    /** <summary>A file from before these keys existed reads as the defaults.</summary> */
    void missingKeysAreDefaults()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        writeFile(path, "baseSize=48\n");
        DockSettings s(path);
        QCOMPARE(s.backgroundOpacity(), 72.0);
        QCOMPARE(s.showRunning(), true);
    }

    /** <summary>Both values are saved when set and read back by a fresh object, each announced once.</summary> */
    void savedAndReadBack()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        {
            DockSettings s(path);
            QSignalSpy opacity(&s, &DockSettings::backgroundOpacityChanged);
            QSignalSpy running(&s, &DockSettings::showRunningChanged);
            s.setBackgroundOpacity(35);
            s.setShowRunning(false);
            QCOMPARE(opacity.count(), 1);
            QCOMPARE(running.count(), 1);
            // The same values again change nothing and announce nothing.
            s.setBackgroundOpacity(35);
            s.setShowRunning(false);
            QCOMPARE(opacity.count(), 1);
            QCOMPARE(running.count(), 1);
        }
        DockSettings again(path);
        QCOMPARE(again.backgroundOpacity(), 35.0);
        QCOMPARE(again.showRunning(), false);
    }

    /** <summary>The setter rounds to a whole number and pulls a value outside 0 to 100 back in; not a number means the default.</summary> */
    void opacitySetterCleans()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        s.setBackgroundOpacity(49.6);
        QCOMPARE(s.backgroundOpacity(), 50.0);
        s.setBackgroundOpacity(-20);
        QCOMPARE(s.backgroundOpacity(), 0.0);
        s.setBackgroundOpacity(250);
        QCOMPARE(s.backgroundOpacity(), 100.0);
        s.setBackgroundOpacity(std::numeric_limits<qreal>::quiet_NaN());
        QCOMPARE(s.backgroundOpacity(), 72.0);
        s.setBackgroundOpacity(0);
        QCOMPARE(s.backgroundOpacity(), 0.0);
        s.setBackgroundOpacity(100);
        QCOMPARE(s.backgroundOpacity(), 100.0);
    }

    /** <summary>A hand edited file: out of range is pulled in, nonsense is the default, and the yes or no words are read strictly.</summary> */
    void handEditedFile()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        writeFile(path, "backgroundOpacity=400\nshowRunning=no\n");
        DockSettings s(path);
        QCOMPARE(s.backgroundOpacity(), 100.0);
        QCOMPARE(s.showRunning(), false);

        QSignalSpy opacity(&s, &DockSettings::backgroundOpacityChanged);
        QSignalSpy running(&s, &DockSettings::showRunningChanged);
        writeFile(path, "backgroundOpacity=-5\nshowRunning=On\n");
        s.reload();
        QCOMPARE(s.backgroundOpacity(), 0.0);
        QCOMPARE(s.showRunning(), true);
        QCOMPARE(opacity.count(), 1);
        QCOMPARE(running.count(), 1);

        writeFile(path, "backgroundOpacity=very\nshowRunning=perhaps\n");
        s.reload();
        QCOMPARE(s.backgroundOpacity(), 72.0);
        QCOMPARE(s.showRunning(), true);

        writeFile(path, "backgroundOpacity=12.4\nshowRunning=0\n");
        s.reload();
        QCOMPARE(s.backgroundOpacity(), 12.0);
        QCOMPARE(s.showRunning(), false);
    }

    /** <summary>"Defaults" puts both back, and leaves the pinned launchers alone.</summary> */
    void defaultsButtonRestoresBoth()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        DockSettings s(path);
        const QStringList pins{QStringLiteral("applications:editor.desktop")};
        s.setLaunchers(pins);
        s.setBackgroundOpacity(10);
        s.setShowRunning(false);
        s.resetSizesAndPlacement();
        QCOMPARE(s.backgroundOpacity(), 72.0);
        QCOMPARE(s.showRunning(), true);
        QCOMPARE(s.launchers(), pins);
        DockSettings again(path);
        QCOMPARE(again.backgroundOpacity(), 72.0);
        QCOMPARE(again.showRunning(), true);
    }

    /** <summary>The start button is on for a fresh install and for a file from before the key existed (PLAN.md section 17.8).</summary> */
    void startButtonDefaultsToOn()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings fresh(tmp.filePath(QStringLiteral("fresh")));
        QCOMPARE(fresh.showStartButton(), true);
        const QString path = tmp.filePath(QStringLiteral("old"));
        writeFile(path, "baseSize=48\n");
        DockSettings old(path);
        QCOMPARE(old.showStartButton(), true);
    }

    /** <summary>The start button setting is saved when set, announced once, and read back by a fresh object.</summary> */
    void startButtonSavedAndReadBack()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        {
            DockSettings s(path);
            QSignalSpy spy(&s, &DockSettings::showStartButtonChanged);
            s.setShowStartButton(false);
            s.setShowStartButton(false);
            QCOMPARE(spy.count(), 1);
            QCOMPARE(s.showStartButton(), false);
        }
        DockSettings again(path);
        QCOMPARE(again.showStartButton(), false);
    }

    /** <summary>A hand edited start button key is read strictly: the yes and no words, and anything else is the default.</summary> */
    void startButtonHandEdited()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        writeFile(path, "showStartButton=off\n");
        DockSettings s(path);
        QCOMPARE(s.showStartButton(), false);
        QSignalSpy spy(&s, &DockSettings::showStartButtonChanged);
        writeFile(path, "showStartButton=YES\n");
        s.reload();
        QCOMPARE(s.showStartButton(), true);
        QCOMPARE(spy.count(), 1);
        writeFile(path, "showStartButton=0\n");
        s.reload();
        QCOMPARE(s.showStartButton(), false);
        writeFile(path, "showStartButton=maybe\n");
        s.reload();
        QCOMPARE(s.showStartButton(), true);
    }

    /** <summary>"Defaults" switches the start button back on.</summary> */
    void defaultsButtonRestoresStartButton()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        DockSettings s(path);
        s.setShowStartButton(false);
        s.resetSizesAndPlacement();
        QCOMPARE(s.showStartButton(), true);
        DockSettings again(path);
        QCOMPARE(again.showStartButton(), true);
    }
};

QTEST_APPLESS_MAIN(TstDockSettingsAppearance)
#include "tst_docksettings_appearance.moc"
