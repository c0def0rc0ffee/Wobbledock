/**
 * <summary>Tests for the three placement keys of DockSettings: mode, edge and screen, written from PLAN.md section 11.3.</summary>
 * <remarks>
 * Every test works in its own temporary folder. Files are written byte by
 * byte, as a person with an editor would, and what was stored is read back
 * either through a fresh DockSettings on the same path or by searching the
 * file's lines. The file watcher is never started, so reload is called by
 * hand. Defaults are written as literal strings so a changed default cannot
 * pass by agreeing with itself.
 * </remarks>
 */
#include <QtTest>

#include "DockSettings.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>

/** <summary>Tests for DockSettings::mode, edge and screen.</summary> */
class TstDockSettingsPlacement : public QObject
{
    Q_OBJECT

    /**
     * <summary>Writes the settings file the way an editor would.</summary>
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
     * <summary>Reads the whole settings file.</summary>
     * <param name="path">The settings file.</param>
     * <returns>The file's bytes.</returns>
     */
    static QByteArray readFile(const QString &path)
    {
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly))
            return QByteArray("unreadable");
        return f.readAll();
    }

    /**
     * <summary>Says whether the file has a line exactly equal to the given text.</summary>
     * <param name="path">The settings file.</param>
     * <param name="line">The exact line, for example mode=front.</param>
     * <returns>True when some line matches exactly.</returns>
     */
    static bool hasLine(const QString &path, const QByteArray &line)
    {
        const QList<QByteArray> lines = readFile(path).split('\n');
        for (const QByteArray &l : lines) {
            if (l == line || l == line + '\r')
                return true;
        }
        return false;
    }

    /**
     * <summary>Calls the setter for a named key.</summary>
     * <param name="s">The settings.</param>
     * <param name="key">mode, edge or screen.</param>
     * <param name="value">The argument to pass.</param>
     */
    static void callSetter(DockSettings &s, const QString &key, const QString &value)
    {
        if (key == QLatin1String("mode"))
            s.setMode(value);
        else if (key == QLatin1String("edge"))
            s.setEdge(value);
        else
            s.setScreen(value);
    }

    /**
     * <summary>Reads the getter for a named key.</summary>
     * <param name="s">The settings.</param>
     * <param name="key">mode, edge or screen.</param>
     * <returns>The current value.</returns>
     */
    static QString getter(const DockSettings &s, const QString &key)
    {
        if (key == QLatin1String("mode"))
            return s.mode();
        if (key == QLatin1String("edge"))
            return s.edge();
        return s.screen();
    }

    /**
     * <summary>Builds the string based signal name for a key.</summary>
     * <param name="key">mode, edge or screen.</param>
     * <returns>The signal text for QSignalSpy.</returns>
     */
    static QByteArray signalFor(const QString &key) { return "2" + key.toLatin1() + "Changed()"; }

