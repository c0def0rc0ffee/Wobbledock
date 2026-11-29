/**
 * <summary>Tests for the swing key of DockSettings, written from PLAN.md section 12.5 (the first list).</summary>
 * <remarks>
 * Every test works in its own temporary folder. Files are written byte by
 * byte, as a person with an editor would, and what was stored is read back
 * either through a fresh DockSettings on the same path or by searching the
 * file's lines. The file watcher is never started, so reload is called by
 * hand. Expected defaults are written as literals so a changed default cannot
 * pass by agreeing with itself.
 * </remarks>
 */
#include <QtTest>

#include "DockSettings.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>

/** <summary>Tests for DockSettings::swing, setSwing, swingChanged, reload and resetSizesAndPlacement as they touch the swing key.</summary> */
class TstDockSettingsSwing : public QObject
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
     * <summary>Reads the whole settings file.</summary>
     * <param name="path">The settings file.</param>
     * <returns>The file's bytes, or the word unreadable.</returns>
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
     * <param name="line">The exact line, for example swing=false.</param>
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
     * <summary>Counts the lines of the file that begin with swing=.</summary>
     * <param name="path">The settings file.</param>
     * <returns>How many swing lines there are.</returns>
     */
    static int swingLines(const QString &path)
    {
        int n = 0;
        const QList<QByteArray> lines = readFile(path).split('\n');
        for (const QByteArray &l : lines) {
            if (l.startsWith("swing="))
                ++n;
        }
        return n;
    }

