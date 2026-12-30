/**
 * <summary>Specification tests for the Cinnamon panel rules, written from the written specification alone.</summary>
 * <remarks>
 * Covers reading and writing gsettings lists, reading panels, choosing the main
 * ones, moving them out of the way, changing only their entries in the two
 * lists, and remembering them so they can be put back.
 * </remarks>
 */
#include <QtTest>

#include "CinnamonPanelRules.h"

using namespace Wobbledock::CinnamonPanelRules;

/** <summary>Specification tests for the Cinnamon panel rules.</summary> */
class TstSpecCinnamonPanelRules : public QObject
{
    Q_OBJECT

    /**
     * <summary>Splits a list written with "|" between items.</summary>
     * <param name="text">The items.</param>
     * <returns>The items in order, none for empty text.</returns>
     */
    static QStringList items(const char *text)
    {
        return QString::fromLatin1(text).split(QLatin1Char('|'), Qt::SkipEmptyParts);
    }

    /**
     * <summary>Builds a panel.</summary>
     * <param name="id">Its number.</param>
     * <param name="monitor">Its monitor.</param>
     * <param name="edge">Its edge.</param>
     * <param name="hiding">How it hides.</param>
     * <returns>The panel.</returns>
     */
    static Panel panel(int id, int monitor, const char *edge, const char *hiding = "false")
    {
        Panel p;
        p.id = id;
        p.monitor = monitor;
        p.edge = QString::fromLatin1(edge);
        p.hiding = QString::fromLatin1(hiding);
        return p;
    }

    /**
     * <summary>Writes panels as text so they can be compared.</summary>
     * <param name="panels">The panels.</param>
     * <returns>"id:monitor:edge:hiding" for each.</returns>
     */
    static QStringList shown(const QList<Panel> &panels)
    {
        QStringList out;
        for (const Panel &p : panels)
            out << QStringLiteral("%1:%2:%3:%4").arg(p.id).arg(p.monitor).arg(p.edge, p.hiding);
        return out;
    }

private Q_SLOTS:
    /** <summary>parseList reads what gsettings prints, with or without a line ending.</summary> */
    void parsesGsettingsOutput()
    {
        const auto two = parseList(QStringLiteral("['1:0:left', '2:1:top']\n"));
        QVERIFY(two.has_value());
        QCOMPARE(*two, items("1:0:left|2:1:top"));

        const auto bare = parseList(QStringLiteral("['1:0:left', '2:1:top']"));
        QVERIFY(bare.has_value());
        QCOMPARE(*bare, items("1:0:left|2:1:top"));
    }

    /** <summary>parseList reads an empty list, typed or plain.</summary> */
    void parsesEmptyLists()
    {
        for (const QString &text : {QStringLiteral("@as []"), QStringLiteral("@as []\n"), QStringLiteral("[]")}) {
            const auto got = parseList(text);
            QVERIFY2(got.has_value(), qPrintable(text));
            QVERIFY2(got->isEmpty(), qPrintable(text));
        }
    }

    /** <summary>parseList takes double quotes and every allowed character.</summary> */
    void parsesDoubleQuotesAndAllowedCharacters()
    {
        const auto got = parseList(QStringLiteral("[\"Az09:.@_- x\", 'panel1:left:2:grouped-window-list@cinnamon.org:2']"));
        QVERIFY(got.has_value());
        QCOMPARE(*got, items("Az09:.@_- x|panel1:left:2:grouped-window-list@cinnamon.org:2"));
    }

    /** <summary>Supplies text that is not a list that can be read in full.</summary> */
    void unreadableLists_data()
    {
        QTest::addColumn<QString>("text");

        /** <summary>Adds one row.</summary> <param name="name">Row name.</param> <param name="text">The text as UTF 8.</param> */
        const auto row = [](const char *name, const char *text) { QTest::newRow(name) << QString::fromUtf8(text); };

        row("empty", "");
        row("word", "nothing");
        row("type only", "@as");
        row("unclosed list", "['1:0:left'");
        row("unopened list", "'1:0:left']");
        row("not bracketed", "'1:0:left'");
        row("unclosed quote", "['1:0:left]");
        row("mismatched quotes", "['1:0:left\"]");
        row("unquoted", "[1, 2]");
        row("no comma", "['a' 'b']");
        row("text after", "['a'] extra");
        row("two lists", "['a']['b']");
        row("escape", "['it\\'s']");
        row("apostrophe in double quotes", "[\"it's\"]");
        row("backslash", "['a\\\\b']");
        row("semicolon", "['a;b']");
        row("comma inside", "['a,b']");
        row("slash", "['a/b']");
        row("dollar", "['$x']");
        row("accent", "['caf\xc3\xa9']");
        row("newline inside", "['a\nb']");
        row("tab inside", "['a\tb']");
        row("one bad item among good", "['1:0:left', 'b!d', '2:0:top']");
        row("error message", "No such schema");
    }

