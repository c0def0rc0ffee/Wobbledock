/**
 * <summary>Tests for the autohide rules in Wobbledock::AutoHide, written from PLAN.md section 11.4.</summary>
 * <remarks>
 * Every expected time and delay is written as a plain number, never through
 * the class constants, so a changed constant cannot pass by agreeing with
 * itself. Only one test reads the constants, and it pins them to 1500, 600
 * and 150. Since 3.6.0 the last two are the defaults of inputs the caller may
 * change; the tests at the end, from PLAN.md section 26, cover that. The
 * commonest timeline is a start at 0 with no input: showing until 2100
 * (1500 of grace plus 600 of quiet), hidden from 2100.
 * </remarks>
 */
#include <QtTest>

#include "AutoHide.h"

#include <optional>

using Wobbledock::AutoHide;
using Wobbledock::AutoHideInputs;
using Wobbledock::AutoHideResult;

namespace {

/** <summary>Enabled and nothing happening: not held and not on the edge.</summary> */
AutoHideInputs quiet() { return AutoHideInputs{true, false, false, false, false}; }
/** <summary>Enabled with the pointer over the dock.</summary> */
AutoHideInputs overDock() { return AutoHideInputs{true, true, false, false, false}; }
/** <summary>Enabled with the pointer on the edge strip only.</summary> */
AutoHideInputs onEdge() { return AutoHideInputs{true, false, true, false, false}; }
/** <summary>Enabled with the menu open.</summary> */
AutoHideInputs menu() { return AutoHideInputs{true, false, false, true, false}; }
/** <summary>Enabled with an icon being dragged.</summary> */
AutoHideInputs drag() { return AutoHideInputs{true, false, false, false, true}; }
/** <summary>Not enabled, with every other input off.</summary> */
AutoHideInputs disabled() { return AutoHideInputs{false, false, false, false, false}; }

/**
 * <summary>Returns a dock that started at 0 and has gone quiet, so it is hidden from 2100.</summary>
 * <returns>An object whose last call was at 2100 and answered hidden.</returns>
 */
AutoHide hiddenDock()
{
    AutoHide a;
    a.update(quiet(), 0);
    a.update(quiet(), 2100);
    return a;
}

} // namespace

