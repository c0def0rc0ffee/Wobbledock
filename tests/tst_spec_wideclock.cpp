/**
 * <summary>Specification tests for the wide clock, written from docs/SETTINGS.md and the doc comments of DockSlots.h alone.</summary>
 * <remarks>
 * The slot half checks that the wide clock takes two slots side by side, in
 * the clock's place in the fixed order at either end, with every other
 * docklet, and that the counts, the lead, the trail and the lookups agree.
 * The settings half checks the clockStyle word "wide" read in any letter
 * case, saved and reloaded, kept apart from clockDate, left alone by Defaults,
 * and kept to its own dock part. Every settings test works in its own
 * temporary folder.
 * </remarks>
 */
#include <QtTest>

#include "DockSettings.h"
#include "DockSlots.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>

#include <vector>

using namespace Wobbledock;

/** <summary>Specification tests for the wide clock.</summary> */
class TstSpecWideClock : public QObject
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
     * <summary>Builds a file of one Dock group with one line, padded so that a reload sees it as a change.</summary>
     * <param name="line">The line, such as "clockStyle=wide".</param>
     * <returns>The file text.</returns>
     */
    static QByteArray dockWith(const QByteArray &line)
    {
        return "[Dock]\n" + line + "\n# padding so the file differs in size from what the dock wrote\n" + QByteArray(500, '#') + "\n";
    }

    /**
     * <summary>Works out the line of slots from the stated order alone, as an independent model.</summary>
     * <param name="rows">Application rows.</param>
     * <param name="start">Whether the start button shows.</param>
     * <param name="x">The docklets.</param>
     * <returns>Every slot from the left, rows as Row.</returns>
     * <remarks>
     * Left end from the outside in: show desktop, bell, clock, tray. Right end
     * from the rows outwards: tray, clock, bell, show desktop. The wide clock
     * is two Clock slots.
     * </remarks>
     */
    static std::vector<SlotKind> model(int rows, bool start, const DockExtras &x)
    {
        const int clockSlots = x.clockWide ? 2 : 1;
        std::vector<SlotKind> left;
        std::vector<SlotKind> right;
        if (start)
            left.push_back(SlotKind::Start);
        // Each docklet in the order of the left end; the right end is its mirror.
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
     * <summary>Checks a DockSlots against the model slot by slot, and every lookup that follows from it.</summary>
     * <param name="rows">Application rows.</param>
     * <param name="start">Whether the start button shows.</param>
     * <param name="x">The docklets.</param>
     * <returns>True when everything agreed.</returns>
     */
    static bool agrees(int rows, bool start, const DockExtras &x)
    {
        const DockSlots s(rows, start, x);
        const std::vector<SlotKind> want = model(rows, start, x);
        if (s.count() != int(want.size()))
            return false;
        if (s.lead() + rows + s.trail() != s.count())
            return false;
        int clockFirst = -1;
        int trayFirst = -1;
        int trayCount = 0;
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
                ++trayCount;
            } else if (s.trayIndexAt(i) != -1) {
                return false;
            }
        }
        if (s.kindAt(-1) != SlotKind::None || s.kindAt(int(want.size())) != SlotKind::None)
            return false;
        if (s.clockSlot() != clockFirst || s.firstSlotOf(SlotKind::Clock) != clockFirst)
            return false;
        if (s.firstSlotOf(SlotKind::Tray) != trayFirst)
            return false;
        for (int r = 0; r < rows; ++r) {
            if (s.slotOfRow(r) != r + s.lead() || s.rowAt(s.slotOfRow(r)) != r || s.kindAt(s.slotOfRow(r)) != SlotKind::Row)
                return false;
        }
        return trayCount == (x.tray > 0 ? x.tray : 0);
    }

