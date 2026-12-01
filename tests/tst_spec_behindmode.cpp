/**
 * <summary>Tests for the "behind" mode, written from docs/SETTINGS.md (the four modes and the mode row) and the comments in DockSettings.h and DockList.h.</summary>
 * <remarks>
 * Each test works in its own temporary folder. The file watcher is never
 * started. Expected words and numbers are written as literals so a changed
 * default cannot pass by agreeing with itself.
 * </remarks>
 */
#include <QtTest>

#include "DockList.h"
#include "DockSettings.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>

/** <summary>Tests for the behind mode in DockSettings and DockList.</summary> */
class TstSpecBehindMode : public QObject
{
    Q_OBJECT

    /**
     * <summary>Writes a settings file with a Dock part holding the given body.</summary>
     * <param name="path">The settings file.</param>
     * <param name="body">Lines for the Dock part, each ending in a newline.</param>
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
     * <returns>The file's bytes, or "unreadable".</returns>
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
     * <param name="line">The exact line.</param>
     * <returns>True when some line matches.</returns>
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
     * <summary>Builds a placement.</summary>
     * <param name="name">The part's name.</param>
     * <param name="edge">The edge.</param>
     * <param name="mode">The mode.</param>
     * <param name="depth">The depth in pixels.</param>
     * <returns>The placement, on one fixed placeholder screen.</returns>
     */
    static DockList::Placement P(const char *name, const char *edge, const char *mode, int depth)
    {
        DockList::Placement p;
        p.name = QString::fromLatin1(name);
        p.screen = QStringLiteral("SCREEN-A");
        p.edge = QString::fromLatin1(edge);
        p.mode = QString::fromLatin1(mode);
        p.depth = depth;
        return p;
    }

