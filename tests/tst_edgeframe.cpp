/**
 * <summary>Tests for the edge words in src/EdgeFrame.h: the frame a dock is drawn in, whether it is turned, the swing side in that frame, and the names of the two ends.</summary>
 * <remarks>
 * Written from PLAN.md section 22.7 alone (Rules A, B and C). Every expected
 * value is a plain literal worked from the rule's wording, never taken from
 * the function under test. Words are compared exactly in lower case, so any
 * other spelling of an edge is an unknown edge and is treated as "bottom".
 * </remarks>
 */
#include <QtTest>

#include <QString>

#include <string>

#include "EdgeFrame.h"

using Wobbledock::EdgeFrame;

/** <summary>Tests for the edge words of EdgeFrame.</summary> */
class TstEdgeFrame : public QObject
{
    Q_OBJECT

    /**
     * <summary>Turns a standard string into a QString so that a failure prints both sides.</summary>
     * <param name="s">The text to convert.</param>
     * <returns>The same text as a QString.</returns>
     */
    static QString q(const std::string &s) { return QString::fromStdString(s); }

    /**
     * <summary>Makes a QString from a plain literal, for the data rows.</summary>
     * <param name="s">An ASCII literal.</param>
     * <returns>The same text as a QString.</returns>
     */
    static QString S(const char *s) { return QString::fromLatin1(s); }

private Q_SLOTS:
    /** <summary>Supplies every row of Rule A's table: the frame for each of the four edges.</summary> */
    void frameForEachEdge_data()
    {
        QTest::addColumn<QString>("edge");
        QTest::addColumn<QString>("expected");
        QTest::newRow("bottom") << QStringLiteral("bottom") << QStringLiteral("bottom");
        QTest::newRow("top") << QStringLiteral("top") << QStringLiteral("top");
        QTest::newRow("left") << QStringLiteral("left") << QStringLiteral("bottom");
        QTest::newRow("right") << QStringLiteral("right") << QStringLiteral("top");
    }

    /** <summary>Rule A: bottom and left are drawn in the bottom frame, top and right in the top frame.</summary> */
    void frameForEachEdge()
    {
        QFETCH(QString, edge);
        QFETCH(QString, expected);
        QCOMPARE(q(EdgeFrame::frame(edge.toStdString())), expected);
    }

    /** <summary>Supplies every row of Rule A's table: whether each of the four edges is turned.</summary> */
    void turnedForEachEdge_data()
    {
        QTest::addColumn<QString>("edge");
        QTest::addColumn<bool>("expected");
        QTest::newRow("bottom") << QStringLiteral("bottom") << false;
        QTest::newRow("top") << QStringLiteral("top") << false;
        QTest::newRow("left") << QStringLiteral("left") << true;
        QTest::newRow("right") << QStringLiteral("right") << true;
    }

    /** <summary>Rule A: only left and right are turned a quarter turn clockwise.</summary> */
    void turnedForEachEdge()
    {
        QFETCH(QString, edge);
        QFETCH(bool, expected);
        QCOMPARE(EdgeFrame::turned(edge.toStdString()), expected);
    }

    /** <summary>Supplies words that are not one of the four edges exactly as written in lower case.</summary> */
    void otherEdgeWords_data()
    {
        QTest::addColumn<QString>("edge");
        QTest::newRow("empty") << QString();
        QTest::newRow("Left") << QStringLiteral("Left");
        QTest::newRow("LEFT") << QStringLiteral("LEFT");
        QTest::newRow("Right") << QStringLiteral("Right");
        QTest::newRow("TOP") << QStringLiteral("TOP");
        QTest::newRow("Bottom") << QStringLiteral("Bottom");
        QTest::newRow("space then left") << QStringLiteral(" left");
        QTest::newRow("left then space") << QStringLiteral("left ");
        QTest::newRow("middle") << QStringLiteral("middle");
        QTest::newRow("edge") << QStringLiteral("edge");
    }