    /** <summary>A list that cannot be read in full gives nothing.</summary> */
    void unreadableLists()
    {
        QFETCH(QString, text);
        QVERIFY(!parseList(text).has_value());
    }

    /** <summary>formatList writes single quoted items, and "[]" for none.</summary> */
    void formats()
    {
        QCOMPARE(formatList(items("1:0:left|2:1:top")), QStringLiteral("['1:0:left', '2:1:top']"));
        QCOMPARE(formatList(items("1:0:left")), QStringLiteral("['1:0:left']"));
        QCOMPARE(formatList(QStringList()), QStringLiteral("[]"));
    }

    /** <summary>What formatList writes, parseList reads back unchanged.</summary> */
    void listRoundTrip()
    {
        for (const QStringList &list : {QStringList(), items("a b|@.:_-|1:0:left")}) {
            const auto back = parseList(formatList(list));
            QVERIFY(back.has_value());
            QCOMPARE(*back, list);
        }
    }

    /** <summary>panels gives one per well formed entry, in order, with its hiding.</summary> */
    void readsPanels()
    {
        const auto got = panels(items("3:1:right|1:0:bottom|2:0:top|12:2:left"), items("1:true|3:intel|2:false"));
        QCOMPARE(shown(got), items("3:1:right:intel|1:0:bottom:true|2:0:top:false|12:2:left:false"));
    }

    /** <summary>An entry that is not two whole numbers and an edge is left out.</summary> */
    void malformedPanelsLeftOut()
    {
        const auto got = panels(items("1:0|1:0:middle|-1:0:top|1:-1:top|a:0:top|1:b:top|1.5:0:top|1:0:TOP|"
                                      "1:0:floating|1:0:top:x|1::top|:0:top|junk|0:0:bottom"),
                                QStringList());
        QCOMPARE(shown(got), items("0:0:bottom:false"));
        QVERIFY(panels(QStringList(), items("1:true")).isEmpty());
    }

    /** <summary>A panel with no well formed hiding item of its own has "false".</summary> */
    void hidingDefaultsToFalse()
    {
        const auto got = panels(items("1:0:top"), items("10:true|11:intel|1:maybe|1|1:true:x|true"));
        QCOMPARE(shown(got), items("1:0:top:false"));
    }

    /** <summary>A panel is main when an applet of its number is a window list, whatever the case.</summary> */
    void mainPanelNames()
    {
        for (const char *name : {"window-list@cinnamon.org", "grouped-window-list@cinnamon.org",
                                 "WindowList@invented", "My-WINDOW-LIST@invented", "IcingTaskManager@invented"}) {
            const QStringList applets{QStringLiteral("panel1:left:2:%1:2").arg(QLatin1String(name))};
            QVERIFY2(mainPanels({panel(1, 0, "bottom")}, applets).size() == 1, name);
        }
    }

    /** <summary>Panels without a window list are not main, and order is kept without repeats.</summary> */
    void mainPanelsChosenByNumber()
    {
        const QList<Panel> all{panel(10, 0, "top"), panel(1, 0, "bottom"), panel(2, 0, "left"), panel(3, 1, "top")};
        const auto got = mainPanels(all, items("panel3:left:0:window-list@cinnamon.org:1|"
                                               "panel2:left:0:menu@cinnamon.org:2|"
                                               "panel10:left:0:grouped-window-list@cinnamon.org:3|"
                                               "panel10:right:0:window-list@cinnamon.org:4"));
        QCOMPARE(shown(got), items("10:0:top:false|3:1:top:false"));
    }

