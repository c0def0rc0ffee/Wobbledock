/**
 * <summary>Tests for the zoom, swingLean, swingPeriod, swingDamping and swingLimit keys of DockSettings.</summary>
 * <remarks>
 * Written from PLAN.md section 12.11 (the table of new keys and the list of
 * rules), with section 12.5 for how a yes or no is read. Every test works in
 * its own temporary folder. Files are written byte by byte, as a person with
 * an editor would. What was stored is read back through a fresh DockSettings
 * on the same path; for zoom the file's lines are also searched. The file
 * watcher is never started, so reload is called by hand. Expected defaults and
 * limits are written as plain literals so a changed constant cannot pass by
 * agreeing with itself. Numbers that are exactly representable are compared
 * with QCOMPARE; the others (0.18, 0.02, 0.6 and anything derived from them)
 * are compared with a tolerance of one part in a billion.
 * </remarks>
 */
#include <QtTest>

#include "DockSettings.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>

#include <cmath>
#include <limits>

/** <summary>Tests for the five effect keys of DockSettings, their links, reload, and the Defaults operation.</summary> */
class TstDockSettingsEffects : public QObject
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
     * <param name="line">The exact line, for example zoom=false.</param>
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
     * <summary>Compares two numbers with a tolerance of one part in a billion.</summary>
     * <param name="a">Actual value.</param>
     * <param name="b">Expected value.</param>
     * <returns>True when they agree closely.</returns>
     */
    static bool near(qreal a, qreal b) { return std::fabs(a - b) < 1e-9; }

    /**
     * <summary>Reads one of the four numbers by key name.</summary>
     * <param name="s">The settings.</param>
     * <param name="key">swingLean, swingPeriod, swingDamping or swingLimit.</param>
     * <returns>The value.</returns>
     */
    static qreal get(const DockSettings &s, const QByteArray &key)
    {
        if (key == "swingLean")
            return s.swingLean();
        if (key == "swingPeriod")
            return s.swingPeriod();
        if (key == "swingDamping")
            return s.swingDamping();
        return s.swingLimit();
    }

    /**
     * <summary>Calls one of the four number setters by key name.</summary>
     * <param name="s">The settings.</param>
     * <param name="key">swingLean, swingPeriod, swingDamping or swingLimit.</param>
     * <param name="v">The value to pass.</param>
     */
    static void set(DockSettings &s, const QByteArray &key, qreal v)
    {
        if (key == "swingLean")
            s.setSwingLean(v);
        else if (key == "swingPeriod")
            s.setSwingPeriod(v);
        else if (key == "swingDamping")
            s.setSwingDamping(v);
        else
            s.setSwingLimit(v);
    }

    /**
     * <summary>Builds a spy on the change signal of one of the five keys, by key name.</summary>
     * <param name="s">The settings.</param>
     * <param name="key">zoom, swingLean, swingPeriod, swingDamping or swingLimit.</param>
     * <returns>The spy, which counts announcements.</returns>
     */
    static QSignalSpy *spyOn(DockSettings &s, const QByteArray &key)
    {
        return new QSignalSpy(&s, QByteArray("2" + key + "Changed()").constData());
    }

