/**
 * <summary>Specification tests for the extra wide clock, written from the doc comments of DockSlots.h and DockSettings.h and docs/SETTINGS.md alone.</summary>
 * <remarks>
 * The slot half checks that the extra wide clock takes three slots side by
 * side in the clock's place in the fixed order at either end, that it wins
 * over the wide clock, and that the counts, lead, trail and lookups agree.
 * The settings half checks the clockStyle word "extrawide" read in any letter
 * case with spaces trimmed, saved and reloaded, and that unknown words mean
 * "analogue". Every settings test works in its own temporary folder.
 * </remarks>
 */
#include <QtTest>

#include "DockSettings.h"
#include "DockSlots.h"

#include <QFile>
#include <QTemporaryDir>

#include <vector>

using namespace Wobbledock;

/** <summary>Specification tests for the extra wide clock.</summary> */
class TstSpecExtraWideClock : public QObject
{
    Q_OBJECT

    /**
     * <summary>Writes a settings file, replacing any there.</summary>
     * <param name="path">The settings file.</param>
     * <param name="text">The whole text, group headings included.</param>
     */
    static void writeText(const QString &path, const QByteArray &text)
    {
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
        f.write(text);
    }

    /**
     * <summary>Works out the line of slots from the stated order alone, as an independent model.</summary>
     * <param name="rows">Application rows.</param>
     * <param name="start">Whether the start button shows.</param>
     * <param name="x">The docklets.</param>
     * <returns>Every slot from the left, rows as Row.</returns>
     * <remarks>Left end from the outside in: desktop, notices, clock, tray. Right end from the rows outwards: tray, clock, notices, desktop.</remarks>
     */
    static std::vector<SlotKind> model(int rows, bool start, const DockExtras &x)
    {
        const int clockSlots = x.clockExtraWide ? 3 : (x.clockWide ? 2 : 1);
        std::vector<SlotKind> left;
        std::vector<SlotKind> right;
        if (start)
            left.push_back(SlotKind::Start);
        for (int step = 0; step < 4; ++step) {
            std::vector<SlotKind> mine;
            bool atLeft = false;
            switch (step) {
            case 0:
                if (x.desktop) {
                    mine.push_back(SlotKind::Desktop);
                    atLeft = x.desktopLeft;
                }
                break;
            case 1:
                if (x.notices) {
                    mine.push_back(SlotKind::Notices);
                    atLeft = x.noticesLeft;
                }
                break;
            case 2:
                if (x.clock) {
                    for (int i = 0; i < clockSlots; ++i)
                        mine.push_back(SlotKind::Clock);
                    atLeft = x.clockLeft;
                }
                break;
            default:
                for (int i = 0; i < x.tray; ++i)
                    mine.push_back(SlotKind::Tray);
                atLeft = x.trayLeft;
                break;
            }
            if (atLeft)
                left.insert(left.end(), mine.begin(), mine.end());
            else
                right.insert(right.begin(), mine.begin(), mine.end());
        }
        std::vector<SlotKind> all = left;
        for (int r = 0; r < rows; ++r)
            all.push_back(SlotKind::Row);
        all.insert(all.end(), right.begin(), right.end());
        return all;
    }