    /** <summary>With no window list, or only broken applet entries, nothing is main.</summary> */
    void noMainPanel()
    {
        const QList<Panel> all{panel(1, 0, "bottom")};
        QVERIFY(mainPanels(all, QStringList()).isEmpty());
        QVERIFY(mainPanels(all, items("panel1:left:0:menu@cinnamon.org:1")).isEmpty());
        QVERIFY(mainPanels(all, items("window-list|panelx:left:0:window-list@invented:1|"
                                      "panel2:left:0:window-list@cinnamon.org:2")).isEmpty());
    }

    /** <summary>A chosen panel goes to the free edge and hides, keeping id and monitor.</summary> */
    void movesToFreeEdge()
    {
        const Panel p = panel(1, 2, "bottom", "intel");
        QCOMPARE(shown(outOfTheWay({p}, {p}, QStringLiteral("right"))), items("1:2:right:true"));
        QVERIFY(outOfTheWay({}, {p}, QStringLiteral("top")).isEmpty());
    }

    /** <summary>The edge is cleaned, and anything unknown is top.</summary> */
    void edgeIsCleaned()
    {
        const Panel p = panel(1, 0, "bottom");
        for (const char *word : {"", "floating", "middle", "top;x", "TOP"})
            QCOMPARE(shown(outOfTheWay({p}, {p}, QLatin1String(word))), items("1:0:top:true"));
        QCOMPARE(shown(outOfTheWay({p}, {p}, QStringLiteral("  Left "))), items("1:0:left:true"));
    }

    /** <summary>A taken edge on the same monitor makes the panel keep its own.</summary> */
    void takenEdgeKeepsOwn()
    {
        const Panel mine = panel(1, 0, "bottom");
        const Panel other = panel(2, 0, "top");
        QCOMPARE(shown(outOfTheWay({mine}, {mine, other}, QStringLiteral("top"))), items("1:0:bottom:true"));
    }

    /** <summary>The same edge on another monitor is not taken.</summary> */
    void otherMonitorDoesNotBlock()
    {
        const Panel mine = panel(1, 0, "bottom");
        const Panel other = panel(2, 1, "top");
        QCOMPARE(shown(outOfTheWay({mine}, {mine, other}, QStringLiteral("top"))), items("1:0:top:true"));
    }

    /** <summary>Of two chosen on one monitor only the first is put on the edge.</summary> */
    void onePanelToAnEdge()
    {
        const Panel a = panel(1, 0, "bottom");
        const Panel b = panel(2, 0, "left");
        const Panel c = panel(3, 1, "bottom");
        QCOMPARE(shown(outOfTheWay({a, b, c}, {a, b, c}, QStringLiteral("top"))),
                 items("1:0:top:true|2:0:left:true|3:1:top:true"));
    }

    /** <summary>A chosen panel already on the edge stays there and only hides.</summary> */
    void alreadyThere()
    {
        const Panel a = panel(1, 0, "top");
        QCOMPARE(shown(outOfTheWay({a}, {a}, QStringLiteral("top"))), items("1:0:top:true"));
    }

    /** <summary>withEdges changes only the named panels' edges, keeping their monitor and all else.</summary> */
    void withEdgesChangesOnlyWanted()
    {
        const QStringList enabled = items("7:1:left|junk entry|1:1:bottom|10:0:bottom|1:0");
        QCOMPARE(withEdges(enabled, {panel(1, 0, "top")}), items("7:1:left|junk entry|1:1:top|10:0:bottom|1:0"));
        QCOMPARE(withEdges(enabled, {}), enabled);
    }

    /** <summary>withEdges does not add a panel that has gone.</summary> */
    void withEdgesAddsNothing()
    {
        const QStringList enabled = items("1:0:bottom");
        QCOMPARE(withEdges(enabled, {panel(2, 0, "top")}), enabled);
        QCOMPARE(withEdges(QStringList(), {panel(2, 0, "top")}), QStringList());
    }

    /** <summary>withEdges leaves a panel where it is when the edge is taken on its own monitor.</summary> */
    void withEdgesRespectsTakenEdges()
    {
        const QStringList enabled = items("1:0:bottom|2:0:top");
        QCOMPARE(withEdges(enabled, {panel(1, 0, "top")}), enabled);
        QCOMPARE(withEdges(items("1:0:bottom|2:1:top"), {panel(1, 1, "top")}), items("1:0:top|2:1:top"));
        QCOMPARE(withEdges(items("1:0:bottom|2:0:left"), {panel(1, 0, "top"), panel(2, 0, "top")}),
                 items("1:0:top|2:0:left"));
    }

