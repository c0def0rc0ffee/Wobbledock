/**
 * <summary>Tests for the choice of edge Plasma's panel hides on: the words accepted, where each panel is moved, and the store's key for it.</summary>
 * <remarks>
 * The store tests each use a settings file in their own temporary folder, so
 * nothing on the desktop is read or changed.
 * </remarks>
 */
#include <QtTest>

#include "DockStore.h"
#include "PanelRules.h"

#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>

using namespace Wobbledock::PanelRules;

/** <summary>Tests for the hide edge in PanelRules and DockStore.</summary> */
class TstSpecPanelEdge : public QObject
{
    Q_OBJECT

private:
    /**
     * <summary>Makes a panel without going through the listing text.</summary>
     * <param name="id">The panel's number.</param>
     * <param name="location">The edge it is on.</param>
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
     * <summary>The four edges a panel may hide on.</summary>
     * <returns>top, bottom, left and right.</returns>
     */
    static QStringList edges()
    {
        return {QStringLiteral("top"), QStringLiteral("bottom"), QStringLiteral("left"), QStringLiteral("right")};
    }

    /**
     * <summary>An edge that is not the one given, for placing a panel away from it.</summary>
     * <param name="edge">One of the four edges.</param>
     * <returns>The opposite edge.</returns>
     */
    static QString opposite(const QString &edge)
    {
        if (edge == QStringLiteral("top")) {
            return QStringLiteral("bottom");
        }
        if (edge == QStringLiteral("bottom")) {
            return QStringLiteral("top");
        }
        if (edge == QStringLiteral("left")) {
            return QStringLiteral("right");
        }
        return QStringLiteral("left");
    }

    /**
     * <summary>Writes the edge key into a settings file, as an editor would.</summary>
     * <param name="path">The settings file.</param>
     * <param name="value">The text to put under the key.</param>
     */
    static void writeEdge(const QString &path, const QString &value)
    {
        QSettings file(path, QSettings::IniFormat);
        file.setValue(QStringLiteral("Program/plasmaPanelEdge"), value);
        file.sync();
    }

    /**
     * <summary>Reads the edge key straight from a settings file.</summary>
     * <param name="path">The settings file.</param>
     * <returns>The text under the key, or empty when the key is missing.</returns>
     */
    static QString readEdge(const QString &path)
    {
        const QSettings file(path, QSettings::IniFormat);
        return file.value(QStringLiteral("Program/plasmaPanelEdge")).toString();
    }

private Q_SLOTS:
    /** <summary>Each of the four edges, exactly as written, is a valid hide edge.</summary> */
    void validHideEdgeAcceptsTheFourEdges()
    {
        for (const QString &edge : edges()) {
            QVERIFY2(validHideEdge(edge), qPrintable(edge));
        }
    }

    /** <summary>Floating, other letter cases, empty text, spaces and nonsense are not valid hide edges.</summary> */
    void validHideEdgeRefusesEverythingElse()
    {
        const QStringList words = {QString(),
                                   QStringLiteral(""),
                                   QStringLiteral("floating"),
                                   QStringLiteral("Top"),
                                   QStringLiteral("BOTTOM"),
                                   QStringLiteral("Left"),
                                   QStringLiteral("rIght"),
                                   QStringLiteral(" top"),
                                   QStringLiteral("top "),
                                   QStringLiteral("to p"),
                                   QStringLiteral("top left"),
                                   QStringLiteral("left\n"),
                                   QStringLiteral("middle"),
                                   QStringLiteral("top\";evil();\"")};
        for (const QString &word : words) {
            QVERIFY2(!validHideEdge(word), qPrintable(word));
        }
    }

    /** <summary>A clean word that is already an edge is returned unchanged.</summary> */
    void cleanHideEdgeKeepsTheFourEdges()
    {
        for (const QString &edge : edges()) {
            QCOMPARE(cleanHideEdge(edge), edge);
        }
    }