    /**
     * <summary>Checks a DockSlots against the model slot by slot and every lookup that follows from it.</summary>
     * <param name="rows">Application rows.</param>
     * <param name="start">Whether the start button shows.</param>
     * <param name="x">The docklets.</param>
     * <returns>True when everything agreed.</returns>
     */
    static bool agrees(int rows, bool start, const DockExtras &x)
    {
        const DockSlots s(rows, start, x);
        const std::vector<SlotKind> want = model(rows, start, x);
        if (s.count() != int(want.size()) || s.lead() + rows + s.trail() != s.count())
            return false;
        int clockFirst = -1;
        int trayFirst = -1;
        for (int i = 0; i < int(want.size()); ++i) {
            if (s.kindAt(i) != want[i])
                return false;
            if (want[i] == SlotKind::Clock && clockFirst < 0)
                clockFirst = i;
            if (want[i] == SlotKind::Tray) {
                if (trayFirst < 0)
                    trayFirst = i;
                if (s.trayIndexAt(i) != i - trayFirst)
                    return false;
            } else if (s.trayIndexAt(i) != -1) {
                return false;
            }
            if (want[i] != SlotKind::Row && s.rowAt(i) != -1)
                return false;
        }
        if (s.kindAt(-1) != SlotKind::None || s.kindAt(int(want.size())) != SlotKind::None)
            return false;
        if (s.clockSlot() != clockFirst || s.firstSlotOf(SlotKind::Clock) != clockFirst || s.firstSlotOf(SlotKind::Tray) != trayFirst)
            return false;
        for (int r = 0; r < rows; ++r) {
            if (s.slotOfRow(r) != r + s.lead() || s.rowAt(s.slotOfRow(r)) != r)
                return false;
        }
        return true;
    }

private slots:
    /** <summary>The extra wide clock alone at the right takes three slots, the leftmost being its slot. Spec: "takes THREE adjacent slots".</summary> */
    void extraWideAloneAtTheRightTakesThreeSlots()
    {
        DockExtras x;
        x.clock = true;
        x.clockExtraWide = true;
        const DockSlots s(3, false, x);
        QCOMPARE(s.lead(), 0);
        QCOMPARE(s.trail(), 3);
        QCOMPARE(s.count(), 6);
        for (const int i : {3, 4, 5})
            QCOMPARE(s.kindAt(i), SlotKind::Clock);
        QCOMPARE(s.clockSlot(), 3);
        QCOMPARE(s.firstSlotOf(SlotKind::Clock), 3);
        QCOMPARE(s.slotOfRow(2), 2);
    }

    /** <summary>At the left it follows the start button and precedes the rows. Spec: left end order.</summary> */
    void extraWideAtTheLeftComesAfterTheStartButton()
    {
        DockExtras x;
        x.clock = true;
        x.clockLeft = true;
        x.clockExtraWide = true;
        const DockSlots s(2, true, x);
        QCOMPARE(s.lead(), 4);
        QCOMPARE(s.trail(), 0);
        QCOMPARE(s.count(), 6);
        QCOMPARE(s.kindAt(0), SlotKind::Start);
        for (const int i : {1, 2, 3})
            QCOMPARE(s.kindAt(i), SlotKind::Clock);
        QCOMPARE(s.clockSlot(), 1);
        QCOMPARE(s.slotOfRow(0), 4);
    }

    /** <summary>It wins over the wide flag when both are set. Spec: "wins over clockWide".</summary> */
    void extraWideWinsOverWide()
    {
        for (const bool left : {false, true}) {
            DockExtras x;
            x.clock = true;
            x.clockLeft = left;
            x.clockWide = true;
            x.clockExtraWide = true;
            const DockSlots s(2, false, x);
            QCOMPARE(s.count(), 5);
            QCOMPARE(s.lead() + s.trail(), 3);
        }
    }

    /** <summary>It is ignored when the clock does not show. Spec: "Ignored when the clock does not show".</summary> */
    void extraWideIsIgnoredWithoutAClock()
    {
        DockExtras x;
        x.clockExtraWide = true;
        x.clockWide = true;
        x.clockLeft = true;
        const DockSlots s(4, true, x);
        QCOMPARE(s.count(), 5);
        QCOMPARE(s.lead(), 1);
        QCOMPARE(s.trail(), 0);
        QCOMPARE(s.clockSlot(), -1);
        QCOMPARE(s.firstSlotOf(SlotKind::Clock), -1);
    }

    /** <summary>Extra wide adds exactly two slots over the narrow clock and one over the wide, on the end it sits at. Spec: three slots where the clock takes one.</summary> */
    void extraWideAddsTwoSlotsOverTheNarrowClock()
    {
        for (const bool left : {false, true}) {
            DockExtras narrow;
            narrow.clock = true;
            narrow.clockLeft = left;
            DockExtras wide = narrow;
            wide.clockWide = true;
            DockExtras extra = narrow;
            extra.clockExtraWide = true;
            const DockSlots a(5, true, narrow);
            const DockSlots w(5, true, wide);
            const DockSlots b(5, true, extra);
            QCOMPARE(b.count(), a.count() + 2);
            QCOMPARE(b.count(), w.count() + 1);
            QCOMPARE(b.lead(), a.lead() + (left ? 2 : 0));
            QCOMPARE(b.trail(), a.trail() + (left ? 0 : 2));
        }
    }