/** <summary>Tests for AutoHide::update.</summary> */
class TstAutoHide : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    /** <summary>The three delays are constants of the class: 1500, 600 and 150 milliseconds.</summary> */
    void constants_arePinned()
    {
        const long long grace = AutoHide::graceMs;
        const long long hide = AutoHide::hideDelayMs;
        const long long reveal = AutoHide::revealDelayMs;
        QCOMPARE(grace, 1500LL);
        QCOMPARE(hide, 600LL);
        QCOMPARE(reveal, 150LL);
    }

    /** <summary>Rule 1: when not enabled the dock shows, whatever else is happening, with no deadline.</summary> */
    void notEnabled_data()
    {
        QTest::addColumn<bool>("over");
        QTest::addColumn<bool>("edge");
        QTest::addColumn<bool>("menu");
        QTest::addColumn<bool>("drag");
        QTest::newRow("nothing") << false << false << false << false;
        QTest::newRow("over dock") << true << false << false << false;
        QTest::newRow("edge") << false << true << false << false;
        QTest::newRow("menu") << false << false << true << false;
        QTest::newRow("drag") << false << false << false << true;
        QTest::newRow("everything") << true << true << true << true;
    }
    void notEnabled()
    {
        QFETCH(bool, over);
        QFETCH(bool, edge);
        QFETCH(bool, menu);
        QFETCH(bool, drag);
        AutoHide a;
        for (long long t : {0LL, 700LL, 5000LL}) {
            const AutoHideResult r = a.update(AutoHideInputs{false, over, edge, menu, drag}, t);
            QVERIFY(r.showing);
            QVERIFY(!r.deadline.has_value());
        }
    }

    /** <summary>Rule 1: not enabled shows at once even when the dock was hidden a moment before.</summary> */
    void notEnabled_showsAHiddenDockAtOnce()
    {
        AutoHide a = hiddenDock();
        QVERIFY(!a.update(quiet(), 2101).showing);
        const AutoHideResult r = a.update(disabled(), 2102);
        QVERIFY(r.showing);
        QVERIFY(!r.deadline.has_value());
    }

    /** <summary>The state before any call is showing: the first call, enabled or not, answers showing.</summary> */
    void firstCall_isShowing()
    {
        AutoHide off;
        QVERIFY(off.update(disabled(), 5000).showing);
        AutoHide on;
        const AutoHideResult r = on.update(quiet(), 5000);
        QVERIFY(r.showing);
    }

    /** <summary>The first call ever uses its own time as the start, however large: showing until start plus 2100.</summary> */
    void firstCall_startsAtItsOwnTime()
    {
        AutoHide a;
        const AutoHideResult r = a.update(quiet(), 5000);
        QVERIFY(r.showing);
        QCOMPARE(r.deadline.value(), 7100LL);
        QVERIFY(a.update(quiet(), 7099).showing);
        QVERIFY(!a.update(quiet(), 7100).showing);
    }

    /** <summary>The worked statement: no input after a start at 0 shows until 2100 and hides from 2100.</summary> */
    void workedStatement_showingUntil2100()
    {
        AutoHide a;
        AutoHideResult r = a.update(quiet(), 0);
        QVERIFY(r.showing);
        QCOMPARE(r.deadline.value(), 2100LL);
        for (long long t : {1LL, 1499LL, 1500LL, 2099LL}) {
            r = a.update(quiet(), t);
            QVERIFY2(r.showing, qPrintable(QString::number(t)));
            QCOMPARE(r.deadline.value(), 2100LL);
        }
        r = a.update(quiet(), 2100);
        QVERIFY(!r.showing);
        QVERIFY(!r.deadline.has_value());
        QVERIFY(!a.update(quiet(), 9000).showing);
    }

    /** <summary>Rule 2: during grace the dock shows and keeps showing whatever the inputs, held or not.</summary> */
    void grace_inputsDoNotHide()
    {
        AutoHide a;
        QVERIFY(a.update(quiet(), 0).showing);
        QVERIFY(a.update(quiet(), 800).showing);
        QVERIFY(a.update(onEdge(), 900).showing);
        QVERIFY(a.update(overDock(), 1450).showing);
        QVERIFY(a.update(quiet(), 1499).showing);
    }

    /** <summary>Rule 2 and the Start definition: enabling again after being disabled is a new start with its own grace.</summary> */
    void grace_newStartWhenEnabledAgain()
    {
        AutoHide a = hiddenDock();
        QVERIFY(a.update(disabled(), 2200).showing);
        const AutoHideResult r = a.update(quiet(), 2300);
        QVERIFY(r.showing);
        QCOMPARE(r.deadline.value(), 4400LL);
        QVERIFY(a.update(quiet(), 3799).showing);
        QVERIFY(a.update(quiet(), 4399).showing);
        QVERIFY(!a.update(quiet(), 4400).showing);
    }

    /** <summary>Start definition: disabled calls before the first enabled call do not count as a start.</summary> */
    void start_isFirstEnabledCall()
    {
        AutoHide a;
        QVERIFY(a.update(disabled(), 0).showing);
        QVERIFY(a.update(disabled(), 100).showing);
        const AutoHideResult r = a.update(quiet(), 5000);
        QVERIFY(r.showing);
        QCOMPARE(r.deadline.value(), 7100LL);
    }

    /** <summary>Start definition: a disabled run in the middle is forgotten, so grace after it begins at the re-enabling call.</summary> */
    void start_afterShortDisable()
    {
        AutoHide a;
        a.update(quiet(), 0);
        a.update(disabled(), 1000);
        const AutoHideResult r = a.update(quiet(), 2000);
        QVERIFY(r.showing);
        QCOMPARE(r.deadline.value(), 4100LL);
        QVERIFY(a.update(quiet(), 4099).showing);
        QVERIFY(!a.update(quiet(), 4100).showing);
    }

    /** <summary>Rule 5 boundary: after activity, 599 ms of quiet still shows and 600 ms hides.</summary> */
    void hideBoundary_data()
    {
        QTest::addColumn<long long>("quietFor");
        QTest::addColumn<bool>("expectShowing");
        QTest::newRow("0") << 0LL << true;
        QTest::newRow("599") << 599LL << true;
        QTest::newRow("600") << 600LL << false;
        QTest::newRow("601") << 601LL << false;
        QTest::newRow("5000") << 5000LL << false;
    }
    void hideBoundary()
    {
        QFETCH(long long, quietFor);
        QFETCH(bool, expectShowing);
        AutoHide a;
        a.update(quiet(), 0);
        a.update(overDock(), 2000);
        QVERIFY(a.update(quiet(), 2100).showing);
        QCOMPARE(a.update(quiet(), 2100 + quietFor).showing, expectShowing);
    }

    /** <summary>Rule 5: a showing, not active dock reports a deadline of quiet since plus 600 once grace is over.</summary> */
    void deadline_showingNotActive_afterGrace()
    {
        AutoHide a;
        a.update(quiet(), 0);
        a.update(overDock(), 2000);
        const AutoHideResult r = a.update(quiet(), 2100);
        QVERIFY(r.showing);
        QCOMPARE(r.deadline.value(), 2700LL);
    }

    /** <summary>Rule 5: the later of quiet since and the end of grace. Quiet since before the end of grace gives 1500 plus 600.</summary> */
    void laterOf_graceEndWins()
    {
        AutoHide a;
        a.update(quiet(), 0);
        a.update(overDock(), 1000);
        const AutoHideResult r = a.update(quiet(), 1200);
        QVERIFY(r.showing);
        QCOMPARE(r.deadline.value(), 2100LL);
        QVERIFY(a.update(quiet(), 2099).showing);
        QVERIFY(!a.update(quiet(), 2100).showing);
    }

    /** <summary>Rule 5: the later of quiet since and the end of grace. Activity in grace is tracked, so a later quiet since wins.</summary> */
    void laterOf_quietSinceWins()
    {
        AutoHide a;
        a.update(quiet(), 0);
        a.update(overDock(), 1400);
        const AutoHideResult r = a.update(quiet(), 1900);
        QVERIFY(r.showing);
        QCOMPARE(r.deadline.value(), 2500LL);
        QVERIFY(a.update(quiet(), 2499).showing);
        QVERIFY(!a.update(quiet(), 2500).showing);
    }

    /** <summary>Quiet since is the first call of an unbroken run, so repeated quiet calls never push the hide later.</summary> */
    void quietSince_repeatedCallsDoNotPushLater()
    {
        AutoHide a;
        a.update(quiet(), 0);
        a.update(overDock(), 2000);
        QCOMPARE(a.update(quiet(), 2100).deadline.value(), 2700LL);
        QCOMPARE(a.update(quiet(), 2300).deadline.value(), 2700LL);
        QCOMPARE(a.update(quiet(), 2600).deadline.value(), 2700LL);
        QCOMPARE(a.update(quiet(), 2699).deadline.value(), 2700LL);
        QVERIFY(!a.update(quiet(), 2700).showing);
    }

    /** <summary>Any activity ends the run and restarts the 600 ms wait: each kind of activity in turn.</summary> */
    void activity_restartsTheWait_data()
    {
        QTest::addColumn<int>("kind");
        QTest::newRow("over dock") << 0;
        QTest::newRow("menu open") << 1;
        QTest::newRow("dragging") << 2;
        QTest::newRow("on edge") << 3;
    }
    void activity_restartsTheWait()
    {
        QFETCH(int, kind);
        const AutoHideInputs busy = kind == 0 ? overDock() : kind == 1 ? menu() : kind == 2 ? drag() : onEdge();
        AutoHide a;
        a.update(quiet(), 0);
        const AutoHideResult during = a.update(busy, 2000);
        QVERIFY(during.showing);
        QVERIFY(!during.deadline.has_value());
        QCOMPARE(a.update(quiet(), 2500).deadline.value(), 3100LL);
        const AutoHideResult busyAgain = a.update(busy, 2800);
        QVERIFY(busyAgain.showing);
        QVERIFY(!busyAgain.deadline.has_value());
        QCOMPARE(a.update(quiet(), 3000).deadline.value(), 3600LL);
        QVERIFY(a.update(quiet(), 3599).showing);
        QVERIFY(!a.update(quiet(), 3600).showing);
    }

    /** <summary>Showing and active gives no deadline, for held inputs and for the edge alone, and never hides however long.</summary> */
    void showingAndActive_neverHides_data()
    {
        QTest::addColumn<int>("kind");
        QTest::newRow("over dock") << 0;
        QTest::newRow("menu open") << 1;
        QTest::newRow("dragging") << 2;
        QTest::newRow("on edge") << 3;
    }
    void showingAndActive_neverHides()
    {
        QFETCH(int, kind);
        const AutoHideInputs busy = kind == 0 ? overDock() : kind == 1 ? menu() : kind == 2 ? drag() : onEdge();
        AutoHide a;
        a.update(quiet(), 0);
        for (long long t : {2100LL, 3000LL, 100000LL}) {
            const AutoHideResult r = a.update(busy, t);
            QVERIFY(r.showing);
            QVERIFY(!r.deadline.has_value());
        }
    }

    /** <summary>Rule 3: a hidden dock shows at once when held, each of the three held inputs on its own, with no deadline.</summary> */
    void held_showsHiddenDockAtOnce_data()
    {
        QTest::addColumn<int>("kind");
        QTest::newRow("over dock") << 0;
        QTest::newRow("menu open") << 1;
        QTest::newRow("dragging") << 2;
    }
    void held_showsHiddenDockAtOnce()
    {
        QFETCH(int, kind);
        const AutoHideInputs held = kind == 0 ? overDock() : kind == 1 ? menu() : drag();
        AutoHide a = hiddenDock();
        QVERIFY(!a.update(quiet(), 2500).showing);
        const AutoHideResult r = a.update(held, 2501);
        QVERIFY(r.showing);
        QVERIFY(!r.deadline.has_value());
    }

    /** <summary>Rule 3: held shows a hidden dock at once even when the pointer is also on the edge, with no reveal delay.</summary> */
    void held_beatsEdgeDelay()
    {
        AutoHide a = hiddenDock();
        AutoHideInputs both = overDock();
        both.pointerOnEdge = true;
        const AutoHideResult r = a.update(both, 3000);
        QVERIFY(r.showing);
        QVERIFY(!r.deadline.has_value());
    }

    /** <summary>After a held reveal the wait of rule 5 starts when the hold ends, so the dock hides 600 ms after that.</summary> */
    void held_thenReleased_hidesAfterWait()
    {
        AutoHide a = hiddenDock();
        QVERIFY(a.update(drag(), 3000).showing);
        const AutoHideResult r = a.update(quiet(), 4000);
        QVERIFY(r.showing);
        QCOMPARE(r.deadline.value(), 4600LL);
        QVERIFY(a.update(quiet(), 4599).showing);
        QVERIFY(!a.update(quiet(), 4600).showing);
    }

    /** <summary>Rule 4 boundary: the pointer resting on the edge for 149 ms leaves the dock hidden and 150 ms shows it.</summary> */
    void revealBoundary_data()
    {
        QTest::addColumn<long long>("restFor");
        QTest::addColumn<bool>("expectShowing");
        QTest::newRow("0") << 0LL << false;
        QTest::newRow("149") << 149LL << false;
        QTest::newRow("150") << 150LL << true;
        QTest::newRow("151") << 151LL << true;
        QTest::newRow("1000") << 1000LL << true;
    }
    void revealBoundary()
    {
        QFETCH(long long, restFor);
        QFETCH(bool, expectShowing);
        AutoHide a = hiddenDock();
        const AutoHideResult first = a.update(onEdge(), 3000);
        QVERIFY(!first.showing);
        QCOMPARE(first.deadline.value(), 3150LL);
        QCOMPARE(a.update(onEdge(), 3000 + restFor).showing, expectShowing);
    }

    /** <summary>Deadline table: hidden with the pointer on the edge reports edge since plus 150, unchanged by repeated calls.</summary> */
    void deadline_hiddenOnEdge()
    {
        AutoHide a = hiddenDock();
        QCOMPARE(a.update(onEdge(), 3000).deadline.value(), 3150LL);
        QCOMPARE(a.update(onEdge(), 3050).deadline.value(), 3150LL);
        QCOMPARE(a.update(onEdge(), 3149).deadline.value(), 3150LL);
    }

    /** <summary>Deadline table: hidden with the pointer off the edge reports no deadline, however long it stays so.</summary> */
    void deadline_hiddenNotOnEdge()
    {
        AutoHide a = hiddenDock();
        for (long long t : {2101LL, 3000LL, 100000LL}) {
            const AutoHideResult r = a.update(quiet(), t);
            QVERIFY(!r.showing);
            QVERIFY(!r.deadline.has_value());
        }
    }

    /** <summary>Rule 4 and rule 6: the pointer on the edge alone shows a hidden dock, and then keeps it showing with no deadline.</summary> */
    void edgeAlone_keepsShowingDockShowing()
    {
        AutoHide a = hiddenDock();
        a.update(onEdge(), 3000);
        for (long long t : {3150LL, 4000LL, 90000LL}) {
            const AutoHideResult r = a.update(onEdge(), t);
            QVERIFY(r.showing);
            QVERIFY(!r.deadline.has_value());
        }
    }

    /** <summary>Edge since: a touch that ends before 150 ms does nothing, and a later touch is timed from its own beginning.</summary> */
    void edgeTouch_endsEarly_thenLaterTouchTimedFromItsOwnStart()
    {
        AutoHide a = hiddenDock();
        QVERIFY(!a.update(onEdge(), 3000).showing);
        const AutoHideResult ended = a.update(quiet(), 3100);
        QVERIFY(!ended.showing);
        QVERIFY(!ended.deadline.has_value());
        const AutoHideResult second = a.update(onEdge(), 3200);
        QVERIFY(!second.showing);
        QCOMPARE(second.deadline.value(), 3350LL);
        QVERIFY(!a.update(onEdge(), 3349).showing);
        QVERIFY(a.update(onEdge(), 3350).showing);
    }

    /** <summary>Edge since: a touch that ended early is not counted towards the next, so 150 ms after the first start is not enough.</summary> */
    void edgeTouch_earlierTouchDoesNotCount()
    {
        AutoHide a = hiddenDock();
        a.update(onEdge(), 3000);
        a.update(quiet(), 3100);
        a.update(onEdge(), 3140);
        QVERIFY(!a.update(onEdge(), 3200).showing);
        QVERIFY(!a.update(onEdge(), 3289).showing);
        QVERIFY(a.update(onEdge(), 3290).showing);
    }

    /** <summary>After an edge reveal ends, the wait of rule 5 begins with the first call that is not active, then hides.</summary> */
    void edgeReveal_thenLeaves_hidesAfterWait()
    {
        AutoHide a = hiddenDock();
        a.update(onEdge(), 3000);
        QVERIFY(a.update(onEdge(), 3150).showing);
        const AutoHideResult r = a.update(quiet(), 4000);
        QVERIFY(r.showing);
        QCOMPARE(r.deadline.value(), 4600LL);
        QVERIFY(!a.update(quiet(), 4600).showing);
    }

    /** <summary>Time: a call with an earlier time behaves as a call at the time of the previous call.</summary> */
    void time_goingBackwards_isTheSameMoment()
    {
        AutoHide a;
        a.update(quiet(), 0);
        QVERIFY(a.update(quiet(), 2000).showing);
        const AutoHideResult r = a.update(quiet(), 1000);
        QVERIFY(r.showing);
        QCOMPARE(r.deadline.value(), 2100LL);
        QVERIFY(!a.update(quiet(), 2100).showing);
        QVERIFY(!a.update(quiet(), 50).showing);
    }

    /** <summary>Time: an earlier time after the previous call has exactly the effect of a repeated call at that previous time.</summary> */
    void time_goingBackwards_doesNotMoveEdgeStart()
    {
        AutoHide a = hiddenDock();
        QCOMPARE(a.update(onEdge(), 3000).deadline.value(), 3150LL);
        const AutoHideResult r = a.update(onEdge(), 2000);
        QVERIFY(!r.showing);
        QCOMPARE(r.deadline.value(), 3150LL);
        QVERIFY(a.update(onEdge(), 3150).showing);
    }

    /** <summary>Time: a repeated time is a second call at the same moment and changes nothing.</summary> */
    void time_repeated_changesNothing()
    {
        AutoHide a;
        const AutoHideResult one = a.update(quiet(), 100);
        const AutoHideResult two = a.update(quiet(), 100);
        QCOMPARE(one.showing, two.showing);
        QCOMPARE(one.deadline.value(), 2200LL);
        QCOMPARE(two.deadline.value(), 2200LL);
    }

    /** <summary>A deadline is never earlier than the call's own time, over a long scripted run of mixed inputs.</summary> */
    void deadline_neverEarlierThanNow()
    {
        AutoHide a;
        unsigned state = 12345u;
        long long now = 0;
        for (int i = 0; i < 4000; ++i) {
            state = state * 1103515245u + 12345u;
            const unsigned bits = (state >> 16) & 0xffu;
            now += static_cast<long long>(bits % 7u) * 90LL;
            AutoHideInputs in;
            in.enabled = (bits % 11u) != 0u;
            in.pointerOverDock = (bits & 0x03u) == 0u;
            in.pointerOnEdge = (bits & 0x0cu) == 0u;
            in.menuOpen = (bits & 0x30u) == 0u && (bits & 0x40u) != 0u;
            in.dragging = (bits & 0x70u) == 0x70u && (bits & 0x80u) != 0u;
            const AutoHideResult r = a.update(in, now);
            if (r.deadline.has_value())
                QVERIFY2(*r.deadline >= now, qPrintable(QString::number(i)));
        }
    }

    /** <summary>Calling again exactly at a returned deadline produces the change promised, and one millisecond before does not.</summary> */
    void deadline_isHonest_overMixedRuns()
    {
        unsigned state = 987654u;
        for (int run = 0; run < 60; ++run) {
            AutoHide a;
            long long now = 0;
            AutoHideInputs in = quiet();
            for (int i = 0; i < 80; ++i) {
                state = state * 1103515245u + 12345u;
                const unsigned bits = (state >> 16) & 0xffu;
                now += static_cast<long long>(bits % 5u) * 130LL;
                in.enabled = (bits % 13u) != 0u;
                in.pointerOverDock = (bits & 0x03u) == 0u;
                in.pointerOnEdge = (bits & 0x0cu) == 0u;
                in.menuOpen = (bits & 0x70u) == 0x70u;
                in.dragging = (bits & 0xf0u) == 0xf0u;
                const AutoHideResult r = a.update(in, now);
                if (!r.deadline.has_value())
                    continue;
                if (*r.deadline > now) {
                    AutoHide before = a;
                    QCOMPARE(before.update(in, *r.deadline - 1).showing, r.showing);
                }
                AutoHide at = a;
                const AutoHideResult changed = at.update(in, *r.deadline);
                QVERIFY2(changed.showing != r.showing, qPrintable(QStringLiteral("run %1 step %2").arg(run).arg(i)));
            }
        }
    }

    /** <summary>Following deadlines in a loop from a start at 0 with no input: showing, then hidden at 2100, with no deadline after.</summary> */
    void followDeadlines_quietScenario()
    {
        AutoHide a;
        AutoHideInputs in = quiet();
        AutoHideResult r = a.update(in, 0);
        QVERIFY(r.showing);
        QVERIFY(r.deadline.has_value());
        QCOMPARE(r.deadline.value(), 2100LL);
        r = a.update(in, *r.deadline);
        QVERIFY(!r.showing);
        QVERIFY(!r.deadline.has_value());
    }

    /** <summary>Following deadlines in a loop through hide, edge reveal and a second hide.</summary> */
    void followDeadlines_edgeScenario()
    {
        AutoHide a;
        AutoHideResult r = a.update(quiet(), 0);
        QCOMPARE(r.deadline.value(), 2100LL);
        r = a.update(quiet(), *r.deadline);
        QVERIFY(!r.showing);
        QVERIFY(!r.deadline.has_value());

        r = a.update(onEdge(), 5000);
        QVERIFY(!r.showing);
        QCOMPARE(r.deadline.value(), 5150LL);
        r = a.update(onEdge(), *r.deadline);
        QVERIFY(r.showing);
        QVERIFY(!r.deadline.has_value());

        r = a.update(quiet(), 6000);
        QVERIFY(r.showing);
        QCOMPARE(r.deadline.value(), 6600LL);
        r = a.update(quiet(), *r.deadline);
        QVERIFY(!r.showing);
        QVERIFY(!r.deadline.has_value());
    }

    /** <summary>Following deadlines after a re-enable: the new start gives a new grace and a new deadline that holds.</summary> */
    void followDeadlines_reenableScenario()
    {
        AutoHide a = hiddenDock();
        a.update(disabled(), 3000);
        AutoHideResult r = a.update(quiet(), 3500);
        QVERIFY(r.showing);
        QCOMPARE(r.deadline.value(), 5600LL);
        r = a.update(quiet(), *r.deadline);
        QVERIFY(!r.showing);
        QVERIFY(!r.deadline.has_value());
    }

    // ------------------------------------------------------------------
    // The two delays as inputs, PLAN.md section 26 (3.6.0). The defaults
    // of the inputs are the old constants, which every test above relies on.
    // ------------------------------------------------------------------

    /** <summary>Inputs left alone carry the old waits: 150 on the edge, 600 before hiding.</summary> */
    void delays_defaultsAreTheOldConstants()
    {
        const AutoHideInputs i;
        QCOMPARE(i.showDelayMs, 150LL);
        QCOMPARE(i.hideDelayMs, 600LL);
    }

    /** <summary>Rows for showDelay_boundary: each wait, with a rest one millisecond short of it and a rest of exactly it.</summary> */
    void showDelay_boundary_data()
    {
        QTest::addColumn<long long>("delay");
        QTest::addColumn<long long>("restFor");
        QTest::addColumn<bool>("expectShowing");
        QTest::newRow("1000, 999") << 1000LL << 999LL << false;
        QTest::newRow("1000, 1000") << 1000LL << 1000LL << true;
        QTest::newRow("2000, 1999") << 2000LL << 1999LL << false;
        QTest::newRow("2000, 2000") << 2000LL << 2000LL << true;
        QTest::newRow("50, 49") << 50LL << 49LL << false;
        QTest::newRow("50, 50") << 50LL << 50LL << true;
    }
    /** <summary>Rule 4 with the caller's wait: a hidden dock shows once the pointer has rested on the edge that long, and the deadline says so.</summary> */
    void showDelay_boundary()
    {
        QFETCH(long long, delay);
        QFETCH(long long, restFor);
        QFETCH(bool, expectShowing);
        AutoHide a = hiddenDock();
        AutoHideInputs in = onEdge();
        in.showDelayMs = delay;
        const AutoHideResult first = a.update(in, 3000);
        QVERIFY(!first.showing);
        QCOMPARE(first.deadline.value(), 3000 + delay);
        QCOMPARE(a.update(in, 3000 + restFor).showing, expectShowing);
    }

    /** <summary>A wait of nought shows a hidden dock on the first call with the pointer on the edge.</summary> */
    void showDelay_zeroIsAtOnce()
    {
        AutoHide a = hiddenDock();
        AutoHideInputs in = onEdge();
        in.showDelayMs = 0;
        QVERIFY(a.update(in, 3000).showing);
    }

    /** <summary>A wait below nought counts as nought.</summary> */
    void showDelay_negativeIsZero()
    {
        AutoHide a = hiddenDock();
        AutoHideInputs in = onEdge();
        in.showDelayMs = -500;
        QVERIFY(a.update(in, 3000).showing);
    }

    /** <summary>Rows for hideDelay_boundary: each wait, with quiet one millisecond short of it and quiet of exactly it.</summary> */
    void hideDelay_boundary_data()
    {
        QTest::addColumn<long long>("delay");
        QTest::addColumn<long long>("quietFor");
        QTest::addColumn<bool>("expectShowing");
        QTest::newRow("2000, 1999") << 2000LL << 1999LL << true;
        QTest::newRow("2000, 2000") << 2000LL << 2000LL << false;
        QTest::newRow("100, 99") << 100LL << 99LL << true;
        QTest::newRow("100, 100") << 100LL << 100LL << false;
    }
    /** <summary>Rule 5 with the caller's wait, timed from the later of quiet since and the end of grace, with a matching deadline.</summary> */
    void hideDelay_boundary()
    {
        QFETCH(long long, delay);
        QFETCH(long long, quietFor);
        QFETCH(bool, expectShowing);
        AutoHide a;
        AutoHideInputs in = quiet();
        in.hideDelayMs = delay;
        a.update(overDock(), 0);
        const AutoHideResult r = a.update(in, 5000);
        QVERIFY(r.showing);
        QCOMPARE(r.deadline.value(), 5000 + delay);
        QCOMPARE(a.update(in, 5000 + quietFor).showing, expectShowing);
    }

    /** <summary>The hiding wait still begins no earlier than the end of grace, whatever its length.</summary> */
    void hideDelay_afterGrace()
    {
        AutoHide a;
        AutoHideInputs in = quiet();
        in.hideDelayMs = 3000;
        const AutoHideResult r = a.update(in, 0);
        QCOMPARE(r.deadline.value(), 4500LL);
        QVERIFY(a.update(in, 4499).showing);
        QVERIFY(!a.update(in, 4500).showing);
    }

    /** <summary>The wait is read at every call: lengthening it during a wait on the edge moves the end of that wait, still timed from edge since.</summary> */
    void showDelay_changedMidWait()
    {
        AutoHide a = hiddenDock();
        AutoHideInputs in = onEdge();
        in.showDelayMs = 150;
        a.update(in, 3000);
        in.showDelayMs = 1000;
        const AutoHideResult r = a.update(in, 3100);
        QVERIFY(!r.showing);
        QCOMPARE(r.deadline.value(), 4000LL);
        QVERIFY(!a.update(in, 3999).showing);
        QVERIFY(a.update(in, 4000).showing);
    }

    /** <summary>Shortening the hiding wait below the time already quiet hides at the next call.</summary> */
    void hideDelay_shortenedMidWait()
    {
        AutoHide a;
        a.update(overDock(), 0);
        AutoHideInputs in = quiet();
        in.hideDelayMs = 3000;
        QVERIFY(a.update(in, 5000).showing);
        in.hideDelayMs = 500;
        QVERIFY(!a.update(in, 5600).showing);
    }
};

QTEST_APPLESS_MAIN(TstAutoHide)
#include "tst_autohide.moc"