    /** <summary>Supplies the rows for the frame test.</summary> */
    void otherEdgeWordsAreBottomFrame_data() { otherEdgeWords_data(); }

    /** <summary>Rule A: any other word is treated as bottom, so it is drawn in the bottom frame.</summary> */
    void otherEdgeWordsAreBottomFrame()
    {
        QFETCH(QString, edge);
        QCOMPARE(q(EdgeFrame::frame(edge.toStdString())), QStringLiteral("bottom"));
    }

    /** <summary>Supplies the rows for the turned test.</summary> */
    void otherEdgeWordsAreNotTurned_data() { otherEdgeWords_data(); }

    /** <summary>Rule A: any other word is treated as bottom, so it is not turned.</summary> */
    void otherEdgeWordsAreNotTurned()
    {
        QFETCH(QString, edge);
        QVERIFY(!EdgeFrame::turned(edge.toStdString()));
    }

    /** <summary>Supplies the twenty cases of Rule B, four edges times five sides, each written out.</summary> */
    void swingSideTable_data()
    {
        QTest::addColumn<QString>("edge");
        QTest::addColumn<QString>("side");
        QTest::addColumn<QString>("expected");
        // Not turned: the side is unchanged, and "edge" is always "edge".
        QTest::newRow("bottom edge") << S("bottom") << S("edge") << S("edge");
        QTest::newRow("bottom top") << S("bottom") << S("top") << S("top");
        QTest::newRow("bottom bottom") << S("bottom") << S("bottom") << S("bottom");
        QTest::newRow("bottom left") << S("bottom") << S("left") << S("left");
        QTest::newRow("bottom right") << S("bottom") << S("right") << S("right");
        QTest::newRow("top edge") << S("top") << S("edge") << S("edge");
        QTest::newRow("top top") << S("top") << S("top") << S("top");
        QTest::newRow("top bottom") << S("top") << S("bottom") << S("bottom");
        QTest::newRow("top left") << S("top") << S("left") << S("left");
        QTest::newRow("top right") << S("top") << S("right") << S("right");
        // Turned: screen left is frame bottom, right is top, top is left, bottom is right.
        QTest::newRow("left edge") << S("left") << S("edge") << S("edge");
        QTest::newRow("left top") << S("left") << S("top") << S("left");
        QTest::newRow("left bottom") << S("left") << S("bottom") << S("right");
        QTest::newRow("left left") << S("left") << S("left") << S("bottom");
        QTest::newRow("left right") << S("left") << S("right") << S("top");
        QTest::newRow("right edge") << S("right") << S("edge") << S("edge");
        QTest::newRow("right top") << S("right") << S("top") << S("left");
        QTest::newRow("right bottom") << S("right") << S("bottom") << S("right");
        QTest::newRow("right left") << S("right") << S("left") << S("bottom");
        QTest::newRow("right right") << S("right") << S("right") << S("top");
    }

    /** <summary>Rule B: the swing side in the dock's own frame, for all four edges and all five sides.</summary> */
    void swingSideTable()
    {
        QFETCH(QString, edge);
        QFETCH(QString, side);
        QFETCH(QString, expected);
        QCOMPARE(q(EdgeFrame::swingSide(edge.toStdString(), side.toStdString())), expected);
    }

    /** <summary>Supplies every edge together with every word that is not one of the five sides.</summary> */
    void swingSideOtherWords_data()
    {
        QTest::addColumn<QString>("edge");
        QTest::addColumn<QString>("side");
        const char *edges[] = {"bottom", "top", "left", "right"};
        const char *words[] = {"", "Left", "TOP", " left", "middle", "centre", "edge "};
        for (const char *e : edges)
            for (const char *w : words)
                QTest::newRow(qPrintable(QStringLiteral("%1 with '%2'").arg(QLatin1String(e), QLatin1String(w))))
                    << QString::fromLatin1(e) << QString::fromLatin1(w);
    }

