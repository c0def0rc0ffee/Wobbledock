/**
 * <summary>Unit tests for SessionActions, the menu's two power requests.</summary>
 * <remarks>
 * Written from PLAN.md section 17.10. No request is ever sent: the switch
 * that forbids sending is set before anything else runs, and one test checks
 * that it is in force. What a button would ask for is checked as text. Where
 * the path past the switch is exercised, a recorder stands in for the session
 * bus on that one object, so nothing can reach the desktop.
 * </remarks>
 */
#include <QtTest>

#include "SessionActions.h"

/** <summary>Tests for SessionActions.</summary> */
class TstSessionActions : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    /** <summary>Sets the switch that forbids sending, before any test runs.</summary> */
    void initTestCase()
    {
        qputenv("WOBBLEDOCK_NO_POWER", "1");
    }

    /** <summary>With the switch set, sending is not allowed, whatever its value, an empty one included.</summary> */
    void switchForbidsSending()
    {
        QVERIFY(!SessionActions::sendingAllowed());
        qputenv("WOBBLEDOCK_NO_POWER", "");
        QVERIFY(!SessionActions::sendingAllowed());
        qputenv("WOBBLEDOCK_NO_POWER", "0");
        QVERIFY(!SessionActions::sendingAllowed());
        qputenv("WOBBLEDOCK_NO_POWER", "1");
    }

    /** <summary>"restart" stands for the desktop's request that shows its restart confirmation screen.</summary> */
    void restartAsksForTheConfirmationScreen()
    {
        const SessionActions::Call call = SessionActions::callFor(QStringLiteral("restart"));
        QVERIFY(call.isValid());
        QCOMPARE(call.service, QStringLiteral("org.kde.LogoutPrompt"));
        QCOMPARE(call.path, QStringLiteral("/LogoutPrompt"));
        QCOMPARE(call.interface, QStringLiteral("org.kde.LogoutPrompt"));
        QCOMPARE(call.method, QStringLiteral("promptReboot"));
    }

    /** <summary>"shutDown" stands for the desktop's request that shows its shut down confirmation screen.</summary> */
    void shutDownAsksForTheConfirmationScreen()
    {
        const SessionActions::Call call = SessionActions::callFor(QStringLiteral("shutDown"));
        QVERIFY(call.isValid());
        QCOMPARE(call.service, QStringLiteral("org.kde.LogoutPrompt"));
        QCOMPARE(call.path, QStringLiteral("/LogoutPrompt"));
        QCOMPARE(call.interface, QStringLiteral("org.kde.LogoutPrompt"));
        QCOMPARE(call.method, QStringLiteral("promptShutDown"));
    }

    /** <summary>No action ever stands for the service that acts without asking, and every method named is one that prompts.</summary> */
    void onlyRequestsThatAskFirst()
    {
        for (const QString &action : {QStringLiteral("restart"), QStringLiteral("shutDown")}) {
            const SessionActions::Call call = SessionActions::callFor(action);
            QVERIFY(!call.service.contains(QStringLiteral("Shutdown"), Qt::CaseInsensitive));
            QVERIFY(call.method.startsWith(QStringLiteral("prompt")));
        }
    }

    /**
     * <summary>On Cinnamon each action is Cinnamon's own tool with the switch that asks first, and never a switch that acts without asking.</summary>
     * <remarks>PLAN.md section 25.3. Any other word, a near miss in case included, gives no command.</remarks>
     */
    void cinnamonCommandsAskFirst()
    {
        QCOMPARE(SessionActions::cinnamonCommandFor(QStringLiteral("restart")),
                 QStringList({QStringLiteral("cinnamon-session-quit"), QStringLiteral("--reboot")}));
        QCOMPARE(SessionActions::cinnamonCommandFor(QStringLiteral("shutDown")),
                 QStringList({QStringLiteral("cinnamon-session-quit"), QStringLiteral("--power-off")}));
        for (const QString &action : {QStringLiteral("restart"), QStringLiteral("shutDown")}) {
            const QStringList command = SessionActions::cinnamonCommandFor(action);
            QVERIFY(!command.contains(QStringLiteral("--no-prompt")));
            QVERIFY(!command.contains(QStringLiteral("--force")));
        }
        for (const QString &action : {QString(), QStringLiteral("Restart"), QStringLiteral("shutdown"), QStringLiteral("logout")}) {
            QVERIFY2(SessionActions::cinnamonCommandFor(action).isEmpty(), qPrintable(action));
        }
    }

    /** <summary>Any other word, a near miss in case included, stands for nothing.</summary> */
    void unknownActionsAreNotValid()
    {
        for (const QString &action : {QString(), QStringLiteral("Restart"), QStringLiteral("shutdown"), QStringLiteral("sleep"),
                                      QStringLiteral("logout"), QStringLiteral("promptReboot"), QStringLiteral(" restart")}) {
            QVERIFY2(!SessionActions::callFor(action).isValid(), qPrintable(action));
        }
    }

    /** <summary>With the switch set, asking for a known action sends nothing, says so in the log, and reports that it was not sent.</summary> */
    void requestIsRefusedWhileTheSwitchIsSet()
    {
        QVERIFY(!SessionActions::sendingAllowed());
        SessionActions actions;
        // Never the real session bus in a test, even behind the switch.
        actions.setSender([](const SessionActions::Call &) { return false; });
        QTest::ignoreMessage(QtInfoMsg,
                             "wobbledock: would have asked the desktop for its promptReboot screen; not sent, because WOBBLEDOCK_NO_POWER is set");
        QVERIFY(!actions.request(QStringLiteral("restart")));
        QTest::ignoreMessage(QtInfoMsg,
                             "wobbledock: would have asked the desktop for its promptShutDown screen; not sent, because WOBBLEDOCK_NO_POWER is set");
        QVERIFY(!actions.request(QStringLiteral("shutDown")));
    }

    /** <summary>An unknown action is refused without a word, switch or no switch.</summary> */
    void requestOfAnUnknownActionIsRefused()
    {
        SessionActions actions;
        actions.setSender([](const SessionActions::Call &) { return true; });
        QVERIFY(!actions.request(QStringLiteral("sleep")));
        QVERIFY(!actions.request(QString()));
    }

    /** <summary>Before anything has been looked for, the service counts as not there.</summary> */
    void notAvailableUntilLookedFor()
    {
        SessionActions actions;
        QCOMPARE(actions.available(), false);
    }

    /**
     * <summary>The switch is checked before anything is handed over: with it set, the sender is never reached.</summary>
     * <remarks>A recorder stands in for the session bus, so that if the check were ever removed this test would fail without anything having been sent.</remarks>
     */
    void switchIsCheckedBeforeTheSender()
    {
        QVERIFY(!SessionActions::sendingAllowed());
        SessionActions actions;
        int handed = 0;
        actions.setSender([&handed](const SessionActions::Call &) {
            ++handed;
            return true;
        });
        QTest::ignoreMessage(QtInfoMsg,
                             "wobbledock: would have asked the desktop for its promptReboot screen; not sent, because WOBBLEDOCK_NO_POWER is set");
        QVERIFY(!actions.request(QStringLiteral("restart")));
        QTest::ignoreMessage(QtInfoMsg,
                             "wobbledock: would have asked the desktop for its promptShutDown screen; not sent, because WOBBLEDOCK_NO_POWER is set");
        QVERIFY(!actions.request(QStringLiteral("shutDown")));
        QCOMPARE(handed, 0);
    }

    /**
     * <summary>Without the switch, a known action is handed to the sender once, as the right request, and an unknown one never is.</summary>
     * <remarks>
     * The switch is lifted only inside this test and only for an object
     * whose sender is a recorder, so nothing can reach the desktop. It is put
     * back before the test ends, whatever happens.
     * </remarks>
     */
    void withoutTheSwitchTheRequestReachesTheSenderOnce()
    {
        SessionActions actions;
        QList<SessionActions::Call> handed;
        actions.setSender([&handed](const SessionActions::Call &call) {
            handed.append(call);
            return true;
        });
        qunsetenv("WOBBLEDOCK_NO_POWER");
        const bool allowed = SessionActions::sendingAllowed();
        const bool restart = actions.request(QStringLiteral("restart"));
        const bool unknown = actions.request(QStringLiteral("sleep"));
        qputenv("WOBBLEDOCK_NO_POWER", "1");
        QVERIFY(!SessionActions::sendingAllowed());
        QVERIFY(allowed);
        QVERIFY(restart);
        QVERIFY(!unknown);
        QCOMPARE(handed.size(), 1);
        QCOMPARE(handed.at(0).service, QStringLiteral("org.kde.LogoutPrompt"));
        QCOMPARE(handed.at(0).method, QStringLiteral("promptReboot"));
    }

    /** <summary>What the sender answers is what the request reports; with no sender at all, nothing is sent and false is reported.</summary> */
    void senderAnswerIsReported()
    {
        SessionActions actions;
        actions.setSender([](const SessionActions::Call &) { return false; });
        qunsetenv("WOBBLEDOCK_NO_POWER");
        const bool refused = actions.request(QStringLiteral("shutDown"));
        actions.setSender(SessionActions::Sender());
        const bool none = actions.request(QStringLiteral("shutDown"));
        qputenv("WOBBLEDOCK_NO_POWER", "1");
        QVERIFY(!refused);
        QVERIFY(!none);
    }
};

QTEST_GUILESS_MAIN(TstSessionActions)
#include "tst_sessionactions.moc"
