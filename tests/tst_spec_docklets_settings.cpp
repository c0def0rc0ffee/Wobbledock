/**
 * <summary>Specification tests for the 3.3.0 settings keys, written from docs/SETTINGS.md alone.</summary>
 * <remarks>
 * Checks the yes and no words of "How values are read" for every key that
 * takes them, the place words, the clock style words, hand edits read back by
 * reload, a second dock's own part of the file, the keys written at start,
 * independence between the keys, and what Defaults does and does not touch.
 * Every test works in its own temporary folder.
 * </remarks>
 */
#include <QtTest>

#include "DockSettings.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>

/** <summary>Specification tests for the 3.3.0 settings keys.</summary> */
class TstSpecDockletsSettings : public QObject
{
    Q_OBJECT

    /**
     * <summary>Writes a settings file, replacing any there.</summary>
     * <param name="path">The settings file.</param>
     * <param name="text">The whole text, group headings included.</param>
     */
    static void writeText(const QString &path, const QByteArray &text)
    {
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
        f.write(text);
    }

    /**
     * <summary>The text of a file.</summary>
     * <param name="path">The settings file.</param>
     * <returns>All of it.</returns>
     */
    static QByteArray readText(const QString &path)
    {
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly))
            return QByteArray();
        return f.readAll();
    }

    /**
     * <summary>Builds a file of one Dock group with one line, padded so that a reload sees it as a change.</summary>
     * <param name="line">The line, such as "hoverGlow=yes".</param>
     * <returns>The file text.</returns>
     */
    static QByteArray dockWith(const QByteArray &line)
    {
        return "[Dock]\n" + line + "\n# padding so the file differs in size from what the dock wrote\n" + QByteArray(500, '#') + "\n";
    }

    /**
     * <summary>Starts the table of the seven keys that take yes and no words.</summary>
     * <remarks>Columns: the key and its default.</remarks>
     */
    static void yesNoKeys()
    {
        QTest::addColumn<QString>("key");
        QTest::addColumn<bool>("fallback");
        QTest::newRow("clockDate") << "clockDate" << true;
        QTest::newRow("showDesktopButton") << "showDesktopButton" << false;
        QTest::newRow("showTray") << "showTray" << false;
        QTest::newRow("showNotifications") << "showNotifications" << false;
        QTest::newRow("hoverGlow") << "hoverGlow" << false;
        QTest::newRow("hoverBounce") << "hoverBounce" << false;
    }

    /**
     * <summary>Starts the table of the four place keys.</summary>
     * <remarks>Columns: the key. The default of every one is "right".</remarks>
     */
    static void placeKeys()
    {
        QTest::addColumn<QString>("key");
        QTest::newRow("clockPlace") << "clockPlace";
        QTest::newRow("desktopPlace") << "desktopPlace";
        QTest::newRow("trayPlace") << "trayPlace";
        QTest::newRow("notificationsPlace") << "notificationsPlace";
    }

