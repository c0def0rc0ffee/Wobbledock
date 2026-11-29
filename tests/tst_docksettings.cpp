/**
 * <summary>Unit tests for the settings file handling in src/DockSettings.h.</summary>
 * <remarks>
 * Every test works in its own temporary folder, so nothing touches the real
 * settings or the real autostart folder. The cases follow the rules stated
 * in the header: defaults on a first run, values pulled into range, text
 * that is not a number replaced by the default, the launcher list owned by
 * the file, and the autostart entry switched off by marking it hidden.
 * The cases below the marker further down were added after a test audit
 * showed which broken behaviours the first set let through. Watching the
 * file for edits needs a running application object and is tested in
 * tst_docksettings_watch.cpp.
 * </remarks>
 */
#include <QtTest>

#include "DockSettings.h"
#include "LauncherList.h"

#include <QDir>
#include <QFile>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QUrl>

/** <summary>Tests for DockSettings.</summary> */
class TstDockSettings : public QObject
{
    Q_OBJECT

    /**
     * <summary>Writes a settings file by hand, as a user with an editor would.</summary>
     * <param name="path">File to write.</param>
     * <param name="body">Lines to put under the Dock group.</param>
     */
    static void writeRaw(const QString &path, const QByteArray &body)
    {
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
        f.write("[Dock]\n" + body);
    }