    /** <summary>The order at each end with every docklet: right is tray, clock, notices, desktop; left is the mirror. Spec: fixed order.</summary> */
    void extraWideInTheFixedOrderAtBothEnds()
    {
        DockExtras x;
        x.clock = true;
        x.clockExtraWide = true;
        x.desktop = true;
        x.notices = true;
        x.tray = 2;
        const DockSlots r(1, false, x);
        const std::vector<SlotKind> right = {SlotKind::Row,   SlotKind::Tray,  SlotKind::Tray,    SlotKind::Clock,
                                             SlotKind::Clock, SlotKind::Clock, SlotKind::Notices, SlotKind::Desktop};
        QCOMPARE(r.count(), int(right.size()));
        for (int i = 0; i < int(right.size()); ++i)
            QCOMPARE(r.kindAt(i), right[i]);
        x.clockLeft = x.desktopLeft = x.noticesLeft = x.trayLeft = true;
        const DockSlots l(1, true, x);
        const std::vector<SlotKind> left = {SlotKind::Start, SlotKind::Desktop, SlotKind::Notices, SlotKind::Clock,
                                            SlotKind::Clock, SlotKind::Clock,   SlotKind::Tray,    SlotKind::Tray,
                                            SlotKind::Row};
        QCOMPARE(l.count(), int(left.size()));
        for (int i = 0; i < int(left.size()); ++i)
            QCOMPARE(l.kindAt(i), left[i]);
    }

    /** <summary>Tray indices count from the tray's left beside an extra wide clock and the clock slots are never tray or row. Spec: trayIndexAt and rowAt consistent.</summary> */
    void trayIndicesStayConsistentBesideExtraWide()
    {
        DockExtras x;
        x.clock = true;
        x.clockLeft = true;
        x.clockExtraWide = true;
        x.tray = 3;
        const DockSlots s(2, false, x);
        QCOMPARE(s.lead(), 3);
        QCOMPARE(s.trail(), 3);
        for (const int i : {0, 1, 2}) {
            QCOMPARE(s.kindAt(i), SlotKind::Clock);
            QCOMPARE(s.trayIndexAt(i), -1);
            QCOMPARE(s.rowAt(i), -1);
        }
        QCOMPARE(s.firstSlotOf(SlotKind::Tray), 5);
        QCOMPARE(s.trayIndexAt(5), 0);
        QCOMPARE(s.trayIndexAt(7), 2);
        QCOMPARE(s.firstSlotOf(SlotKind::Row), -1);
    }

    /** <summary>With no rows or negative rows the extra wide clock still takes three slots. Spec: rows below 0 count as 0.</summary> */
    void extraWideWithNoRowsOrNegativeRows()
    {
        DockExtras x;
        x.clock = true;
        x.clockExtraWide = true;
        for (const int rows : {0, -4}) {
            const DockSlots s(rows, true, x);
            QCOMPARE(s.count(), 4);
            QCOMPARE(s.slotOfRow(0), -1);
            QCOMPARE(s.kindAt(0), SlotKind::Start);
            QCOMPARE(s.kindAt(3), SlotKind::Clock);
        }
    }

    /** <summary>Every combination of ends, tray, start and rows matches the stated order, with the wide flag also set on odd cases. Spec: fixed order and consistency.</summary> */
    void everyCombinationFollowsTheFixedOrder()
    {
        for (int bits = 0; bits < 1024; ++bits) {
            DockExtras x;
            x.clock = true;
            x.clockExtraWide = true;
            x.clockWide = bits & 512;
            x.clockLeft = bits & 1;
            x.desktop = bits & 2;
            x.desktopLeft = bits & 4;
            x.notices = bits & 8;
            x.noticesLeft = bits & 16;
            x.tray = (bits & 32) ? 3 : 0;
            x.trayLeft = bits & 64;
            const bool start = bits & 128;
            const int rows = (bits & 256) ? 4 : 0;
            QVERIFY2(agrees(rows, start, x), qPrintable(QStringLiteral("combination %1").arg(bits)));
        }
    }

