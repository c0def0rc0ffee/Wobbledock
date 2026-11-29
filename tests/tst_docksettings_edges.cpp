/**
 * <summary>Tests for the edge key of DockSettings with its four words.</summary>
 * <remarks>
 * Written from PLAN.md section 22.7 (the settings paragraph) alone: bottom,
 * top, left and right through the setter and from a hand edited file in any
 * letter case and with spaces around, anything else being bottom, the default,
 * saving and reading back, one announcement per real change, reload, what
 * resetSizesAndPlacement leaves alone, and two parts of one file keeping their
 * own edges. Every test works in its own temporary folder, the file watcher
 * is never started so reload is called by hand, and each rewrite of the file
 * is made a different length from the one before it.
 * </remarks>
 */
#include <QtTest>

#include "DockSettings.h"

#include <QFile>
#include <QFileInfo>
#include <QSignalSpy>
#include <QTemporaryDir>

/** <summary>Tests for the edge key of DockSettings.</summary> */
class TstDockSettingsEdges : public QObject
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
    /** <summary>A fresh file gives the edge "bottom".</summary> */
    void defaultIsBottomOnAFreshFile()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        QCOMPARE(s.edge(), QStringLiteral("bottom"));
    }

    /** <summary>A file with other keys but no edge key gives "bottom".</summary> */
    void defaultIsBottomWhenKeyMissing()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        writeFile(path, "baseSize=48\n");
        DockSettings s(path);
        QCOMPARE(s.edge(), QStringLiteral("bottom"));
    }

    /** <summary>Supplies spellings of the four edges, in any letter case and with spaces around, for the setter.</summary> */
    void setterAcceptsFourEdges_data()
    {
        QTest::addColumn<QString>("word");
        QTest::addColumn<QString>("expected");
        QTest::newRow("bottom") << QStringLiteral("bottom") << QStringLiteral("bottom");
        QTest::newRow("top") << QStringLiteral("top") << QStringLiteral("top");
        QTest::newRow("left") << QStringLiteral("left") << QStringLiteral("left");
        QTest::newRow("right") << QStringLiteral("right") << QStringLiteral("right");
        QTest::newRow("Left") << QStringLiteral("Left") << QStringLiteral("left");
        QTest::newRow("LEFT") << QStringLiteral("LEFT") << QStringLiteral("left");
        QTest::newRow("RiGhT") << QStringLiteral("RiGhT") << QStringLiteral("right");
        QTest::newRow("TOP") << QStringLiteral("TOP") << QStringLiteral("top");
        QTest::newRow("Top") << QStringLiteral("Top") << QStringLiteral("top");
        QTest::newRow("BOTTOM") << QStringLiteral("BOTTOM") << QStringLiteral("bottom");
        QTest::newRow("spaces round left") << QStringLiteral("  left  ") << QStringLiteral("left");
        QTest::newRow("spaces and case right") << QStringLiteral(" Right ") << QStringLiteral("right");
        QTest::newRow("spaces and case top") << QStringLiteral("   TOP") << QStringLiteral("top");
        QTest::newRow("trailing spaces bottom") << QStringLiteral("bottom   ") << QStringLiteral("bottom");
    }

    /** <summary>The setter takes bottom, top, left and right in any letter case and with spaces around.</summary> */
    void setterAcceptsFourEdges()
    {
        QFETCH(QString, word);
        QFETCH(QString, expected);
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        s.setEdge(word);
        QCOMPARE(s.edge(), expected);
    }

    /** <summary>Supplies words that are not an edge, for the setter and the file.</summary> */
    void notAnEdge_data()
    {
        QTest::addColumn<QString>("word");
        QTest::newRow("empty") << QString();
        QTest::newRow("spaces only") << QStringLiteral("   ");
        QTest::newRow("middle") << QStringLiteral("middle");
        QTest::newRow("edge") << QStringLiteral("edge");
        QTest::newRow("centre") << QStringLiteral("centre");
        QTest::newRow("lefty") << QStringLiteral("lefty");
        QTest::newRow("two words") << QStringLiteral("left right");
        QTest::newRow("number") << QStringLiteral("1");
    }

    /** <summary>Supplies the words that are not an edge for the setter test.</summary> */
    void setterTurnsAnythingElseIntoBottom_data() { notAnEdge_data(); }

    /** <summary>Anything that is not one of the four words is "bottom", whatever the dock was on before.</summary> */
    void setterTurnsAnythingElseIntoBottom()
    {
        QFETCH(QString, word);
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        s.setEdge(QStringLiteral("right"));
        s.setEdge(word);
        QCOMPARE(s.edge(), QStringLiteral("bottom"));
    }

    /** <summary>Supplies how a hand edited file may spell the four edges, including a quoted value that keeps its spaces.</summary> */
    void fileAcceptsFourEdges_data()
    {
        QTest::addColumn<QByteArray>("raw");
        QTest::addColumn<QString>("expected");
        QTest::newRow("bottom") << QByteArray("bottom") << QStringLiteral("bottom");
        QTest::newRow("top") << QByteArray("top") << QStringLiteral("top");
        QTest::newRow("left") << QByteArray("left") << QStringLiteral("left");
        QTest::newRow("right") << QByteArray("right") << QStringLiteral("right");
        QTest::newRow("Left") << QByteArray("Left") << QStringLiteral("left");
        QTest::newRow("RIGHT") << QByteArray("RIGHT") << QStringLiteral("right");
        QTest::newRow("tOp") << QByteArray("tOp") << QStringLiteral("top");
        QTest::newRow("BOTTOM") << QByteArray("BOTTOM") << QStringLiteral("bottom");
        QTest::newRow("unquoted spaces") << QByteArray("  left  ") << QStringLiteral("left");
        QTest::newRow("quoted spaces and case left") << QByteArray("\" Left \"") << QStringLiteral("left");
        QTest::newRow("quoted spaces and case right") << QByteArray("\"   RIGHT\"") << QStringLiteral("right");
        QTest::newRow("quoted trailing spaces top") << QByteArray("\"top   \"") << QStringLiteral("top");
    }

    /** <summary>A hand edited file may spell the four edges in any letter case and with spaces around.</summary> */
    void fileAcceptsFourEdges()
    {
        QFETCH(QByteArray, raw);
        QFETCH(QString, expected);
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        writeFile(path, "edge=" + raw + "\n");
        DockSettings s(path);
        QCOMPARE(s.edge(), expected);
    }

    /** <summary>Supplies the words that are not an edge for the file test.</summary> */
    void fileTurnsAnythingElseIntoBottom_data() { notAnEdge_data(); }

    /** <summary>Any word in the file that is not an edge gives "bottom".</summary> */
    void fileTurnsAnythingElseIntoBottom()
    {
        QFETCH(QString, word);
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        writeFile(path, "edge=\"" + word.toUtf8() + "\"\n");
        DockSettings s(path);
        QCOMPARE(s.edge(), QStringLiteral("bottom"));
    }

    /** <summary>Supplies the four edges.</summary> */
    void fourEdges_data()
    {
        QTest::addColumn<QString>("edge");
        QTest::newRow("bottom") << QStringLiteral("bottom");
        QTest::newRow("top") << QStringLiteral("top");
        QTest::newRow("left") << QStringLiteral("left");
        QTest::newRow("right") << QStringLiteral("right");
    }

    /** <summary>Supplies the rows for the save test.</summary> */
    void edgeSavedAndReadBack_data() { fourEdges_data(); }

    /** <summary>Each of the four edges is saved and read back by a fresh object.</summary> */
    void edgeSavedAndReadBack()
    {
        QFETCH(QString, edge);
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        {
            DockSettings s(path);
            // Start somewhere else so that bottom is a real change and is saved too.
            s.setEdge(QStringLiteral("left"));
            s.setEdge(edge);
        }
        DockSettings again(path);
        QCOMPARE(again.edge(), edge);
    }

    /** <summary>edgeChanged fires once per real change and not at all for the same value, whether spelled the same or cleaned to it.</summary> */
    void edgeSignalOncePerChange()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        QSignalSpy spy(&s, &DockSettings::edgeChanged);
        s.setEdge(QStringLiteral("bottom"));        // already bottom
        QCOMPARE(spy.count(), 0);
        s.setEdge(QStringLiteral("middle"));        // cleans to bottom, no change
        QCOMPARE(spy.count(), 0);
        s.setEdge(QStringLiteral("left"));
        QCOMPARE(spy.count(), 1);
        s.setEdge(QStringLiteral(" LEFT "));        // cleans to left, no change
        QCOMPARE(spy.count(), 1);
        s.setEdge(QStringLiteral("right"));         // left to right is a change
        QCOMPARE(spy.count(), 2);
        s.setEdge(QStringLiteral("top"));
        QCOMPARE(spy.count(), 3);
        s.setEdge(QStringLiteral("nonsense"));      // top to bottom is a change
        QCOMPARE(spy.count(), 4);
        QCOMPARE(s.edge(), QStringLiteral("bottom"));
    }

    /** <summary>reload announces a real change of the edge once, and a second reload of the same file announces nothing.</summary> */
    void reloadAnnouncesRealChangeOnce()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        DockSettings s(path);
        QSignalSpy spy(&s, &DockSettings::edgeChanged);

        writeFile(path, "edge=left\n");
        s.reload();
        QCOMPARE(s.edge(), QStringLiteral("left"));
        QCOMPARE(spy.count(), 1);

        s.reload();                                  // nothing new in the file
        QCOMPARE(spy.count(), 1);

        writeFile(path, "baseSize=48\nedge=RIGHT\n");  // a different length, a different edge
        s.reload();
        QCOMPARE(s.edge(), QStringLiteral("right"));
        QCOMPARE(spy.count(), 2);

        writeFile(path, "baseSize=48\nedge=\" Right \"\nspread=150\n");  // same edge once cleaned
        s.reload();
        QCOMPARE(s.edge(), QStringLiteral("right"));
        QCOMPARE(spy.count(), 2);
    }

    /** <summary>reload with the edge key taken out of the file goes back to "bottom" and announces it once.</summary> */
    void reloadWithKeyRemovedGoesBackToBottom()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        writeFile(path, "edge=top\n");
        DockSettings s(path);
        QCOMPARE(s.edge(), QStringLiteral("top"));
        QSignalSpy spy(&s, &DockSettings::edgeChanged);
        writeFile(path, "baseSize=48\nspread=200\n");
        s.reload();
        QCOMPARE(s.edge(), QStringLiteral("bottom"));
        QCOMPARE(spy.count(), 1);
    }

    /** <summary>resetSizesAndPlacement leaves each of the four edges as it is, in the object and in a fresh one, announces no edge change, and puts position back to 50.</summary> */
    void resetLeavesTheEdgeAlone()
    {
        QFETCH(QString, edge);
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        DockSettings s(path);
        s.setEdge(edge);
        s.setPosition(20);
        QCOMPARE(s.position(), 20.0);
        QSignalSpy edgeSpy(&s, &DockSettings::edgeChanged);
        QSignalSpy positionSpy(&s, &DockSettings::positionChanged);

        s.resetSizesAndPlacement();

        QCOMPARE(s.edge(), edge);
        QCOMPARE(edgeSpy.count(), 0);
        QCOMPARE(s.position(), 50.0);
        QCOMPARE(positionSpy.count(), 1);

        DockSettings again(path);
        QCOMPARE(again.edge(), edge);
        QCOMPARE(again.position(), 50.0);
    }

    /** <summary>Supplies the four edges for the reset test.</summary> */
    void resetLeavesTheEdgeAlone_data() { fourEdges_data(); }

    /** <summary>resetSizesAndPlacement on a file whose edge was set by hand leaves that edge too.</summary> */
    void resetLeavesAHandEditedEdgeAlone()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        writeFile(path, "edge=Right\nposition=10\nbaseSize=64\n");
        DockSettings s(path);
        QCOMPARE(s.edge(), QStringLiteral("right"));
        s.resetSizesAndPlacement();
        QCOMPARE(s.edge(), QStringLiteral("right"));
        QCOMPARE(s.position(), 50.0);
        QCOMPARE(s.baseSize(), DockSettings::defaultBase);
        DockSettings again(path);
        QCOMPARE(again.edge(), QStringLiteral("right"));
    }

    /** <summary>Two parts of one file keep their own edges, the second given an edge other than the default and the first saved last.</summary> */
    void twoPartsKeepTheirOwnEdges()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        {
            DockSettings first(path, QStringLiteral("Dock"), true, nullptr);
            DockSettings second(path, QStringLiteral("Dock2"), true, nullptr);
            second.setEdge(QStringLiteral("right"));
            first.setEdge(QStringLiteral("top"));   // the first part is saved last
        }
        DockSettings first(path, QStringLiteral("Dock"), true, nullptr);
        DockSettings second(path, QStringLiteral("Dock2"), true, nullptr);
        QCOMPARE(first.edge(), QStringLiteral("top"));
        QCOMPARE(second.edge(), QStringLiteral("right"));
    }

    /** <summary>Two parts again, with the first on a side edge and the second on the default, so that neither is mistaken for the other.</summary> */
    void twoPartsSideAndDefault()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        {
            DockSettings first(path, QStringLiteral("Dock"), true, nullptr);
            DockSettings second(path, QStringLiteral("Dock2"), true, nullptr);
            second.setEdge(QStringLiteral("left"));
            first.setEdge(QStringLiteral("right"));
            first.setPosition(30);                  // saved last again, by a different key
        }
        DockSettings first(path, QStringLiteral("Dock"), true, nullptr);
        DockSettings second(path, QStringLiteral("Dock2"), true, nullptr);
        QCOMPARE(first.edge(), QStringLiteral("right"));
        QCOMPARE(second.edge(), QStringLiteral("left"));
    }

    /** <summary>Resetting one part leaves the other part's edge and its own edge as they were.</summary> */
    void resetOnOnePartLeavesBothEdges()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        {
            DockSettings first(path, QStringLiteral("Dock"), true, nullptr);
            DockSettings second(path, QStringLiteral("Dock2"), true, nullptr);
            second.setEdge(QStringLiteral("left"));
            first.setEdge(QStringLiteral("top"));
            second.resetSizesAndPlacement();
            QCOMPARE(second.edge(), QStringLiteral("left"));
            QCOMPARE(first.edge(), QStringLiteral("top"));
        }
        DockSettings first(path, QStringLiteral("Dock"), true, nullptr);
        DockSettings second(path, QStringLiteral("Dock2"), true, nullptr);
        QCOMPARE(first.edge(), QStringLiteral("top"));
        QCOMPARE(second.edge(), QStringLiteral("left"));
    }

    /** <summary>Supplies the four edges for the whole reset test.</summary> */
    void resetPutsTheRestBackOnEveryEdge_data() { fourEdges_data(); }

    /**
     * <summary>resetSizesAndPlacement puts the screen, the mode, the sizes, the swing and the position back whatever the edge, and leaves only the edge.</summary>
     * <remarks>
     * The reset tests above look at the edge and the position, and at one
     * size on one hand edited edge. A reset that skipped the rest on a side
     * edge only would pass them, so every other key it owns is moved off its
     * default first and checked on each of the four edges. Added after a
     * check showed exactly that could go unseen.
     * </remarks>
     */
    void resetPutsTheRestBackOnEveryEdge()
    {
        QFETCH(QString, edge);
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        s.setEdge(edge);
        s.setScreen(QStringLiteral("HDMI-A-1"));
        s.setMode(QStringLiteral("autohide"));
        s.setBaseSize(80);
        s.setMaxSize(150);
        s.setSpread(250);
        s.setSwing(false);
        s.setSwingFrom(QStringLiteral("left"));
        s.setPosition(10);

        s.resetSizesAndPlacement();

        QCOMPARE(s.edge(), edge);
        QCOMPARE(s.screen(), QString());
        QCOMPARE(s.mode(), QStringLiteral("reserve"));
        QCOMPARE(s.baseSize(), 48.0);
        QCOMPARE(s.maxSize(), 96.0);
        QCOMPARE(s.spread(), 150.0);
        QVERIFY(s.swing());
        QCOMPARE(s.swingFrom(), QStringLiteral("edge"));
        QCOMPARE(s.position(), 50.0);
    }

    /** <summary>When reload announces a new edge, edge() already holds it: whoever hears the signal must not read the old value.</summary> */
    void reloadAnnouncesAfterTheValueIsStored()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        DockSettings s(path);
        QString seen;
        connect(&s, &DockSettings::edgeChanged, &s, [&s, &seen] { seen = s.edge(); });
        writeFile(path, "edge=left\n");
        s.reload();
        QCOMPARE(seen, QStringLiteral("left"));
    }
};

QTEST_APPLESS_MAIN(TstDockSettingsEdges)
#include "tst_docksettings_edges.moc"
