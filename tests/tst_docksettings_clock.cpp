/**
 * <summary>Tests for the showClock and clockPlace keys of DockSettings.</summary>
 * <remarks>
 * Written from PLAN.md section 21.5 alone: the defaults of no and "right",
 * saving and reading back, one announcement per real change, the yes and no
 * words, the cleaning of the place word through the setter and from a hand
 * edited file, reload, what "Defaults" leaves alone, and each part of one
 * file keeping its own values. Every test works in its own temporary folder
 * and reads what was stored through a fresh DockSettings on the same path.
 * The file watcher is never started, so reload is called by hand, and each
 * rewrite of the file is made a different length from the one before it.
 * </remarks>
 */
#include <QtTest>

#include "DockSettings.h"

#include <QFile>
#include <QFileInfo>
#include <QSignalSpy>
#include <QTemporaryDir>

/** <summary>Tests for the clock keys of DockSettings.</summary> */
class TstDockSettingsClock : public QObject
{
    Q_OBJECT

    /**
     * <summary>Writes the settings file the way an editor would, with the group line first.</summary>
     * <remarks>
     * If the new content would be the same length as the file already there,
     * a comment line is added so that it never is, because the settings
     * library does not notice a file of the same size rewritten at once.
     * </remarks>
     * <param name="path">The settings file.</param>
     * <param name="body">Lines to put under the Dock group, each ending in a newline.</param>
     */
    static void writeFile(const QString &path, const QByteArray &body)
    {
        QByteArray content = "[Dock]\n" + body;
        const QFileInfo old(path);
        if (old.exists() && old.size() == content.size())
            content += "#\n";
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
        f.write(content);
        f.close();
    }

private Q_SLOTS:
    /** <summary>A fresh file gives showClock false and clockPlace "right".</summary> */
    void defaultsOnAFreshFile()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        QCOMPARE(s.showClock(), false);
        QCOMPARE(s.clockPlace(), QStringLiteral("right"));
    }

    /** <summary>A file with other keys but neither clock key gives the same defaults.</summary> */
    void defaultsWhenKeysMissing()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        writeFile(path, "baseSize=48\n");
        DockSettings s(path);
        QCOMPARE(s.showClock(), false);
        QCOMPARE(s.clockPlace(), QStringLiteral("right"));
    }

    /** <summary>showClock is saved and read back by a fresh object.</summary> */
    void showClockSavedAndReadBack()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        {
            DockSettings s(path);
            s.setShowClock(true);
        }
        DockSettings again(path);
        QCOMPARE(again.showClock(), true);
    }

    /** <summary>clockPlace is saved and read back by a fresh object.</summary> */
    void clockPlaceSavedAndReadBack()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        {
            DockSettings s(path);
            s.setClockPlace(QStringLiteral("left"));
        }
        DockSettings again(path);
        QCOMPARE(again.clockPlace(), QStringLiteral("left"));
    }

    /** <summary>showClock announces once per real change and not at all for the same value.</summary> */
    void showClockSignalOncePerChange()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        QSignalSpy spy(&s, &DockSettings::showClockChanged);
        s.setShowClock(false);          // already false
        QCOMPARE(spy.count(), 0);
        s.setShowClock(true);
        QCOMPARE(spy.count(), 1);
        s.setShowClock(true);           // same again
        QCOMPARE(spy.count(), 1);
        s.setShowClock(false);
        QCOMPARE(spy.count(), 2);
    }

    /** <summary>clockPlace announces once per real change and not at all for the same value, including the same value once cleaned.</summary> */
    void clockPlaceSignalOncePerChange()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        QSignalSpy spy(&s, &DockSettings::clockPlaceChanged);
        s.setClockPlace(QStringLiteral("right"));   // already right
        QCOMPARE(spy.count(), 0);
        s.setClockPlace(QStringLiteral("middle"));  // cleans to right, no change
        QCOMPARE(spy.count(), 0);
        s.setClockPlace(QStringLiteral("left"));
        QCOMPARE(spy.count(), 1);
        s.setClockPlace(QStringLiteral("LEFT"));    // cleans to left, no change
        QCOMPARE(spy.count(), 1);
        s.setClockPlace(QStringLiteral("right"));
        QCOMPARE(spy.count(), 2);
    }

    /** <summary>Supplies the yes and no words for the hand edited showClock test.</summary> */
    void showClockWords_data()
    {
        QTest::addColumn<QByteArray>("word");
        QTest::addColumn<bool>("expected");
        const char *yes[] = {"true", "yes", "on", "1", "TRUE", "Yes", "ON", "yEs"};
        const char *no[] = {"false", "no", "off", "0", "FALSE", "No", "OFF", "nO"};
        for (const char *w : yes)
            QTest::newRow(w) << QByteArray(w) << true;
        for (const char *w : no)
            QTest::newRow(w) << QByteArray(w) << false;
        QTest::newRow("maybe") << QByteArray("maybe") << false;
        QTest::newRow("2") << QByteArray("2") << false;
        QTest::newRow("empty") << QByteArray("") << false;
        QTest::newRow("y") << QByteArray("y") << false;
        QTest::newRow("enabled") << QByteArray("enabled") << false;
    }

    /** <summary>A hand edited showClock: the yes words mean yes in any letter case, the no words mean no, anything else is the default, no.</summary> */
    void showClockWords()
    {
        QFETCH(QByteArray, word);
        QFETCH(bool, expected);
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        writeFile(path, "showClock=" + word + "\n");
        DockSettings s(path);
        QCOMPARE(s.showClock(), expected);
    }

    /** <summary>Supplies the place words for the hand edited clockPlace test.</summary> */
    void clockPlaceWords_data()
    {
        QTest::addColumn<QByteArray>("word");
        QTest::addColumn<QString>("expected");
        QTest::newRow("left") << QByteArray("left") << QStringLiteral("left");
        QTest::newRow("LEFT") << QByteArray("LEFT") << QStringLiteral("left");
        QTest::newRow("Left") << QByteArray("Left") << QStringLiteral("left");
        QTest::newRow("right") << QByteArray("right") << QStringLiteral("right");
        QTest::newRow("RIGHT") << QByteArray("RIGHT") << QStringLiteral("right");
        QTest::newRow("middle") << QByteArray("middle") << QStringLiteral("right");
        QTest::newRow("empty") << QByteArray("") << QStringLiteral("right");
        QTest::newRow("centre") << QByteArray("centre") << QStringLiteral("right");
        QTest::newRow("lef") << QByteArray("lef") << QStringLiteral("right");
    }

    /** <summary>A hand edited clockPlace: left or right in any letter case, anything else is "right".</summary> */
    void clockPlaceWords()
    {
        QFETCH(QByteArray, word);
        QFETCH(QString, expected);
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        writeFile(path, "clockPlace=" + word + "\n");
        DockSettings s(path);
        QCOMPARE(s.clockPlace(), expected);
    }

    /** <summary>The setter cleans the place: LEFT and " left " become "left"; middle and empty become "right".</summary> */
    void setterCleansThePlace()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        DockSettings s(path);
        s.setClockPlace(QStringLiteral("LEFT"));
        QCOMPARE(s.clockPlace(), QStringLiteral("left"));
        s.setClockPlace(QStringLiteral("right"));
        s.setClockPlace(QStringLiteral(" left "));
        QCOMPARE(s.clockPlace(), QStringLiteral("left"));
        s.setClockPlace(QStringLiteral("middle"));
        QCOMPARE(s.clockPlace(), QStringLiteral("right"));
        s.setClockPlace(QStringLiteral("left"));
        s.setClockPlace(QString());
        QCOMPARE(s.clockPlace(), QStringLiteral("right"));
        // What was saved is the cleaned word.
        s.setClockPlace(QStringLiteral("LEFT"));
        DockSettings again(path);
        QCOMPARE(again.clockPlace(), QStringLiteral("left"));
    }

    /** <summary>A hand edited place with spaces round it, read at start, is cleaned too.</summary> */
    void spacedPlaceInFileIsCleaned()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        writeFile(path, "clockPlace= left \n");
        DockSettings s(path);
        QCOMPARE(s.clockPlace(), QStringLiteral("left"));
    }

    /** <summary>reload announces a real change of showClock once, and nothing when the value is the same.</summary> */
    void reloadAnnouncesShowClockOnce()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        writeFile(path, "showClock=no\n");
        DockSettings s(path);
        QCOMPARE(s.showClock(), false);
        QSignalSpy spy(&s, &DockSettings::showClockChanged);
        writeFile(path, "showClock=yes\n");
        s.reload();
        QCOMPARE(s.showClock(), true);
        QCOMPARE(spy.count(), 1);
        s.reload();                                  // nothing has changed
        QCOMPARE(spy.count(), 1);
        writeFile(path, "showClock=true\n");         // a different word, the same value
        s.reload();
        QCOMPARE(s.showClock(), true);
        QCOMPARE(spy.count(), 1);
        writeFile(path, "showClock=off\n");
        s.reload();
        QCOMPARE(s.showClock(), false);
        QCOMPARE(spy.count(), 2);
    }

    /** <summary>reload announces a real change of clockPlace once, and nothing when the cleaned value is the same.</summary> */
    void reloadAnnouncesClockPlaceOnce()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        writeFile(path, "clockPlace=right\n");
        DockSettings s(path);
        QSignalSpy spy(&s, &DockSettings::clockPlaceChanged);
        writeFile(path, "clockPlace=left\n");
        s.reload();
        QCOMPARE(s.clockPlace(), QStringLiteral("left"));
        QCOMPARE(spy.count(), 1);
        s.reload();
        QCOMPARE(spy.count(), 1);
        writeFile(path, "clockPlace=LEFT\n");        // same value once cleaned
        s.reload();
        QCOMPARE(s.clockPlace(), QStringLiteral("left"));
        QCOMPARE(spy.count(), 1);
        writeFile(path, "clockPlace=middle\n");      // falls back to right
        s.reload();
        QCOMPARE(s.clockPlace(), QStringLiteral("right"));
        QCOMPARE(spy.count(), 2);
    }

    /** <summary>A reload after the keys are taken out of the file goes back to the defaults and says so once each.</summary> */
    void reloadWithKeysRemovedGoesToDefaults()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        writeFile(path, "showClock=yes\nclockPlace=left\n");
        DockSettings s(path);
        QCOMPARE(s.showClock(), true);
        QCOMPARE(s.clockPlace(), QStringLiteral("left"));
        QSignalSpy shows(&s, &DockSettings::showClockChanged);
        QSignalSpy places(&s, &DockSettings::clockPlaceChanged);
        writeFile(path, "baseSize=48\n");
        s.reload();
        QCOMPARE(s.showClock(), false);
        QCOMPARE(s.clockPlace(), QStringLiteral("right"));
        QCOMPARE(shows.count(), 1);
        QCOMPARE(places.count(), 1);
    }

    /** <summary>resetSizesAndPlacement leaves both clock settings as they are, in the object and in a fresh one.</summary> */
    void resetLeavesTheClockAlone()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        DockSettings s(path);
        s.setShowClock(true);
        s.setClockPlace(QStringLiteral("left"));
        QSignalSpy shows(&s, &DockSettings::showClockChanged);
        QSignalSpy places(&s, &DockSettings::clockPlaceChanged);
        s.resetSizesAndPlacement();
        QCOMPARE(s.showClock(), true);
        QCOMPARE(s.clockPlace(), QStringLiteral("left"));
        QCOMPARE(shows.count(), 0);
        QCOMPARE(places.count(), 0);
        DockSettings fresh(path);
        QCOMPARE(fresh.showClock(), true);
        QCOMPARE(fresh.clockPlace(), QStringLiteral("left"));
    }

    /** <summary>Two parts of one file keep their own values: "Dock" and "Dock2".</summary> */
    void partsKeepTheirOwnValues()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        {
            DockSettings first(path, QStringLiteral("Dock"), true, nullptr);
            DockSettings second(path, QStringLiteral("Dock2"), true, nullptr);
            first.setShowClock(true);
            first.setClockPlace(QStringLiteral("left"));
            QCOMPARE(second.showClock(), false);
            QCOMPARE(second.clockPlace(), QStringLiteral("right"));
            second.setShowClock(true);
            second.setClockPlace(QStringLiteral("right"));
            first.setShowClock(false);
        }
        DockSettings first(path, QStringLiteral("Dock"), true, nullptr);
        DockSettings second(path, QStringLiteral("Dock2"), true, nullptr);
        QCOMPARE(first.showClock(), false);
        QCOMPARE(first.clockPlace(), QStringLiteral("left"));
        QCOMPARE(second.showClock(), true);
        QCOMPARE(second.clockPlace(), QStringLiteral("right"));
    }

    /**
     * <summary>Spaces kept inside quotes in the file are still cleaned from both words.</summary>
     * <remarks>
     * The settings library trims unquoted spaces itself, so only a quoted
     * value reaches the code's own cleaning with its spaces and letter case
     * intact. spacedPlaceInFileIsCleaned cannot tell whether that cleaning is
     * there; this can. Added after a check showed the cleaning could be taken
     * out unnoticed.
     * </remarks>
     */
    void quotedSpacesInFileAreCleaned()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        writeFile(path, "clockPlace=\" Left \"\nshowClock=\" YES \"\n");
        DockSettings s(path);
        QCOMPARE(s.clockPlace(), QStringLiteral("left"));
        QCOMPARE(s.showClock(), true);
    }

    /**
     * <summary>A part's own clockPlace is saved in that part, and the other part's is not disturbed.</summary>
     * <remarks>
     * The second part is given the place that is not the default, and the
     * first part is saved last, so a save that put the place into the wrong
     * part would be overwritten by the first part's own and go unseen if the
     * second part were left at the default.
     * </remarks>
     */
    void partsKeepTheirOwnPlaces()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        {
            DockSettings first(path, QStringLiteral("Dock"), true, nullptr);
            DockSettings second(path, QStringLiteral("Dock2"), true, nullptr);
            second.setClockPlace(QStringLiteral("left"));
            first.setShowClock(true);
        }
        DockSettings first(path, QStringLiteral("Dock"), true, nullptr);
        DockSettings second(path, QStringLiteral("Dock2"), true, nullptr);
        QCOMPARE(first.clockPlace(), QStringLiteral("right"));
        QCOMPARE(second.clockPlace(), QStringLiteral("left"));
    }
};

QTEST_APPLESS_MAIN(TstDockSettingsClock)
#include "tst_docksettings_clock.moc"