    /** <summary>A word is trimmed and lower cased before it is judged.</summary> */
    void cleanHideEdgeTrimsAndLowerCases()
    {
        QCOMPARE(cleanHideEdge(QStringLiteral(" Left ")), QStringLiteral("left"));
        QCOMPARE(cleanHideEdge(QStringLiteral("\tBOTTOM\n")), QStringLiteral("bottom"));
        QCOMPARE(cleanHideEdge(QStringLiteral("Right")), QStringLiteral("right"));
        QCOMPARE(cleanHideEdge(QStringLiteral("  tOp")), QStringLiteral("top"));
    }

    /** <summary>Empty text, floating, nonsense and script like text all become top.</summary> */
    void cleanHideEdgeGivesTopForAnythingElse()
    {
        const QStringList words = {QString(),
                                   QStringLiteral("   "),
                                   QStringLiteral("floating"),
                                   QStringLiteral(" Floating "),
                                   QStringLiteral("middle"),
                                   QStringLiteral("le ft"),
                                   QStringLiteral("leftx"),
                                   QStringLiteral("bottom right"),
                                   QStringLiteral("left\";evil();\"")};
        for (const QString &word : words) {
            QCOMPARE(cleanHideEdge(word), QStringLiteral("top"));
        }
    }

    /** <summary>A main panel with a free chosen edge is sent to that edge, hiding itself, 20 pixels thick.</summary> */
    void outOfTheWaySendsThePanelToTheChosenEdge()
    {
        for (const QString &edge : edges()) {
            Panel p = panel(7, "top", 0, true, 44);
            p.location = opposite(edge);
            const QList<Panel> all = {p};
            const QList<Move> moves = outOfTheWay(all, all, edge);
            QCOMPARE(moves.size(), 1);
            QCOMPARE(moves.at(0).id, 7);
            QCOMPARE(moves.at(0).location, edge);
            QCOMPARE(moves.at(0).hiding, QStringLiteral("autohide"));
            QCOMPARE(moves.at(0).height, 20);
        }
    }

    /** <summary>Leaving the edge out behaves as top.</summary> */
    void outOfTheWayWithNoEdgeUsesTop()
    {
        const QList<Panel> all = {panel(1, "bottom", 0, true, 44)};
        const QList<Move> moves = outOfTheWay(all, all);
        QCOMPARE(moves.size(), 1);
        QCOMPARE(moves.at(0).location, QStringLiteral("top"));
    }

    /** <summary>An edge word that is not one of the four, as written, is taken as top.</summary> */
    void outOfTheWayTakesAnInvalidEdgeAsTop()
    {
        const QList<Panel> all = {panel(1, "bottom", 0, true, 44)};
        const QStringList words = {QString(), QStringLiteral("floating"), QStringLiteral("middle"), QStringLiteral("top\";evil();\"")};
        for (const QString &word : words) {
            const QList<Move> moves = outOfTheWay(all, all, word);
            QCOMPARE(moves.size(), 1);
            QCOMPARE(moves.at(0).location, QStringLiteral("top"));
        }
    }

    /** <summary>With nothing chosen there are no moves, whatever the edge.</summary> */
    void outOfTheWayWithNothingChosenGivesNoMoves()
    {
        const QList<Panel> all = {panel(1, "bottom", 0, false, 44)};
        for (const QString &edge : edges()) {
            QVERIFY(outOfTheWay(QList<Panel>(), all, edge).isEmpty());
            QVERIFY(outOfTheWay(QList<Panel>(), QList<Panel>(), edge).isEmpty());
        }
    }

    /** <summary>There is one move for each chosen panel, in the order chosen.</summary> */
    void outOfTheWayKeepsTheChosenOrder()
    {
        const QList<Panel> all = {panel(8, "bottom", 0, true, 44), panel(3, "bottom", 1, true, 44), panel(5, "top", 2, true, 44)};
        const QList<Move> moves = outOfTheWay(all, all, QStringLiteral("left"));
        QCOMPARE(moves.size(), 3);
        QCOMPARE(moves.at(0).id, 8);
        QCOMPARE(moves.at(1).id, 3);
        QCOMPARE(moves.at(2).id, 5);
        for (const Move &m : moves) {
            QCOMPARE(m.location, QStringLiteral("left"));
        }
    }

