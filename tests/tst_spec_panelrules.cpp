/**
 * <summary>Spec only tests for PanelRules and the store's tray icon and Plasma panel keys, aimed at the edges the first test file does not reach.</summary>
 * <remarks>
 * Written from the header comments and docs/SETTINGS.md alone. Where the
 * wording leaves a case open, the test leaves it out rather than guess.
 * </remarks>
 */
#include <QtTest>

#include "DockStore.h"
#include "PanelRules.h"

#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>

using namespace Wobbledock::PanelRules;

/** <summary>Spec tests for PanelRules and the store's program keys.</summary> */
class TstSpecPanelRules : public QObject
{
    Q_OBJECT

private:
    /**
     * <summary>Makes a panel without going through the listing text.</summary>
     * <param name="id">The panel's number.</param>
     * <param name="location">The edge.</param>
     * <param name="screen">The screen number.</param>
     * <param name="tasks">Whether it holds a task manager.</param>
     * <param name="height">The thickness, or -1 for unknown.</param>
     * <returns>The panel, hiding set to none.</returns>
     */
    static Panel panel(int id, const char *location, int screen, bool tasks, int height)
    {
        Panel p;
        p.id = id;
        p.location = QString::fromLatin1(location);
        p.hiding = QStringLiteral("none");
        p.screen = screen;
        p.hasTasks = tasks;
        p.height = height;
        return p;
    }

    /**
     * <summary>Makes a move.</summary>
     * <param name="id">The panel's number.</param>
     * <param name="location">The edge.</param>
     * <param name="hiding">The hiding word.</param>
     * <param name="height">The thickness, or -1.</param>
     * <returns>The move.</returns>
     */
    static Move move(int id, const char *location, const char *hiding, int height)
    {
        Move m;
        m.id = id;
        m.location = QString::fromLatin1(location);
        m.hiding = QString::fromLatin1(hiding);
        m.height = height;
        return m;
    }

private Q_SLOTS:
    /** <summary>The thinnest panel is 20 pixels.</summary> */
    void thinnestIsTwenty()
    {
        QCOMPARE(kThinnest, 20);
    }

    /** <summary>A thickness is valid from 20 to 500 and not outside it.</summary> */
    void validHeightBoundaries()
    {
        QVERIFY(!validHeight(-1));
        QVERIFY(!validHeight(0));
        QVERIFY(!validHeight(19));
        QVERIFY(validHeight(20));
        QVERIFY(validHeight(44));
        QVERIFY(validHeight(500));
        QVERIFY(!validHeight(501));
    }

    /** <summary>Only the five edge words, exactly as written, are valid locations.</summary> */
    void validLocationIsExact()
    {
        for (const char *word : {"top", "bottom", "left", "right", "floating"}) {
            QVERIFY(validLocation(QString::fromLatin1(word)));
        }
        QVERIFY(!validLocation(QString()));
        QVERIFY(!validLocation(QStringLiteral("Top")));
        QVERIFY(!validLocation(QStringLiteral("top ")));
        QVERIFY(!validLocation(QStringLiteral("middle")));
        QVERIFY(!validLocation(QStringLiteral("top\";evil();\"")));
    }

    /** <summary>Only the five hiding words, exactly as written, are valid.</summary> */
    void validHidingIsExact()
    {
        for (const char *word : {"none", "autohide", "dodgewindows", "windowsgobelow", "windowscover"}) {
            QVERIFY(validHiding(QString::fromLatin1(word)));
        }
        QVERIFY(!validHiding(QString()));
        QVERIFY(!validHiding(QStringLiteral("AutoHide")));
        QVERIFY(!validHiding(QStringLiteral("hide")));
        QVERIFY(!validHiding(QStringLiteral(" none")));
    }

    /** <summary>The listing script is not empty, so there is something to run.</summary> */
    void listScriptIsNotEmpty()
    {
        QVERIFY(!listScript().isEmpty());
    }

    /** <summary>Nothing printed gives no panels, and lines of the wrong field count are left out.</summary> */
    void parseWrongFieldCounts()
    {
        QVERIFY(parseList(QString()).isEmpty());
        QVERIFY(parseList(QStringLiteral("\n\n")).isEmpty());
        QVERIFY(parseList(QStringLiteral("3|bottom|none|0|1")).isEmpty());
        QVERIFY(parseList(QStringLiteral("3|bottom|none|0|1|20|extra")).isEmpty());
    }