    /** <summary>Supplies the rows for the swing side test.</summary> */
    void swingSideOtherWordsGiveEdge_data() { swingSideOtherWords_data(); }

    /** <summary>Rule B: any other word is "edge", on every edge.</summary> */
    void swingSideOtherWordsGiveEdge()
    {
        QFETCH(QString, edge);
        QFETCH(QString, side);
        QCOMPARE(q(EdgeFrame::swingSide(edge.toStdString(), side.toStdString())), QStringLiteral("edge"));
    }

    /** <summary>Rule B with Rule A: an unknown edge is treated as bottom, which is not turned, so a side is unchanged.</summary> */
    void swingSideOnUnknownEdgeIsUnchanged()
    {
        QCOMPARE(q(EdgeFrame::swingSide("middle", "left")), QStringLiteral("left"));
        QCOMPARE(q(EdgeFrame::swingSide("Left", "top")), QStringLiteral("top"));
        QCOMPARE(q(EdgeFrame::swingSide("", "edge")), QStringLiteral("edge"));
    }

    /** <summary>Rule B: on a turned edge the four sides map to four different frame sides, which are the four sides again.</summary> */
    void turnedEdgeSidesArePermutation()
    {
        const char *edges[] = {"left", "right"};
        for (const char *e : edges) {
            QSet<QString> seen;
            seen.insert(q(EdgeFrame::swingSide(e, "top")));
            seen.insert(q(EdgeFrame::swingSide(e, "bottom")));
            seen.insert(q(EdgeFrame::swingSide(e, "left")));
            seen.insert(q(EdgeFrame::swingSide(e, "right")));
            const QSet<QString> all = {QStringLiteral("top"), QStringLiteral("bottom"), QStringLiteral("left"), QStringLiteral("right")};
            QVERIFY2(seen == all, e);
        }
    }

    /** <summary>Rule B: left and right edges use the same translation, side by side.</summary> */
    void leftAndRightEdgesShareTheTranslation()
    {
        const char *sides[] = {"edge", "top", "bottom", "left", "right"};
        for (const char *s : sides)
            QCOMPARE(q(EdgeFrame::swingSide("left", s)), q(EdgeFrame::swingSide("right", s)));
    }

    /** <summary>Supplies Rule C: the two end words for each edge, and for an unknown edge as bottom.</summary> */
    void endWords_data()
    {
        QTest::addColumn<QString>("edge");
        QTest::addColumn<QString>("start");
        QTest::addColumn<QString>("other");
        QTest::newRow("bottom") << S("bottom") << S("left") << S("right");
        QTest::newRow("top") << S("top") << S("left") << S("right");
        QTest::newRow("left") << S("left") << S("top") << S("bottom");
        QTest::newRow("right") << S("right") << S("top") << S("bottom");
        QTest::newRow("unknown middle") << S("middle") << S("left") << S("right");
        QTest::newRow("unknown empty") << S("") << S("left") << S("right");
        QTest::newRow("unknown capital") << S("Left") << S("left") << S("right");
    }

    /** <summary>Supplies the rows for the start end test.</summary> */
    void startEndWord_data() { endWords_data(); }

    /** <summary>Rule C: the end where the start button sits is "left" when not turned and "top" when turned.</summary> */
    void startEndWord()
    {
        QFETCH(QString, edge);
        QFETCH(QString, start);
        QFETCH(QString, other);
        QCOMPARE(q(EdgeFrame::startEnd(edge.toStdString())), start);
    }

    /** <summary>Supplies the rows for the other end test.</summary> */
    void otherEndWord_data() { endWords_data(); }

    /** <summary>Rule C: the other end is "right" when not turned and "bottom" when turned.</summary> */
    void otherEndWord()
    {
        QFETCH(QString, edge);
        QFETCH(QString, start);
        QFETCH(QString, other);
        QCOMPARE(q(EdgeFrame::otherEnd(edge.toStdString())), other);
    }
};

QTEST_APPLESS_MAIN(TstEdgeFrame)
#include "tst_edgeframe.moc"