private Q_SLOTS:

    /** <summary>Default: with no file at all, the first run has swing on.</summary> */
    void firstRunDefaultIsOn()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        DockSettings s(dir.filePath("wobbledockrc"));
        QCOMPARE(s.swing(), true);
    }

    /** <summary>data for the eight words, in several letter cases and with white space around them.</summary> */
    void wordsAreReadIgnoringCaseAndWhiteSpace_data()
    {
        QTest::addColumn<QByteArray>("raw");
        QTest::addColumn<bool>("expected");

        const struct {
            const char *word;
            bool on;
        } words[] = {{"true", true}, {"yes", true}, {"on", true}, {"1", true},
                     {"false", false}, {"no", false}, {"off", false}, {"0", false}};
        const struct {
            const char *name;
            const char *before;
            const char *after;
        } pads[] = {{"bare", "", ""},
                    {"spaces", "  ", "   "},
                    {"tabs", "\t", "\t\t"},
                    {"mixed", " \t ", "\t "}};

        for (const auto &w : words) {
            const QByteArray lower = QByteArray(w.word).toLower();
            QByteArray title = lower;
            title[0] = QByteArray(1, lower[0]).toUpper()[0];
            QByteArray alternating = lower;
            for (int i = 0; i < alternating.size(); i += 2)
                alternating[i] = QByteArray(1, lower[i]).toUpper()[0];
            const QByteArray cases[] = {lower, lower.toUpper(), title, alternating};
            for (const QByteArray &c : cases) {
                for (const auto &p : pads) {
                    const QByteArray raw = QByteArray(p.before) + c + QByteArray(p.after);
                    const QByteArray name = c + " " + p.name;
                    QTest::newRow(name.constData()) << raw << w.on;
                }
            }
        }
    }

    /** <summary>Reading: true, yes, on and 1 mean on; false, no, off and 0 mean off, ignoring letter case and surrounding white space.</summary> */
    void wordsAreReadIgnoringCaseAndWhiteSpace()
    {
        QFETCH(QByteArray, raw);
        QFETCH(bool, expected);
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        writeFile(path, "swing=" + raw + "\n");
        DockSettings s(path);
        QCOMPARE(s.swing(), expected);
    }

    /** <summary>data for values that mean the default, which is on.</summary> */
    void otherTextMeansDefaultOn_data()
    {
        QTest::addColumn<QByteArray>("body");
        QTest::newRow("missing key") << QByteArray("baseSize=64\n");
        QTest::newRow("empty value") << QByteArray("swing=\n");
        QTest::newRow("spaces only") << QByteArray("swing=    \n");
        QTest::newRow("tabs only") << QByteArray("swing=\t\t\n");
        QTest::newRow("maybe") << QByteArray("swing=maybe\n");
        QTest::newRow("two") << QByteArray("swing=2\n");
        QTest::newRow("truee") << QByteArray("swing=truee\n");
        QTest::newRow("yes please") << QByteArray("swing=yes please\n");
        QTest::newRow("minus one") << QByteArray("swing=-1\n");
        QTest::newRow("zero zero") << QByteArray("swing=00\n");
    }

    /** <summary>Reading: a missing key, an empty value, white space only or any other text means the default, which is on.</summary> */
    void otherTextMeansDefaultOn()
    {
        QFETCH(QByteArray, body);
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        writeFile(path, body);
        DockSettings s(path);
        QCOMPARE(s.swing(), true);
    }

    /** <summary>Reading: unrecognised text on a file that otherwise says off does not leave the setting off, since the default is on.</summary> */
    void otherTextOverridesNothingElse()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        writeFile(path, "baseSize=64\nswing=maybe\nmode=front\n");
        DockSettings s(path);
        QCOMPARE(s.swing(), true);
        QCOMPARE(s.baseSize(), 64.0);
        QCOMPARE(s.mode(), QStringLiteral("front"));
    }

    /** <summary>data for the file rewrite on construction.</summary> */
    void fileIsRewrittenAsTrueOrFalse_data()
    {
        QTest::addColumn<QByteArray>("body");
        QTest::addColumn<QByteArray>("line");
        QTest::newRow("OFF") << QByteArray("swing=OFF\n") << QByteArray("swing=false");
        QTest::newRow("No padded") << QByteArray("swing=\t No \n") << QByteArray("swing=false");
        QTest::newRow("0") << QByteArray("swing=0\n") << QByteArray("swing=false");
        QTest::newRow("false") << QByteArray("swing=false\n") << QByteArray("swing=false");
        QTest::newRow("ON") << QByteArray("swing=ON\n") << QByteArray("swing=true");
        QTest::newRow("Yes padded") << QByteArray("swing= Yes\t\n") << QByteArray("swing=true");
        QTest::newRow("1") << QByteArray("swing=1\n") << QByteArray("swing=true");
        QTest::newRow("true") << QByteArray("swing=true\n") << QByteArray("swing=true");
        QTest::newRow("maybe") << QByteArray("swing=maybe\n") << QByteArray("swing=true");
        QTest::newRow("empty") << QByteArray("swing=\n") << QByteArray("swing=true");
        QTest::newRow("missing") << QByteArray("baseSize=64\n") << QByteArray("swing=true");
    }

    /** <summary>Storing: on construction the file is rewritten with the value as swing=true or swing=false, with exactly one swing line and none of the original text left.</summary> */
    void fileIsRewrittenAsTrueOrFalse()
    {
        QFETCH(QByteArray, body);
        QFETCH(QByteArray, line);
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        writeFile(path, body);
        DockSettings s(path);
        QVERIFY2(hasLine(path, line), readFile(path).constData());
        QCOMPARE(swingLines(path), 1);
    }

    /** <summary>Storing: a first run with no file creates one that says swing=true.</summary> */
    void firstRunWritesSwingTrue()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        DockSettings s(path);
        QVERIFY2(hasLine(path, "swing=true"), readFile(path).constData());
    }

    /** <summary>Reload: a reload does not write the file, so a hand edit that is left in its own text stays byte for byte as it was.</summary> */
    void reloadDoesNotWriteTheFile()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        writeFile(path, "swing=true\n");
        DockSettings s(path);

        const QByteArray edited = "[Dock]\nswing=  OFF\t\n";
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
        f.write(edited);
        f.close();

        s.reload();
        QCOMPARE(s.swing(), false);
        QCOMPARE(readFile(path), edited);

        s.reload();
        QCOMPARE(readFile(path), edited);
    }

    /** <summary>Setter: setSwing saves at once, so a fresh object on the same path reads the new value back, both ways, and the file says swing=false or swing=true.</summary> */
    void setterSavesByItself()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        DockSettings s(path);

        s.setSwing(false);
        QCOMPARE(s.swing(), false);
        QVERIFY2(hasLine(path, "swing=false"), readFile(path).constData());
        {
            DockSettings fresh(path);
            QCOMPARE(fresh.swing(), false);
        }

        s.setSwing(true);
        QCOMPARE(s.swing(), true);
        QVERIFY2(hasLine(path, "swing=true"), readFile(path).constData());
        {
            DockSettings fresh(path);
            QCOMPARE(fresh.swing(), true);
        }
    }

    /** <summary>Setter: setSwing saves only on a real change, so setting the value it already has leaves the file untouched.</summary> */
    void setterWritesNothingWhenUnchanged()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        DockSettings s(path);

        const QByteArray marker = "[Dock]\nswing=true\n# left by an editor\n";
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
        f.write(marker);
        f.close();

        s.setSwing(true);
        QCOMPARE(readFile(path), marker);
    }

    /** <summary>Setter: setSwing announces exactly once on a real change, in either direction, and not at all when the value is unchanged.</summary> */
    void setterAnnouncesOnceOnRealChangeOnly()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        DockSettings s(dir.filePath("wobbledockrc"));
        QSignalSpy spy(&s, &DockSettings::swingChanged);

        s.setSwing(true);
        QCOMPARE(spy.count(), 0);

        s.setSwing(false);
        QCOMPARE(spy.count(), 1);
        s.setSwing(false);
        QCOMPARE(spy.count(), 1);

        s.setSwing(true);
        QCOMPARE(spy.count(), 2);
        s.setSwing(true);
        QCOMPARE(spy.count(), 2);
    }

    /** <summary>data for reloads where the value in the file differs from the one held.</summary> */
    void reloadAnnouncesOnceWhenValueDiffers_data()
    {
        QTest::addColumn<QByteArray>("first");
        QTest::addColumn<QByteArray>("second");
        QTest::addColumn<bool>("expectedAfter");
        QTest::newRow("true to false") << QByteArray("true") << QByteArray("false") << false;
        QTest::newRow("on to OFF") << QByteArray("on") << QByteArray(" OFF ") << false;
        QTest::newRow("false to true") << QByteArray("false") << QByteArray("true") << true;
        QTest::newRow("0 to Yes") << QByteArray("0") << QByteArray("\tYes") << true;
        QTest::newRow("off to other text, meaning on") << QByteArray("off") << QByteArray("maybe") << true;
        QTest::newRow("off to empty, meaning on") << QByteArray("off") << QByteArray("") << true;
    }

    /** <summary>Reload: announces swingChanged exactly once when the value in the file differs, and a second reload of the same file announces nothing more.</summary> */
    void reloadAnnouncesOnceWhenValueDiffers()
    {
        QFETCH(QByteArray, first);
        QFETCH(QByteArray, second);
        QFETCH(bool, expectedAfter);
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        writeFile(path, "swing=" + first + "\n");
        DockSettings s(path);
        QSignalSpy spy(&s, &DockSettings::swingChanged);

        writeFile(path, "swing=" + second + "\n");
        s.reload();
        QCOMPARE(s.swing(), expectedAfter);
        QCOMPARE(spy.count(), 1);

        s.reload();
        QCOMPARE(spy.count(), 1);
    }

    /** <summary>data for reloads where the value does not differ.</summary> */
    void reloadAnnouncesNothingWhenValueSame_data()
    {
        QTest::addColumn<QByteArray>("first");
        QTest::addColumn<QByteArray>("second");
        QTest::newRow("untouched true") << QByteArray("true") << QByteArray("true");
        QTest::newRow("untouched false") << QByteArray("false") << QByteArray("false");
        QTest::newRow("no to off, text changes meaning does not") << QByteArray("no") << QByteArray("off");
        QTest::newRow("0 to FALSE") << QByteArray("0") << QByteArray(" FALSE\t");
        QTest::newRow("yes to 1") << QByteArray("yes") << QByteArray("1");
        QTest::newRow("on to padded True") << QByteArray("on") << QByteArray("\t True ");
        QTest::newRow("on to other text, both mean on") << QByteArray("on") << QByteArray("yes please");
        QTest::newRow("on to empty, both mean on") << QByteArray("on") << QByteArray("");
    }

    /** <summary>Reload: announces nothing when the meaning is unchanged, including when the text changes but the meaning does not.</summary> */
    void reloadAnnouncesNothingWhenValueSame()
    {
        QFETCH(QByteArray, first);
        QFETCH(QByteArray, second);
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        writeFile(path, "swing=" + first + "\n");
        DockSettings s(path);
        const bool before = s.swing();
        QSignalSpy spy(&s, &DockSettings::swingChanged);

        writeFile(path, "swing=" + second + "\n");
        s.reload();
        QCOMPARE(s.swing(), before);
        QCOMPARE(spy.count(), 0);
    }

    /** <summary>Reload: reading back the file the setter just wrote announces nothing.</summary> */
    void reloadAfterOwnWriteAnnouncesNothing()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        DockSettings s(dir.filePath("wobbledockrc"));
        s.setSwing(false);
        QSignalSpy spy(&s, &DockSettings::swingChanged);
        s.reload();
        QCOMPARE(s.swing(), false);
        QCOMPARE(spy.count(), 0);
    }

    /** <summary>Defaults button: resetSizesAndPlacement puts swing back to on from off, announces that once and saves it.</summary> */
    void resetPutsSwingBackToOnAndAnnouncesOnce()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        writeFile(path, "swing=off\nbaseSize=64\nmode=front\n");
        DockSettings s(path);
        QCOMPARE(s.swing(), false);
        QSignalSpy spy(&s, &DockSettings::swingChanged);

        s.resetSizesAndPlacement();
        QCOMPARE(s.swing(), true);
        QCOMPARE(spy.count(), 1);
        QVERIFY2(hasLine(path, "swing=true"), readFile(path).constData());
        DockSettings fresh(path);
        QCOMPARE(fresh.swing(), true);

        s.resetSizesAndPlacement();
        QCOMPARE(spy.count(), 1);
    }

    /** <summary>Defaults button: resetSizesAndPlacement announces nothing about swing when it was already on.</summary> */
    void resetAnnouncesNothingWhenAlreadyOn()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        writeFile(path, "swing=true\nbaseSize=64\n");
        DockSettings s(path);
        QSignalSpy spy(&s, &DockSettings::swingChanged);
        s.resetSizesAndPlacement();
        QCOMPARE(s.swing(), true);
        QCOMPARE(spy.count(), 0);
    }

    /** <summary>Defaults button: the sizes and placement still go back to their defaults at the same time as swing, and the file keeps swing=true.</summary> */
    void resetStillResetsTheSizesAlongWithSwing()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        writeFile(path, "swing=no\nbaseSize=64\nmode=front\nedge=top\n");
        DockSettings s(path);
        QCOMPARE(s.baseSize(), 64.0);
        s.resetSizesAndPlacement();
        QCOMPARE(s.baseSize(), 48.0);
        QCOMPARE(s.mode(), QStringLiteral("reserve"));
        // The edge is left where it was, since 3.2.0 (PLAN.md section 22.7).
        QCOMPARE(s.edge(), QStringLiteral("top"));
        QCOMPARE(s.swing(), true);
    }

    /** <summary>Existing keys: a file with swing off and other keys set reads them all, and changing swing through the setter leaves the other keys as they were, in memory and in the file.</summary> */
    void existingKeysAreNotDisturbed()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        writeFile(path, "baseSize=64\nmode=front\nedge=top\nswing=off\n");
        DockSettings s(path);
        QCOMPARE(s.baseSize(), 64.0);
        QCOMPARE(s.mode(), QStringLiteral("front"));
        QCOMPARE(s.edge(), QStringLiteral("top"));
        QCOMPARE(s.swing(), false);

        s.setSwing(true);
        QCOMPARE(s.baseSize(), 64.0);
        QCOMPARE(s.mode(), QStringLiteral("front"));
        QCOMPARE(s.edge(), QStringLiteral("top"));
        QVERIFY(hasLine(path, "baseSize=64"));
        QVERIFY(hasLine(path, "mode=front"));
        QVERIFY(hasLine(path, "edge=top"));
        QVERIFY(hasLine(path, "swing=true"));

        DockSettings fresh(path);
        QCOMPARE(fresh.baseSize(), 64.0);
        QCOMPARE(fresh.mode(), QStringLiteral("front"));
        QCOMPARE(fresh.edge(), QStringLiteral("top"));
        QCOMPARE(fresh.swing(), true);
    }

    /** <summary>Existing keys: changing other keys leaves swing alone and does not announce swingChanged.</summary> */
    void otherSettersDoNotTouchSwing()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        writeFile(path, "swing=off\n");
        DockSettings s(path);
        QSignalSpy spy(&s, &DockSettings::swingChanged);
        s.setBaseSize(72.0);
        s.setMode(QStringLiteral("front"));
        s.setEdge(QStringLiteral("top"));
        QCOMPARE(s.swing(), false);
        QCOMPARE(spy.count(), 0);
        QVERIFY(hasLine(path, "swing=false"));
        DockSettings fresh(path);
        QCOMPARE(fresh.swing(), false);
    }

    /** <summary>Other change signals: setSwing announces swingChanged only, and none of the other eight change signals fire.</summary> */
    void setterDoesNotAnnounceOtherSignals()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        DockSettings s(dir.filePath("wobbledockrc"));
        QSignalSpy launchers(&s, &DockSettings::launchersChanged);
        QSignalSpy base(&s, &DockSettings::baseSizeChanged);
        QSignalSpy max(&s, &DockSettings::maxSizeChanged);
        QSignalSpy spread(&s, &DockSettings::spreadChanged);
        QSignalSpy start(&s, &DockSettings::startWithSessionChanged);
        QSignalSpy mode(&s, &DockSettings::modeChanged);
        QSignalSpy edge(&s, &DockSettings::edgeChanged);
        QSignalSpy screen(&s, &DockSettings::screenChanged);
        QSignalSpy swing(&s, &DockSettings::swingChanged);

        s.setSwing(false);
        QCOMPARE(swing.count(), 1);
        QCOMPARE(launchers.count() + base.count() + max.count() + spread.count() + start.count() + mode.count()
                     + edge.count() + screen.count(),
                 0);
    }

    /** <summary>Other change signals: a reload that changes only swing announces swingChanged only.</summary> */
    void reloadOfSwingAloneAnnouncesOnlySwing()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        writeFile(path, "baseSize=64\nmode=front\nedge=top\nswing=on\n");
        DockSettings s(path);
        QSignalSpy base(&s, &DockSettings::baseSizeChanged);
        QSignalSpy max(&s, &DockSettings::maxSizeChanged);
        QSignalSpy mode(&s, &DockSettings::modeChanged);
        QSignalSpy edge(&s, &DockSettings::edgeChanged);
        QSignalSpy screen(&s, &DockSettings::screenChanged);
        QSignalSpy swing(&s, &DockSettings::swingChanged);

        writeFile(path, "baseSize=64\nmode=front\nedge=top\nswing=off\n");
        s.reload();
        QCOMPARE(swing.count(), 1);
        QCOMPARE(base.count() + max.count() + mode.count() + edge.count() + screen.count(), 0);
    }
};

QTEST_APPLESS_MAIN(TstDockSettingsSwing)
#include "tst_docksettings_swing.moc"