    /** <summary>The tasks field is 1 for a main panel and 0 for any other.</summary> */
    void parseTasksFlag()
    {
        const QList<Panel> panels = parseList(QStringLiteral("1|top|none|0|0|30\n2|top|none|0|1|30\n"));
        QCOMPARE(panels.size(), 2);
        QVERIFY(!panels.at(0).hasTasks);
        QVERIFY(panels.at(1).hasTasks);
    }

    /** <summary>The panels come back in the order printed.</summary> */
    void parseKeepsOrder()
    {
        const QList<Panel> panels = parseList(QStringLiteral("9|top|none|0|0|30\n2|left|none|0|0|30\n5|right|none|0|0|30\n"));
        QCOMPARE(panels.size(), 3);
        QCOMPARE(panels.at(0).id, 9);
        QCOMPARE(panels.at(1).id, 2);
        QCOMPARE(panels.at(2).id, 5);
    }

    /** <summary>A line whose screen number is not a number is not read as a panel with a real number.</summary> */
    void parseIdNotANumberIsLeftOut()
    {
        QVERIFY(parseList(QStringLiteral("abc|top|none|0|0|30\n")).isEmpty());
    }

    /** <summary>With no panel holding a task manager, there is no main panel, and nothing is moved.</summary> */
    void noMainPanelNothingMoved()
    {
        const QList<Panel> all = {panel(1, "bottom", 0, false, 44), panel(2, "left", 0, false, 44)};
        QVERIFY(mainPanels(all).isEmpty());
        QVERIFY(mainPanels(QList<Panel>()).isEmpty());
        QVERIFY(outOfTheWay(QList<Panel>(), all).isEmpty());
    }

    /** <summary>Every panel with a task manager is a main panel, in order.</summary> */
    void mainPanelsKeepOrder()
    {
        const QList<Panel> all = {panel(4, "bottom", 0, true, 44), panel(5, "top", 0, false, 30), panel(6, "left", 1, true, 44)};
        const QList<Panel> chosen = mainPanels(all);
        QCOMPARE(chosen.size(), 2);
        QCOMPARE(chosen.at(0).id, 4);
        QCOMPARE(chosen.at(1).id, 6);
    }

    /** <summary>A panel of 21 pixels is made 20; a panel of exactly 20 or 19 keeps its thickness.</summary> */
    void thicknessBoundaryAtTwenty()
    {
        const QList<Panel> thick = {panel(1, "bottom", 0, true, 21)};
        QCOMPARE(outOfTheWay(thick, thick).at(0).height, 20);
        const QList<Panel> exact = {panel(1, "bottom", 0, true, 20)};
        QCOMPARE(outOfTheWay(exact, exact).at(0).height, -1);
        const QList<Panel> thin = {panel(1, "bottom", 0, true, 19)};
        QCOMPARE(outOfTheWay(thin, thin).at(0).height, -1);
    }

    /** <summary>A main panel alone on its screen, already on the top, still goes to the top and hides itself.</summary> */
    void mainPanelAlreadyOnTop()
    {
        const QList<Panel> all = {panel(1, "top", 0, true, 44)};
        const QList<Move> moves = outOfTheWay(all, all);
        QCOMPARE(moves.size(), 1);
        QCOMPARE(moves.at(0).location, QStringLiteral("top"));
        QCOMPARE(moves.at(0).hiding, QStringLiteral("autohide"));
        QCOMPARE(moves.at(0).height, 20);
    }

    /** <summary>A taken top edge still lets the panel hide itself and get thinner, as the manual says.</summary> */
    void takenTopStillHidesAndThins()
    {
        const QList<Panel> all = {panel(1, "left", 0, true, 60), panel(2, "top", 0, false, 30)};
        const QList<Move> moves = outOfTheWay(mainPanels(all), all);
        QCOMPARE(moves.size(), 1);
        QCOMPARE(moves.at(0).location, QStringLiteral("left"));
        QCOMPARE(moves.at(0).hiding, QStringLiteral("autohide"));
        QCOMPARE(moves.at(0).height, 20);
    }

    /** <summary>A top panel on another screen does not stop the main panel going to the top.</summary> */
    void topOnAnotherScreenDoesNotBlock()
    {
        const QList<Panel> all = {panel(1, "bottom", 0, true, 44), panel(2, "top", 1, false, 30)};
        QCOMPARE(outOfTheWay(mainPanels(all), all).at(0).location, QStringLiteral("top"));
    }