    /** <summary>Reads a whole file as text.</summary> */
    static QByteArray readAll(const QString &path)
    {
        QFile f(path);
        return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
    }

private Q_SLOTS:
    /** <summary>With no file, the defaults apply and the file is created, folder included.</summary> */
    void firstRun_createsFileWithDefaults()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("nested/wobbledockrc"));
        DockSettings s(path);
        QCOMPARE(s.launchers(), LauncherList::defaults());
        QCOMPARE(s.baseSize(), DockSettings::defaultBase);
        QCOMPARE(s.maxSize(), DockSettings::defaultMax);
        QCOMPARE(s.spread(), DockSettings::defaultSpread);
        QCOMPARE(s.startWithSession(), true);
        QVERIFY(QFile::exists(path));
    }

    /** <summary>What one run saves, the next run reads back.</summary> */
    void roundTrip_valuesPersist()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        const QStringList pinned{QStringLiteral("applications:a.desktop"), QStringLiteral("applications:b.desktop")};
        {
            DockSettings s(path);
            s.setLaunchers(pinned);
            s.setBaseSize(40);
            s.setMaxSize(120);
            s.setSpread(200);
            s.setStartWithSession(false);
        }
        DockSettings again(path);
        QCOMPARE(again.launchers(), pinned);
        QCOMPARE(again.baseSize(), 40.0);
        QCOMPARE(again.maxSize(), 120.0);
        QCOMPARE(again.spread(), 200.0);
        QCOMPARE(again.startWithSession(), false);
    }

    /** <summary>A single pinned launcher survives a save and load as a list of one.</summary> */
    void roundTrip_singleLauncher()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        {
            DockSettings s(path);
            s.setLaunchers({QStringLiteral("applications:only.desktop")});
        }
        QCOMPARE(DockSettings(path).launchers(), QStringList{QStringLiteral("applications:only.desktop")});
    }

    /** <summary>Unpinning everything is remembered and is not replaced by the defaults on the next run.</summary> */
    void roundTrip_emptyLauncherListStaysEmpty()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        {
            DockSettings s(path);
            s.setLaunchers({});
            QVERIFY(s.launchers().isEmpty());
        }
        QVERIFY(DockSettings(path).launchers().isEmpty());
    }

    /** <summary>Hand written values outside the allowed range are pulled back into it.</summary> */
    void load_outOfRangeIsClamped()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        writeRaw(path, "baseSize=2\nmaxSize=9000\nspread=-5\n");
        DockSettings s(path);
        QCOMPARE(s.baseSize(), DockSettings::minimumBase);
        QCOMPARE(s.maxSize(), DockSettings::maximumMax);
        QCOMPARE(s.spread(), DockSettings::minimumSpread);
    }

    /** <summary>A zoomed size below the resting size is raised to the resting size.</summary> */
    void load_maxBelowBaseIsRaised()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        writeRaw(path, "baseSize=64\nmaxSize=20\n");
        DockSettings s(path);
        QCOMPARE(s.baseSize(), 64.0);
        QCOMPARE(s.maxSize(), 64.0);
    }

    /** <summary>Text that is not a number becomes the default, never zero.</summary> */
    void load_garbageBecomesDefault()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        writeRaw(path, "baseSize=big\nmaxSize=\nspread=nan\n");
        DockSettings s(path);
        QCOMPARE(s.baseSize(), DockSettings::defaultBase);
        QCOMPARE(s.maxSize(), DockSettings::defaultMax);
        QCOMPARE(s.spread(), DockSettings::defaultSpread);
    }

    /** <summary>A file with no launcher line gets the default launchers; other values in it are still honoured.</summary> */
    void load_missingLaunchersGivesDefaults()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        writeRaw(path, "baseSize=40\n");
        DockSettings s(path);
        QCOMPARE(s.launchers(), LauncherList::defaults());
        QCOMPARE(s.baseSize(), 40.0);
    }

    /** <summary>A hand written launcher line is sanitised: repeats and entries with no scheme go.</summary> */
    void load_launchersAreSanitised()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        writeRaw(path, "launchers=applications:a.desktop, firefox, applications:a.desktop, applications:b.desktop\n");
        DockSettings s(path);
        QCOMPARE(s.launchers(), (QStringList{QStringLiteral("applications:a.desktop"), QStringLiteral("applications:b.desktop")}));
    }

    /** <summary>Setters clamp too, and raising the resting size above the zoomed size raises the zoomed size with it.</summary> */
    void setters_clampAndKeepMaxAboveBase()
    {
        QTemporaryDir dir;
        DockSettings s(dir.filePath(QStringLiteral("wobbledockrc")));
        s.setMaxSize(60);
        QSignalSpy maxSpy(&s, &DockSettings::maxSizeChanged);
        s.setBaseSize(100);
        QCOMPARE(s.baseSize(), 100.0);
        QCOMPARE(s.maxSize(), 100.0);
        QCOMPARE(maxSpy.count(), 1);
        s.setMaxSize(10);
        QCOMPARE(s.maxSize(), 100.0);
        s.setBaseSize(100000);
        QCOMPARE(s.baseSize(), DockSettings::maximumBase);
        s.setSpread(1.0e9);
        QCOMPARE(s.spread(), DockSettings::maximumSpread);
    }

    /** <summary>Setting a value to what it already is announces nothing.</summary> */
    void setters_noSignalWhenUnchanged()
    {
        QTemporaryDir dir;
        DockSettings s(dir.filePath(QStringLiteral("wobbledockrc")));
        QSignalSpy spy(&s, &DockSettings::launchersChanged);
        s.setLaunchers(s.launchers());
        s.setLaunchers(QStringList(s.launchers()) << s.launchers().constFirst());
        QCOMPARE(spy.count(), 0);
    }

    /** <summary>Reloading after an outside edit announces only what changed; reloading the dock's own write announces nothing.</summary> */
    void reload_announcesOnlyRealChanges()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        DockSettings s(path);
        QSignalSpy baseSpy(&s, &DockSettings::baseSizeChanged);
        QSignalSpy spreadSpy(&s, &DockSettings::spreadChanged);
        s.reload();
        QCOMPARE(baseSpy.count(), 0);
        {
            QSettings raw(path, QSettings::IniFormat);
            raw.setValue(QStringLiteral("Dock/baseSize"), 32);
        }
        s.reload();
        QCOMPARE(baseSpy.count(), 1);
        QCOMPARE(spreadSpy.count(), 0);
        QCOMPARE(s.baseSize(), 32.0);
    }

    /** <summary>With no autostart path, nothing is written anywhere but the settings file.</summary> */
    void autostart_leftAloneWithoutPath()
    {
        QTemporaryDir dir;
        DockSettings s(dir.filePath(QStringLiteral("wobbledockrc")));
        s.setStartWithSession(false);
        s.setStartWithSession(true);
        QCOMPARE(QDir(dir.path()).entryList(QDir::Files).size(), 1);
    }

    /** <summary>With a path, the entry is written, names the program, and is hidden rather than removed when switched off.</summary> */
    void autostart_writtenAndHiddenNotRemoved()
    {
        QTemporaryDir dir;
        const QString entry = dir.filePath(QStringLiteral("autostart/wobbledock.desktop"));
        DockSettings s(dir.filePath(QStringLiteral("wobbledockrc")), entry, QStringLiteral("/opt/example/wobbledock"));
        QVERIFY(QFile::exists(entry));
        QVERIFY(readAll(entry).contains("Exec=/opt/example/wobbledock\n"));
        QVERIFY(readAll(entry).contains("Hidden=false\n"));
        s.setStartWithSession(false);
        QVERIFY(QFile::exists(entry));
        QVERIFY(readAll(entry).contains("Hidden=true\n"));
        s.setStartWithSession(true);
        QVERIFY(readAll(entry).contains("Hidden=false\n"));
    }

    /** <summary>If session start is already off and no entry exists, none is created just to say so.</summary> */
    void autostart_notCreatedWhenOffFromTheStart()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        writeRaw(path, "startWithSession=false\n");
        const QString entry = dir.filePath(QStringLiteral("autostart/wobbledock.desktop"));
        DockSettings s(path, entry, QStringLiteral("/opt/example/wobbledock"));
        QCOMPARE(s.startWithSession(), false);
        QVERIFY(!QFile::exists(entry));
    }

    // ------------------------------------------------------------------
    // Added after the test audit of 26th November 2026, which broke the code
    // one behaviour at a time and listed every break no test noticed.
    // ------------------------------------------------------------------

    /** <summary>The defaults and limits are pinned as plain numbers, so a changed constant cannot pass by agreeing with itself.</summary> */
    void literalDefaultsAndLimits()
    {
        QCOMPARE(DockSettings::defaultBase, 48.0);
        QCOMPARE(DockSettings::defaultMax, 96.0);
        QCOMPARE(DockSettings::defaultSpread, 150.0);
        QCOMPARE(DockSettings::minimumBase, 16.0);
        QCOMPARE(DockSettings::maximumBase, 128.0);
        QCOMPARE(DockSettings::maximumMax, 256.0);
        QCOMPARE(DockSettings::minimumSpread, 20.0);
        QCOMPARE(DockSettings::maximumSpread, 600.0);
        QCOMPARE(LauncherList::defaults(),
                 (QStringList{QStringLiteral("preferred://filemanager"), QStringLiteral("preferred://browser"),
                              QStringLiteral("applications:org.kde.konsole.desktop"), QStringLiteral("applications:systemsettings.desktop")}));
        QTemporaryDir dir;
        DockSettings s(dir.filePath(QStringLiteral("wobbledockrc")));
        QCOMPARE(s.baseSize(), 48.0);
        QCOMPARE(s.maxSize(), 96.0);
        QCOMPARE(s.spread(), 150.0);
        QCOMPARE(s.startWithSession(), true);
    }

    /** <summary>Each setter writes the file by itself. No other setter is called, so one cannot cover for another.</summary> */
    void setters_eachSavesAlone()
    {
        {
            QTemporaryDir dir;
            const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
            {
                DockSettings s(path);
                s.setBaseSize(40);
            }
            QCOMPARE(DockSettings(path).baseSize(), 40.0);
        }
        {
            QTemporaryDir dir;
            const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
            {
                DockSettings s(path);
                s.setMaxSize(120);
            }
            QCOMPARE(DockSettings(path).maxSize(), 120.0);
        }
        {
            QTemporaryDir dir;
            const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
            {
                DockSettings s(path);
                s.setSpread(222);
            }
            QCOMPARE(DockSettings(path).spread(), 222.0);
        }
        {
            QTemporaryDir dir;
            const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
            {
                DockSettings s(path);
                s.setStartWithSession(false);
            }
            QCOMPARE(DockSettings(path).startWithSession(), false);
        }
    }

    /** <summary>The limits the first tests did not reach: the upper ones on load, and both ends through the setters.</summary> */
    void clamps_everyLimitBothWays()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        writeRaw(path, "baseSize=9000\nmaxSize=1\nspread=9000\n");
        DockSettings loaded(path);
        QCOMPARE(loaded.baseSize(), 128.0);
        QCOMPARE(loaded.maxSize(), 128.0);
        QCOMPARE(loaded.spread(), 600.0);

        DockSettings s(dir.filePath(QStringLiteral("second")));
        s.setBaseSize(2);
        QCOMPARE(s.baseSize(), 16.0);
        s.setMaxSize(9999);
        QCOMPARE(s.maxSize(), 256.0);
        s.setSpread(1);
        QCOMPARE(s.spread(), 20.0);
        s.setSpread(100000);
        QCOMPARE(s.spread(), 600.0);
    }

    /** <summary>A value that is not a finite number, passed to a setter, becomes the default and never reaches the file as nonsense.</summary> */
    void setters_nonFiniteBecomesDefault()
    {
        const double bad[] = {qQNaN(), qInf(), -qInf()};
        for (double value : bad) {
            QTemporaryDir dir;
            DockSettings s(dir.filePath(QStringLiteral("wobbledockrc")));
            s.setBaseSize(30);
            s.setMaxSize(200);
            s.setSpread(300);
            s.setBaseSize(value);
            QCOMPARE(s.baseSize(), 48.0);
            s.setMaxSize(value);
            QCOMPARE(s.maxSize(), 96.0);
            s.setSpread(value);
            QCOMPARE(s.spread(), 150.0);
        }
    }

    /** <summary>Every setter announces a real change exactly once and a repeat of the same value not at all.</summary> */
    void signals_settersOncePerRealChange()
    {
        QTemporaryDir dir;
        DockSettings s(dir.filePath(QStringLiteral("wobbledockrc")));
        QSignalSpy launchers(&s, &DockSettings::launchersChanged);
        QSignalSpy base(&s, &DockSettings::baseSizeChanged);
        QSignalSpy max(&s, &DockSettings::maxSizeChanged);
        QSignalSpy spread(&s, &DockSettings::spreadChanged);
        QSignalSpy start(&s, &DockSettings::startWithSessionChanged);

        s.setBaseSize(s.baseSize());
        s.setMaxSize(s.maxSize());
        s.setSpread(s.spread());
        s.setStartWithSession(s.startWithSession());
        s.setLaunchers(s.launchers());
        QCOMPARE(launchers.count() + base.count() + max.count() + spread.count() + start.count(), 0);

        s.setBaseSize(40);
        QCOMPARE(base.count(), 1);
        QCOMPARE(max.count(), 0);
        s.setMaxSize(120);
        QCOMPARE(max.count(), 1);
        s.setSpread(200);
        QCOMPARE(spread.count(), 1);
        s.setStartWithSession(false);
        QCOMPARE(start.count(), 1);
        s.setLaunchers({QStringLiteral("applications:a.desktop")});
        QCOMPARE(launchers.count(), 1);
        QCOMPARE(base.count(), 1);
    }

    /** <summary>A reload announces each value edited outside exactly once, the others not at all, and an untouched file nothing.</summary> */
    void signals_reloadOncePerEditedValue()
    {
        struct Edit {
            const char *key;
            QVariant value;
            int changed;
        };
        const Edit edits[] = {
            {"Dock/launchers", QStringList{QStringLiteral("applications:x.desktop")}, 0},
            {"Dock/baseSize", 32, 1},
            {"Dock/maxSize", 200, 2},
            {"Dock/spread", 333, 3},
            {"Dock/startWithSession", false, 4},
        };
        for (const Edit &edit : edits) {
            QTemporaryDir dir;
            const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
            DockSettings s(path);
            QSignalSpy spies[] = {QSignalSpy(&s, &DockSettings::launchersChanged), QSignalSpy(&s, &DockSettings::baseSizeChanged),
                                  QSignalSpy(&s, &DockSettings::maxSizeChanged), QSignalSpy(&s, &DockSettings::spreadChanged),
                                  QSignalSpy(&s, &DockSettings::startWithSessionChanged)};
            s.reload();
            for (const QSignalSpy &spy : spies) {
                QCOMPARE(spy.count(), 0);
            }
            {
                QSettings raw(path, QSettings::IniFormat);
                raw.setValue(QLatin1String(edit.key), edit.value);
            }
            s.reload();
            for (int i = 0; i < 5; ++i) {
                QCOMPARE(spies[i].count(), i == edit.changed ? 1 : 0);
            }
        }
    }

    /** <summary>A file that says nothing about session start means on.</summary> */
    void load_missingStartWithSessionIsOn()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        writeRaw(path, "baseSize=40\n");
        QCOMPARE(DockSettings(path).startWithSession(), true);
    }

    /** <summary>The autostart entry is exactly the expected text, with nothing left over from an earlier write.</summary> */
    void autostart_exactTextAfterEachSwitch()
    {
        QTemporaryDir dir;
        const QString entry = dir.filePath(QStringLiteral("autostart/wobbledock.desktop"));
        const QByteArray head = "[Desktop Entry]\nType=Application\nName=Wobbledock\nExec=/opt/example/wobbledock\nX-KDE-autostart-phase=1\n";
        DockSettings s(dir.filePath(QStringLiteral("wobbledockrc")), entry, QStringLiteral("/opt/example/wobbledock"));
        QCOMPARE(readAll(entry), head + "Hidden=false\n");
        s.setStartWithSession(false);
        QCOMPARE(readAll(entry), head + "Hidden=true\n");
        s.setStartWithSession(true);
        QCOMPARE(readAll(entry), head + "Hidden=false\n");
    }

    /** <summary>Without both a place for the entry and a program to name in it, no entry is written.</summary> */
    void autostart_needsBothPathAndProgram()
    {
        QTemporaryDir dir;
        const QString entry = dir.filePath(QStringLiteral("autostart/wobbledock.desktop"));
        {
            DockSettings s(dir.filePath(QStringLiteral("a")), entry, QString());
            s.setStartWithSession(false);
            s.setStartWithSession(true);
        }
        QVERIFY(!QFile::exists(entry));
        {
            DockSettings s(dir.filePath(QStringLiteral("b")), QString(), QStringLiteral("/opt/example/wobbledock"));
            s.setStartWithSession(false);
        }
        QVERIFY(!QFile::exists(entry));
        QCOMPARE(QDir(dir.path()).entryList(QDir::Dirs | QDir::NoDotAndDotDot).size(), 0);
    }

    /** <summary>Switching session start off by editing the file, then reloading, hides the entry too.</summary> */
    void autostart_followsAnOutsideEdit()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        const QString entry = dir.filePath(QStringLiteral("autostart/wobbledock.desktop"));
        DockSettings s(path, entry, QStringLiteral("/opt/example/wobbledock"));
        QVERIFY(readAll(entry).endsWith("Hidden=false\n"));
        {
            QSettings raw(path, QSettings::IniFormat);
            raw.setValue(QStringLiteral("Dock/startWithSession"), false);
        }
        s.reload();
        QVERIFY(readAll(entry).endsWith("Hidden=true\n"));
    }

    /** <summary>The file address handed to QML is the settings file itself.</summary> */
    void fileUrl_pointsAtTheSettingsFile()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        QCOMPARE(DockSettings(path).fileUrl(), QUrl::fromLocalFile(path));
        QVERIFY(DockSettings::defaultFilePath().endsWith(QStringLiteral("/wobbledock/wobbledockrc")));
        QVERIFY(DockSettings::defaultAutostartPath().endsWith(QStringLiteral("/autostart/wobbledock.desktop")));
    }

    /** <summary>A settings file that cannot be written does not stop the dock: values are kept in memory and nothing crashes.</summary> */
    void save_unwritableFolderKeepsValuesInMemory()
    {
        QTemporaryDir dir;
        const QString folder = dir.filePath(QStringLiteral("locked"));
        QVERIFY(QDir().mkpath(folder));
        QVERIFY(QFile::setPermissions(folder, QFileDevice::ReadOwner | QFileDevice::ExeOwner));
        {
            DockSettings s(folder + QStringLiteral("/wobbledockrc"));
            s.setBaseSize(40);
            QCOMPARE(s.baseSize(), 40.0);
            QCOMPARE(s.maxSize(), 96.0);
        }
        // Give the folder back so the temporary folder can be cleared.
        QFile::setPermissions(folder, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
    }

    /**
     * <summary>The reset puts back sizes and placement, announces each once, and leaves the pinned launchers, session start and screen edge alone.</summary>
     * <remarks>Until 3.2.0 the reset moved the dock to the bottom edge. The owner decided on 29th November 2026 that it leaves the edge where it is (PLAN.md section 22.7), and this test was changed to say so.</remarks>
     */
    void reset_sizesAndPlacementOnly()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        const QStringList pinned{QStringLiteral("applications:a.desktop"), QStringLiteral("applications:b.desktop")};
        DockSettings s(path);
        s.setLaunchers(pinned);
        s.setStartWithSession(false);
        s.setBaseSize(100);
        s.setMaxSize(200);
        s.setSpread(400);
        s.setEdge(QStringLiteral("top"));
        s.setScreen(QStringLiteral("DP-9"));
        s.setMode(QStringLiteral("autohide"));

        QSignalSpy base(&s, &DockSettings::baseSizeChanged);
        QSignalSpy max(&s, &DockSettings::maxSizeChanged);
        QSignalSpy spread(&s, &DockSettings::spreadChanged);
        QSignalSpy edge(&s, &DockSettings::edgeChanged);
        QSignalSpy screen(&s, &DockSettings::screenChanged);
        QSignalSpy mode(&s, &DockSettings::modeChanged);
        QSignalSpy launchers(&s, &DockSettings::launchersChanged);
        QSignalSpy start(&s, &DockSettings::startWithSessionChanged);

        s.resetSizesAndPlacement();

        QCOMPARE(s.baseSize(), 48.0);
        QCOMPARE(s.maxSize(), 96.0);
        QCOMPARE(s.spread(), 150.0);
        QCOMPARE(s.edge(), QStringLiteral("top"));
        QCOMPARE(s.screen(), QString());
        QCOMPARE(s.mode(), QStringLiteral("reserve"));
        QCOMPARE(s.launchers(), pinned);
        QCOMPARE(s.startWithSession(), false);
        QCOMPARE(base.count(), 1);
        QCOMPARE(max.count(), 1);
        QCOMPARE(spread.count(), 1);
        QCOMPARE(edge.count(), 0);
        QCOMPARE(screen.count(), 1);
        QCOMPARE(mode.count(), 1);
        QCOMPARE(launchers.count(), 0);
        QCOMPARE(start.count(), 0);

        // Saved, not only held in memory, and pressing it again changes nothing.
        DockSettings again(path);
        QCOMPARE(again.baseSize(), 48.0);
        QCOMPARE(again.mode(), QStringLiteral("reserve"));
        QCOMPARE(again.launchers(), pinned);
        s.resetSizesAndPlacement();
        QCOMPARE(base.count() + max.count() + spread.count() + edge.count() + screen.count() + mode.count(), 5);
    }

    /** <summary>The ranges offered to the settings window's sliders are the limits the settings enforce.</summary> */
    void ranges_matchTheLimits()
    {
        QTemporaryDir dir;
        DockSettings s(dir.filePath(QStringLiteral("wobbledockrc")));
        QCOMPARE(s.baseMinimum(), 16.0);
        QCOMPARE(s.baseMaximum(), 128.0);
        QCOMPARE(s.maxMaximum(), 256.0);
        QCOMPARE(s.spreadMinimum(), 20.0);
        QCOMPARE(s.spreadMaximum(), 600.0);
    }

    /** <summary>With only the old file present, it is copied to the new place, read from there, and left exactly as it was.</summary> */
    void carryOver_copiesOnceAndLeavesTheOldFileAlone()
    {
        QTemporaryDir dir;
        const QString oldPath = dir.filePath(QStringLiteral("old/oldrc"));
        const QString newPath = dir.filePath(QStringLiteral("new/deeper/newrc"));
        QVERIFY(QDir().mkpath(dir.filePath(QStringLiteral("old"))));
        const QByteArray oldBody("[Dock]\nbaseSize=64\nswingLean=26\nzoom=false\nlaunchers=applications:a.desktop, applications:b.desktop\n");
        {
            QFile f(oldPath);
            QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
            f.write(oldBody);
        }
        QVERIFY(DockSettings::carryOver(newPath, oldPath));
        QVERIFY(QFile::exists(newPath));
        QCOMPARE(readAll(oldPath), oldBody);

        DockSettings s(newPath);
        QCOMPARE(s.baseSize(), 64.0);
        QCOMPARE(s.swingLean(), 26.0);
        QCOMPARE(s.zoom(), false);
        QCOMPARE(s.launchers(), (QStringList{QStringLiteral("applications:a.desktop"), QStringLiteral("applications:b.desktop")}));
        // The settings object rewrites the new file in its own tidy form; the
        // old one must still be byte for byte what the user had.
        QCOMPARE(readAll(oldPath), oldBody);
        // And it happens at most once: the new file now exists.
        QCOMPARE(DockSettings::carryOver(newPath, oldPath), false);
    }

    /** <summary>With the new file already present, the old one is ignored and the new one is not overwritten.</summary> */
    void carryOver_neverOverwritesTheNewFile()
    {
        QTemporaryDir dir;
        const QString oldPath = dir.filePath(QStringLiteral("oldrc"));
        const QString newPath = dir.filePath(QStringLiteral("newrc"));
        writeRaw(oldPath, "baseSize=64\n");
        writeRaw(newPath, "baseSize=32\n");
        QCOMPARE(DockSettings::carryOver(newPath, oldPath), false);
        QCOMPARE(DockSettings(newPath).baseSize(), 32.0);
    }

    /** <summary>With neither file present nothing is created, and the defaults apply as always.</summary> */
    void carryOver_neitherPresentDoesNothing()
    {
        QTemporaryDir dir;
        const QString oldPath = dir.filePath(QStringLiteral("oldrc"));
        const QString newPath = dir.filePath(QStringLiteral("sub/newrc"));
        QCOMPARE(DockSettings::carryOver(newPath, oldPath), false);
        QVERIFY(!QFile::exists(newPath));
        QVERIFY(!QDir(dir.filePath(QStringLiteral("sub"))).exists());
        QCOMPARE(DockSettings(newPath).baseSize(), 48.0);
    }

    /** <summary>An old file that cannot be read is not carried over, nothing breaks, and the defaults apply.</summary> */
    void carryOver_unreadableOldFileFallsBackToDefaults()
    {
        QTemporaryDir dir;
        const QString oldPath = dir.filePath(QStringLiteral("oldrc"));
        const QString newPath = dir.filePath(QStringLiteral("newrc"));
        writeRaw(oldPath, "baseSize=64\n");
        QVERIFY(QFile::setPermissions(oldPath, QFileDevice::Permissions()));
        QCOMPARE(DockSettings::carryOver(newPath, oldPath), false);
        QCOMPARE(DockSettings(newPath).baseSize(), 48.0);
        QFile::setPermissions(oldPath, QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    }

    /** <summary>The old place is the settings file of the earlier name, and it is not the present place.</summary> */
    void legacyPath_isTheEarlierName()
    {
        QVERIFY(DockSettings::legacyFilePath().endsWith(QStringLiteral("/tuxdock/tuxdockrc")));
        QVERIFY(DockSettings::defaultFilePath().endsWith(QStringLiteral("/wobbledock/wobbledockrc")));
        QVERIFY(DockSettings::legacyFilePath() != DockSettings::defaultFilePath());
    }
};

QTEST_APPLESS_MAIN(TstDockSettings)
#include "tst_docksettings.moc"