private slots:
    /** <summary>The wide clock at the right end with nothing else is two slots, the left one being its slot, and the rows keep their numbers. Spec: "takes two slots together where the clock would take one".</summary> */
    void wideAloneAtTheRightTakesTwoSlots()
    {
        DockExtras x;
        x.clock = true;
        x.clockWide = true;
        const DockSlots s(3, false, x);
        QCOMPARE(s.lead(), 0);
        QCOMPARE(s.trail(), 2);
        QCOMPARE(s.count(), 5);
        QCOMPARE(s.kindAt(3), SlotKind::Clock);
        QCOMPARE(s.kindAt(4), SlotKind::Clock);
        QCOMPARE(s.clockSlot(), 3);
        QCOMPARE(s.firstSlotOf(SlotKind::Clock), 3);
        QCOMPARE(s.slotOfRow(2), 2);
    }

    /** <summary>The wide clock with a start button at the left end: the start button comes first, then the two clock slots, then the rows. Spec: "the start button if it shows; then the docklets placed at the left end".</summary> */
    void wideAtTheLeftComesAfterTheStartButton()
    {
        DockExtras x;
        x.clock = true;
        x.clockLeft = true;
        x.clockWide = true;
        const DockSlots s(2, true, x);
        QCOMPARE(s.lead(), 3);
        QCOMPARE(s.trail(), 0);
        QCOMPARE(s.count(), 5);
        QCOMPARE(s.kindAt(0), SlotKind::Start);
        QCOMPARE(s.kindAt(1), SlotKind::Clock);
        QCOMPARE(s.kindAt(2), SlotKind::Clock);
        QCOMPARE(s.clockSlot(), 1);
        QCOMPARE(s.slotOfRow(0), 3);
        QCOMPARE(s.startSlot(), 0);
    }

    /** <summary>The wide flag does nothing when the clock is off. Spec: "Ignored when the clock does not show".</summary> */
    void wideIsIgnoredWithoutAClock()
    {
        DockExtras x;
        x.clockWide = true;
        x.clockLeft = true;
        const DockSlots s(4, true, x);
        QCOMPARE(s.count(), 5);
        QCOMPARE(s.lead(), 1);
        QCOMPARE(s.trail(), 0);
        QCOMPARE(s.clockSlot(), -1);
        QCOMPARE(s.firstSlotOf(SlotKind::Clock), -1);
    }

    /** <summary>Wide and narrow differ by exactly one slot in the count, and in the lead or the trail by the end it is at. Spec: "arithmetic of the line is unchanged".</summary> */
    void wideAddsExactlyOneSlotOverTheNarrowClock()
    {
        for (const bool left : {false, true}) {
            DockExtras narrow;
            narrow.clock = true;
            narrow.clockLeft = left;
            DockExtras wide = narrow;
            wide.clockWide = true;
            const DockSlots a(5, true, narrow);
            const DockSlots b(5, true, wide);
            QCOMPARE(b.count(), a.count() + 1);
            QCOMPARE(b.lead(), a.lead() + (left ? 1 : 0));
            QCOMPARE(b.trail(), a.trail() + (left ? 0 : 1));
            QCOMPARE(b.lead() + 5 + b.trail(), b.count());
        }
    }

    /** <summary>The wide clock at the right end sits between the tray and the bell, mirrored at the left end. Spec: "tray, the clock, the bell, the show desktop button" and "the mirror".</summary> */
    void wideClockInTheFixedOrderAtBothEnds()
    {
        DockExtras x;
        x.clock = true;
        x.clockWide = true;
        x.desktop = true;
        x.notices = true;
        x.tray = 2;
        const DockSlots r(1, false, x);
        const std::vector<SlotKind> right = {SlotKind::Row,   SlotKind::Tray,    SlotKind::Tray,    SlotKind::Clock,
                                             SlotKind::Clock, SlotKind::Notices, SlotKind::Desktop};
        QCOMPARE(r.count(), int(right.size()));
        for (int i = 0; i < int(right.size()); ++i)
            QCOMPARE(r.kindAt(i), right[i]);
        x.clockLeft = x.desktopLeft = x.noticesLeft = x.trayLeft = true;
        const DockSlots l(1, true, x);
        const std::vector<SlotKind> left = {SlotKind::Start,  SlotKind::Desktop, SlotKind::Notices, SlotKind::Clock,
                                            SlotKind::Clock,  SlotKind::Tray,    SlotKind::Tray,    SlotKind::Row};
        QCOMPARE(l.count(), int(left.size()));
        for (int i = 0; i < int(left.size()); ++i)
            QCOMPARE(l.kindAt(i), left[i]);
    }

    /** <summary>With the tray at the right and the wide clock at the left the tray is next to the rows and the clock halves are together. Spec: "the tray always sits next to the applications".</summary> */
    void wideClockAtTheLeftWithTheTrayAtTheRight()
    {
        DockExtras x;
        x.clock = true;
        x.clockWide = true;
        x.clockLeft = true;
        x.tray = 3;
        const DockSlots s(2, false, x);
        QCOMPARE(s.lead(), 2);
        QCOMPARE(s.trail(), 3);
        QCOMPARE(s.kindAt(0), SlotKind::Clock);
        QCOMPARE(s.kindAt(1), SlotKind::Clock);
        QCOMPARE(s.kindAt(4), SlotKind::Tray);
        QCOMPARE(s.firstSlotOf(SlotKind::Tray), 4);
        QCOMPARE(s.trayIndexAt(4), 0);
        QCOMPARE(s.trayIndexAt(6), 2);
        QCOMPARE(s.trayIndexAt(1), -1);
    }

    /** <summary>With the tray at the left and the wide clock at the right the tray indices count from the tray's left and the clock stays after the rows. Spec: "counted from the tray's left".</summary> */
    void wideClockAtTheRightWithTheTrayAtTheLeft()
    {
        DockExtras x;
        x.clock = true;
        x.clockWide = true;
        x.tray = 2;
        x.trayLeft = true;
        const DockSlots s(2, true, x);
        QCOMPARE(s.kindAt(0), SlotKind::Start);
        QCOMPARE(s.firstSlotOf(SlotKind::Tray), 1);
        QCOMPARE(s.trayIndexAt(1), 0);
        QCOMPARE(s.trayIndexAt(2), 1);
        QCOMPARE(s.trayIndexAt(3), -1);
        QCOMPARE(s.clockSlot(), 5);
        QCOMPARE(s.trayIndexAt(5), -1);
        QCOMPARE(s.trayIndexAt(6), -1);
        QCOMPARE(s.count(), 7);
    }

    /** <summary>Both halves of the wide clock answer as the Clock kind and neither is a row or a tray slot. Spec: "each of its halves grows with the zoom like any slot".</summary> */
    void bothHalvesAreClockAndNotRowsOrTray()
    {
        DockExtras x;
        x.clock = true;
        x.clockWide = true;
        x.tray = 1;
        const DockSlots s(2, false, x);
        // Rows 0 and 1, tray 2, clock 3 and 4.
        for (const int slot : {3, 4}) {
            QCOMPARE(s.kindAt(slot), SlotKind::Clock);
            QCOMPARE(s.rowAt(slot), -1);
            QCOMPARE(s.trayIndexAt(slot), -1);
        }
        QCOMPARE(s.firstSlotOf(SlotKind::Clock), 3);
        QCOMPARE(s.firstSlotOf(SlotKind::Row), -1);
        QCOMPARE(s.firstSlotOf(SlotKind::None), -1);
    }

    /** <summary>The wide clock with no rows still takes two slots and a tray beside it still counts from its own left. Spec: "Below 0 counts as 0".</summary> */
    void wideClockWithNoRowsOrNegativeRows()
    {
        DockExtras x;
        x.clock = true;
        x.clockWide = true;
        x.tray = 1;
        for (const int rows : {0, -4}) {
            const DockSlots s(rows, true, x);
            QCOMPARE(s.count(), 4);
            QCOMPARE(s.slotOfRow(0), -1);
            QCOMPARE(s.kindAt(0), SlotKind::Start);
            QCOMPARE(s.kindAt(1), SlotKind::Tray);
            QCOMPARE(s.kindAt(2), SlotKind::Clock);
            QCOMPARE(s.kindAt(3), SlotKind::Clock);
        }
    }

    /** <summary>A tray of zero or fewer items beside a wide clock takes no slots. Spec: "0, or below, means no tray slots at all".</summary> */
    void wideClockWithNoTrayItems()
    {
        for (const int tray : {0, -3}) {
            DockExtras x;
            x.clock = true;
            x.clockWide = true;
            x.tray = tray;
            const DockSlots s(2, false, x);
            QCOMPARE(s.count(), 4);
            QCOMPARE(s.firstSlotOf(SlotKind::Tray), -1);
            QCOMPARE(s.trayIndexAt(2), -1);
        }
    }

    /** <summary>Every combination of ends for the clock and the other docklets, with and without the start button and rows, matches the order written in the specification. Spec: "The order is fixed" and "the mirror of the other".</summary> */
    void everyCombinationFollowsTheFixedOrder()
    {
        int checked = 0;
        for (int bits = 0; bits < 512; ++bits) {
            DockExtras x;
            x.clock = true;
            x.clockWide = true;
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
            ++checked;
        }
        QCOMPARE(checked, 512);
    }

    /** <summary>The same combinations with the narrow clock also match, so the model and the wide result differ only by the clock's width. Spec: "With nothing but the clock showing this is exactly the line before 3.3.0".</summary> */
    void narrowCombinationsAlsoFollowTheOrder()
    {
        for (int bits = 0; bits < 256; ++bits) {
            DockExtras x;
            x.clock = true;
            x.clockLeft = bits & 1;
            x.desktop = bits & 2;
            x.desktopLeft = bits & 4;
            x.notices = bits & 8;
            x.noticesLeft = bits & 16;
            x.tray = (bits & 32) ? 2 : 0;
            x.trayLeft = bits & 64;
            QVERIFY2(agrees(3, bits & 128, x), qPrintable(QStringLiteral("combination %1").arg(bits)));
        }
    }

    /** <summary>The four argument form with the narrow clock and the full form with the wide flag off give the same line. Spec: "exactly the line before 3.3.0".</summary> */
    void wideOffMatchesTheShortConstructor()
    {
        for (const bool left : {false, true}) {
            DockExtras x;
            x.clock = true;
            x.clockLeft = left;
            const DockSlots a(3, true, true, left);
            const DockSlots b(3, true, x);
            QCOMPARE(b.count(), a.count());
            for (int i = -1; i <= a.count(); ++i)
                QCOMPARE(b.kindAt(i), a.kindAt(i));
        }
    }

    // The settings tests follow.

    /** <summary>The default style is analogue, so a new dock has no wide clock. Spec: clockStyle default "analogue".</summary> */
    void styleDefaultsToAnalogue()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        QCOMPARE(s.clockStyle(), QStringLiteral("analogue"));
    }

    /** <summary>The word wide is read in any letter case and with spaces round it from a hand edited file. Spec: "in any letter case" and the clockStyle values.</summary> */
    void wideIsReadInAnyCaseFromAFile()
    {
        for (const char *word : {"wide", "Wide", "WIDE", "wIdE", " wide ", "\twide"}) {
            QTemporaryDir tmp;
            QVERIFY(tmp.isValid());
            const QString path = tmp.filePath(QStringLiteral("rc"));
            writeText(path, QByteArray("[Dock]\nclockStyle=") + word + "\n");
            DockSettings s(path);
            QVERIFY2(s.clockStyle() == QStringLiteral("wide"), word);
        }
    }

    /** <summary>Words near to wide are not wide and give the default. Spec: "Anything else becomes the default".</summary> */
    void wordsNearWideBecomeTheDefault()
    {
        for (const char *word : {"wider", "wid", "w", "twice", "wide wide", "2", ""}) {
            QTemporaryDir tmp;
            QVERIFY(tmp.isValid());
            const QString path = tmp.filePath(QStringLiteral("rc"));
            writeText(path, QByteArray("[Dock]\nclockStyle=") + word + "\n");
            DockSettings s(path);
            QVERIFY2(s.clockStyle() == QStringLiteral("analogue"), word);
        }
    }

    /** <summary>Setting the style to wide is announced once, kept, and is on disk for a fresh object to read. Spec: "saves".</summary> */
    void wideIsSavedAndReloaded()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        {
            DockSettings s(path);
            QSignalSpy spy(&s, &DockSettings::clockStyleChanged);
            s.setClockStyle(QStringLiteral("wide"));
            QCOMPARE(s.clockStyle(), QStringLiteral("wide"));
            QCOMPARE(spy.count(), 1);
            s.setClockStyle(QStringLiteral("wide"));
            QCOMPARE(spy.count(), 1);
        }
        DockSettings again(path);
        QCOMPARE(again.clockStyle(), QStringLiteral("wide"));
    }

    /** <summary>Moving between all three styles round trips through the file each time. Spec: the three clockStyle values.</summary> */
    void allThreeStylesRoundTrip()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        for (const QString &style : {QStringLiteral("wide"), QStringLiteral("digital"), QStringLiteral("analogue"), QStringLiteral("wide")}) {
            {
                DockSettings s(path);
                s.setClockStyle(style);
            }
            DockSettings again(path);
            QCOMPARE(again.clockStyle(), style);
        }
    }

    /** <summary>A hand edit to wide while the dock runs is picked up by reload and announced once; a later edit to junk goes back to analogue. Spec: values read in any letter case, anything else the default.</summary> */
    void reloadReadsWideAndJunk()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        DockSettings s(path);
        QSignalSpy spy(&s, &DockSettings::clockStyleChanged);
        writeText(path, dockWith("clockStyle=WIDE"));
        s.reload();
        QCOMPARE(s.clockStyle(), QStringLiteral("wide"));
        QCOMPARE(spy.count(), 1);
        s.reload();
        QCOMPARE(spy.count(), 1);
        writeText(path, dockWith("clockStyle=sundial"));
        s.reload();
        QCOMPARE(s.clockStyle(), QStringLiteral("analogue"));
        QCOMPARE(spy.count(), 2);
    }

    /** <summary>clockDate is independent of the style: choosing wide leaves it as it was, and it is kept when the style changes away. Spec: "works for it as for the digital clock".</summary> */
    void clockDateIsIndependentOfTheStyle()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        {
            DockSettings s(path);
            QCOMPARE(s.clockDate(), true);
            s.setClockStyle(QStringLiteral("wide"));
            QCOMPARE(s.clockDate(), true);
            s.setClockDate(false);
            QCOMPARE(s.clockStyle(), QStringLiteral("wide"));
            s.setClockStyle(QStringLiteral("analogue"));
            QCOMPARE(s.clockDate(), false);
            s.setClockStyle(QStringLiteral("wide"));
        }
        DockSettings again(path);
        QCOMPARE(again.clockStyle(), QStringLiteral("wide"));
        QCOMPARE(again.clockDate(), false);
    }

    /** <summary>Changing clockDate does not change the style or announce it. Spec: clockDate is a separate key.</summary> */
    void changingClockDateDoesNotTouchTheStyle()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        s.setClockStyle(QStringLiteral("wide"));
        QSignalSpy spy(&s, &DockSettings::clockStyleChanged);
        s.setClockDate(false);
        s.setClockDate(true);
        QCOMPARE(spy.count(), 0);
        QCOMPARE(s.clockStyle(), QStringLiteral("wide"));
    }

    /** <summary>The style and the date are read together from a file, each on its own. Spec: both table rows.</summary> */
    void styleAndDateReadTogetherFromAFile()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        writeText(path, "[Dock]\nclockStyle=wide\nclockDate=OFF\nshowClock=yes\nclockPlace=left\n");
        DockSettings s(path);
        QCOMPARE(s.clockStyle(), QStringLiteral("wide"));
        QCOMPARE(s.clockDate(), false);
        QCOMPARE(s.showClock(), true);
        QCOMPARE(s.clockPlace(), QStringLiteral("left"));
    }

    /** <summary>Defaults leaves a wide style, the date choice and the clock alone, in memory and on disk. Spec: "the Defaults button leaves the clock as it is".</summary> */
    void defaultsLeavesTheWideStyleAlone()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        {
            DockSettings s(path);
            s.setShowClock(true);
            s.setClockStyle(QStringLiteral("wide"));
            s.setClockDate(false);
            QSignalSpy spy(&s, &DockSettings::clockStyleChanged);
            s.setBaseSize(100);
            s.resetSizesAndPlacement();
            QCOMPARE(s.clockStyle(), QStringLiteral("wide"));
            QCOMPARE(s.clockDate(), false);
            QCOMPARE(s.showClock(), true);
            QCOMPARE(spy.count(), 0);
        }
        DockSettings again(path);
        QCOMPARE(again.clockStyle(), QStringLiteral("wide"));
        QCOMPARE(again.clockDate(), false);
        QCOMPARE(again.showClock(), true);
    }

    /** <summary>A second dock part keeps its own clock style: wide in one does not make the other wide. Spec: each dock has its own part of the file.</summary> */
    void secondDockKeepsItsOwnStyle()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        writeText(path, "[Docks]\ninUse=Dock, Dock2\n\n[Dock]\nclockStyle=digital\n\n[Dock2]\nclockStyle=Wide\nclockDate=no\n");
        DockSettings first(path, QStringLiteral("Dock"), true, nullptr);
        DockSettings second(path, QStringLiteral("Dock2"), true, nullptr);
        QCOMPARE(first.clockStyle(), QStringLiteral("digital"));
        QCOMPARE(first.clockDate(), true);
        QCOMPARE(second.clockStyle(), QStringLiteral("wide"));
        QCOMPARE(second.clockDate(), false);
        second.setClockStyle(QStringLiteral("analogue"));
        DockSettings first2(path, QStringLiteral("Dock"), true, nullptr);
        DockSettings second2(path, QStringLiteral("Dock2"), true, nullptr);
        QCOMPARE(first2.clockStyle(), QStringLiteral("digital"));
        QCOMPARE(second2.clockStyle(), QStringLiteral("analogue"));
    }

    /** <summary>Setting wide on a second dock is saved to its part only, and Defaults on it leaves the style alone. Spec: Defaults leaves the clock alone.</summary> */
    void secondDockWideSavesAndSurvivesDefaults()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        {
            DockSettings first(path, QStringLiteral("Dock"), true, nullptr);
            DockSettings second(path, QStringLiteral("Dock2"), true, nullptr);
            second.setClockStyle(QStringLiteral("wide"));
            second.resetSizesAndPlacement();
            QCOMPARE(second.clockStyle(), QStringLiteral("wide"));
            QCOMPARE(first.clockStyle(), QStringLiteral("analogue"));
        }
        DockSettings first(path, QStringLiteral("Dock"), true, nullptr);
        DockSettings second(path, QStringLiteral("Dock2"), true, nullptr);
        QCOMPARE(first.clockStyle(), QStringLiteral("analogue"));
        QCOMPARE(second.clockStyle(), QStringLiteral("wide"));
    }

    /** <summary>A second dock reloads a hand edit to wide in its own part only. Spec: values read in any letter case.</summary> */
    void secondDockReloadsWide()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        writeText(path, "[Docks]\ninUse=Dock, Dock2\n\n[Dock]\nshowClock=yes\n\n[Dock2]\nshowClock=yes\n");
        DockSettings first(path, QStringLiteral("Dock"), true, nullptr);
        DockSettings second(path, QStringLiteral("Dock2"), true, nullptr);
        writeText(path, "[Docks]\ninUse=Dock, Dock2\n\n[Dock]\nshowClock=yes\n\n[Dock2]\nshowClock=yes\nclockStyle=wide\n"
                        "# padding so the file differs in size\n" + QByteArray(500, '#') + "\n");
        first.reload();
        second.reload();
        QCOMPARE(first.clockStyle(), QStringLiteral("analogue"));
        QCOMPARE(second.clockStyle(), QStringLiteral("wide"));
    }
};

QTEST_APPLESS_MAIN(TstSpecWideClock)
#include "tst_spec_wideclock.moc"