    /** <summary>A floating or side panel on the same screen does not take the top edge.</summary> */
    void otherEdgesDoNotBlock()
    {
        const QList<Panel> all = {panel(1, "bottom", 0, true, 44), panel(2, "floating", 0, false, 30), panel(3, "right", 0, false, 30)};
        QCOMPARE(outOfTheWay(mainPanels(all), all).at(0).location, QStringLiteral("top"));
    }

    /** <summary>Three main panels on one screen: at most one goes to the top.</summary> */
    void threeMainPanelsAtMostOneOnTop()
    {
        const QList<Panel> all = {panel(1, "bottom", 0, true, 44), panel(2, "left", 0, true, 44), panel(3, "right", 0, true, 44)};
        const QList<Move> moves = outOfTheWay(all, all);
        QCOMPARE(moves.size(), 3);
        int onTop = 0;
        for (const Move &m : moves) {
            if (m.location == QStringLiteral("top")) {
                ++onTop;
            }
            QCOMPARE(m.hiding, QStringLiteral("autohide"));
        }
        QVERIFY(onTop <= 1);
    }

    /** <summary>Each move names the panel it is for, in the order chosen.</summary> */
    void movesFollowChosenOrder()
    {
        const QList<Panel> all = {panel(8, "bottom", 0, true, 44), panel(3, "bottom", 1, true, 44)};
        const QList<Move> moves = outOfTheWay(all, all);
        QCOMPARE(moves.size(), 2);
        QCOMPARE(moves.at(0).id, 8);
        QCOMPARE(moves.at(1).id, 3);
    }

    /** <summary>Nothing to remember gives an empty text, and an empty text gives no moves.</summary> */
    void savedEmptyBothWays()
    {
        QVERIFY(encodeSaved(QList<Panel>()).isEmpty());
        QVERIFY(decodeSaved(QString()).isEmpty());
    }

    /** <summary>A panel with an invalid word is left out of what is remembered; the others stay.</summary> */
    void encodeLeavesOutInvalidWords()
    {
        Panel badEdge = panel(1, "middle", 0, true, 44);
        Panel badHiding = panel(2, "top", 0, true, 44);
        badHiding.hiding = QStringLiteral("vanish");
        Panel good = panel(3, "right", 0, true, 44);
        good.hiding = QStringLiteral("windowscover");
        QCOMPARE(encodeSaved({badEdge, badHiding, good}), QStringLiteral("3,right,windowscover,44"));
    }

    /** <summary>Edge, hiding and thickness all round trip, for every hiding word.</summary> */
    void roundTripEveryHidingWord()
    {
        QList<Panel> before;
        int id = 1;
        for (const char *word : {"none", "autohide", "dodgewindows", "windowsgobelow", "windowscover"}) {
            Panel p = panel(id, "top", 0, true, 20 + id);
            p.hiding = QString::fromLatin1(word);
            before.append(p);
            ++id;
        }
        const QList<Move> back = decodeSaved(encodeSaved(before));
        QCOMPARE(back.size(), before.size());
        for (int i = 0; i < back.size(); ++i) {
            QCOMPARE(back.at(i).id, before.at(i).id);
            QCOMPARE(back.at(i).location, before.at(i).location);
            QCOMPARE(back.at(i).hiding, before.at(i).hiding);
            QCOMPARE(back.at(i).height, before.at(i).height);
        }
    }

    /** <summary>The thickness limits 20 and 500 are read back; 19 and 501 leave the thickness alone but keep the edge and hiding.</summary> */
    void decodeThicknessBoundaries()
    {
        const QList<Move> back = decodeSaved(QStringLiteral("1,top,none,20;2,top,none,500;3,left,autohide,19;4,right,none,501"));
        QCOMPARE(back.size(), 4);
        QCOMPARE(back.at(0).height, 20);
        QCOMPARE(back.at(1).height, 500);
        QCOMPARE(back.at(2).height, -1);
        QCOMPARE(back.at(2).location, QStringLiteral("left"));
        QCOMPARE(back.at(2).hiding, QStringLiteral("autohide"));
        QCOMPARE(back.at(3).height, -1);
    }