    /** <summary>A panel over 20 pixels is made 20; one of 20 or under, or of unknown thickness, is left alone.</summary> */
    void outOfTheWayThinsOnlyPanelsOverTwenty()
    {
        const QList<QPair<int, int>> cases = {{500, 20}, {21, 20}, {20, -1}, {19, -1}, {0, -1}, {-1, -1}};
        for (const auto &[before, after] : cases) {
            const QList<Panel> all = {panel(1, "bottom", 0, true, before)};
            const QList<Move> moves = outOfTheWay(all, all, QStringLiteral("right"));
            QCOMPARE(moves.size(), 1);
            QCOMPARE(moves.at(0).height, after);
            QCOMPARE(moves.at(0).hiding, QStringLiteral("autohide"));
        }
    }

    /** <summary>Another panel on the chosen edge of the same screen makes the chosen panel keep its own edge, still hiding and thinned.</summary> */
    void outOfTheWayKeepsOwnEdgeWhenChosenEdgeIsTaken()
    {
        for (const QString &edge : edges()) {
            Panel main = panel(1, "top", 0, true, 44);
            main.location = opposite(edge);
            Panel other = panel(2, "top", 0, false, 30);
            other.location = edge;
            const QList<Panel> chosen = {main};
            const QList<Panel> all = {main, other};
            const QList<Move> moves = outOfTheWay(chosen, all, edge);
            QCOMPARE(moves.size(), 1);
            QCOMPARE(moves.at(0).id, 1);
            QCOMPARE(moves.at(0).location, opposite(edge));
            QCOMPARE(moves.at(0).hiding, QStringLiteral("autohide"));
            QCOMPARE(moves.at(0).height, 20);
        }
    }

    /** <summary>Panels on edges other than the chosen one do not block it, the top included.</summary> */
    void outOfTheWayIgnoresPanelsOnOtherEdges()
    {
        const QList<Panel> all = {panel(1, "bottom", 0, true, 44), panel(2, "top", 0, false, 30), panel(3, "right", 0, false, 30),
                                  panel(4, "floating", 0, false, 30), panel(5, "bottom", 0, false, 30)};
        const QList<Panel> chosen = {all.at(0)};
        const QList<Move> moves = outOfTheWay(chosen, all, QStringLiteral("left"));
        QCOMPARE(moves.size(), 1);
        QCOMPARE(moves.at(0).location, QStringLiteral("left"));
    }

    /** <summary>A panel on the chosen edge of a different screen does not block it.</summary> */
    void outOfTheWayIgnoresTheChosenEdgeOfAnotherScreen()
    {
        for (const QString &edge : edges()) {
            Panel main = panel(1, "top", 0, true, 44);
            main.location = opposite(edge);
            Panel other = panel(2, "top", 1, false, 30);
            other.location = edge;
            const QList<Panel> chosen = {main};
            const QList<Panel> all = {main, other};
            const QList<Move> moves = outOfTheWay(chosen, all, edge);
            QCOMPARE(moves.size(), 1);
            QCOMPARE(moves.at(0).location, edge);
        }
    }

    /** <summary>Of two chosen panels on one screen the first goes to the chosen edge and the second keeps its own.</summary> */
    void outOfTheWayNeverSendsTwoChosenPanelsToOneEdge()
    {
        const QList<Panel> all = {panel(1, "bottom", 0, true, 44), panel(2, "right", 0, true, 44)};
        const QList<Move> moves = outOfTheWay(all, all, QStringLiteral("left"));
        QCOMPARE(moves.size(), 2);
        QCOMPARE(moves.at(0).id, 1);
        QCOMPARE(moves.at(0).location, QStringLiteral("left"));
        QCOMPARE(moves.at(1).id, 2);
        QCOMPARE(moves.at(1).location, QStringLiteral("right"));
        QCOMPARE(moves.at(1).hiding, QStringLiteral("autohide"));
        QCOMPARE(moves.at(1).height, 20);
    }