private Q_SLOTS:
    /** <summary>The data for yesWordsMeanYes.</summary> */
    void yesWordsMeanYes_data() { yesNoKeys(); }
    /** <summary>true, yes, on and 1 mean yes, in any letter case.</summary> */
    void yesWordsMeanYes()
    {
        QFETCH(QString, key);
        for (const char *word : {"true", "yes", "on", "1", "TRUE", "Yes", "ON", "tRuE"}) {
            QTemporaryDir tmp;
            QVERIFY(tmp.isValid());
            const QString path = tmp.filePath(QStringLiteral("rc"));
            writeText(path, "[Dock]\n" + key.toLatin1() + "=" + word + "\n");
            DockSettings s(path);
            QVERIFY2(s.property(key.toLatin1().constData()).toBool(), word);
        }
    }

    /** <summary>The data for noWordsMeanNo.</summary> */
    void noWordsMeanNo_data() { yesNoKeys(); }
    /** <summary>false, no, off and 0 mean no, in any letter case, even for a key whose default is yes.</summary> */
    void noWordsMeanNo()
    {
        QFETCH(QString, key);
        for (const char *word : {"false", "no", "off", "0", "FALSE", "No", "OFF", "fAlSe"}) {
            QTemporaryDir tmp;
            QVERIFY(tmp.isValid());
            const QString path = tmp.filePath(QStringLiteral("rc"));
            writeText(path, "[Dock]\n" + key.toLatin1() + "=" + word + "\n");
            DockSettings s(path);
            QVERIFY2(!s.property(key.toLatin1().constData()).toBool(), word);
        }
    }

    /** <summary>The data for anyOtherWordBecomesTheDefault.</summary> */
    void anyOtherWordBecomesTheDefault_data() { yesNoKeys(); }
    /** <summary>Anything that is not one of the eight words becomes the key's default, empty included.</summary> */
    void anyOtherWordBecomesTheDefault()
    {
        QFETCH(QString, key);
        QFETCH(bool, fallback);
        for (const char *word : {"maybe", "", "2", "-1", "enabled", "yep", "t", "n", "truee", "nope"}) {
            QTemporaryDir tmp;
            QVERIFY(tmp.isValid());
            const QString path = tmp.filePath(QStringLiteral("rc"));
            writeText(path, "[Dock]\n" + key.toLatin1() + "=" + word + "\n");
            DockSettings s(path);
            QVERIFY2(s.property(key.toLatin1().constData()).toBool() == fallback, word);
        }
    }

    /** <summary>The data for placeWordsAreReadInAnyCase.</summary> */
    void placeWordsAreReadInAnyCase_data() { placeKeys(); }
    /** <summary>left and right are read in any letter case.</summary> */
    void placeWordsAreReadInAnyCase()
    {
        QFETCH(QString, key);
        const QByteArray name = key.toLatin1();
        for (const char *word : {"left", "Left", "LEFT"}) {
            QTemporaryDir tmp;
            QVERIFY(tmp.isValid());
            const QString path = tmp.filePath(QStringLiteral("rc"));
            writeText(path, "[Dock]\n" + name + "=" + word + "\n");
            DockSettings s(path);
            QVERIFY2(s.property(name.constData()).toString() == QLatin1String("left"), word);
        }
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        writeText(path, "[Dock]\n" + name + "=RIGHT\n");
        DockSettings s(path);
        QCOMPARE(s.property(name.constData()).toString(), QStringLiteral("right"));
    }

    /** <summary>The data for placeWordsNotAChoiceBecomeRight.</summary> */
    void placeWordsNotAChoiceBecomeRight_data() { placeKeys(); }
    /** <summary>A word that is not left or right becomes the default choice, right.</summary> */
    void placeWordsNotAChoiceBecomeRight()
    {
        QFETCH(QString, key);
        const QByteArray name = key.toLatin1();
        for (const char *word : {"centre", "top", "bottom", "0", "", "lefty", "yes"}) {
            QTemporaryDir tmp;
            QVERIFY(tmp.isValid());
            const QString path = tmp.filePath(QStringLiteral("rc"));
            writeText(path, "[Dock]\n" + name + "=" + word + "\n");
            DockSettings s(path);
            QVERIFY2(s.property(name.constData()).toString() == QLatin1String("right"), word);
        }
    }

    /** <summary>The data for placeIsKeptWhileTheDockletIsOff.</summary> */
    void placeIsKeptWhileTheDockletIsOff_data() { placeKeys(); }
    /** <summary>A place chosen for a docklet that is off is saved and read back by a fresh object.</summary> */
    void placeIsKeptWhileTheDockletIsOff()
    {
        QFETCH(QString, key);
        const QByteArray name = key.toLatin1();
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        {
            DockSettings s(path);
            QVERIFY(s.setProperty(name.constData(), QStringLiteral("left")));
            QVERIFY(!s.showClock());
            QVERIFY(!s.showDesktopButton());
            QVERIFY(!s.showTray());
            QVERIFY(!s.showNotifications());
        }
        DockSettings again(path);
        QCOMPARE(again.property(name.constData()).toString(), QStringLiteral("left"));
    }

    /** <summary>The setters take a place in any letter case, and anything else means right.</summary> */
    void placeSettersCleanTheirValue()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        s.setDesktopPlace(QStringLiteral("LEFT"));
        QCOMPARE(s.desktopPlace(), QStringLiteral("left"));
        s.setDesktopPlace(QStringLiteral("sideways"));
        QCOMPARE(s.desktopPlace(), QStringLiteral("right"));
        s.setTrayPlace(QStringLiteral("Left"));
        QCOMPARE(s.trayPlace(), QStringLiteral("left"));
        s.setTrayPlace(QString());
        QCOMPARE(s.trayPlace(), QStringLiteral("right"));
        s.setNotificationsPlace(QStringLiteral("LEFT"));
        QCOMPARE(s.notificationsPlace(), QStringLiteral("left"));
        s.setNotificationsPlace(QStringLiteral("up"));
        QCOMPARE(s.notificationsPlace(), QStringLiteral("right"));
    }

    /** <summary>clockStyle reads analogue and digital in any letter case, and any other word as analogue.</summary> */
    void clockStyleWords()
    {
        struct Case
        {
            const char *written;
            const char *expected;
        };
        for (const Case c : {Case{"analogue", "analogue"}, Case{"ANALOGUE", "analogue"}, Case{"digital", "digital"},
                             Case{"DIGITAL", "digital"}, Case{"Digital", "digital"}, Case{"analog", "analogue"},
                             Case{"binary", "analogue"}, Case{"", "analogue"}, Case{"1", "analogue"}}) {
            QTemporaryDir tmp;
            QVERIFY(tmp.isValid());
            const QString path = tmp.filePath(QStringLiteral("rc"));
            writeText(path, QByteArray("[Dock]\nclockStyle=") + c.written + "\n");
            DockSettings s(path);
            QVERIFY2(s.clockStyle() == QLatin1String(c.expected), c.written);
        }
    }

    /** <summary>The setter for clockStyle cleans its word the same way.</summary> */
    void clockStyleSetterCleansItsWord()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        s.setClockStyle(QStringLiteral("DIGITAL"));
        QCOMPARE(s.clockStyle(), QStringLiteral("digital"));
        s.setClockStyle(QStringLiteral("roman"));
        QCOMPARE(s.clockStyle(), QStringLiteral("analogue"));
    }

    /** <summary>The defaults on a fresh file are the table's: clock analogue with the date on, every other docklet off and at the right.</summary> */
    void defaultsOnAFreshFile()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        QCOMPARE(s.clockStyle(), QStringLiteral("analogue"));
        QCOMPARE(s.clockDate(), true);
        QCOMPARE(s.showDesktopButton(), false);
        QCOMPARE(s.desktopPlace(), QStringLiteral("right"));
        QCOMPARE(s.showTray(), false);
        QCOMPARE(s.trayPlace(), QStringLiteral("right"));
        QCOMPARE(s.showNotifications(), false);
        QCOMPARE(s.notificationsPlace(), QStringLiteral("right"));
        QCOMPARE(s.hoverGlow(), false);
        QCOMPARE(s.hoverBounce(), false);
    }

    /** <summary>A missing key takes its default when the file has other keys: a file with one docklet key leaves the rest at their defaults.</summary> */
    void missingKeysTakeTheirDefaults()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        writeText(path, "[Dock]\nshowTray=yes\n");
        DockSettings s(path);
        QCOMPARE(s.showTray(), true);
        QCOMPARE(s.trayPlace(), QStringLiteral("right"));
        QCOMPARE(s.clockDate(), true);
        QCOMPARE(s.clockStyle(), QStringLiteral("analogue"));
        QCOMPARE(s.showNotifications(), false);
        QCOMPARE(s.baseSize(), qreal(48));
    }

    /** <summary>The dock writes the file when it starts, so a missing key is put right where it can be seen.</summary> */
    void startWritesEveryDockletKey()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        writeText(path, "[Dock]\nbaseSize=48\n");
        {
            DockSettings s(path);
        }
        const QByteArray text = readText(path);
        for (const char *key : {"clockStyle", "clockDate", "showDesktopButton", "desktopPlace", "showTray", "trayPlace",
                                "showNotifications", "notificationsPlace", "hoverGlow", "hoverBounce"})
            QVERIFY2(text.contains(key), key);
    }

    /** <summary>An edit to a file that is read while the dock runs: a valid yes then a junk word, and the key returns to its default.</summary> */
    void reloadOfJunkGivesTheDefault()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        DockSettings s(path);
        writeText(path, dockWith("showNotifications=yes"));
        s.reload();
        QCOMPARE(s.showNotifications(), true);
        writeText(path, dockWith("showNotifications=perhaps and then some"));
        s.reload();
        QCOMPARE(s.showNotifications(), false);
        writeText(path, dockWith("notificationsPlace=left"));
        s.reload();
        QCOMPARE(s.notificationsPlace(), QStringLiteral("left"));
        writeText(path, dockWith("notificationsPlace=middle of nowhere"));
        s.reload();
        QCOMPARE(s.notificationsPlace(), QStringLiteral("right"));
    }

    /** <summary>A hand edit of several keys at once is read as a whole by reload, each key announcing once.</summary> */
    void reloadReadsSeveralKeysAtOnce()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        DockSettings s(path);
        QSignalSpy glow(&s, &DockSettings::hoverGlowChanged);
        QSignalSpy bounce(&s, &DockSettings::hoverBounceChanged);
        QSignalSpy style(&s, &DockSettings::clockStyleChanged);
        QSignalSpy tray(&s, &DockSettings::trayPlaceChanged);
        writeText(path, dockWith("hoverGlow=on\nhoverBounce=1\nclockStyle=digital\ntrayPlace=left"));
        s.reload();
        QCOMPARE(s.hoverGlow(), true);
        QCOMPARE(s.hoverBounce(), true);
        QCOMPARE(s.clockStyle(), QStringLiteral("digital"));
        QCOMPARE(s.trayPlace(), QStringLiteral("left"));
        QCOMPARE(glow.count(), 1);
        QCOMPARE(bounce.count(), 1);
        QCOMPARE(style.count(), 1);
        QCOMPARE(tray.count(), 1);
    }

    /** <summary>Setting the same value again announces nothing, for every yes and no key.</summary> */
    void noSignalWhenNothingChanged()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        QSignalSpy a(&s, &DockSettings::hoverGlowChanged);
        QSignalSpy b(&s, &DockSettings::hoverBounceChanged);
        QSignalSpy c(&s, &DockSettings::clockDateChanged);
        QSignalSpy d(&s, &DockSettings::showDesktopButtonChanged);
        s.setHoverGlow(false);
        s.setHoverBounce(false);
        s.setClockDate(true);
        s.setShowDesktopButton(false);
        QCOMPARE(a.count() + b.count() + c.count() + d.count(), 0);
    }

    /** <summary>The docklet keys are independent of each other: changing one leaves the others as they were.</summary> */
    void keysAreIndependent()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        s.setShowTray(true);
        QCOMPARE(s.showNotifications(), false);
        QCOMPARE(s.showDesktopButton(), false);
        QCOMPARE(s.showClock(), false);
        s.setTrayPlace(QStringLiteral("left"));
        QCOMPARE(s.desktopPlace(), QStringLiteral("right"));
        QCOMPARE(s.notificationsPlace(), QStringLiteral("right"));
        QCOMPARE(s.clockPlace(), QStringLiteral("right"));
        s.setClockStyle(QStringLiteral("digital"));
        QCOMPARE(s.clockDate(), true);
        QCOMPARE(s.showClock(), false);
    }

    /** <summary>The glow and the hop work alongside the zoom and the swing: setting them changes neither.</summary> */
    void effectsLeaveZoomAndSwingAlone()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        s.setZoom(false);
        s.setSwing(false);
        s.setHoverGlow(true);
        s.setHoverBounce(true);
        QCOMPARE(s.zoom(), false);
        QCOMPARE(s.swing(), false);
        s.setZoom(true);
        s.setSwing(true);
        QCOMPARE(s.hoverGlow(), true);
        QCOMPARE(s.hoverBounce(), true);
    }

    /** <summary>A second dock reads its own part: Dock2 keys do not leak from or into Dock.</summary> */
    void secondDockReadsItsOwnPart()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        writeText(path, "[Docks]\ninUse=Dock, Dock2\n\n[Dock]\nhoverGlow=yes\nshowTray=yes\n\n"
                        "[Dock2]\nhoverBounce=on\nclockStyle=digital\nshowDesktopButton=1\ndesktopPlace=left\nclockDate=no\n");
        DockSettings first(path, QStringLiteral("Dock"), true, nullptr);
        DockSettings second(path, QStringLiteral("Dock2"), true, nullptr);
        QCOMPARE(first.hoverGlow(), true);
        QCOMPARE(first.showTray(), true);
        QCOMPARE(first.hoverBounce(), false);
        QCOMPARE(first.clockStyle(), QStringLiteral("analogue"));
        QCOMPARE(first.showDesktopButton(), false);
        QCOMPARE(first.clockDate(), true);
        QCOMPARE(second.hoverGlow(), false);
        QCOMPARE(second.showTray(), false);
        QCOMPARE(second.hoverBounce(), true);
        QCOMPARE(second.clockStyle(), QStringLiteral("digital"));
        QCOMPARE(second.showDesktopButton(), true);
        QCOMPARE(second.desktopPlace(), QStringLiteral("left"));
        QCOMPARE(second.clockDate(), false);
    }

    /** <summary>A second dock whose part is missing takes the defaults for every new key.</summary> */
    void secondDockWithNoPartTakesDefaults()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        writeText(path, "[Dock]\nhoverGlow=yes\n");
        DockSettings second(path, QStringLiteral("Dock2"), true, nullptr);
        QCOMPARE(second.hoverGlow(), false);
        QCOMPARE(second.clockDate(), true);
        QCOMPARE(second.trayPlace(), QStringLiteral("right"));
    }

    /** <summary>A second dock reloads its own part from a hand edited file, and cleans its values by the same rules.</summary> */
    void secondDockReloadsItsOwnPart()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        writeText(path, "[Dock]\nhoverGlow=no\n\n[Dock2]\nhoverGlow=no\n");
        DockSettings first(path, QStringLiteral("Dock"), true, nullptr);
        DockSettings second(path, QStringLiteral("Dock2"), true, nullptr);
        QSignalSpy firstSpy(&first, &DockSettings::hoverGlowChanged);
        QSignalSpy secondSpy(&second, &DockSettings::hoverGlowChanged);
        writeText(path, "[Dock]\nhoverGlow=no\n\n[Dock2]\nhoverGlow=ON\ntrayPlace=LEFT\nnotificationsPlace=nowhere\n"
                        "# padding\n" + QByteArray(300, '#') + "\n");
        first.reload();
        second.reload();
        QCOMPARE(first.hoverGlow(), false);
        QCOMPARE(firstSpy.count(), 0);
        QCOMPARE(second.hoverGlow(), true);
        QCOMPARE(secondSpy.count(), 1);
        QCOMPARE(second.trayPlace(), QStringLiteral("left"));
        QCOMPARE(second.notificationsPlace(), QStringLiteral("right"));
    }

    /** <summary>A second dock that may not write (the store found the file must not be written) saves nothing.</summary> */
    void unwritableSecondDockSavesNothing()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        const QByteArray before = "[Dock2]\nhoverGlow=no\n";
        writeText(path, before);
        {
            DockSettings second(path, QStringLiteral("Dock2"), false, nullptr);
            second.setHoverGlow(true);
            second.setShowTray(true);
            QCOMPARE(second.hoverGlow(), true);
        }
        QCOMPARE(readText(path), before);
    }

    /** <summary>Defaults puts the glow and the hop back to off, and announces each once, but stays quiet for one already off.</summary> */
    void defaultsAnnouncesTheEffectsOnce()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        s.setHoverGlow(true);
        QSignalSpy glow(&s, &DockSettings::hoverGlowChanged);
        QSignalSpy bounce(&s, &DockSettings::hoverBounceChanged);
        s.resetSizesAndPlacement();
        QCOMPARE(s.hoverGlow(), false);
        QCOMPARE(glow.count(), 1);
        QCOMPARE(bounce.count(), 0);
    }

    /** <summary>Defaults leaves the clock on, its place, its style and the screen edge alone, and the glow still goes off.</summary> */
    void defaultsLeavesTheClockAndEdgeAlone()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        s.setShowClock(true);
        s.setClockPlace(QStringLiteral("left"));
        s.setClockStyle(QStringLiteral("digital"));
        s.setEdge(QStringLiteral("left"));
        s.setHoverGlow(true);
        s.setBaseSize(100);
        s.resetSizesAndPlacement();
        QCOMPARE(s.showClock(), true);
        QCOMPARE(s.clockPlace(), QStringLiteral("left"));
        QCOMPARE(s.clockStyle(), QStringLiteral("digital"));
        QCOMPARE(s.edge(), QStringLiteral("left"));
        QCOMPARE(s.hoverGlow(), false);
        QCOMPARE(s.baseSize(), qreal(48));
    }

    /** <summary>Defaults leaves the docklets alone after a fresh object reads the saved file, so the result is on disk and not only in memory.</summary> */
    void defaultsResultIsSaved()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        {
            DockSettings s(path);
            s.setShowTray(true);
            s.setTrayPlace(QStringLiteral("left"));
            s.setShowNotifications(true);
            s.setHoverBounce(true);
            s.resetSizesAndPlacement();
        }
        DockSettings again(path);
        QCOMPARE(again.showTray(), true);
        QCOMPARE(again.trayPlace(), QStringLiteral("left"));
        QCOMPARE(again.showNotifications(), true);
        QCOMPARE(again.hoverBounce(), false);
    }

    /** <summary>Defaults on a second dock puts its glow and hop off and leaves its docklets, and leaves the first dock's part alone.</summary> */
    void defaultsOnASecondDock()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        DockSettings first(path, QStringLiteral("Dock"), true, nullptr);
        DockSettings second(path, QStringLiteral("Dock2"), true, nullptr);
        first.setHoverGlow(true);
        second.setHoverGlow(true);
        second.setShowDesktopButton(true);
        second.setDesktopPlace(QStringLiteral("left"));
        second.resetSizesAndPlacement();
        QCOMPARE(second.hoverGlow(), false);
        QCOMPARE(second.showDesktopButton(), true);
        QCOMPARE(second.desktopPlace(), QStringLiteral("left"));
        QCOMPARE(first.hoverGlow(), true);
    }

    /** <summary>startWithSession is read more loosely: only false, 0 or empty switch it off, and no and off count as on.</summary> */
    void startWithSessionIsReadLoosely()
    {
        struct Case
        {
            const char *written;
            bool expected;
        };
        for (const Case c : {Case{"false", false}, Case{"0", false}, Case{"", false}, Case{"no", true}, Case{"off", true},
                             Case{"true", true}, Case{"1", true}}) {
            QTemporaryDir tmp;
            QVERIFY(tmp.isValid());
            const QString path = tmp.filePath(QStringLiteral("rc"));
            writeText(path, QByteArray("[Dock]\nstartWithSession=") + c.written + "\n");
            DockSettings s(path);
            QVERIFY2(s.startWithSession() == c.expected, c.written);
        }
    }
};

QTEST_APPLESS_MAIN(TstSpecDockletsSettings)
#include "tst_spec_docklets_settings.moc"
