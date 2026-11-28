/**
 * <summary>Tests for ClockHands, where the hands point and when to look again.</summary>
 * <remarks>
 * Written from PLAN.md section 21.5, rules B and C, alone. Rule B is checked
 * against the four worked examples, every minute of a day, the wrapping of
 * hours and minutes, and the half degree a minute of the hour hand. Rule C is
 * checked against literals either side of a minute and of the ten second
 * boundary, and by following the waits from several starts. Expected numbers
 * are plain literals worked by hand in comments.
 * </remarks>
 */
#include <QtTest>

#include "ClockHands.h"

using namespace Wobbledock;

/** <summary>Tests for ClockHands.</summary> */
class TstClockHands : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    /** <summary>Rule B worked example: at 3:00 the hands are 0 (minute) and 90 (hour).</summary> */
    void threeOClock()
    {
        // minute 0 * 6 = 0; hour 3 * 30 + 0 * 0.5 = 90.
        QCOMPARE(ClockHands::minuteAngle(0), 0.0);
        QCOMPARE(ClockHands::hourAngle(3, 0), 90.0);
    }

    /** <summary>Rule B worked example: at 6:30 the hands are 180 and 195.</summary> */
    void sixThirty()
    {
        // 30 * 6 = 180; 6 * 30 + 30 * 0.5 = 180 + 15 = 195.
        QCOMPARE(ClockHands::minuteAngle(30), 180.0);
        QCOMPARE(ClockHands::hourAngle(6, 30), 195.0);
    }

    /** <summary>Rule B worked example: at 10:10 the hands are 60 and 305.</summary> */
    void tenTen()
    {
        // 10 * 6 = 60; 10 * 30 + 10 * 0.5 = 300 + 5 = 305.
        QCOMPARE(ClockHands::minuteAngle(10), 60.0);
        QCOMPARE(ClockHands::hourAngle(10, 10), 305.0);
    }

    /** <summary>Rule B worked example: at 12:00 both hands are 0.</summary> */
    void twelveOClock()
    {
        QCOMPARE(ClockHands::minuteAngle(0), 0.0);
        QCOMPARE(ClockHands::hourAngle(12, 0), 0.0);
    }

    /** <summary>Rule B.2: the minute hand is minute * 6 at some further literals.</summary> */
    void minuteHandLiterals()
    {
        QCOMPARE(ClockHands::minuteAngle(1), 6.0);
        QCOMPARE(ClockHands::minuteAngle(15), 90.0);
        QCOMPARE(ClockHands::minuteAngle(45), 270.0);
        QCOMPARE(ClockHands::minuteAngle(59), 354.0);
    }

    /** <summary>Rule B.3: the hour hand at some further literals.</summary> */
    void hourHandLiterals()
    {
        QCOMPARE(ClockHands::hourAngle(0, 0), 0.0);
        QCOMPARE(ClockHands::hourAngle(11, 59), 359.5);  // 330 + 29.5
        QCOMPARE(ClockHands::hourAngle(1, 1), 30.5);     // 30 + 0.5
        QCOMPARE(ClockHands::hourAngle(9, 45), 292.5);   // 270 + 22.5
    }

    /** <summary>Rule B: every minute of a day leaves both hands from 0 up to but not reaching 360.</summary> */
    void everyMinuteOfADayInRange()
    {
        for (int h = 0; h < 24; ++h)
            for (int m = 0; m < 60; ++m) {
                const double a = ClockHands::minuteAngle(m);
                const double b = ClockHands::hourAngle(h, m);
                QVERIFY(a >= 0.0 && a < 360.0);
                QVERIFY(b >= 0.0 && b < 360.0);
            }
    }

    /** <summary>Rule B.2: the minute hand ignores the hour; it takes only the minute.</summary> */
    void minuteHandIgnoresHour()
    {
        // minuteAngle has no hour to take; this checks it is a function of the minute alone
        // and agrees with minute * 6 for every minute of the hour.
        for (int m = 0; m < 60; ++m)
            QCOMPARE(ClockHands::minuteAngle(m), m * 6.0);
    }

    /** <summary>Rule B.1: hours 12 apart give the same hour hand: 13 is 1, 0 and 12 and 24 are the same.</summary> */
    void hoursWrapOnATwelveHourFace()
    {
        QCOMPARE(ClockHands::hourAngle(13, 0), ClockHands::hourAngle(1, 0));
        QCOMPARE(ClockHands::hourAngle(13, 0), 30.0);
        QCOMPARE(ClockHands::hourAngle(0, 0), 0.0);
        QCOMPARE(ClockHands::hourAngle(12, 0), 0.0);
        QCOMPARE(ClockHands::hourAngle(24, 0), 0.0);
        QCOMPARE(ClockHands::hourAngle(23, 30), ClockHands::hourAngle(11, 30));
        QCOMPARE(ClockHands::hourAngle(23, 30), 345.0);  // 330 + 15
        QCOMPARE(ClockHands::hourAngle(36, 0), 0.0);
        QCOMPARE(ClockHands::hourAngle(25, 10), ClockHands::hourAngle(1, 10));
    }

    /** <summary>Rule B.1: a negative hour is made 0 to 11, so -1 is 11 and -12 is 0.</summary> */
    void negativeHoursWrap()
    {
        QCOMPARE(ClockHands::hourAngle(-1, 0), 330.0);   // 11 * 30
        QCOMPARE(ClockHands::hourAngle(-12, 0), 0.0);
        QCOMPARE(ClockHands::hourAngle(-13, 0), 330.0);  // -13 made 0 to 11 is 11
        QCOMPARE(ClockHands::hourAngle(-11, 0), 30.0);   // -11 made 0 to 11 is 1
        QCOMPARE(ClockHands::hourAngle(-1, 30), 345.0);  // 330 + 15
    }

    /** <summary>Rule B.1: a negative minute is made 0 to 59 the same way, so -1 is 59 and -60 is 0 (assumed from the rule).</summary> */
    void negativeMinutesWrap()
    {
        QCOMPARE(ClockHands::minuteAngle(-1), 354.0);    // 59 * 6
        QCOMPARE(ClockHands::minuteAngle(-60), 0.0);
        QCOMPARE(ClockHands::minuteAngle(-59), 6.0);     // -59 made 0 to 59 is 1
        QCOMPARE(ClockHands::minuteAngle(-61), 354.0);   // -61 made 0 to 59 is 59
        QCOMPARE(ClockHands::hourAngle(2, -1), 89.5);    // 60 + 59 * 0.5, the hour is not carried
    }

    /** <summary>Rule B.1: a minute of 60 or more wraps, and the hour is not carried by it.</summary> */
    void largeMinutesWrap()
    {
        QCOMPARE(ClockHands::minuteAngle(60), 0.0);
        QCOMPARE(ClockHands::minuteAngle(61), 6.0);
        QCOMPARE(ClockHands::minuteAngle(125), 30.0);    // 125 mod 60 is 5
        QCOMPARE(ClockHands::hourAngle(3, 60), 90.0);    // minute 0, hour stays 3
        QCOMPARE(ClockHands::hourAngle(3, 90), 105.0);   // minute 30: 90 + 15
    }

    /** <summary>Rule B.3: within an hour the hour hand moves half a degree a minute and never goes backwards.</summary> */
    void hourHandMovesHalfADegreePerMinute()
    {
        for (int h = 0; h < 12; ++h) {
            double previous = ClockHands::hourAngle(h, 0);
            QCOMPARE(previous, h * 30.0);
            for (int m = 1; m < 60; ++m) {
                const double now = ClockHands::hourAngle(h, m);
                QVERIFY(now > previous);
                QCOMPARE(now - previous, 0.5);
                previous = now;
            }
        }
    }

    /** <summary>Rule C: exactly on a minute, the wait is a whole 60000.</summary> */
    void waitOnTheMinute()
    {
        QCOMPARE(ClockHands::waitForNextMinute(60000), 60000LL);
        QCOMPARE(ClockHands::waitForNextMinute(120000), 60000LL);
    }

    /** <summary>Rule C: one millisecond before a minute the wait is 1.</summary> */
    void waitOneBeforeTheMinute()
    {
        QCOMPARE(ClockHands::waitForNextMinute(59999), 1LL);
        QCOMPARE(ClockHands::waitForNextMinute(119999), 1LL);
    }

    /** <summary>Rule C: one millisecond after a minute the wait is 59999.</summary> */
    void waitOneAfterTheMinute()
    {
        QCOMPARE(ClockHands::waitForNextMinute(60001), 59999LL);
        QCOMPARE(ClockHands::waitForNextMinute(1), 59999LL);
    }

    /** <summary>Rule C: mid minute, and at 0, which is on a minute.</summary> */
    void waitMidMinuteAndAtZero()
    {
        QCOMPARE(ClockHands::waitForNextMinute(30000), 30000LL);
        QCOMPARE(ClockHands::waitForNextMinute(90000), 30000LL);   // 90000 mod 60000 = 30000
        QCOMPARE(ClockHands::waitForNextMinute(0), 60000LL);
    }

    /** <summary>Rule C: a large present day value. 1700000000000 mod 60000 is 20000, so the wait is 40000.</summary> */
    void waitForALargeValue()
    {
        // 1700000000000 = 28333333 * 60000 + 20000.
        QCOMPARE(ClockHands::waitForNextMinute(1700000000000LL), 40000LL);
        QCOMPARE(ClockHands::waitForNextMinute(1700000000000LL - 20000LL), 60000LL);
        QCOMPARE(ClockHands::waitForNextMinute(1700000000000LL - 20001LL), 1LL);
    }

    /** <summary>Rule C: the wait until the next minute is always from 1 to 60000.</summary> */
    void waitForNextMinuteAlwaysInRange()
    {
        for (long long t = 0; t < 200000; t += 7) {
            const long long w = ClockHands::waitForNextMinute(t);
            QVERIFY(w >= 1 && w <= 60000);
        }
        for (long long t = 1700000000000LL; t < 1700000000000LL + 130000; t += 13) {
            const long long w = ClockHands::waitForNextMinute(t);
            QVERIFY(w >= 1 && w <= 60000);
        }
    }

    /** <summary>Rule C: the wait until the next look is the lesser of the minute wait and 10000, with literals either side of the boundary.</summary> */
    void lookIsTheLesserOfMinuteAndTenSeconds()
    {
        // 49999 into a minute: 60000 - 49999 = 10001, so 10000.
        QCOMPARE(ClockHands::waitForNextLook(49999), 10000LL);
        // 50000: 10000 exactly.
        QCOMPARE(ClockHands::waitForNextLook(50000), 10000LL);
        // 50001: 9999.
        QCOMPARE(ClockHands::waitForNextLook(50001), 9999LL);
        // The same one minute on.
        QCOMPARE(ClockHands::waitForNextLook(60000 + 49999), 10000LL);
        QCOMPARE(ClockHands::waitForNextLook(60000 + 50000), 10000LL);
        QCOMPARE(ClockHands::waitForNextLook(60000 + 50001), 9999LL);
        // On the minute: the minute wait is 60000, so 10000.
        QCOMPARE(ClockHands::waitForNextLook(0), 10000LL);
        QCOMPARE(ClockHands::waitForNextLook(60000), 10000LL);
        // One before a minute: 1.
        QCOMPARE(ClockHands::waitForNextLook(59999), 1LL);
        // Mid minute, the minute wait is 30000, so 10000.
        QCOMPARE(ClockHands::waitForNextLook(30000), 10000LL);
        // A large value: the minute wait is 40000, so 10000.
        QCOMPARE(ClockHands::waitForNextLook(1700000000000LL), 10000LL);
    }

    /** <summary>Rule C: the look wait is always from 1 to 10000.</summary> */
    void lookAlwaysInRange()
    {
        for (long long t = 0; t < 200000; t += 3) {
            const long long w = ClockHands::waitForNextLook(t);
            QVERIFY(w >= 1 && w <= 10000);
        }
    }

    /** <summary>Rule C property: following the waits from any start lands exactly on each whole minute and never waits more than 10000.</summary> */
    void followingLooksHitEveryMinute()
    {
        const long long starts[] = {0, 1, 9999, 10000, 49999, 50000, 50001, 59999, 60000, 60001,
                                    123456, 1700000000000LL, 1700000000000LL + 59999};
        for (long long start : starts) {
            long long t = start;
            const long long end = start + 5 * 60000;
            long long nextMinute = (start / 60000 + 1) * 60000;
            int minutesHit = 0;
            while (t < end) {
                const long long w = ClockHands::waitForNextLook(t);
                QVERIFY(w >= 1 && w <= 10000);
                // A look may not step over a minute: it lands on it or short of it.
                QVERIFY(t + w <= nextMinute);
                t += w;
                if (t == nextMinute) {
                    ++minutesHit;
                    nextMinute += 60000;
                }
            }
            // Five minutes of looking from any start crosses at least four whole minutes.
            QVERIFY(minutesHit >= 4);
        }
    }
};

QTEST_APPLESS_MAIN(TstClockHands)
#include "tst_clockhands.moc"