private Q_SLOTS:

    // ------------------------------------------------------------ defaults

    /** <summary>Defaults: with no file at all, the first run is zoom on, 14, 700, 0.18, 16.</summary> */
    void firstRunDefaults()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        DockSettings s(dir.filePath("wobbledockrc"));
        QCOMPARE(s.zoom(), true);
        QCOMPARE(s.swingLean(), 14.0);
        QCOMPARE(s.swingPeriod(), 700.0);
        QVERIFY(near(s.swingDamping(), 0.18));
        QCOMPARE(s.swingLimit(), 16.0);
    }

    /** <summary>Limits: the seven read only limit getters return 2, 30, 300, 2000, 0.02, 0.6 and 45.</summary> */
    void limitGettersArePinned()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        DockSettings s(dir.filePath("wobbledockrc"));
        QCOMPARE(s.swingLeanMinimum(), 2.0);
        QCOMPARE(s.swingLeanMaximum(), 30.0);
        QCOMPARE(s.swingPeriodMinimum(), 300.0);
        QCOMPARE(s.swingPeriodMaximum(), 2000.0);
        QVERIFY(near(s.swingDampingMinimum(), 0.02));
        QVERIFY(near(s.swingDampingMaximum(), 0.6));
        QCOMPARE(s.swingLimitMaximum(), 45.0);
    }

    // ---------------------------------------------------------------- zoom

    /** <summary>data for the eight words, in several letter cases and with white space around them.</summary> */
    void zoomWordsAreReadIgnoringCaseAndWhiteSpace_data()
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
        } pads[] = {{"bare", "", ""}, {"spaces", "  ", "   "}, {"tabs", "\t", "\t\t"}, {"mixed", " \t ", "\t "}};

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

    /** <summary>Rule 1 and 12.5: zoom is read ignoring letter case and surrounding white space; the eight words mean on or off.</summary> */
    void zoomWordsAreReadIgnoringCaseAndWhiteSpace()
    {
        QFETCH(QByteArray, raw);
        QFETCH(bool, expected);
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        writeFile(path, "zoom=" + raw + "\n");
        QCOMPARE(DockSettings(path).zoom(), expected);
    }

    /** <summary>data for the cases that mean the default, which is on.</summary> */
    void zoomOtherTextMeansOn_data()
    {
        QTest::addColumn<QByteArray>("raw");
        QTest::newRow("empty") << QByteArray("");
        QTest::newRow("spaces only") << QByteArray("   ");
        QTest::newRow("tab only") << QByteArray("\t");
        QTest::newRow("maybe") << QByteArray("maybe");
        QTest::newRow("two") << QByteArray("2");
        QTest::newRow("truthy") << QByteArray("truthy");
        QTest::newRow("nope") << QByteArray("nope");
        QTest::newRow("word with inner space") << QByteArray("of f");
    }

    /** <summary>Rule 1: an empty value, white space only or any other text means the default, on.</summary> */
    void zoomOtherTextMeansOn()
    {
        QFETCH(QByteArray, raw);
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        writeFile(path, "zoom=" + raw + "\n");
        QCOMPARE(DockSettings(path).zoom(), true);
    }

    /** <summary>Rule 1: a missing zoom key means the default, on.</summary> */
    void zoomMissingKeyMeansOn()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        writeFile(path, "swingLean=20\n");
        QCOMPARE(DockSettings(path).zoom(), true);
    }

    /** <summary>data for how zoom is rewritten on construction.</summary> */
    void zoomIsRewrittenAsTrueOrFalse_data()
    {
        QTest::addColumn<QByteArray>("raw");
        QTest::addColumn<QByteArray>("line");
        QTest::newRow("OFF") << QByteArray("OFF") << QByteArray("zoom=false");
        QTest::newRow("  No ") << QByteArray("  No ") << QByteArray("zoom=false");
        QTest::newRow("0") << QByteArray("0") << QByteArray("zoom=false");
        QTest::newRow("Yes") << QByteArray("Yes") << QByteArray("zoom=true");
        QTest::newRow("1") << QByteArray("1") << QByteArray("zoom=true");
        QTest::newRow("on") << QByteArray(" ON ") << QByteArray("zoom=true");
        QTest::newRow("rubbish") << QByteArray("rubbish") << QByteArray("zoom=true");
        QTest::newRow("empty") << QByteArray("") << QByteArray("zoom=true");
    }

    /** <summary>Rule 1 and 12.5: zoom is stored as true or false, and the file is rewritten that way on construction.</summary> */
    void zoomIsRewrittenAsTrueOrFalse()
    {
        QFETCH(QByteArray, raw);
        QFETCH(QByteArray, line);
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        writeFile(path, "zoom=" + raw + "\n");
        { DockSettings s(path); }
        QVERIFY2(hasLine(path, line), readFile(path).constData());
    }

    /** <summary>Rule 5 for zoom: the setter saves by itself, as true or false, and a fresh object reads it back.</summary> */
    void zoomSetterSavesAtOnce()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        DockSettings s(path);
        s.setZoom(false);
        QVERIFY(hasLine(path, "zoom=false"));
        QCOMPARE(DockSettings(path).zoom(), false);
        s.setZoom(true);
        QVERIFY(hasLine(path, "zoom=true"));
        QCOMPARE(DockSettings(path).zoom(), true);
    }

    /** <summary>Rule 5 for zoom: the setter announces exactly once on a real change and not at all when unchanged.</summary> */
    void zoomSetterAnnouncesOnlyRealChanges()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        DockSettings s(dir.filePath("wobbledockrc"));
        QSignalSpy spy(&s, &DockSettings::zoomChanged);
        s.setZoom(true);
        QCOMPARE(spy.count(), 0);
        s.setZoom(false);
        QCOMPARE(spy.count(), 1);
        s.setZoom(false);
        QCOMPARE(spy.count(), 1);
        s.setZoom(true);
        QCOMPARE(spy.count(), 2);
    }

    /** <summary>Rule 5 for zoom: a reload announces once when the meaning differs, and not when only the text differs.</summary> */
    void zoomReloadAnnouncesOnMeaningOnly()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        DockSettings s(path);
        QSignalSpy spy(&s, &DockSettings::zoomChanged);

        writeFile(path, "zoom=  YES \n");
        s.reload();
        QCOMPARE(spy.count(), 0);
        QCOMPARE(s.zoom(), true);

        writeFile(path, "zoom=Off\n");
        s.reload();
        QCOMPARE(spy.count(), 1);
        QCOMPARE(s.zoom(), false);

        writeFile(path, "zoom=no\n");
        s.reload();
        QCOMPARE(spy.count(), 1);

        writeFile(path, "zoom=banana\n");
        s.reload();
        QCOMPARE(spy.count(), 2);
        QCOMPARE(s.zoom(), true);
    }

    // ------------------------------------------------- the four numbers

    /** <summary>data for load tests: key, text in the file, expected value.</summary> */
    void numbersLoadAsWrittenInsideRange_data()
    {
        QTest::addColumn<QByteArray>("key");
        QTest::addColumn<QByteArray>("text");
        QTest::addColumn<qreal>("expected");
        QTest::newRow("lean 20") << QByteArray("swingLean") << QByteArray("20") << 20.0;
        QTest::newRow("lean 7.5") << QByteArray("swingLean") << QByteArray("7.5") << 7.5;
        QTest::newRow("period 1000") << QByteArray("swingPeriod") << QByteArray("1000") << 1000.0;
        QTest::newRow("period 450.5") << QByteArray("swingPeriod") << QByteArray("450.5") << 450.5;
        QTest::newRow("damping 0.3") << QByteArray("swingDamping") << QByteArray("0.3") << 0.3;
        QTest::newRow("damping 0.05") << QByteArray("swingDamping") << QByteArray("0.05") << 0.05;
        QTest::newRow("limit 30") << QByteArray("swingLimit") << QByteArray("30") << 30.0;
        QTest::newRow("limit 44.5") << QByteArray("swingLimit") << QByteArray("44.5") << 44.5;
    }

    /** <summary>Rule 2: a value inside its range loads as written.</summary> */
    void numbersLoadAsWrittenInsideRange()
    {
        QFETCH(QByteArray, key);
        QFETCH(QByteArray, text);
        QFETCH(qreal, expected);
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        writeFile(path, key + "=" + text + "\n");
        const DockSettings s(path);
        QVERIFY2(near(get(s, key), expected), QByteArray::number(get(s, key)).constData());
    }

    /** <summary>data for out of range loads: key, text, expected cleaned value.</summary> */
    void numbersOutsideRangeLoadPulledToNearestEnd_data()
    {
        QTest::addColumn<QByteArray>("key");
        QTest::addColumn<QByteArray>("text");
        QTest::addColumn<qreal>("expected");
        QTest::newRow("lean below") << QByteArray("swingLean") << QByteArray("1") << 2.0;
        QTest::newRow("lean negative") << QByteArray("swingLean") << QByteArray("-50") << 2.0;
        QTest::newRow("lean above") << QByteArray("swingLean") << QByteArray("31") << 30.0;
        QTest::newRow("lean far above") << QByteArray("swingLean") << QByteArray("1000") << 30.0;
        QTest::newRow("period below") << QByteArray("swingPeriod") << QByteArray("299") << 300.0;
        QTest::newRow("period zero") << QByteArray("swingPeriod") << QByteArray("0") << 300.0;
        QTest::newRow("period above") << QByteArray("swingPeriod") << QByteArray("2001") << 2000.0;
        QTest::newRow("period far above") << QByteArray("swingPeriod") << QByteArray("99999") << 2000.0;
        QTest::newRow("damping below") << QByteArray("swingDamping") << QByteArray("0.01") << 0.02;
        QTest::newRow("damping negative") << QByteArray("swingDamping") << QByteArray("-1") << 0.02;
        QTest::newRow("damping above") << QByteArray("swingDamping") << QByteArray("0.61") << 0.6;
        QTest::newRow("damping far above") << QByteArray("swingDamping") << QByteArray("50") << 0.6;
        QTest::newRow("limit above") << QByteArray("swingLimit") << QByteArray("46") << 45.0;
        QTest::newRow("limit far above") << QByteArray("swingLimit") << QByteArray("1000") << 45.0;
    }

    /** <summary>Rule 2: a value below or above its range is pulled to the nearest end of the range on load.</summary> */
    void numbersOutsideRangeLoadPulledToNearestEnd()
    {
        QFETCH(QByteArray, key);
        QFETCH(QByteArray, text);
        QFETCH(qreal, expected);
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        writeFile(path, key + "=" + text + "\n");
        const DockSettings s(path);
        QVERIFY2(near(get(s, key), expected), QByteArray::number(get(s, key)).constData());
    }

    /** <summary>data for exact ends: key, text, expected.</summary> */
    void numbersExactlyAtAnEndAreKept_data()
    {
        QTest::addColumn<QByteArray>("key");
        QTest::addColumn<QByteArray>("text");
        QTest::addColumn<qreal>("expected");
        QTest::newRow("lean min") << QByteArray("swingLean") << QByteArray("2") << 2.0;
        QTest::newRow("lean max") << QByteArray("swingLean") << QByteArray("30") << 30.0;
        QTest::newRow("period min") << QByteArray("swingPeriod") << QByteArray("300") << 300.0;
        QTest::newRow("period max") << QByteArray("swingPeriod") << QByteArray("2000") << 2000.0;
        QTest::newRow("damping min") << QByteArray("swingDamping") << QByteArray("0.02") << 0.02;
        QTest::newRow("damping max") << QByteArray("swingDamping") << QByteArray("0.6") << 0.6;
        QTest::newRow("limit max") << QByteArray("swingLimit") << QByteArray("45") << 45.0;
    }

    /** <summary>Rule 2: a value exactly at either end of its range is kept, on load and through the setter.</summary> */
    void numbersExactlyAtAnEndAreKept()
    {
        QFETCH(QByteArray, key);
        QFETCH(QByteArray, text);
        QFETCH(qreal, expected);
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        writeFile(path, key + "=" + text + "\n");
        QVERIFY(near(get(DockSettings(path), key), expected));

        const QString path2 = dir.filePath("second");
        DockSettings s(path2);
        set(s, key, expected);
        QVERIFY(near(get(s, key), expected));
        QVERIFY(near(get(DockSettings(path2), key), expected));
    }

    /** <summary>data for text that is not a finite number: key, text, default.</summary> */
    void numbersThatAreNotNumbersLoadAsDefault_data()
    {
        QTest::addColumn<QByteArray>("key");
        QTest::addColumn<QByteArray>("text");
        QTest::addColumn<qreal>("expected");
        const struct {
            const char *key;
            qreal def;
        } keys[] = {{"swingLean", 14.0}, {"swingPeriod", 700.0}, {"swingDamping", 0.18}, {"swingLimit", 16.0}};
        const char *texts[] = {"", "big", "nan", "NaN", "inf", "-inf", "Infinity", "12abc"};
        for (const auto &k : keys) {
            for (const char *t : texts) {
                const QByteArray name = QByteArray(k.key) + " [" + t + "]";
                QTest::newRow(name.constData()) << QByteArray(k.key) << QByteArray(t) << k.def;
            }
        }
    }

    /** <summary>Rule 2: an empty value, or text that is not a finite number (words, nan, inf), becomes the default on load.</summary> */
    void numbersThatAreNotNumbersLoadAsDefault()
    {
        QFETCH(QByteArray, key);
        QFETCH(QByteArray, text);
        QFETCH(qreal, expected);
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        writeFile(path, key + "=" + text + "\n");
        const DockSettings s(path);
        QVERIFY2(near(get(s, key), expected), QByteArray::number(get(s, key)).constData());
    }

    /** <summary>data for a missing key: key and default.</summary> */
    void missingNumberKeyLoadsAsDefault_data()
    {
        QTest::addColumn<QByteArray>("key");
        QTest::addColumn<qreal>("expected");
        QTest::newRow("lean") << QByteArray("swingLean") << 14.0;
        QTest::newRow("period") << QByteArray("swingPeriod") << 700.0;
        QTest::newRow("damping") << QByteArray("swingDamping") << 0.18;
        QTest::newRow("limit") << QByteArray("swingLimit") << 16.0;
    }

    /** <summary>Rule 2: a missing key becomes the default, even when the other keys are present.</summary> */
    void missingNumberKeyLoadsAsDefault()
    {
        QFETCH(QByteArray, key);
        QFETCH(qreal, expected);
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        writeFile(path, "baseSize=64\nzoom=false\n");
        const DockSettings s(path);
        QVERIFY(near(get(s, key), expected));
    }

    /** <summary>data for setter clamping: key, wanted, stored.</summary> */
    void setterPullsToNearestEnd_data()
    {
        QTest::addColumn<QByteArray>("key");
        QTest::addColumn<qreal>("wanted");
        QTest::addColumn<qreal>("stored");
        QTest::newRow("lean below") << QByteArray("swingLean") << -3.0 << 2.0;
        QTest::newRow("lean above") << QByteArray("swingLean") << 1000.0 << 30.0;
        QTest::newRow("period below") << QByteArray("swingPeriod") << 10.0 << 300.0;
        QTest::newRow("period above") << QByteArray("swingPeriod") << 5000.0 << 2000.0;
        QTest::newRow("damping below") << QByteArray("swingDamping") << 0.0 << 0.02;
        QTest::newRow("damping above") << QByteArray("swingDamping") << 3.0 << 0.6;
        QTest::newRow("limit above") << QByteArray("swingLimit") << 46.0 << 45.0;
        QTest::newRow("limit far above") << QByteArray("swingLimit") << 1e9 << 45.0;
    }

    /** <summary>Rule 2: through the setter, a value outside its range is pulled to the nearest end, and the file keeps that cleaned value.</summary> */
    void setterPullsToNearestEnd()
    {
        QFETCH(QByteArray, key);
        QFETCH(qreal, wanted);
        QFETCH(qreal, stored);
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        DockSettings s(path);
        set(s, key, wanted);
        QVERIFY(near(get(s, key), stored));
        QVERIFY(near(get(DockSettings(path), key), stored));
    }

    /** <summary>data for non finite setter arguments: key, a non default starting value, the default.</summary> */
    void setterGivenNotFiniteStoresDefault_data()
    {
        QTest::addColumn<QByteArray>("key");
        QTest::addColumn<qreal>("start");
        QTest::addColumn<qreal>("def");
        QTest::addColumn<int>("which");
        const struct {
            const char *key;
            qreal start;
            qreal def;
        } keys[] = {{"swingLean", 20.0, 14.0}, {"swingPeriod", 1000.0, 700.0}, {"swingDamping", 0.3, 0.18}, {"swingLimit", 30.0, 16.0}};
        const char *names[] = {"nan", "+inf", "-inf"};
        for (const auto &k : keys) {
            for (int w = 0; w < 3; ++w) {
                const QByteArray name = QByteArray(k.key) + " " + names[w];
                QTest::newRow(name.constData()) << QByteArray(k.key) << k.start << k.def << w;
            }
        }
    }

    /** <summary>Rule 5: a setter given NaN, positive infinity or negative infinity stores the default, and saves it.</summary> */
    void setterGivenNotFiniteStoresDefault()
    {
        QFETCH(QByteArray, key);
        QFETCH(qreal, start);
        QFETCH(qreal, def);
        QFETCH(int, which);
        const qreal bad[] = {std::numeric_limits<qreal>::quiet_NaN(), std::numeric_limits<qreal>::infinity(),
                             -std::numeric_limits<qreal>::infinity()};
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        DockSettings s(path);
        set(s, key, start);
        QVERIFY(near(get(s, key), start));
        set(s, key, bad[which]);
        QVERIFY2(near(get(s, key), def), QByteArray::number(get(s, key)).constData());
        QVERIFY(near(get(DockSettings(path), key), def));
    }

    /** <summary>data for setter saving: key and a value that differs from the default.</summary> */
    void setterSavesByItself_data()
    {
        QTest::addColumn<QByteArray>("key");
        QTest::addColumn<qreal>("value");
        QTest::newRow("lean") << QByteArray("swingLean") << 22.0;
        QTest::newRow("period") << QByteArray("swingPeriod") << 1250.0;
        QTest::newRow("damping") << QByteArray("swingDamping") << 0.4;
        QTest::newRow("limit") << QByteArray("swingLimit") << 33.0;
    }

    /** <summary>Rule 5: the setter saves at once, so a fresh object reads the value back with no other setter called.</summary> */
    void setterSavesByItself()
    {
        QFETCH(QByteArray, key);
        QFETCH(qreal, value);
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        DockSettings s(path);
        set(s, key, value);
        QVERIFY(near(get(DockSettings(path), key), value));
    }

    /** <summary>data for announcements: key, a first value that changes things, and a value that cleans to the stored end.</summary> */
    void setterAnnouncesOnlyRealChanges_data()
    {
        QTest::addColumn<QByteArray>("key");
        QTest::addColumn<qreal>("changeTo");
        QTest::addColumn<qreal>("topEnd");
        QTest::addColumn<qreal>("beyondTop");
        QTest::newRow("lean") << QByteArray("swingLean") << 10.0 << 30.0 << 1000.0;
        QTest::newRow("period") << QByteArray("swingPeriod") << 1000.0 << 2000.0 << 99999.0;
        QTest::newRow("damping") << QByteArray("swingDamping") << 0.3 << 0.6 << 7.0;
        QTest::newRow("limit") << QByteArray("swingLimit") << 30.0 << 45.0 << 1000.0;
    }

    /** <summary>Rule 5: the setter announces exactly once on a real change, and not at all when the cleaned value is unchanged.</summary> */
    void setterAnnouncesOnlyRealChanges()
    {
        QFETCH(QByteArray, key);
        QFETCH(qreal, changeTo);
        QFETCH(qreal, topEnd);
        QFETCH(qreal, beyondTop);
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        DockSettings s(dir.filePath("wobbledockrc"));
        QScopedPointer<QSignalSpy> spy(spyOn(s, key));
        QVERIFY(spy->isValid());

        set(s, key, get(s, key));
        QCOMPARE(spy->count(), 0);

        set(s, key, changeTo);
        QCOMPARE(spy->count(), 1);
        set(s, key, changeTo);
        QCOMPARE(spy->count(), 1);

        set(s, key, topEnd);
        QCOMPARE(spy->count(), 2);
        set(s, key, beyondTop);
        QCOMPARE(spy->count(), 2);
        QVERIFY(near(get(s, key), topEnd));
    }

    /** <summary>Rule 5: a non finite argument that cleans to the value already held announces nothing.</summary> */
    void setterNotFiniteAtDefaultAnnouncesNothing()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        DockSettings s(dir.filePath("wobbledockrc"));
        QSignalSpy lean(&s, &DockSettings::swingLeanChanged);
        QSignalSpy period(&s, &DockSettings::swingPeriodChanged);
        QSignalSpy damping(&s, &DockSettings::swingDampingChanged);
        QSignalSpy limit(&s, &DockSettings::swingLimitChanged);
        const qreal nan = std::numeric_limits<qreal>::quiet_NaN();
        s.setSwingLean(nan);
        s.setSwingPeriod(nan);
        s.setSwingDamping(nan);
        s.setSwingLimit(nan);
        QCOMPARE(lean.count() + period.count() + damping.count() + limit.count(), 0);
    }

    // ---------------------------------------- limit and lean are linked

    /** <summary>data for load: lean text, limit text, order, expected limit.</summary> */
    void loadLimitIsNeverBelowLean_data()
    {
        QTest::addColumn<QByteArray>("lean");
        QTest::addColumn<QByteArray>("limit");
        QTest::addColumn<bool>("limitFirst");
        QTest::addColumn<qreal>("expectedLean");
        QTest::addColumn<qreal>("expectedLimit");
        for (int order = 0; order < 2; ++order) {
            const QByteArray tag = order ? " limit first" : " lean first";
            const bool lf = order;
            QTest::newRow(("20 and 10" + tag).constData()) << QByteArray("20") << QByteArray("10") << lf << 20.0 << 20.0;
            QTest::newRow(("30 and 5" + tag).constData()) << QByteArray("30") << QByteArray("5") << lf << 30.0 << 30.0;
            QTest::newRow(("20 and 25" + tag).constData()) << QByteArray("20") << QByteArray("25") << lf << 20.0 << 25.0;
            QTest::newRow(("20 and 20" + tag).constData()) << QByteArray("20") << QByteArray("20") << lf << 20.0 << 20.0;
            QTest::newRow(("14 and 16" + tag).constData()) << QByteArray("14") << QByteArray("16") << lf << 14.0 << 16.0;
            QTest::newRow(("10 and 45" + tag).constData()) << QByteArray("10") << QByteArray("45") << lf << 10.0 << 45.0;
            QTest::newRow(("lean 100 and limit 10" + tag).constData()) << QByteArray("100") << QByteArray("10") << lf << 30.0 << 30.0;
            QTest::newRow(("20 and 1000" + tag).constData()) << QByteArray("20") << QByteArray("1000") << lf << 20.0 << 45.0;
        }
    }

    /** <summary>Rule 3: on load a limit below the lean is raised to the lean, a higher one is kept, whatever the order of the two lines.</summary> */
    void loadLimitIsNeverBelowLean()
    {
        QFETCH(QByteArray, lean);
        QFETCH(QByteArray, limit);
        QFETCH(bool, limitFirst);
        QFETCH(qreal, expectedLean);
        QFETCH(qreal, expectedLimit);
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        const QByteArray l = "swingLean=" + lean + "\n";
        const QByteArray m = "swingLimit=" + limit + "\n";
        writeFile(path, limitFirst ? m + l : l + m);
        {
            const DockSettings s(path);
            QCOMPARE(s.swingLean(), expectedLean);
            QCOMPARE(s.swingLimit(), expectedLimit);
        }
        // The cleaned pair was written back, so a second object agrees.
        const DockSettings again(path);
        QCOMPARE(again.swingLean(), expectedLean);
        QCOMPARE(again.swingLimit(), expectedLimit);
    }

    /** <summary>Rule 3: setting a limit below the lean stores the lean, and announces nothing if the limit already equalled the lean.</summary> */
    void setLimitBelowLeanStoresLeanQuietlyWhenAlreadyEqual()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        DockSettings s(path);
        s.setSwingLean(20.0);
        QCOMPARE(s.swingLimit(), 20.0);
        QSignalSpy limit(&s, &DockSettings::swingLimitChanged);
        s.setSwingLimit(10.0);
        QCOMPARE(s.swingLimit(), 20.0);
        QCOMPARE(limit.count(), 0);
        QCOMPARE(DockSettings(path).swingLimit(), 20.0);
    }

    /** <summary>Rule 3: setting a limit below the lean stores the lean and announces the limit once when that is a real change.</summary> */
    void setLimitBelowLeanStoresLeanAndAnnouncesOnce()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        DockSettings s(path);
        s.setSwingLean(20.0);
        s.setSwingLimit(30.0);
        QSignalSpy limit(&s, &DockSettings::swingLimitChanged);
        QSignalSpy lean(&s, &DockSettings::swingLeanChanged);
        s.setSwingLimit(10.0);
        QCOMPARE(s.swingLimit(), 20.0);
        QCOMPARE(s.swingLean(), 20.0);
        QCOMPARE(limit.count(), 1);
        QCOMPARE(lean.count(), 0);
        QCOMPARE(DockSettings(path).swingLimit(), 20.0);
    }

    /** <summary>Rule 3: setting a limit to the lean exactly is kept.</summary> */
    void setLimitEqualToLeanIsKept()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        DockSettings s(dir.filePath("wobbledockrc"));
        s.setSwingLimit(14.0);
        QCOMPARE(s.swingLimit(), 14.0);
        QCOMPARE(s.swingLean(), 14.0);
    }

    /** <summary>Rule 3: raising the lean above the limit raises the limit with it, announces both exactly once each, and saves both.</summary> */
    void raisingLeanAboveLimitRaisesLimitAndAnnouncesBoth()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        DockSettings s(path);
        QSignalSpy lean(&s, &DockSettings::swingLeanChanged);
        QSignalSpy limit(&s, &DockSettings::swingLimitChanged);
        s.setSwingLean(20.0);
        QCOMPARE(s.swingLean(), 20.0);
        QCOMPARE(s.swingLimit(), 20.0);
        QCOMPARE(lean.count(), 1);
        QCOMPARE(limit.count(), 1);
        const DockSettings again(path);
        QCOMPARE(again.swingLean(), 20.0);
        QCOMPARE(again.swingLimit(), 20.0);
    }

    /** <summary>Rule 3: raising the lean to the very top with a lower limit raises the limit to 30 and announces both once.</summary> */
    void raisingLeanToMaximumRaisesLimit()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        DockSettings s(dir.filePath("wobbledockrc"));
        QSignalSpy lean(&s, &DockSettings::swingLeanChanged);
        QSignalSpy limit(&s, &DockSettings::swingLimitChanged);
        s.setSwingLean(1000.0);
        QCOMPARE(s.swingLean(), 30.0);
        QCOMPARE(s.swingLimit(), 30.0);
        QCOMPARE(lean.count(), 1);
        QCOMPARE(limit.count(), 1);
    }

    /** <summary>Rule 3: raising the lean but staying at or below the limit leaves the limit alone and announces only the lean.</summary> */
    void raisingLeanBelowOrAtLimitLeavesLimitAlone()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        DockSettings s(dir.filePath("wobbledockrc"));
        s.setSwingLimit(30.0);
        QSignalSpy lean(&s, &DockSettings::swingLeanChanged);
        QSignalSpy limit(&s, &DockSettings::swingLimitChanged);
        s.setSwingLean(25.0);
        QCOMPARE(s.swingLimit(), 30.0);
        QCOMPARE(lean.count(), 1);
        QCOMPARE(limit.count(), 0);
        s.setSwingLean(30.0);
        QCOMPARE(s.swingLimit(), 30.0);
        QCOMPARE(lean.count(), 2);
        QCOMPARE(limit.count(), 0);
    }

    /** <summary>Rule 3: lowering the lean never lowers the limit.</summary> */
    void loweringLeanNeverLowersLimit()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        DockSettings s(path);
        s.setSwingLean(20.0);
        QCOMPARE(s.swingLimit(), 20.0);
        QSignalSpy lean(&s, &DockSettings::swingLeanChanged);
        QSignalSpy limit(&s, &DockSettings::swingLimitChanged);
        s.setSwingLean(10.0);
        QCOMPARE(s.swingLean(), 10.0);
        QCOMPARE(s.swingLimit(), 20.0);
        QCOMPARE(lean.count(), 1);
        QCOMPARE(limit.count(), 0);
        QCOMPARE(DockSettings(path).swingLimit(), 20.0);
    }

    /** <summary>Rule 3 and the table: a limit set above 45 stores 45, and 45 is accepted exactly.</summary> */
    void limitAboveMaximumStoresMaximum()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        DockSettings s(path);
        s.setSwingLimit(45.0);
        QCOMPARE(s.swingLimit(), 45.0);
        s.setSwingLimit(60.0);
        QCOMPARE(s.swingLimit(), 45.0);
        QCOMPARE(DockSettings(path).swingLimit(), 45.0);
    }

    /** <summary>Table defaults: the default pair of 14 and 16 survives a round trip through the file.</summary> */
    void defaultPairSurvivesRoundTrip()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        { DockSettings first(path); }
        const DockSettings second(path);
        QCOMPARE(second.swingLean(), 14.0);
        QCOMPARE(second.swingLimit(), 16.0);
        { DockSettings third(path); }
        const DockSettings fourth(path);
        QCOMPARE(fourth.swingLean(), 14.0);
        QCOMPARE(fourth.swingLimit(), 16.0);
    }

    /** <summary>Rule 3 with rule 5: a limit setter given a value that is not finite stores the default, 16, which is still held to the lean when the lean is above it.</summary> */
    void limitNotFiniteIsDefaultHeldToLean()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        DockSettings s(dir.filePath("wobbledockrc"));
        s.setSwingLimit(30.0);
        s.setSwingLimit(std::numeric_limits<qreal>::quiet_NaN());
        QCOMPARE(s.swingLimit(), 16.0);

        s.setSwingLean(20.0);
        s.setSwingLimit(30.0);
        s.setSwingLimit(std::numeric_limits<qreal>::infinity());
        QCOMPARE(s.swingLimit(), 20.0);
    }

    // ------------------------------------------------ rewrite and reload

    /** <summary>Rule 4: the file is rewritten with cleaned values on construction, read back through a fresh object, and zoom as a line.</summary> */
    void fileIsRewrittenWithCleanedValuesOnConstruction()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        writeFile(path, "zoom=OFF\nswingLean=100\nswingPeriod=5\nswingDamping=9\nswingLimit=99\n");
        { DockSettings s(path); }
        QVERIFY2(hasLine(path, "zoom=false"), readFile(path).constData());
        const DockSettings again(path);
        QCOMPARE(again.zoom(), false);
        QCOMPARE(again.swingLean(), 30.0);
        QCOMPARE(again.swingPeriod(), 300.0);
        QVERIFY(near(again.swingDamping(), 0.6));
        QCOMPARE(again.swingLimit(), 45.0);
    }

    /** <summary>Rule 4: the cleaned pair is what is written when the lean in the file is above the limit in the file.</summary> */
    void rewrittenFileHoldsRaisedLimit()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        writeFile(path, "swingLean=20\nswingLimit=10\n");
        { DockSettings s(path); }
        const DockSettings again(path);
        QCOMPARE(again.swingLean(), 20.0);
        QCOMPARE(again.swingLimit(), 20.0);
    }

    /** <summary>Rule 4: a reload does not write the file, so its bytes are the same before and after, even when it announces changes.</summary> */
    void reloadDoesNotWriteTheFile()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        DockSettings s(path);
        writeFile(path, "zoom=OFF\nswingLean=100\nswingPeriod=5\nswingDamping=9\nswingLimit=99\n");
        const QByteArray before = readFile(path);
        QSignalSpy spy(&s, &DockSettings::swingLeanChanged);
        s.reload();
        QCOMPARE(spy.count(), 1);
        QCOMPARE(s.swingLean(), 30.0);
        QCOMPARE(readFile(path), before);
    }

    /** <summary>data for reload: the line to edit, then the expected announcements for zoom, lean, period, damping, limit.</summary> */
    void reloadAnnouncesExactlyTheKeysThatDiffer_data()
    {
        QTest::addColumn<QByteArray>("body");
        QTest::addColumn<QList<int>>("counts");
        QTest::newRow("untouched") << QByteArray("zoom=true\nswingLean=14\nswingPeriod=700\nswingDamping=0.18\nswingLimit=16\n")
                                   << QList<int>{0, 0, 0, 0, 0};
        QTest::newRow("zoom") << QByteArray("zoom=false\nswingLean=14\nswingPeriod=700\nswingDamping=0.18\nswingLimit=16\n")
                              << QList<int>{1, 0, 0, 0, 0};
        QTest::newRow("lean lower") << QByteArray("zoom=true\nswingLean=10\nswingPeriod=700\nswingDamping=0.18\nswingLimit=16\n")
                                    << QList<int>{0, 1, 0, 0, 0};
        QTest::newRow("lean up to limit") << QByteArray("zoom=true\nswingLean=16\nswingPeriod=700\nswingDamping=0.18\nswingLimit=16\n")
                                          << QList<int>{0, 1, 0, 0, 0};
        QTest::newRow("lean above limit") << QByteArray("zoom=true\nswingLean=20\nswingPeriod=700\nswingDamping=0.18\nswingLimit=16\n")
                                          << QList<int>{0, 1, 0, 0, 1};
        QTest::newRow("period") << QByteArray("zoom=true\nswingLean=14\nswingPeriod=1000\nswingDamping=0.18\nswingLimit=16\n")
                                << QList<int>{0, 0, 1, 0, 0};
        QTest::newRow("damping") << QByteArray("zoom=true\nswingLean=14\nswingPeriod=700\nswingDamping=0.3\nswingLimit=16\n")
                                 << QList<int>{0, 0, 0, 1, 0};
        QTest::newRow("limit") << QByteArray("zoom=true\nswingLean=14\nswingPeriod=700\nswingDamping=0.18\nswingLimit=30\n")
                               << QList<int>{0, 0, 0, 0, 1};
        QTest::newRow("same values, other text")
            << QByteArray("zoom= YES \nswingLean=14.0\nswingPeriod=700.00\nswingDamping=0.180\nswingLimit=16.0\n")
            << QList<int>{0, 0, 0, 0, 0};
        QTest::newRow("out of range lean pulled up")
            << QByteArray("zoom=true\nswingLean=500\nswingPeriod=700\nswingDamping=0.18\nswingLimit=16\n") << QList<int>{0, 1, 0, 0, 1};
        QTest::newRow("out of range period pulled")
            << QByteArray("zoom=true\nswingLean=14\nswingPeriod=1\nswingDamping=0.18\nswingLimit=16\n") << QList<int>{0, 0, 1, 0, 0};
        QTest::newRow("out of range damping pulled")
            << QByteArray("zoom=true\nswingLean=14\nswingPeriod=700\nswingDamping=-4\nswingLimit=16\n") << QList<int>{0, 0, 0, 1, 0};
        QTest::newRow("out of range limit pulled")
            << QByteArray("zoom=true\nswingLean=14\nswingPeriod=700\nswingDamping=0.18\nswingLimit=900\n") << QList<int>{0, 0, 0, 0, 1};
    }

    /** <summary>Rule 5: a reload announces exactly the keys whose cleaned value differs, once each, and none of the others.</summary> */
    void reloadAnnouncesExactlyTheKeysThatDiffer()
    {
        QFETCH(QByteArray, body);
        QFETCH(QList<int>, counts);
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        DockSettings s(path);
        const QByteArray keys[] = {"zoom", "swingLean", "swingPeriod", "swingDamping", "swingLimit"};
        QScopedPointer<QSignalSpy> spies[5];
        for (int i = 0; i < 5; ++i) {
            spies[i].reset(spyOn(s, keys[i]));
            QVERIFY(spies[i]->isValid());
        }
        writeFile(path, body);
        s.reload();
        for (int i = 0; i < 5; ++i)
            QVERIFY2(spies[i]->count() == counts[i], (keys[i] + " announced " + QByteArray::number(spies[i]->count())).constData());
    }

    /** <summary>Rule 5: reloading an untouched file, after values were set through the setters, announces nothing.</summary> */
    void reloadOfOwnWriteAnnouncesNothing()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        DockSettings s(dir.filePath("wobbledockrc"));
        s.setZoom(false);
        s.setSwingLean(22.0);
        s.setSwingPeriod(1200.0);
        s.setSwingDamping(0.35);
        s.setSwingLimit(40.0);
        QSignalSpy z(&s, &DockSettings::zoomChanged);
        QSignalSpy a(&s, &DockSettings::swingLeanChanged);
        QSignalSpy b(&s, &DockSettings::swingPeriodChanged);
        QSignalSpy c(&s, &DockSettings::swingDampingChanged);
        QSignalSpy d(&s, &DockSettings::swingLimitChanged);
        s.reload();
        QCOMPARE(z.count() + a.count() + b.count() + c.count() + d.count(), 0);
        QCOMPARE(s.swingLean(), 22.0);
        QCOMPARE(s.swingLimit(), 40.0);
    }

    /** <summary>Rule 5: a reload whose out of range text cleans to the value already held announces nothing.</summary> */
    void reloadWithTextCleaningToSameValueAnnouncesNothing()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        DockSettings s(path);
        s.setSwingLimit(45.0);
        s.setSwingLean(30.0);
        QSignalSpy a(&s, &DockSettings::swingLeanChanged);
        QSignalSpy d(&s, &DockSettings::swingLimitChanged);
        writeFile(path, "swingLean=999\nswingLimit=999\n");
        s.reload();
        QCOMPARE(a.count() + d.count(), 0);
    }

    // ----------------------------------------------------------- Defaults

    /** <summary>Rule 6: resetSizesAndPlacement puts zoom back to on and the four numbers to their defaults, each announced exactly once.</summary> */
    void resetPutsEffectsBackAndAnnouncesOnce()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        DockSettings s(path);
        s.setZoom(false);
        s.setSwingLean(20.0);
        s.setSwingPeriod(1000.0);
        s.setSwingDamping(0.3);
        s.setSwingLimit(30.0);
        QSignalSpy z(&s, &DockSettings::zoomChanged);
        QSignalSpy a(&s, &DockSettings::swingLeanChanged);
        QSignalSpy b(&s, &DockSettings::swingPeriodChanged);
        QSignalSpy c(&s, &DockSettings::swingDampingChanged);
        QSignalSpy d(&s, &DockSettings::swingLimitChanged);
        s.resetSizesAndPlacement();
        QCOMPARE(s.zoom(), true);
        QCOMPARE(s.swingLean(), 14.0);
        QCOMPARE(s.swingPeriod(), 700.0);
        QVERIFY(near(s.swingDamping(), 0.18));
        QCOMPARE(s.swingLimit(), 16.0);
        QCOMPARE(z.count(), 1);
        QCOMPARE(a.count(), 1);
        QCOMPARE(b.count(), 1);
        QCOMPARE(c.count(), 1);
        QCOMPARE(d.count(), 1);
        const DockSettings again(path);
        QCOMPARE(again.zoom(), true);
        QCOMPARE(again.swingLean(), 14.0);
        QCOMPARE(again.swingLimit(), 16.0);

        // Pressing it a second time changes nothing.
        s.resetSizesAndPlacement();
        QCOMPARE(z.count() + a.count() + b.count() + c.count() + d.count(), 5);
    }

    /** <summary>Rule 6: with everything already at its default the reset announces none of the five keys.</summary> */
    void resetAnnouncesNothingAtDefaults()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        DockSettings s(dir.filePath("wobbledockrc"));
        QSignalSpy z(&s, &DockSettings::zoomChanged);
        QSignalSpy a(&s, &DockSettings::swingLeanChanged);
        QSignalSpy b(&s, &DockSettings::swingPeriodChanged);
        QSignalSpy c(&s, &DockSettings::swingDampingChanged);
        QSignalSpy d(&s, &DockSettings::swingLimitChanged);
        s.resetSizesAndPlacement();
        QCOMPARE(z.count() + a.count() + b.count() + c.count() + d.count(), 0);
    }

    /** <summary>Rule 6: only the keys that differ are announced by the reset; the others stay silent.</summary> */
    void resetAnnouncesOnlyKeysThatChanged()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        DockSettings s(dir.filePath("wobbledockrc"));
        s.setSwingPeriod(900.0);
        s.setZoom(false);
        QSignalSpy z(&s, &DockSettings::zoomChanged);
        QSignalSpy a(&s, &DockSettings::swingLeanChanged);
        QSignalSpy b(&s, &DockSettings::swingPeriodChanged);
        QSignalSpy c(&s, &DockSettings::swingDampingChanged);
        QSignalSpy d(&s, &DockSettings::swingLimitChanged);
        s.resetSizesAndPlacement();
        QCOMPARE(z.count(), 1);
        QCOMPARE(a.count(), 0);
        QCOMPARE(b.count(), 1);
        QCOMPARE(c.count(), 0);
        QCOMPARE(d.count(), 0);
    }

    /** <summary>Rule 6: the reset leaves the pinned launchers and start with the session alone.</summary> */
    void resetLeavesLaunchersAndSessionStartAlone()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        DockSettings s(path);
        s.setLaunchers({QStringLiteral("applications:only.desktop")});
        s.setStartWithSession(false);
        s.setZoom(false);
        s.setSwingLean(25.0);
        QSignalSpy lau(&s, &DockSettings::launchersChanged);
        QSignalSpy start(&s, &DockSettings::startWithSessionChanged);
        s.resetSizesAndPlacement();
        QCOMPARE(s.launchers(), QStringList{QStringLiteral("applications:only.desktop")});
        QCOMPARE(s.startWithSession(), false);
        QCOMPARE(lau.count(), 0);
        QCOMPARE(start.count(), 0);
        const DockSettings again(path);
        QCOMPARE(again.launchers(), QStringList{QStringLiteral("applications:only.desktop")});
        QCOMPARE(again.startWithSession(), false);
    }

    // ---------------------------------------------- independence of keys

    /** <summary>Independence: the new setters leave the existing keys and their signals undisturbed.</summary> */
    void newSettersDoNotDisturbOldKeys()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        DockSettings s(path);
        s.setBaseSize(64.0);
        s.setMaxSize(120.0);
        s.setSpread(200.0);
        s.setMode(QStringLiteral("front"));
        s.setEdge(QStringLiteral("top"));
        s.setScreen(QStringLiteral("Example-1"));
        s.setSwing(false);
        QSignalSpy base(&s, &DockSettings::baseSizeChanged);
        QSignalSpy max(&s, &DockSettings::maxSizeChanged);
        QSignalSpy spread(&s, &DockSettings::spreadChanged);
        QSignalSpy mode(&s, &DockSettings::modeChanged);
        QSignalSpy edge(&s, &DockSettings::edgeChanged);
        QSignalSpy screen(&s, &DockSettings::screenChanged);
        QSignalSpy swing(&s, &DockSettings::swingChanged);

        s.setZoom(false);
        s.setSwingLean(25.0);
        s.setSwingPeriod(1500.0);
        s.setSwingDamping(0.4);
        s.setSwingLimit(40.0);

        QCOMPARE(s.baseSize(), 64.0);
        QCOMPARE(s.maxSize(), 120.0);
        QCOMPARE(s.spread(), 200.0);
        QCOMPARE(s.mode(), QStringLiteral("front"));
        QCOMPARE(s.edge(), QStringLiteral("top"));
        QCOMPARE(s.screen(), QStringLiteral("Example-1"));
        QCOMPARE(s.swing(), false);
        QCOMPARE(base.count() + max.count() + spread.count() + mode.count() + edge.count() + screen.count() + swing.count(), 0);

        const DockSettings again(path);
        QCOMPARE(again.baseSize(), 64.0);
        QCOMPARE(again.maxSize(), 120.0);
        QCOMPARE(again.spread(), 200.0);
        QCOMPARE(again.mode(), QStringLiteral("front"));
        QCOMPARE(again.edge(), QStringLiteral("top"));
        QCOMPARE(again.screen(), QStringLiteral("Example-1"));
        QCOMPARE(again.swing(), false);
    }

    /** <summary>Independence: the old setters leave the five new keys and their signals undisturbed.</summary> */
    void oldSettersDoNotDisturbNewKeys()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wobbledockrc");
        DockSettings s(path);
        s.setZoom(false);
        s.setSwingLean(25.0);
        s.setSwingPeriod(1500.0);
        s.setSwingDamping(0.4);
        s.setSwingLimit(40.0);
        QSignalSpy z(&s, &DockSettings::zoomChanged);
        QSignalSpy a(&s, &DockSettings::swingLeanChanged);
        QSignalSpy b(&s, &DockSettings::swingPeriodChanged);
        QSignalSpy c(&s, &DockSettings::swingDampingChanged);
        QSignalSpy d(&s, &DockSettings::swingLimitChanged);

        s.setBaseSize(64.0);
        s.setMaxSize(120.0);
        s.setSpread(200.0);
        s.setMode(QStringLiteral("front"));
        s.setEdge(QStringLiteral("top"));
        s.setScreen(QStringLiteral("Example-1"));
        s.setSwing(false);
        s.setLaunchers({QStringLiteral("applications:only.desktop")});
        s.setStartWithSession(false);

        QCOMPARE(s.zoom(), false);
        QCOMPARE(s.swingLean(), 25.0);
        QCOMPARE(s.swingPeriod(), 1500.0);
        QVERIFY(near(s.swingDamping(), 0.4));
        QCOMPARE(s.swingLimit(), 40.0);
        QCOMPARE(z.count() + a.count() + b.count() + c.count() + d.count(), 0);

        const DockSettings again(path);
        QCOMPARE(again.zoom(), false);
        QCOMPARE(again.swingLean(), 25.0);
        QCOMPARE(again.swingPeriod(), 1500.0);
        QVERIFY(near(again.swingDamping(), 0.4));
        QCOMPARE(again.swingLimit(), 40.0);
    }
};

QTEST_APPLESS_MAIN(TstDockSettingsEffects)
#include "tst_docksettings_effects.moc"