    /** <summary>Words in the wrong letter case or with spaces are refused when reading back.</summary> */
    void decodeRefusesInexactWords()
    {
        QVERIFY(decodeSaved(QStringLiteral("1,Top,none,30")).isEmpty());
        QVERIFY(decodeSaved(QStringLiteral("1,top,AUTOHIDE,30")).isEmpty());
        QVERIFY(decodeSaved(QStringLiteral("1,top,vanish,30")).isEmpty());
        QVERIFY(decodeSaved(QStringLiteral("1,,none,30")).isEmpty());
    }

    /** <summary>An entry whose number is not a number is refused, and a good neighbour still reads.</summary> */
    void decodeBadIdLeavesGoodNeighbour()
    {
        const QList<Move> back = decodeSaved(QStringLiteral("1x,top,none,30;2,top,none,30"));
        QCOMPARE(back.size(), 1);
        QCOMPARE(back.at(0).id, 2);
    }

    /** <summary>Whatever a hand edited record holds, a script made from it carries only numbers and the fixed words.</summary> */
    void scriptFromHostileRecordIsClean()
    {
        const QString hostile = QStringLiteral("1,top\"+x+\",none,30;2,top,none\\\");evil();(\";3,top,none,30\";evil();\"");
        const QString script = applyScript(decodeSaved(hostile));
        QVERIFY(!script.contains(QStringLiteral("evil")));
        QVERIFY(!script.contains(QStringLiteral("+x+")));
    }

    /** <summary>Moves with an invalid word or a negative number are left out of the script; valid ones stay.</summary> */
    void scriptLeavesOutBadMovesOnly()
    {
        const Move good = move(4, "left", "none", -1);
        const QString script = applyScript({move(-1, "top", "none", 30), move(5, "middle", "none", 30), move(6, "top", "vanish", 30), good});
        QVERIFY(script.contains(QStringLiteral("panelById(4)")));
        QVERIFY(!script.contains(QStringLiteral("panelById(5)")));
        QVERIFY(!script.contains(QStringLiteral("panelById(6)")));
        QVERIFY(!script.contains(QStringLiteral("panelById(-1)")));
        QVERIFY(applyScript({move(-1, "top", "none", 30)}).isEmpty());
    }

    /** <summary>A move with no thickness never sets one, and one with a thickness does.</summary> */
    void scriptSetsThicknessOnlyWhenThere()
    {
        QVERIFY(!applyScript({move(1, "top", "none", -1)}).contains(QStringLiteral("p.height")));
        QVERIFY(applyScript({move(1, "top", "none", 33)}).contains(QStringLiteral("p.height = 33")));
    }

    /** <summary>Several moves each get their own panel lookup, so a missing panel does not stop the rest.</summary> */
    void scriptCoversEveryPanel()
    {
        const QString script = applyScript({move(1, "top", "autohide", 20), move(2, "left", "none", -1)});
        QVERIFY(script.contains(QStringLiteral("panelById(1)")));
        QVERIFY(script.contains(QStringLiteral("panelById(2)")));
        QVERIFY(script.contains(QStringLiteral("p.location = \"left\"")));
    }

    /** <summary>The yes words, in any letter case, switch the tray icon and the panel option on.</summary> */
    void storeReadsYesWords()
    {
        for (const char *word : {"true", "yes", "on", "1", "TRUE", "Yes", "ON"}) {
            QTemporaryDir tmp;
            const QString path = tmp.filePath(QStringLiteral("wobbledockrc"));
            {
                QSettings file(path, QSettings::IniFormat);
                file.setValue(QStringLiteral("Program/trayIcon"), QString::fromLatin1(word));
                file.setValue(QStringLiteral("Program/hidePlasmaPanel"), QString::fromLatin1(word));
                file.sync();
            }
            DockStore store(path);
            QVERIFY2(store.trayIcon(), word);
            QVERIFY2(store.hidePlasmaPanel(), word);
        }
    }

    /** <summary>The no words, in any letter case, switch both options off.</summary> */
    void storeReadsNoWords()
    {
        for (const char *word : {"false", "no", "off", "0", "FALSE", "No", "OFF"}) {
            QTemporaryDir tmp;
            const QString path = tmp.filePath(QStringLiteral("wobbledockrc"));
            {
                QSettings file(path, QSettings::IniFormat);
                file.setValue(QStringLiteral("Program/trayIcon"), QString::fromLatin1(word));
                file.setValue(QStringLiteral("Program/hidePlasmaPanel"), QString::fromLatin1(word));
                file.sync();
            }
            DockStore store(path);
            QVERIFY2(!store.trayIcon(), word);
            QVERIFY2(!store.hidePlasmaPanel(), word);
        }
    }