    /** <summary>A chosen panel already on the chosen edge does not block itself.</summary> */
    void outOfTheWayPanelDoesNotBlockItself()
    {
        for (const QString &edge : edges()) {
            Panel main = panel(1, "top", 0, true, 44);
            main.location = edge;
            const QList<Panel> all = {main};
            const QList<Move> moves = outOfTheWay(all, all, edge);
            QCOMPARE(moves.size(), 1);
            QCOMPARE(moves.at(0).location, edge);
            QCOMPARE(moves.at(0).hiding, QStringLiteral("autohide"));
            QCOMPARE(moves.at(0).height, 20);
        }
    }

    /** <summary>Panels read from the listing text are moved to the chosen edge in the same way.</summary> */
    void outOfTheWayWorksOnParsedPanels()
    {
        const QList<Panel> all = parseList(QStringLiteral("3|bottom|none|0|1|44\n4|left|none|0|0|30\n"));
        QCOMPARE(all.size(), 2);
        const QList<Move> blocked = outOfTheWay(mainPanels(all), all, QStringLiteral("left"));
        QCOMPARE(blocked.size(), 1);
        QCOMPARE(blocked.at(0).location, QStringLiteral("bottom"));
        const QList<Move> open = outOfTheWay(mainPanels(all), all, QStringLiteral("right"));
        QCOMPARE(open.size(), 1);
        QCOMPARE(open.at(0).id, 3);
        QCOMPARE(open.at(0).location, QStringLiteral("right"));
    }

    /** <summary>The script for a move to a chosen edge sets that edge.</summary> */
    void applyScriptSetsTheChosenEdge()
    {
        const QList<Panel> all = {panel(1, "floating", 0, true, 44)};
        for (const QString &edge : edges()) {
            const QString script = applyScript(outOfTheWay(all, all, edge));
            QVERIFY2(script.contains(QStringLiteral("p.location = \"%1\"").arg(edge)), qPrintable(script));
        }
    }

    /** <summary>A fresh store hides the panel on the top.</summary> */
    void storeEdgeIsTopOnAFreshStore()
    {
        QTemporaryDir tmp;
        DockStore store(tmp.filePath(QStringLiteral("wobbledockrc")));
        QCOMPARE(store.plasmaPanelEdge(), QStringLiteral("top"));
    }

    /** <summary>A settings file without the key gives the top.</summary> */
    void storeEdgeIsTopWhenTheKeyIsMissing()
    {
        QTemporaryDir tmp;
        const QString path = tmp.filePath(QStringLiteral("wobbledockrc"));
        {
            QSettings file(path, QSettings::IniFormat);
            file.setValue(QStringLiteral("Program/hidePlasmaPanel"), QStringLiteral("true"));
            file.sync();
        }
        DockStore store(path);
        QCOMPARE(store.plasmaPanelEdge(), QStringLiteral("top"));
    }

    /** <summary>Setting an edge saves it at once under its key and announces it once.</summary> */
    void storeSetterSavesAtOnceAndAnnouncesOnce()
    {
        QTemporaryDir tmp;
        const QString path = tmp.filePath(QStringLiteral("wobbledockrc"));
        DockStore store(path);
        QSignalSpy spy(&store, &DockStore::plasmaPanelEdgeChanged);
        store.setPlasmaPanelEdge(QStringLiteral("left"));
        QCOMPARE(store.plasmaPanelEdge(), QStringLiteral("left"));
        QCOMPARE(readEdge(path), QStringLiteral("left"));
        QCOMPARE(spy.count(), 1);
        store.setPlasmaPanelEdge(QStringLiteral("right"));
        QCOMPARE(readEdge(path), QStringLiteral("right"));
        QCOMPARE(spy.count(), 2);
        store.setPlasmaPanelEdge(QStringLiteral("top"));
        QCOMPARE(store.plasmaPanelEdge(), QStringLiteral("top"));
        QCOMPARE(readEdge(path), QStringLiteral("top"));
        QCOMPARE(spy.count(), 3);
    }