private Q_SLOTS:
    /** <summary>Defaults on a first run with no file: reserve, bottom and empty.</summary> */
    void defaults_onFirstRun()
    {
        QTemporaryDir dir;
        DockSettings s(dir.filePath(QStringLiteral("wobbledockrc")));
        QCOMPARE(s.mode(), QStringLiteral("reserve"));
        QCOMPARE(s.edge(), QStringLiteral("bottom"));
        QCOMPARE(s.screen(), QString());
        QVERIFY(s.screen().isEmpty());
    }

    /** <summary>Each allowed value of mode and edge loads as itself.</summary> */
    void allowedValues_load_data()
    {
        QTest::addColumn<QString>("key");
        QTest::addColumn<QString>("value");
        QTest::newRow("mode reserve") << "mode" << "reserve";
        QTest::newRow("mode front") << "mode" << "front";
        QTest::newRow("mode autohide") << "mode" << "autohide";
        QTest::newRow("mode behind") << "mode" << "behind";
        QTest::newRow("edge bottom") << "edge" << "bottom";
        QTest::newRow("edge top") << "edge" << "top";
    }
    void allowedValues_load()
    {
        QFETCH(QString, key);
        QFETCH(QString, value);
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        writeFile(path, key.toLatin1() + "=" + value.toLatin1() + "\n");
        DockSettings s(path);
        QCOMPARE(getter(s, key), value);
    }

    /** <summary>Mode and edge ignore letter case and surrounding spaces on load, so " Front " means front.</summary> */
    void caseFoldingAndTrimming_onLoad_data()
    {
        QTest::addColumn<QString>("key");
        QTest::addColumn<QByteArray>("raw");
        QTest::addColumn<QString>("expected");
        QTest::newRow("mode spaces and capital") << "mode" << QByteArray(" Front ") << "front";
        QTest::newRow("mode upper") << "mode" << QByteArray("FRONT") << "front";
        QTest::newRow("mode behind mixed") << "mode" << QByteArray(" Behind ") << "behind";
        QTest::newRow("mode mixed") << "mode" << QByteArray("AutoHide") << "autohide";
        QTest::newRow("mode padded upper") << "mode" << QByteArray("   RESERVE   ") << "reserve";
        QTest::newRow("edge upper") << "edge" << QByteArray("TOP") << "top";
        QTest::newRow("edge padded mixed") << "edge" << QByteArray("  Top  ") << "top";
        QTest::newRow("edge padded bottom") << "edge" << QByteArray(" BOTTOM ") << "bottom";
    }
    void caseFoldingAndTrimming_onLoad()
    {
        QFETCH(QString, key);
        QFETCH(QByteArray, raw);
        QFETCH(QString, expected);
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        writeFile(path, key.toLatin1() + "=" + raw + "\n");
        DockSettings s(path);
        QCOMPARE(getter(s, key), expected);
    }

    /** <summary>Mode and edge setters ignore letter case and surrounding spaces, and the getter returns the cleaned word.</summary> */
    void caseFoldingAndTrimming_throughSetters_data()
    {
        QTest::addColumn<QString>("key");
        QTest::addColumn<QString>("argument");
        QTest::addColumn<QString>("expected");
        QTest::newRow("mode spaces and capital") << "mode" << " Front " << "front";
        QTest::newRow("mode upper") << "mode" << "AUTOHIDE" << "autohide";
        QTest::newRow("edge spaces and capital") << "edge" << " Top " << "top";
        QTest::newRow("edge upper") << "edge" << "TOP" << "top";
    }
    void caseFoldingAndTrimming_throughSetters()
    {
        QFETCH(QString, key);
        QFETCH(QString, argument);
        QFETCH(QString, expected);
        QTemporaryDir dir;
        DockSettings s(dir.filePath(QStringLiteral("wobbledockrc")));
        callSetter(s, key, argument);
        QCOMPARE(getter(s, key), expected);
    }

    /** <summary>A missing key, an empty value, spaces only or unknown text gives the default for mode and edge, on load.</summary> */
    void modeAndEdge_defaultOnBadInput_data()
    {
        QTest::addColumn<QString>("key");
        QTest::addColumn<QByteArray>("body");
        QTest::addColumn<QString>("expected");
        const QByteArray other = "baseSize=64\n";
        QTest::newRow("mode missing") << "mode" << other << "reserve";
        QTest::newRow("mode empty") << "mode" << QByteArray("mode=\n") << "reserve";
        QTest::newRow("mode spaces only") << "mode" << QByteArray("mode=    \n") << "reserve";
        QTest::newRow("mode unknown") << "mode" << QByteArray("mode=sideways\n") << "reserve";
        QTest::newRow("mode near miss") << "mode" << QByteArray("mode=fronts\n") << "reserve";
        QTest::newRow("edge missing") << "edge" << other << "bottom";
        QTest::newRow("edge empty") << "edge" << QByteArray("edge=\n") << "bottom";
        QTest::newRow("edge spaces only") << "edge" << QByteArray("edge=    \n") << "bottom";
        // "left" was the unknown word here until 3.2.0 made it a real edge.
        QTest::newRow("edge unknown") << "edge" << QByteArray("edge=middle\n") << "bottom";
        QTest::newRow("edge near miss") << "edge" << QByteArray("edge=tops\n") << "bottom";
    }
    void modeAndEdge_defaultOnBadInput()
    {
        QFETCH(QString, key);
        QFETCH(QByteArray, body);
        QFETCH(QString, expected);
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        writeFile(path, body);
        DockSettings s(path);
        QCOMPARE(getter(s, key), expected);
    }

    /** <summary>Unknown text and spaces only passed to the mode and edge setters mean the default.</summary> */
    void modeAndEdge_setterBadInputMeansDefault_data()
    {
        QTest::addColumn<QString>("key");
        QTest::addColumn<QString>("argument");
        QTest::addColumn<QString>("expected");
        QTest::newRow("mode unknown") << "mode" << "sideways" << "reserve";
        QTest::newRow("mode empty") << "mode" << "" << "reserve";
        QTest::newRow("mode spaces only") << "mode" << "   " << "reserve";
        QTest::newRow("edge unknown") << "edge" << "middle" << "bottom";
        QTest::newRow("edge empty") << "edge" << "" << "bottom";
        QTest::newRow("edge spaces only") << "edge" << "   " << "bottom";
    }
    void modeAndEdge_setterBadInputMeansDefault()
    {
        QFETCH(QString, key);
        QFETCH(QString, argument);
        QFETCH(QString, expected);
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        writeFile(path, "mode=autohide\nedge=top\n");
        DockSettings s(path);
        callSetter(s, key, argument);
        QCOMPARE(getter(s, key), expected);
        DockSettings fresh(path);
        QCOMPARE(getter(fresh, key), expected);
    }

    /** <summary>Screen keeps letter case, is trimmed, and keeps text that names no real screen, on load.</summary> */
    void screen_keptAsWritten_data()
    {
        QTest::addColumn<QByteArray>("raw");
        QTest::addColumn<QString>("expected");
        QTest::newRow("plain") << QByteArray("DP-1") << "DP-1";
        QTest::newRow("lower case kept") << QByteArray("dp-1") << "dp-1";
        QTest::newRow("mixed case kept") << QByteArray("HDMI-A-2") << "HDMI-A-2";
        QTest::newRow("trimmed") << QByteArray("  DP-1  ") << "DP-1";
        QTest::newRow("trimmed lower") << QByteArray(" dp-1 ") << "dp-1";
        QTest::newRow("names no real screen") << QByteArray("Nonexistent-99") << "Nonexistent-99";
        QTest::newRow("looks like a mode word") << QByteArray("Front") << "Front";
    }
    void screen_keptAsWritten()
    {
        QFETCH(QByteArray, raw);
        QFETCH(QString, expected);
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        writeFile(path, "screen=" + raw + "\n");
        DockSettings s(path);
        QCOMPARE(s.screen(), expected);
    }

    /** <summary>Screen: a missing key, an empty value or spaces only means empty.</summary> */
    void screen_emptyCases_data()
    {
        QTest::addColumn<QByteArray>("body");
        QTest::newRow("missing") << QByteArray("baseSize=64\n");
        QTest::newRow("empty") << QByteArray("screen=\n");
        QTest::newRow("spaces only") << QByteArray("screen=     \n");
    }
    void screen_emptyCases()
    {
        QFETCH(QByteArray, body);
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        writeFile(path, body);
        DockSettings s(path);
        QVERIFY(s.screen().isEmpty());
    }

    /** <summary>Screen setter: keeps case, trims, keeps unknown names, and turns empty or spaces only into empty.</summary> */
    void screen_throughSetter_data()
    {
        QTest::addColumn<QString>("argument");
        QTest::addColumn<QString>("expected");
        QTest::newRow("case kept") << "dp-1" << "dp-1";
        QTest::newRow("upper kept") << "DP-1" << "DP-1";
        QTest::newRow("trimmed") << "  HDMI-A-2 " << "HDMI-A-2";
        QTest::newRow("unknown kept") << "Nonexistent-99" << "Nonexistent-99";
        QTest::newRow("empty") << "" << "";
        QTest::newRow("spaces only") << "    " << "";
    }
    void screen_throughSetter()
    {
        QFETCH(QString, argument);
        QFETCH(QString, expected);
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        writeFile(path, "screen=Starting-1\n");
        DockSettings s(path);
        QCOMPARE(s.screen(), QStringLiteral("Starting-1"));
        s.setScreen(argument);
        QCOMPARE(s.screen(), expected);
        DockSettings fresh(path);
        QCOMPARE(fresh.screen(), expected);
    }

    /** <summary>The file is rewritten with cleaned values on construction: write mode=FRONT, construct, and the file says mode=front.</summary> */
    void construction_rewritesFileWithCleanedValues()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        writeFile(path, "mode=FRONT\nedge=  Top \nscreen=  DP-1  \n");
        DockSettings s(path);
        QVERIFY(hasLine(path, "mode=front"));
        QVERIFY(hasLine(path, "edge=top"));
        QVERIFY(hasLine(path, "screen=DP-1"));
        QVERIFY(!readFile(path).contains("FRONT"));
    }

    /** <summary>The file is rewritten on construction with the default in place of unknown or missing words.</summary> */
    void construction_rewritesDefaultsForBadWords()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        writeFile(path, "mode=sideways\nbaseSize=64\n");
        DockSettings s(path);
        QVERIFY(hasLine(path, "mode=reserve"));
        QVERIFY(hasLine(path, "edge=bottom"));
        QVERIFY(!readFile(path).contains("sideways"));
    }

    /** <summary>A reload does not write: the bytes of the file are identical before and after, even when untidy.</summary> */
    void reload_doesNotWrite()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        DockSettings s(path);
        writeFile(path, "mode= FRONT \nedge=TOP\nscreen=  dp-1 \n");
        const QByteArray before = readFile(path);
        s.reload();
        QCOMPARE(readFile(path), before);
        QCOMPARE(s.mode(), QStringLiteral("front"));
        QCOMPARE(s.edge(), QStringLiteral("top"));
        QCOMPARE(s.screen(), QStringLiteral("dp-1"));
    }

    /** <summary>Each setter saves by itself: a fresh object reads the value back, and the other two keys keep their values.</summary> */
    void setters_saveByThemselves_data()
    {
        QTest::addColumn<QString>("key");
        QTest::addColumn<QString>("argument");
        QTest::newRow("mode") << "mode" << "autohide";
        QTest::newRow("edge") << "edge" << "top";
        QTest::newRow("screen") << "screen" << "DP-2";
    }
    void setters_saveByThemselves()
    {
        QFETCH(QString, key);
        QFETCH(QString, argument);
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        {
            DockSettings s(path);
            callSetter(s, key, argument);
        }
        DockSettings fresh(path);
        QCOMPARE(getter(fresh, key), argument);
        if (key != QLatin1String("mode"))
            QCOMPARE(fresh.mode(), QStringLiteral("reserve"));
        if (key != QLatin1String("edge"))
            QCOMPARE(fresh.edge(), QStringLiteral("bottom"));
        if (key != QLatin1String("screen"))
            QVERIFY(fresh.screen().isEmpty());
    }

    /** <summary>A setter that changes mode or edge puts the cleaned line in the file.</summary> */
    void setters_writeCleanedLine()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        DockSettings s(path);
        s.setMode(QStringLiteral(" FRONT "));
        s.setEdge(QStringLiteral("Top"));
        QVERIFY(hasLine(path, "mode=front"));
        QVERIFY(hasLine(path, "edge=top"));
    }

    /** <summary>A setter announces exactly once on a real change and not at all when the cleaned value is unchanged.</summary> */
    void setters_announceOnlyRealChanges_data()
    {
        QTest::addColumn<QString>("key");
        QTest::addColumn<QByteArray>("initial");
        QTest::addColumn<QString>("argument");
        QTest::addColumn<int>("expectedCount");
        QTest::newRow("mode real change") << "mode" << QByteArray("mode=front\n") << "autohide" << 1;
        QTest::newRow("mode change by case and spaces") << "mode" << QByteArray("mode=front\n") << " AUTOHIDE " << 1;
        QTest::newRow("mode same word") << "mode" << QByteArray("mode=front\n") << "front" << 0;
        QTest::newRow("mode same by case") << "mode" << QByteArray("mode=front\n") << "Front" << 0;
        QTest::newRow("mode same by spaces") << "mode" << QByteArray("mode=front\n") << "  front " << 0;
        QTest::newRow("mode bad text to default when default already") << "mode" << QByteArray("mode=reserve\n") << "sideways" << 0;
        QTest::newRow("mode bad text changes to default") << "mode" << QByteArray("mode=front\n") << "sideways" << 1;
        QTest::newRow("edge real change") << "edge" << QByteArray("edge=bottom\n") << "top" << 1;
        QTest::newRow("edge same by case") << "edge" << QByteArray("edge=top\n") << "TOP" << 0;
        QTest::newRow("edge same by spaces") << "edge" << QByteArray("edge=top\n") << " top " << 0;
        QTest::newRow("screen real change") << "screen" << QByteArray("screen=DP-1\n") << "DP-2" << 1;
        QTest::newRow("screen change of case only") << "screen" << QByteArray("screen=DP-1\n") << "dp-1" << 1;
        QTest::newRow("screen same") << "screen" << QByteArray("screen=DP-1\n") << "DP-1" << 0;
        QTest::newRow("screen same after trimming") << "screen" << QByteArray("screen=DP-1\n") << "  DP-1  " << 0;
        QTest::newRow("screen to empty") << "screen" << QByteArray("screen=DP-1\n") << "" << 1;
        QTest::newRow("screen empty to empty") << "screen" << QByteArray("baseSize=64\n") << "   " << 0;
    }
    void setters_announceOnlyRealChanges()
    {
        QFETCH(QString, key);
        QFETCH(QByteArray, initial);
        QFETCH(QString, argument);
        QFETCH(int, expectedCount);
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        writeFile(path, initial);
        DockSettings s(path);
        const QByteArray signalName = signalFor(key);
        QSignalSpy spy(&s, signalName.constData());
        QVERIFY(spy.isValid());
        QSignalSpy modeSpy(&s, SIGNAL(modeChanged()));
        QSignalSpy edgeSpy(&s, SIGNAL(edgeChanged()));
        QSignalSpy screenSpy(&s, SIGNAL(screenChanged()));
        callSetter(s, key, argument);
        QCOMPARE(spy.count(), expectedCount);
        const int total = modeSpy.count() + edgeSpy.count() + screenSpy.count();
        QCOMPARE(total, expectedCount);
    }

    /** <summary>A setter given the unchanged cleaned value saves nothing: the file's bytes stay as they were.</summary> */
    void setters_unchangedValueSavesNothing_data()
    {
        QTest::addColumn<QString>("key");
        QTest::addColumn<QString>("argument");
        QTest::newRow("mode") << "mode" << "Front";
        QTest::newRow("edge") << "edge" << " TOP ";
        QTest::newRow("screen") << "screen" << "  DP-1 ";
    }
    void setters_unchangedValueSavesNothing()
    {
        QFETCH(QString, key);
        QFETCH(QString, argument);
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        writeFile(path, "mode=front\nedge=top\nscreen=DP-1\n");
        DockSettings s(path);
        writeFile(path, "mode= untidy \n");
        const QByteArray before = readFile(path);
        callSetter(s, key, argument);
        QCOMPARE(readFile(path), before);
    }

    /** <summary>A reload announces exactly the one key edited outside and none of the other two.</summary> */
    void reload_announcesOnlyTheEditedKey_data()
    {
        QTest::addColumn<QByteArray>("edited");
        QTest::addColumn<int>("modeCount");
        QTest::addColumn<int>("edgeCount");
        QTest::addColumn<int>("screenCount");
        QTest::newRow("mode only") << QByteArray("mode=autohide\nedge=top\nscreen=DP-1\n") << 1 << 0 << 0;
        QTest::newRow("edge only") << QByteArray("mode=front\nedge=bottom\nscreen=DP-1\n") << 0 << 1 << 0;
        QTest::newRow("screen only") << QByteArray("mode=front\nedge=top\nscreen=DP-3\n") << 0 << 0 << 1;
        QTest::newRow("screen case only") << QByteArray("mode=front\nedge=top\nscreen=dp-1\n") << 0 << 0 << 1;
        QTest::newRow("untouched file") << QByteArray("mode=front\nedge=top\nscreen=DP-1\n") << 0 << 0 << 0;
        QTest::newRow("mode edited to same cleaned value") << QByteArray("mode= FRONT \nedge=top\nscreen=DP-1\n") << 0 << 0 << 0;
        QTest::newRow("edge edited to same cleaned value") << QByteArray("mode=front\nedge=TOP\nscreen=DP-1\n") << 0 << 0 << 0;
        QTest::newRow("screen edited to same cleaned value") << QByteArray("mode=front\nedge=top\nscreen=  DP-1 \n") << 0 << 0 << 0;
        QTest::newRow("mode edited to bad text") << QByteArray("mode=sideways\nedge=top\nscreen=DP-1\n") << 1 << 0 << 0;
        QTest::newRow("edge key removed") << QByteArray("mode=front\nscreen=DP-1\n") << 0 << 1 << 0;
        QTest::newRow("screen key removed") << QByteArray("mode=front\nedge=top\n") << 0 << 0 << 1;
        QTest::newRow("all three") << QByteArray("mode=autohide\nedge=bottom\nscreen=\n") << 1 << 1 << 1;
    }
    void reload_announcesOnlyTheEditedKey()
    {
        QFETCH(QByteArray, edited);
        QFETCH(int, modeCount);
        QFETCH(int, edgeCount);
        QFETCH(int, screenCount);
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        writeFile(path, "mode=front\nedge=top\nscreen=DP-1\n");
        DockSettings s(path);
        QSignalSpy modeSpy(&s, &DockSettings::modeChanged);
        QSignalSpy edgeSpy(&s, &DockSettings::edgeChanged);
        QSignalSpy screenSpy(&s, &DockSettings::screenChanged);
        writeFile(path, edited);
        s.reload();
        QCOMPARE(modeSpy.count(), modeCount);
        QCOMPARE(edgeSpy.count(), edgeCount);
        QCOMPARE(screenSpy.count(), screenCount);
    }

    /** <summary>A second reload of the same edited file announces nothing more.</summary> */
    void reload_twiceAnnouncesOnce()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        DockSettings s(path);
        QSignalSpy modeSpy(&s, &DockSettings::modeChanged);
        writeFile(path, "mode=front\n");
        s.reload();
        s.reload();
        QCOMPARE(modeSpy.count(), 1);
        QCOMPARE(s.mode(), QStringLiteral("front"));
    }

    /** <summary>Existing keys such as baseSize are not disturbed by loading, setting or reloading the placement keys.</summary> */
    void existingKeys_areNotDisturbed()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        writeFile(path, "baseSize=64\nmaxSize=120\nspread=200\nmode=FRONT\nedge=Top\nscreen=DP-1\n");
        DockSettings s(path);
        QCOMPARE(s.baseSize(), 64.0);
        QCOMPARE(s.maxSize(), 120.0);
        QCOMPARE(s.spread(), 200.0);

        QSignalSpy baseSpy(&s, &DockSettings::baseSizeChanged);
        QSignalSpy maxSpy(&s, &DockSettings::maxSizeChanged);
        QSignalSpy spreadSpy(&s, &DockSettings::spreadChanged);
        s.setMode(QStringLiteral("autohide"));
        s.setEdge(QStringLiteral("bottom"));
        s.setScreen(QStringLiteral("HDMI-A-1"));
        QCOMPARE(s.baseSize(), 64.0);
        QCOMPARE(s.maxSize(), 120.0);
        QCOMPARE(s.spread(), 200.0);

        writeFile(path, "baseSize=64\nmaxSize=120\nspread=200\nmode=front\nedge=top\nscreen=\n");
        s.reload();
        QCOMPARE(s.baseSize(), 64.0);
        QCOMPARE(s.maxSize(), 120.0);
        QCOMPARE(s.spread(), 200.0);
        QCOMPARE(baseSpy.count(), 0);
        QCOMPARE(maxSpy.count(), 0);
        QCOMPARE(spreadSpy.count(), 0);

        DockSettings fresh(path);
        QCOMPARE(fresh.baseSize(), 64.0);
        QCOMPARE(fresh.maxSize(), 120.0);
        QCOMPARE(fresh.spread(), 200.0);
    }

    /** <summary>Existing keys survive a placement setter save: a fresh object still reads the old sizes.</summary> */
    void existingKeys_surviveASetterSave()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        writeFile(path, "baseSize=64\nmaxSize=120\nspread=200\n");
        {
            DockSettings s(path);
            s.setScreen(QStringLiteral("DP-1"));
        }
        DockSettings fresh(path);
        QCOMPARE(fresh.baseSize(), 64.0);
        QCOMPARE(fresh.maxSize(), 120.0);
        QCOMPARE(fresh.spread(), 200.0);
        QCOMPARE(fresh.screen(), QStringLiteral("DP-1"));
        QVERIFY(hasLine(path, "baseSize=64"));
    }
};

QTEST_APPLESS_MAIN(TstDockSettingsPlacement)
#include "tst_docksettings_placement.moc"