    /** <summary>With the flag off the line is the same as before, so the narrow and wide results are untouched. Spec: "otherwise unchanged".</summary> */
    void flagOffLeavesTheLineUnchanged()
    {
        for (int bits = 0; bits < 128; ++bits) {
            DockExtras x;
            x.clock = true;
            x.clockWide = bits & 1;
            x.clockLeft = bits & 2;
            x.desktop = bits & 4;
            x.notices = bits & 8;
            x.noticesLeft = bits & 16;
            x.tray = (bits & 32) ? 2 : 0;
            x.trayLeft = bits & 64;
            QVERIFY2(agrees(3, true, x), qPrintable(QStringLiteral("combination %1").arg(bits)));
        }
    }

    /** <summary>The word extrawide is read in any letter case with spaces trimmed. Spec: clockStyle accepts it.</summary> */
    void extraWideIsReadInAnyCaseFromAFile()
    {
        for (const char *word : {"extrawide", "ExtraWide", "EXTRAWIDE", "eXtRaWiDe", " extrawide ", "\textrawide"}) {
            QTemporaryDir tmp;
            QVERIFY(tmp.isValid());
            const QString path = tmp.filePath(QStringLiteral("rc"));
            writeText(path, QByteArray("[Dock]\nclockStyle=") + word + "\n");
            DockSettings s(path);
            QVERIFY2(s.clockStyle() == QStringLiteral("extrawide"), word);
        }
    }

    /** <summary>setClockStyle accepts the word in any case and spaces and stores it normalised. Spec: same rules as the file.</summary> */
    void setterNormalisesTheWord()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        s.setClockStyle(QStringLiteral("  ExtraWide "));
        QCOMPARE(s.clockStyle(), QStringLiteral("extrawide"));
    }

    /** <summary>Unknown words, including near misses, mean analogue. Spec: "unknown words mean analogue".</summary> */
    void unknownWordsMeanAnalogue()
    {
        for (const char *word : {"extra", "extra wide", "extra-wide", "extrawider", "wides", "3", "sundial", ""}) {
            QTemporaryDir tmp;
            QVERIFY(tmp.isValid());
            const QString path = tmp.filePath(QStringLiteral("rc"));
            writeText(path, QByteArray("[Dock]\nclockStyle=") + word + "\n");
            DockSettings s(path);
            QVERIFY2(s.clockStyle() == QStringLiteral("analogue"), word);
        }
    }

    /** <summary>Extra wide is saved under clockStyle and read back by a fresh object. Spec: saved under key clockStyle.</summary> */
    void extraWideIsSavedAndReloaded()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        {
            DockSettings s(path);
            s.setClockStyle(QStringLiteral("extrawide"));
            QCOMPARE(s.clockStyle(), QStringLiteral("extrawide"));
        }
        QFile f(path);
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QByteArray text = f.readAll();
        QVERIFY(text.contains("clockStyle=extrawide"));
        DockSettings again(path);
        QCOMPARE(again.clockStyle(), QStringLiteral("extrawide"));
    }

    /** <summary>Moving between all four styles round trips through the file each time. Spec: the clockStyle values.</summary> */
    void allFourStylesRoundTrip()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        for (const QString &style : {QStringLiteral("extrawide"), QStringLiteral("wide"), QStringLiteral("digital"),
                                     QStringLiteral("analogue"), QStringLiteral("extrawide")}) {
            {
                DockSettings s(path);
                s.setClockStyle(style);
            }
            DockSettings again(path);
            QCOMPARE(again.clockStyle(), style);
        }
    }

    /** <summary>Setting an unknown word after extra wide returns the style to analogue. Spec: unknown words mean analogue.</summary> */
    void unknownWordAfterExtraWideGivesAnalogue()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        s.setClockStyle(QStringLiteral("extrawide"));
        s.setClockStyle(QStringLiteral("sundial"));
        QCOMPARE(s.clockStyle(), QStringLiteral("analogue"));
    }
};

QTEST_APPLESS_MAIN(TstSpecExtraWideClock)
#include "tst_spec_extrawideclock.moc"
