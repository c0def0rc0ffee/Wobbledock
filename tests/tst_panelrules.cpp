/**
 * <summary>Tests for PanelRules, which panel is moved out of the way, where to, what is remembered and the scripts, and for the store's program keys that go with it and with the tray icon.</summary>
 * <remarks>
 * The listing line "3|bottom|autohide|0|1|20" is the form Plasma 6.6 printed
 * for the owner's own panel on 1st December 2026, read without changing it.
 * </remarks>
 */
#include <QtTest>

#include "DockStore.h"
#include "PanelRules.h"

#include <QSignalSpy>
#include <QTemporaryDir>

using namespace Wobbledock::PanelRules;

/** <summary>Tests for PanelRules and the store's program keys.</summary> */
class TstPanelRules : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    /** <summary>A real listing line is read field by field; broken lines are left out.</summary> */
    void parseReadsLinesAndSkipsBrokenOnes()
    {
        const QList<Panel> panels = parseList(QStringLiteral("3|bottom|autohide|0|1|20\n\n7|top|none|1|0|44\nbroken\nx|top|none|0|0|30\n"
                                                             "9|left|none|0|0|abc\n"));
        QCOMPARE(panels.size(), 3);
        QCOMPARE(panels.at(0).id, 3);
        QCOMPARE(panels.at(0).location, QStringLiteral("bottom"));
        QCOMPARE(panels.at(0).hiding, QStringLiteral("autohide"));
        QCOMPARE(panels.at(0).screen, 0);
        QVERIFY(panels.at(0).hasTasks);
        QCOMPARE(panels.at(0).height, 20);
        QCOMPARE(panels.at(1).id, 7);
        QVERIFY(!panels.at(1).hasTasks);
        // A thickness that is not a number is unknown, not a reason to drop the panel.
        QCOMPARE(panels.at(2).id, 9);
        QCOMPARE(panels.at(2).height, -1);
    }

    /** <summary>Only panels with a task manager are the main panel.</summary> */
    void mainPanelsAreThoseWithTasks()
    {
        const QList<Panel> all = parseList(QStringLiteral("3|bottom|none|0|1|44\n7|top|none|0|0|30\n"));
        const QList<Panel> chosen = mainPanels(all);
        QCOMPARE(chosen.size(), 1);
        QCOMPARE(chosen.at(0).id, 3);
        QVERIFY(mainPanels(parseList(QStringLiteral("7|top|none|0|0|30\n"))).isEmpty());
    }

    /** <summary>The main panel goes to the top, hides itself and is made 20 thick.</summary> */
    void outOfTheWayIsTopAutohideThin()
    {
        const QList<Panel> all = parseList(QStringLiteral("3|bottom|none|0|1|44\n"));
        const QList<Move> moves = outOfTheWay(all, all);
        QCOMPARE(moves.size(), 1);
        QCOMPARE(moves.at(0).id, 3);
        QCOMPARE(moves.at(0).location, QStringLiteral("top"));
        QCOMPARE(moves.at(0).hiding, QStringLiteral("autohide"));
        QCOMPARE(moves.at(0).height, 20);
    }

    /** <summary>A panel already 20 thick, or thinner, or of unknown thickness, keeps its thickness.</summary> */
    void thinPanelsKeepTheirThickness()
    {
        const QList<Panel> all = parseList(QStringLiteral("3|bottom|autohide|0|1|20\n4|bottom|none|1|1|16\n5|bottom|none|2|1|zz\n"));
        const QList<Move> moves = outOfTheWay(all, all);
        QCOMPARE(moves.size(), 3);
        for (const Move &move : moves) {
            QCOMPARE(move.height, -1);
        }
    }

    /** <summary>With another panel already on the top edge of that screen, the main panel stays on its own edge; on another screen it still goes to the top.</summary> */
    void topTakenKeepsItsEdge()
    {
        const QList<Panel> all = parseList(QStringLiteral("3|bottom|none|0|1|44\n8|top|none|0|0|30\n4|bottom|none|1|1|44\n"));
        const QList<Move> moves = outOfTheWay(mainPanels(all), all);
        QCOMPARE(moves.size(), 2);
        QCOMPARE(moves.at(0).location, QStringLiteral("bottom"));
        QCOMPARE(moves.at(0).hiding, QStringLiteral("autohide"));
        QCOMPARE(moves.at(1).location, QStringLiteral("top"));
    }

    /** <summary>The edge to hide on can be chosen; a word that is not an edge to hide on is taken as the top.</summary> */
    void outOfTheWayGoesToTheChosenEdge()
    {
        const QList<Panel> all = parseList(QStringLiteral("3|bottom|none|0|1|44\n"));
        for (const char *edge : {"top", "bottom", "left", "right"}) {
            const QList<Move> moves = outOfTheWay(all, all, QString::fromLatin1(edge));
            QCOMPARE(moves.size(), 1);
            QCOMPARE(moves.at(0).location, QString::fromLatin1(edge));
            QCOMPARE(moves.at(0).hiding, QStringLiteral("autohide"));
            QCOMPARE(moves.at(0).height, 20);
        }
        QCOMPARE(outOfTheWay(all, all, QStringLiteral("floating")).at(0).location, QStringLiteral("top"));
        QCOMPARE(outOfTheWay(all, all, QStringLiteral("nowhere")).at(0).location, QStringLiteral("top"));
        QCOMPARE(outOfTheWay(all, all, QString()).at(0).location, QStringLiteral("top"));
    }

    /** <summary>With another panel already on the chosen edge of that screen, the main panel stays where it is; a panel on the top edge is then no bar.</summary> */
    void chosenEdgeTakenKeepsItsEdge()
    {
        const QList<Panel> all = parseList(QStringLiteral("3|bottom|none|0|1|44\n8|left|none|0|0|30\n9|top|none|0|0|30\n4|bottom|none|1|1|44\n"));
        const QList<Move> moves = outOfTheWay(mainPanels(all), all, QStringLiteral("left"));
        QCOMPARE(moves.size(), 2);
        QCOMPARE(moves.at(0).location, QStringLiteral("bottom"));
        QCOMPARE(moves.at(0).hiding, QStringLiteral("autohide"));
        QCOMPARE(moves.at(1).location, QStringLiteral("left"));
    }

    /** <summary>Words from the settings file are tidied into an edge to hide on, the top for anything else.</summary> */
    void hideEdgeIsCleaned()
    {
        QCOMPARE(cleanHideEdge(QStringLiteral(" Left ")), QStringLiteral("left"));
        QCOMPARE(cleanHideEdge(QStringLiteral("RIGHT")), QStringLiteral("right"));
        QCOMPARE(cleanHideEdge(QStringLiteral("bottom")), QStringLiteral("bottom"));
        QCOMPARE(cleanHideEdge(QStringLiteral("floating")), QStringLiteral("top"));
        QCOMPARE(cleanHideEdge(QString()), QStringLiteral("top"));
        QVERIFY(validHideEdge(QStringLiteral("top")));
        QVERIFY(!validHideEdge(QStringLiteral("floating")));
        QVERIFY(!validHideEdge(QStringLiteral("Top")));
    }

    /** <summary>The chosen edge is top unless set, is saved, says when it changes, and follows the file.</summary> */
    void storeKeepsTheChosenEdge()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("wobbledockrc"));
        {
            DockStore store(path, dir.filePath(QStringLiteral("autostart.desktop")), QStringLiteral("/usr/bin/wobbledock"));
            QCOMPARE(store.plasmaPanelEdge(), QStringLiteral("top"));
            QSignalSpy spy(&store, &DockStore::plasmaPanelEdgeChanged);
            store.setPlasmaPanelEdge(QStringLiteral("left"));
            store.setPlasmaPanelEdge(QStringLiteral("left"));
            QCOMPARE(spy.count(), 1);
            store.setPlasmaPanelEdge(QStringLiteral("floating"));
            QCOMPARE(store.plasmaPanelEdge(), QStringLiteral("top"));
            store.setPlasmaPanelEdge(QStringLiteral("right"));
        }
        DockStore again(path, dir.filePath(QStringLiteral("autostart.desktop")), QStringLiteral("/usr/bin/wobbledock"));
        QCOMPARE(again.plasmaPanelEdge(), QStringLiteral("right"));
    }

    /** <summary>Two main panels on one screen are not both put on its top edge.</summary> */
    void twoMainPanelsDoNotShareTheTop()
    {
        const QList<Panel> all = parseList(QStringLiteral("3|bottom|none|0|1|44\n4|left|none|0|1|44\n"));
        const QList<Move> moves = outOfTheWay(all, all);
        QCOMPARE(moves.at(0).location, QStringLiteral("top"));
        QCOMPARE(moves.at(1).location, QStringLiteral("left"));
    }

    /** <summary>What is remembered reads back as the moves that put the panels back, thickness included.</summary> */
    void savedRoundTrips()
    {
        const QList<Panel> before = parseList(QStringLiteral("3|bottom|none|0|1|44\n4|left|dodgewindows|1|1|zz\n"));
        const QString saved = encodeSaved(before);
        QCOMPARE(saved, QStringLiteral("3,bottom,none,44;4,left,dodgewindows,-1"));
        const QList<Move> back = decodeSaved(saved);
        QCOMPARE(back.size(), 2);
        QCOMPARE(back.at(0).id, 3);
        QCOMPARE(back.at(0).location, QStringLiteral("bottom"));
        QCOMPARE(back.at(0).hiding, QStringLiteral("none"));
        QCOMPARE(back.at(0).height, 44);
        QCOMPARE(back.at(1).height, -1);
    }

    /** <summary>A hand edited record never puts anything but a number and the fixed words into a script.</summary> */
    void savedRejectsAnythingElse()
    {
        const QList<Move> back = decodeSaved(QStringLiteral("3,bottom\";evil();\",none,44;x,top,none,30;5,top,autohide;6,top,none,5;7,top,none,9999;-2,top,none,30"));
        // 5 has no thickness: edge and hiding only. 6 and 7 have thicknesses
        // out of range: likewise. The rest are refused outright.
        QCOMPARE(back.size(), 3);
        QCOMPARE(back.at(0).id, 5);
        QCOMPARE(back.at(0).height, -1);
        QCOMPARE(back.at(1).id, 6);
        QCOMPARE(back.at(1).height, -1);
        QCOMPARE(back.at(2).id, 7);
        QCOMPARE(back.at(2).height, -1);
        const QString script = applyScript(back);
        QVERIFY(!script.contains(QStringLiteral("evil")));
        QVERIFY(!script.contains(QStringLiteral("p.height")));
    }

    /** <summary>The script sets the edge, then the thickness when there is one, then the hiding, for each panel that still exists.</summary> */
    void scriptSetsEdgeThicknessHiding()
    {
        Move move;
        move.id = 3;
        move.location = QStringLiteral("top");
        move.hiding = QStringLiteral("autohide");
        move.height = 20;
        const QString script = applyScript({move});
        QVERIFY(script.contains(QStringLiteral("panelById(3)")));
        QVERIFY(script.contains(QStringLiteral("if (p)")));
        const int edge = script.indexOf(QStringLiteral("p.location = \"top\""));
        const int thick = script.indexOf(QStringLiteral("p.height = 20"));
        const int hide = script.indexOf(QStringLiteral("p.hiding = \"autohide\""));
        QVERIFY(edge >= 0 && thick > edge && hide > thick);
        QVERIFY(applyScript({}).isEmpty());
        Move bad = move;
        bad.location = QStringLiteral("middle");
        QVERIFY(applyScript({bad}).isEmpty());
    }

    /** <summary>A record from before thicknesses were kept, three fields, still puts the edge and hiding back.</summary> */
    void threeFieldRecordStillReads()
    {
        const QList<Move> back = decodeSaved(QStringLiteral("3,bottom,none"));
        QCOMPARE(back.size(), 1);
        QCOMPARE(back.at(0).height, -1);
    }

    /** <summary>The store's tray icon is on and panel moving off by default, and both are read strictly, saved and read back.</summary> */
    void storeProgramKeys()
    {
        QTemporaryDir tmp;
        const QString path = tmp.filePath(QStringLiteral("wobbledockrc"));
        {
            DockStore store(path);
            QVERIFY(store.trayIcon());
            QVERIFY(!store.hidePlasmaPanel());
            QVERIFY(store.plasmaPanelSaved().isEmpty());
            QSignalSpy tray(&store, &DockStore::trayIconChanged);
            QSignalSpy panel(&store, &DockStore::hidePlasmaPanelChanged);
            store.setTrayIcon(false);
            store.setTrayIcon(false);
            store.setHidePlasmaPanel(true);
            store.setPlasmaPanelSaved(QStringLiteral("3,bottom,none,44"));
            QCOMPARE(tray.count(), 1);
            QCOMPARE(panel.count(), 1);
        }
        {
            DockStore again(path);
            QVERIFY(!again.trayIcon());
            QVERIFY(again.hidePlasmaPanel());
            QCOMPARE(again.plasmaPanelSaved(), QStringLiteral("3,bottom,none,44"));
            again.setPlasmaPanelSaved(QString());
        }
        QSettings file(path, QSettings::IniFormat);
        QVERIFY(!file.contains(QStringLiteral("Program/plasmaPanelSaved")));
        // "no" means no, and junk means the default.
        file.setValue(QStringLiteral("Program/trayIcon"), QStringLiteral("no"));
        file.setValue(QStringLiteral("Program/hidePlasmaPanel"), QStringLiteral("maybe"));
        file.sync();
        DockStore third(path);
        QVERIFY(!third.trayIcon());
        QVERIFY(!third.hidePlasmaPanel());
    }

    /** <summary>A hand edit of the file switching the options is picked up on reload and announced.</summary> */
    void storeReloadFollowsTheFile()
    {
        QTemporaryDir tmp;
        const QString path = tmp.filePath(QStringLiteral("wobbledockrc"));
        DockStore store(path);
        QSignalSpy tray(&store, &DockStore::trayIconChanged);
        QSignalSpy panel(&store, &DockStore::hidePlasmaPanelChanged);
        {
            QSettings file(path, QSettings::IniFormat);
            file.setValue(QStringLiteral("Program/trayIcon"), QStringLiteral("off"));
            file.setValue(QStringLiteral("Program/hidePlasmaPanel"), QStringLiteral("yes"));
            file.sync();
        }
        store.reload();
        QVERIFY(!store.trayIcon());
        QVERIFY(store.hidePlasmaPanel());
        QCOMPARE(tray.count(), 1);
        QCOMPARE(panel.count(), 1);
        store.reload();
        QCOMPARE(tray.count(), 1);
    }
};

QTEST_GUILESS_MAIN(TstPanelRules)
#include "tst_panelrules.moc"