    /** <summary>Setting the value already held announces nothing, however it is typed.</summary> */
    void storeSetterIsSilentForTheSameValue()
    {
        QTemporaryDir tmp;
        DockStore store(tmp.filePath(QStringLiteral("wobbledockrc")));
        store.setPlasmaPanelEdge(QStringLiteral("bottom"));
        QSignalSpy spy(&store, &DockStore::plasmaPanelEdgeChanged);
        store.setPlasmaPanelEdge(QStringLiteral("bottom"));
        store.setPlasmaPanelEdge(QStringLiteral(" Bottom "));
        QCOMPARE(spy.count(), 0);
        QCOMPARE(store.plasmaPanelEdge(), QStringLiteral("bottom"));
    }

    /** <summary>The setter trims and lower cases the word before keeping and saving it.</summary> */
    void storeSetterCleansTheWord()
    {
        QTemporaryDir tmp;
        const QString path = tmp.filePath(QStringLiteral("wobbledockrc"));
        DockStore store(path);
        store.setPlasmaPanelEdge(QStringLiteral(" Right "));
        QCOMPARE(store.plasmaPanelEdge(), QStringLiteral("right"));
        QCOMPARE(readEdge(path), QStringLiteral("right"));
    }

    /** <summary>An invalid word while the value is already top announces nothing.</summary> */
    void storeSetterInvalidWordOnTopIsSilent()
    {
        QTemporaryDir tmp;
        DockStore store(tmp.filePath(QStringLiteral("wobbledockrc")));
        QSignalSpy spy(&store, &DockStore::plasmaPanelEdgeChanged);
        store.setPlasmaPanelEdge(QStringLiteral("floating"));
        store.setPlasmaPanelEdge(QString());
        store.setPlasmaPanelEdge(QStringLiteral("nonsense"));
        QCOMPARE(spy.count(), 0);
        QCOMPARE(store.plasmaPanelEdge(), QStringLiteral("top"));
    }

    /** <summary>An invalid word while another edge is held changes it to top, with one signal.</summary> */
    void storeSetterInvalidWordGoesBackToTop()
    {
        QTemporaryDir tmp;
        const QString path = tmp.filePath(QStringLiteral("wobbledockrc"));
        DockStore store(path);
        store.setPlasmaPanelEdge(QStringLiteral("left"));
        QSignalSpy spy(&store, &DockStore::plasmaPanelEdgeChanged);
        store.setPlasmaPanelEdge(QStringLiteral("floating"));
        QCOMPARE(store.plasmaPanelEdge(), QStringLiteral("top"));
        QCOMPARE(readEdge(path), QStringLiteral("top"));
        QCOMPARE(spy.count(), 1);
    }

    /** <summary>A new store on the same file reads the saved edge back.</summary> */
    void storeEdgeSurvivesARestart()
    {
        for (const QString &edge : edges()) {
            QTemporaryDir tmp;
            const QString path = tmp.filePath(QStringLiteral("wobbledockrc"));
            {
                DockStore store(path);
                store.setPlasmaPanelEdge(edge);
            }
            DockStore again(path);
            QCOMPARE(again.plasmaPanelEdge(), edge);
        }
    }

    /** <summary>A hand edited value is cleaned as it is read, and anything that is not an edge reads as top.</summary> */
    void storeCleansAHandEditedValue()
    {
        const QList<QPair<QString, QString>> cases = {{QStringLiteral(" Left "), QStringLiteral("left")},
                                                      {QStringLiteral("BOTTOM"), QStringLiteral("bottom")},
                                                      {QStringLiteral("floating"), QStringLiteral("top")},
                                                      {QStringLiteral("nonsense"), QStringLiteral("top")},
                                                      {QString(), QStringLiteral("top")}};
        for (const auto &[written, expected] : cases) {
            QTemporaryDir tmp;
            const QString path = tmp.filePath(QStringLiteral("wobbledockrc"));
            writeEdge(path, written);
            DockStore store(path);
            QCOMPARE(store.plasmaPanelEdge(), expected);
        }
    }