    /** <summary>A word that is neither yes nor no gives each option its own default: tray icon on, panel moving off.</summary> */
    void storeJunkGivesDefaults()
    {
        QTemporaryDir tmp;
        const QString path = tmp.filePath(QStringLiteral("wobbledockrc"));
        {
            QSettings file(path, QSettings::IniFormat);
            file.setValue(QStringLiteral("Program/trayIcon"), QStringLiteral("maybe"));
            file.setValue(QStringLiteral("Program/hidePlasmaPanel"), QStringLiteral("2"));
            file.sync();
        }
        DockStore store(path);
        QVERIFY(store.trayIcon());
        QVERIFY(!store.hidePlasmaPanel());
    }

    /** <summary>Switching the panel option on and off again is saved and read back as off, with one signal each way.</summary> */
    void storePanelOptionOnThenOff()
    {
        QTemporaryDir tmp;
        const QString path = tmp.filePath(QStringLiteral("wobbledockrc"));
        {
            DockStore store(path);
            QSignalSpy spy(&store, &DockStore::hidePlasmaPanelChanged);
            store.setHidePlasmaPanel(true);
            store.setHidePlasmaPanel(false);
            QCOMPARE(spy.count(), 2);
        }
        DockStore again(path);
        QVERIFY(!again.hidePlasmaPanel());
    }

    /** <summary>A saved record survives a restart exactly, and is kept in memory in the same run.</summary> */
    void storeSavedRecordSurvives()
    {
        QTemporaryDir tmp;
        const QString path = tmp.filePath(QStringLiteral("wobbledockrc"));
        const QString record = QStringLiteral("3,bottom,none,44;4,left,dodgewindows,-1");
        {
            DockStore store(path);
            store.setPlasmaPanelSaved(record);
            QCOMPARE(store.plasmaPanelSaved(), record);
        }
        DockStore again(path);
        QCOMPARE(again.plasmaPanelSaved(), record);
    }

    /** <summary>A hand edit back to the defaults is announced on reload, and an unchanged reload is silent.</summary> */
    void storeReloadAnnouncesEachChangeOnce()
    {
        QTemporaryDir tmp;
        const QString path = tmp.filePath(QStringLiteral("wobbledockrc"));
        DockStore store(path);
        store.setTrayIcon(false);
        store.setHidePlasmaPanel(true);
        QSignalSpy tray(&store, &DockStore::trayIconChanged);
        QSignalSpy panel(&store, &DockStore::hidePlasmaPanelChanged);
        store.reload();
        QCOMPARE(tray.count(), 0);
        QCOMPARE(panel.count(), 0);
        {
            QSettings file(path, QSettings::IniFormat);
            file.setValue(QStringLiteral("Program/trayIcon"), QStringLiteral("true"));
            file.setValue(QStringLiteral("Program/hidePlasmaPanel"), QStringLiteral("false"));
            file.sync();
        }
        store.reload();
        QVERIFY(store.trayIcon());
        QVERIFY(!store.hidePlasmaPanel());
        QCOMPARE(tray.count(), 1);
        QCOMPARE(panel.count(), 1);
        store.reload();
        QCOMPARE(tray.count(), 1);
        QCOMPARE(panel.count(), 1);
    }

    /** <summary>A hand edit that changes only the tray icon announces only the tray icon.</summary> */
    void storeReloadAnnouncesOnlyWhatChanged()
    {
        QTemporaryDir tmp;
        const QString path = tmp.filePath(QStringLiteral("wobbledockrc"));
        DockStore store(path);
        QSignalSpy tray(&store, &DockStore::trayIconChanged);
        QSignalSpy panel(&store, &DockStore::hidePlasmaPanelChanged);
        {
            QSettings file(path, QSettings::IniFormat);
            file.setValue(QStringLiteral("Program/trayIcon"), QStringLiteral("off"));
            file.sync();
        }
        store.reload();
        QVERIFY(!store.trayIcon());
        QCOMPARE(tray.count(), 1);
        QCOMPARE(panel.count(), 0);
    }
};

QTEST_GUILESS_MAIN(TstSpecPanelRules)
#include "tst_spec_panelrules.moc"