    /** <summary>withHiding changes only the named panels' items.</summary> */
    void withHidingChangesOnlyWanted()
    {
        const QStringList autohide = items("10:false|junk entry|1:false|2:intel");
        QCOMPARE(withHiding(autohide, {panel(1, 0, "top", "true")}), items("10:false|junk entry|1:true|2:intel"));
        QCOMPARE(withHiding(autohide, {}), autohide);
    }

    /** <summary>withHiding adds an item at the end for a panel that had none.</summary> */
    void withHidingAppends()
    {
        QCOMPARE(withHiding(items("10:false"), {panel(1, 0, "top", "intel")}), items("10:false|1:intel"));
        QCOMPARE(withHiding(QStringList(), {panel(1, 0, "top", "true")}), items("1:true"));
    }

    /** <summary>withHiding leaves alone a panel whose hiding is not one of the three words.</summary> */
    void withHidingIgnoresUnknownWords()
    {
        const QStringList autohide = items("1:false");
        for (const char *word : {"", "yes", "True", "true'"}) {
            QCOMPARE(withHiding(autohide, {panel(1, 0, "top", word)}), autohide);
            QCOMPARE(withHiding(autohide, {panel(2, 0, "top", word)}), autohide);
        }
    }

    /** <summary>encodeSaved writes "id,edge,hiding" joined with ";".</summary> */
    void encodes()
    {
        QCOMPARE(encodeSaved({panel(1, 0, "bottom", "false"), panel(12, 1, "top", "intel")}),
                 QStringLiteral("1,bottom,false;12,top,intel"));
        QCOMPARE(encodeSaved({}), QString());
    }

    /** <summary>encodeSaved leaves out panels that are not valid.</summary> */
    void encodeLeavesOutInvalid()
    {
        QCOMPARE(encodeSaved({panel(-1, 0, "top", "true"), panel(1, 0, "middle", "true"),
                              panel(2, 0, "top", "maybe"), panel(3, 0, "", "true"),
                              panel(4, 0, "left", "true")}),
                 QStringLiteral("4,left,true"));
    }

    /** <summary>decodeSaved reads entries, allowing spaces, and gives monitor -1.</summary> */
    void decodes()
    {
        QCOMPARE(shown(decodeSaved(QStringLiteral(" 1 , bottom , false ;12,top,intel"))),
                 items("1:-1:bottom:false|12:-1:top:intel"));
        QVERIFY(decodeSaved(QString()).isEmpty());
    }

    /** <summary>decodeSaved leaves out each broken entry and keeps the good ones.</summary> */
    void decodeLeavesOutBroken()
    {
        const QString saved = QStringLiteral(";;1,top;1,top,true,9;-1,top,true;x,top,true;,top,true;"
                                             "2,middle,true;3,top,yes;4,floating,true;5,top,;6,right,true;");
        QCOMPARE(shown(decodeSaved(saved)), items("6:-1:right:true"));
    }

    /** <summary>Moving out of the way and putting back restores both lists exactly.</summary> */
    void moveAndRestore()
    {
        const QStringList enabled = items("1:0:bottom|2:1:left");
        const QStringList autohide = items("1:intel|2:false");
        const QList<Panel> all = panels(enabled, autohide);
        const QList<Panel> chosen = mainPanels(all, items("panel1:left:0:window-list@cinnamon.org:0"));
        const QString saved = encodeSaved(chosen);
        const QList<Panel> moves = outOfTheWay(chosen, all, QStringLiteral("top"));

        const QStringList movedEdges = withEdges(enabled, moves);
        const QStringList movedHiding = withHiding(autohide, moves);
        QCOMPARE(movedEdges, items("1:0:top|2:1:left"));
        QCOMPARE(movedHiding, items("1:true|2:false"));

        const QList<Panel> back = decodeSaved(saved);
        QCOMPARE(withEdges(movedEdges, back), enabled);
        QCOMPARE(withHiding(movedHiding, back), autohide);
    }
};

QTEST_APPLESS_MAIN(TstSpecCinnamonPanelRules)
#include "tst_spec_cinnamonpanelrules.moc"