    /** <summary>Changing the edge leaves the panel option and the remembered panels alone.</summary> */
    void storeEdgeChangeLeavesThePanelOptionAndRecordAlone()
    {
        QTemporaryDir tmp;
        const QString path = tmp.filePath(QStringLiteral("wobbledockrc"));
        const QString record = QStringLiteral("3,bottom,none,44");
        for (const bool hide : {false, true}) {
            DockStore store(path);
            store.setHidePlasmaPanel(hide);
            store.setPlasmaPanelSaved(record);
            QSignalSpy spy(&store, &DockStore::hidePlasmaPanelChanged);
            for (const QString &edge : edges()) {
                store.setPlasmaPanelEdge(edge);
                QCOMPARE(store.hidePlasmaPanel(), hide);
                QCOMPARE(store.plasmaPanelSaved(), record);
            }
            QCOMPARE(spy.count(), 0);
            DockStore again(path);
            QCOMPARE(again.hidePlasmaPanel(), hide);
            QCOMPARE(again.plasmaPanelSaved(), record);
        }
    }

    /** <summary>A file edit of the key is followed on reload, announced once, and leaves the panel option unannounced.</summary> */
    void storeReloadFollowsAFileEdit()
    {
        QTemporaryDir tmp;
        const QString path = tmp.filePath(QStringLiteral("wobbledockrc"));
        DockStore store(path);
        QSignalSpy edge(&store, &DockStore::plasmaPanelEdgeChanged);
        QSignalSpy hide(&store, &DockStore::hidePlasmaPanelChanged);
        writeEdge(path, QStringLiteral(" Left "));
        store.reload();
        QCOMPARE(store.plasmaPanelEdge(), QStringLiteral("left"));
        QCOMPARE(edge.count(), 1);
        store.reload();
        QCOMPARE(edge.count(), 1);
        writeEdge(path, QStringLiteral("floating"));
        store.reload();
        QCOMPARE(store.plasmaPanelEdge(), QStringLiteral("top"));
        QCOMPARE(edge.count(), 2);
        QCOMPARE(hide.count(), 0);
    }

    /** <summary>Removing the key from the file gives the top again on reload.</summary> */
    void storeReloadGivesTopWhenTheKeyIsRemoved()
    {
        QTemporaryDir tmp;
        const QString path = tmp.filePath(QStringLiteral("wobbledockrc"));
        DockStore store(path);
        store.setPlasmaPanelEdge(QStringLiteral("right"));
        QSignalSpy spy(&store, &DockStore::plasmaPanelEdgeChanged);
        {
            QSettings file(path, QSettings::IniFormat);
            file.remove(QStringLiteral("Program/plasmaPanelEdge"));
            file.sync();
        }
        store.reload();
        QCOMPARE(store.plasmaPanelEdge(), QStringLiteral("top"));
        QCOMPARE(spy.count(), 1);
    }

    /** <summary>Reading back the store's own write announces nothing.</summary> */
    void storeReloadOfItsOwnWriteIsSilent()
    {
        QTemporaryDir tmp;
        DockStore store(tmp.filePath(QStringLiteral("wobbledockrc")));
        store.setPlasmaPanelEdge(QStringLiteral("bottom"));
        QSignalSpy spy(&store, &DockStore::plasmaPanelEdgeChanged);
        store.reload();
        QCOMPARE(store.plasmaPanelEdge(), QStringLiteral("bottom"));
        QCOMPARE(spy.count(), 0);
    }
};

QTEST_GUILESS_MAIN(TstSpecPanelEdge)
#include "tst_spec_paneledge.moc"