    /**
     * <summary>Reads the zones of the reservations for some docks.</summary>
     * <param name="docks">The docks.</param>
     * <returns>The zones in order.</returns>
     */
    static QList<int> zones(const QList<DockList::Placement> &docks)
    {
        QList<int> out;
        const QList<DockList::Reservation> r = DockList::reservations(docks);
        for (const DockList::Reservation &x : r)
            out.append(x.zone);
        return out;
    }

private Q_SLOTS:
    /** <summary>"behind" loads as behind from a file.</summary> */
    void load_behindIsAccepted()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        writeFile(path, "mode=behind\n");
        DockSettings s(path);
        QCOMPARE(s.mode(), QStringLiteral("behind"));
    }

    /** <summary>On load, the word is read in any letter case with spaces trimmed.</summary> */
    void load_caseAndSpacesIgnored_data()
    {
        QTest::addColumn<QByteArray>("raw");
        QTest::newRow("upper") << QByteArray("BEHIND");
        QTest::newRow("mixed") << QByteArray("BeHiNd");
        QTest::newRow("spaces") << QByteArray("   behind   ");
        QTest::newRow("spaces and capital") << QByteArray(" Behind ");
    }
    void load_caseAndSpacesIgnored()
    {
        QFETCH(QByteArray, raw);
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        writeFile(path, "mode=" + raw + "\n");
        DockSettings s(path);
        QCOMPARE(s.mode(), QStringLiteral("behind"));
    }

    /** <summary>Unknown words on load mean reserve, including near misses of behind.</summary> */
    void load_unknownWordsMeanReserve_data()
    {
        QTest::addColumn<QByteArray>("raw");
        QTest::newRow("nonsense") << QByteArray("sideways");
        QTest::newRow("near miss") << QByteArray("behin");
        QTest::newRow("inner space") << QByteArray("be hind");
        QTest::newRow("plural") << QByteArray("behinds");
        QTest::newRow("empty") << QByteArray("");
    }
    void load_unknownWordsMeanReserve()
    {
        QFETCH(QByteArray, raw);
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        writeFile(path, "mode=" + raw + "\n");
        DockSettings s(path);
        QCOMPARE(s.mode(), QStringLiteral("reserve"));
    }

    /** <summary>setMode accepts behind in any letter case with spaces trimmed, and the getter gives lower case.</summary> */
    void setMode_acceptsBehindInAnyCase_data()
    {
        QTest::addColumn<QString>("given");
        QTest::newRow("plain") << "behind";
        QTest::newRow("upper") << "BEHIND";
        QTest::newRow("mixed") << "Behind";
        QTest::newRow("spaces") << "  behind  ";
    }
    void setMode_acceptsBehindInAnyCase()
    {
        QFETCH(QString, given);
        QTemporaryDir dir;
        DockSettings s(dir.filePath(QStringLiteral("wobbledockrc")));
        s.setMode(given);
        QCOMPARE(s.mode(), QStringLiteral("behind"));
    }

    /** <summary>setMode with an unknown word means reserve, even when the mode was behind.</summary> */
    void setMode_unknownWordMeansReserve()
    {
        QTemporaryDir dir;
        DockSettings s(dir.filePath(QStringLiteral("wobbledockrc")));
        s.setMode(QStringLiteral("behind"));
        s.setMode(QStringLiteral("hovering"));
        QCOMPARE(s.mode(), QStringLiteral("reserve"));
    }

    /** <summary>setMode saves the mode as mode=behind, and a fresh DockSettings reads it back.</summary> */
    void setMode_savesAndReadsBack()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        {
            DockSettings s(path);
            s.setMode(QStringLiteral(" BEHIND "));
        }
        QVERIFY2(hasLine(path, "mode=behind"), readFile(path).constData());
        DockSettings again(path);
        QCOMPARE(again.mode(), QStringLiteral("behind"));
    }

    /** <summary>Changing to behind announces modeChanged once, and setting it again announces nothing.</summary> */
    void setMode_announcesOnlyARealChange()
    {
        QTemporaryDir dir;
        DockSettings s(dir.filePath(QStringLiteral("wobbledockrc")));
        QSignalSpy spy(&s, &DockSettings::modeChanged);
        s.setMode(QStringLiteral("behind"));
        QCOMPARE(spy.count(), 1);
        s.setMode(QStringLiteral("Behind"));
        QCOMPARE(spy.count(), 1);
    }

    /** <summary>Defaults puts the mode back to reserve from behind, saves it, and announces once.</summary> */
    void defaults_putsModeBackToReserve()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        DockSettings s(path);
        s.setMode(QStringLiteral("behind"));
        QSignalSpy spy(&s, &DockSettings::modeChanged);
        s.resetSizesAndPlacement();
        QCOMPARE(s.mode(), QStringLiteral("reserve"));
        QCOMPARE(spy.count(), 1);
        DockSettings again(path);
        QCOMPARE(again.mode(), QStringLiteral("reserve"));
    }

    /** <summary>A lone behind dock reserves nothing, as a lone front dock does.</summary> */
    void reservations_loneBehindIsPlain()
    {
        QCOMPARE(zones({P("Dock", "bottom", "behind", 64)}), (QList<int>{0}));
        QCOMPARE(zones({P("Dock", "bottom", "behind", 64)}),
                 zones({P("Dock", "bottom", "front", 64)}));
    }

    /** <summary>Two behind docks on one edge are both plain, as in a group where none reserves.</summary> */
    void reservations_twoBehindDocksArePlain()
    {
        QCOMPARE(zones({P("Dock", "bottom", "behind", 64), P("Dock2", "bottom", "behind", 40)}),
                 (QList<int>{0, 0}));
    }

    /** <summary>A behind dock sharing an edge with a reserving dock ignores reservations, and the reserving dock carries its own depth.</summary> */
    void reservations_behindBesideReserving()
    {
        QCOMPARE(zones({P("Dock", "bottom", "behind", 90), P("Dock2", "bottom", "reserve", 50)}),
                 (QList<int>{-1, 50}));
        QCOMPARE(zones({P("Dock", "bottom", "reserve", 50), P("Dock2", "bottom", "behind", 90)}),
                 (QList<int>{50, -1}));
    }

    /** <summary>A behind dock is answered exactly as a front dock would be in the same group.</summary> */
    void reservations_behindMatchesFront()
    {
        QCOMPARE(zones({P("Dock", "bottom", "reserve", 50), P("Dock2", "bottom", "behind", 70), P("Dock3", "bottom", "reserve", 30)}),
                 zones({P("Dock", "bottom", "reserve", 50), P("Dock2", "bottom", "front", 70), P("Dock3", "bottom", "reserve", 30)}));
    }

    /** <summary>A behind dock does not add to the depth the reserving dock carries, however deep it is.</summary> */
    void reservations_behindDepthNotReserved()
    {
        const QList<int> z = zones({P("Dock", "bottom", "reserve", 40), P("Dock2", "bottom", "behind", 500)});
        QCOMPARE(z.value(0), 40);
        QCOMPARE(z.value(1), -1);
    }

    /** <summary>A behind dock on another edge is plain and does not disturb a reserving dock elsewhere.</summary> */
    void reservations_behindOnOtherEdgeIsIndependent()
    {
        QCOMPARE(zones({P("Dock", "bottom", "reserve", 50), P("Dock2", "top", "behind", 60)}),
                 (QList<int>{50, 0}));
    }
};

QTEST_APPLESS_MAIN(TstSpecBehindMode)
#include "tst_spec_behindmode.moc"
