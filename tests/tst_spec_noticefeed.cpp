/**
 * <summary>Specification tests for the notification feed, written from the written specification alone.</summary>
 * <remarks>
 * Covers holding a Notify call until its reply, matching replies by sender and
 * cookie, errors, closing signals, malformed and hostile lines, the limits on
 * held calls and line length, resetting, and the launcher entry name check.
 * All program and bus names here are invented.
 * </remarks>
 */
#include <QtTest>

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include "NoticeFeed.h"

using Wobbledock::NoticeFeed;

/** <summary>Specification tests for the notification feed.</summary> */
class TstSpecNoticeFeed : public QObject
{
    Q_OBJECT

    /**
     * <summary>Writes an object as one short line.</summary>
     * <param name="object">The message.</param>
     * <returns>The line, without a line ending.</returns>
     */
    static QByteArray line(const QJsonObject &object)
    {
        return QJsonDocument(object).toJson(QJsonDocument::Compact);
    }

    /**
     * <summary>The eight arguments of an ordinary Notify call.</summary>
     * <returns>App, replaces, icon, summary, body, actions, hints and timeout.</returns>
     */
    static QJsonArray arguments()
    {
        return QJsonArray{QStringLiteral("teapot"), 0, QStringLiteral("teapot-icon"),
                          QStringLiteral("Heading"), QStringLiteral("Text"),
                          QJsonArray(), QJsonObject(), 1500};
    }

    /**
     * <summary>Builds a Notify call.</summary>
     * <param name="cookie">The call's number.</param>
     * <param name="sender">Who sends it.</param>
     * <param name="args">Its arguments.</param>
     * <returns>The message as an object, so a test can spoil one field.</returns>
     */
    static QJsonObject call(qint64 cookie = 9, const QString &sender = QStringLiteral(":1.171"),
                            const QJsonArray &args = arguments())
    {
        return QJsonObject{
            {QStringLiteral("type"), QStringLiteral("method_call")},
            {QStringLiteral("cookie"), cookie},
            {QStringLiteral("sender"), sender},
            {QStringLiteral("destination"), QStringLiteral(":1.53")},
            {QStringLiteral("path"), QStringLiteral("/org/freedesktop/Notifications")},
            {QStringLiteral("interface"), QStringLiteral("org.freedesktop.Notifications")},
            {QStringLiteral("member"), QStringLiteral("Notify")},
            {QStringLiteral("payload"), QJsonObject{{QStringLiteral("type"), QStringLiteral("susssasa{sv}i")},
                                                    {QStringLiteral("data"), args}}}};
    }

    /**
     * <summary>Builds the server's reply to a call.</summary>
     * <param name="replyCookie">The cookie answered.</param>
     * <param name="destination">The sender of that call.</param>
     * <param name="id">The first argument, of any type so that bad ones can be tried.</param>
     * <returns>A method_return message.</returns>
     */
    static QJsonObject reply(qint64 replyCookie = 9, const QString &destination = QStringLiteral(":1.171"),
                             const QJsonValue &id = QJsonValue(42))
    {
        return QJsonObject{
            {QStringLiteral("type"), QStringLiteral("method_return")},
            {QStringLiteral("cookie"), 77},
            {QStringLiteral("reply_cookie"), replyCookie},
            {QStringLiteral("sender"), QStringLiteral(":1.53")},
            {QStringLiteral("destination"), destination},
            {QStringLiteral("payload"), QJsonObject{{QStringLiteral("type"), QStringLiteral("u")},
                                                    {QStringLiteral("data"), QJsonArray{id}}}}};
    }

    /**
     * <summary>Builds the signal that says a notification closed.</summary>
     * <param name="id">The first argument.</param>
     * <returns>A NotificationClosed signal.</returns>
     */
    static QJsonObject closed(const QJsonValue &id)
    {
        return QJsonObject{
            {QStringLiteral("type"), QStringLiteral("signal")},
            {QStringLiteral("cookie"), 80},
            {QStringLiteral("sender"), QStringLiteral(":1.53")},
            {QStringLiteral("interface"), QStringLiteral("org.freedesktop.Notifications")},
            {QStringLiteral("member"), QStringLiteral("NotificationClosed")},
            {QStringLiteral("payload"), QJsonObject{{QStringLiteral("type"), QStringLiteral("uu")},
                                                    {QStringLiteral("data"), QJsonArray{id, 2}}}}};
    }

    /**
     * <summary>Changes one argument of the ordinary arguments.</summary>
     * <param name="index">Which argument.</param>
     * <param name="value">Its new value.</param>
     * <returns>The changed arguments.</returns>
     */
    static QJsonArray with(int index, const QJsonValue &value)
    {
        QJsonArray a = arguments();
        a.replace(index, value);
        return a;
    }

    /**
     * <summary>Sends a call and its reply to a fresh feed.</summary>
     * <param name="args">The call's arguments.</param>
     * <returns>What the reply turned out to say.</returns>
     */
    static NoticeFeed::Event roundTrip(const QJsonArray &args)
    {
        NoticeFeed feed;
        feed.read(line(call(9, QStringLiteral(":1.171"), args)));
        return feed.read(line(reply()));
    }

    /**
     * <summary>A call whose body is padded so the line is an exact length.</summary>
     * <param name="length">The wanted length in bytes.</param>
     * <returns>The line.</returns>
     */
    static QByteArray callOfLength(int length)
    {
        const int base = line(call(9, QStringLiteral(":1.171"), with(4, QString()))).size();
        return line(call(9, QStringLiteral(":1.171"), with(4, QString(length - base, QLatin1Char('a')))));
    }

private Q_SLOTS:
    /** <summary>A Notify call alone is Nothing and is held.</summary> */
    void callAloneIsNothing()
    {
        NoticeFeed feed;
        QCOMPARE(feed.waiting(), 0);
        QVERIFY(feed.read(line(call())).kind == NoticeFeed::Kind::Nothing);
        QCOMPARE(feed.waiting(), 1);
    }

    /** <summary>Real monitor lines, with endings, give Arrived with every field.</summary> */
    void realLinesArrive()
    {
        NoticeFeed feed;
        const QByteArray first =
            R"({"type":"method_call","endian":"l","flags":0,"version":1,"cookie":9,"timestamp-realtime":1798624092387648,"sender":":1.171","destination":":1.53","path":"/org/freedesktop/Notifications","interface":"org.freedesktop.Notifications","member":"Notify","payload":{"type":"susssasa{sv}i","data":["notify-send",0,"","Heading","Text",[],{"urgency":{"type":"y","data":1},"sender-pid":{"type":"x","data":7662}},1500]}})"
            "\n";
        const QByteArray second =
            R"({"type":"method_return","cookie":77,"reply_cookie":9,"sender":":1.53","destination":":1.171","payload":{"type":"u","data":[42]}})"
            "\n";
        QVERIFY(feed.read(first).kind == NoticeFeed::Kind::Nothing);
        const NoticeFeed::Event e = feed.read(second);
        QVERIFY(e.kind == NoticeFeed::Kind::Arrived);
        QCOMPARE(e.id, 42u);
        QCOMPARE(e.replacesId, 0u);
        QCOMPARE(e.app, QStringLiteral("notify-send"));
        QCOMPARE(e.icon, QString());
        QCOMPARE(e.summary, QStringLiteral("Heading"));
        QCOMPARE(e.body, QStringLiteral("Text"));
        QCOMPARE(e.actions, QStringList());
        QCOMPARE(e.desktopEntry, QString());
        QCOMPARE(feed.waiting(), 0);
    }

    /** <summary>Text, markup, icon address, replaces number and actions come through as sent.</summary> */
    void fieldsAsSent()
    {
        QJsonArray a = arguments();
        a.replace(0, QStringLiteral("Kettle \u00e9"));
        a.replace(1, 17);
        a.replace(2, QStringLiteral("file:///opt/invented/pic.png"));
        a.replace(3, QStringLiteral("  \"Quoted\" \u2615  "));
        a.replace(4, QStringLiteral("<b>Bold</b> &amp;\nsecond line"));
        a.replace(5, QJsonArray{QStringLiteral("default"), QStringLiteral("Open"),
                                QStringLiteral("no"), QStringLiteral("Not now")});
        const NoticeFeed::Event e = roundTrip(a);
        QVERIFY(e.kind == NoticeFeed::Kind::Arrived);
        QCOMPARE(e.app, a.at(0).toString());
        QCOMPARE(e.replacesId, 17u);
        QCOMPARE(e.icon, a.at(2).toString());
        QCOMPARE(e.summary, a.at(3).toString());
        QCOMPARE(e.body, a.at(4).toString());
        QCOMPARE(e.actions, (QStringList{QStringLiteral("default"), QStringLiteral("Open"),
                                         QStringLiteral("no"), QStringLiteral("Not now")}));
    }

    /** <summary>A text "desktop-entry" hint is passed on as sent, safe or not.</summary> */
    void desktopEntryAsSent()
    {
        for (const QString &entry : {QStringLiteral("org.invented.Teapot"), QStringLiteral("../../nasty")}) {
            const QJsonObject hints{{QStringLiteral("desktop-entry"),
                                     QJsonObject{{QStringLiteral("type"), QStringLiteral("s")},
                                                 {QStringLiteral("data"), entry}}}};
            const NoticeFeed::Event e = roundTrip(with(6, hints));
            QVERIFY(e.kind == NoticeFeed::Kind::Arrived);
            QCOMPARE(e.desktopEntry, entry);
        }
    }

    /** <summary>A "desktop-entry" hint that is not text is empty and the notice still arrives.</summary> */
    void desktopEntryNotText()
    {
        const QList<QJsonValue> values{
            QJsonObject{{QStringLiteral("type"), QStringLiteral("u")}, {QStringLiteral("data"), 5}},
            QJsonObject{{QStringLiteral("type"), QStringLiteral("as")},
                        {QStringLiteral("data"), QJsonArray{QStringLiteral("x")}}},
            QJsonObject{{QStringLiteral("type"), QStringLiteral("s")}}};
        for (const QJsonValue &value : values) {
            const NoticeFeed::Event e = roundTrip(with(6, QJsonObject{{QStringLiteral("desktop-entry"), value}}));
            QVERIFY(e.kind == NoticeFeed::Kind::Arrived);
            QCOMPARE(e.desktopEntry, QString());
        }
    }

    /** <summary>A call lacking fields the feed does not use is still read.</summary> */
    void unusedFieldsMayBeMissing()
    {
        QJsonObject c = call();
        c.remove(QStringLiteral("path"));
        QJsonObject payload = c.value(QStringLiteral("payload")).toObject();
        payload.remove(QStringLiteral("type"));
        c.insert(QStringLiteral("payload"), payload);
        NoticeFeed feed;
        feed.read(line(c));
        QVERIFY(feed.read(line(reply())).kind == NoticeFeed::Kind::Arrived);
    }

    /** <summary>Supplies spoilt Notify calls that must not be held.</summary> */
    void badCalls_data()
    {
        QTest::addColumn<QByteArray>("text");

        /** <summary>Adds a call with one field replaced.</summary> <param name="name">Row name.</param> <param name="key">The field.</param> <param name="value">Its bad value.</param> */
        const auto field = [](const char *name, const char *key, const QJsonValue &value) {
            QJsonObject c = call();
            c.insert(QLatin1String(key), value);
            QTest::newRow(name) << line(c);
        };
        /** <summary>Adds a call with a field removed.</summary> <param name="key">The field.</param> */
        const auto without = [](const char *key) {
            QJsonObject c = call();
            c.remove(QLatin1String(key));
            QTest::newRow(qPrintable(QStringLiteral("no ") + QLatin1String(key))) << line(c);
        };
        /** <summary>Adds a call with other arguments.</summary> <param name="name">Row name.</param> <param name="args">The arguments.</param> */
        const auto args = [](const char *name, const QJsonArray &args) {
            QTest::newRow(name) << line(call(9, QStringLiteral(":1.171"), args));
        };

        for (const char *key : {"type", "sender", "cookie", "interface", "member", "payload"})
            without(key);
        field("type signal", "type", QStringLiteral("signal"));
        field("type return", "type", QStringLiteral("method_return"));
        field("other interface", "interface", QStringLiteral("org.invented.Notifications"));
        field("other member", "member", QStringLiteral("CloseNotification"));
        field("sender a number", "sender", 171);
        field("cookie text", "cookie", QStringLiteral("9"));
        field("payload list", "payload", arguments());
        field("payload text", "payload", QStringLiteral("data"));
        field("data an object", "payload", QJsonObject{{QStringLiteral("data"), QJsonObject()}});

        QJsonArray seven = arguments();
        seven.removeLast();
        args("seven arguments", seven);
        args("no arguments", QJsonArray());
        args("app a number", with(0, 3));
        args("app null", with(0, QJsonValue()));
        args("replaces text", with(1, QStringLiteral("0")));
        args("icon a number", with(2, 1));
        args("summary a list", with(3, QJsonArray()));
        args("body an object", with(4, QJsonObject()));
        args("actions text", with(5, QStringLiteral("default")));
        args("actions of numbers", with(5, QJsonArray{1, 2}));
        args("hints a list", with(6, QJsonArray()));
        args("hints text", with(6, QStringLiteral("x")));
    }

    /** <summary>A call with something missing or of the wrong kind is dropped.</summary> */
    void badCalls()
    {
        QFETCH(QByteArray, text);
        NoticeFeed feed;
        QVERIFY(feed.read(text).kind == NoticeFeed::Kind::Nothing);
        QCOMPARE(feed.waiting(), 0);
        QVERIFY(feed.read(line(reply())).kind == NoticeFeed::Kind::Nothing);
    }

    /** <summary>Supplies lines that are not JSON objects.</summary> */
    void junk_data()
    {
        QTest::addColumn<QByteArray>("text");
        QTest::newRow("empty") << QByteArray();
        QTest::newRow("newline") << QByteArray("\n");
        QTest::newRow("words") << QByteArray("Monitoring bus message stream.");
        QTest::newRow("cut short") << line(reply()).chopped(5);
        QTest::newRow("list") << QByteArray("[1,2,3]");
        QTest::newRow("number") << QByteArray("42");
        QTest::newRow("null") << QByteArray("null");
        QTest::newRow("empty object") << QByteArray("{}");
        QTest::newRow("binary") << QByteArray("\x00\xff\xfe{", 4);
        QTest::newRow("deeply nested") << QByteArray(100000, '[');
        QTest::newRow("two objects") << line(reply()) + line(reply());
    }

    /** <summary>Junk is Nothing and leaves held calls alone.</summary> */
    void junk()
    {
        QFETCH(QByteArray, text);
        NoticeFeed feed;
        feed.read(line(call()));
        QVERIFY(feed.read(text).kind == NoticeFeed::Kind::Nothing);
        QCOMPARE(feed.waiting(), 1);
    }

    /** <summary>A reply to no held call is Nothing.</summary> */
    void replyWithoutCall()
    {
        NoticeFeed feed;
        QVERIFY(feed.read(line(reply())).kind == NoticeFeed::Kind::Nothing);
    }

    /** <summary>A reply for another destination or another cookie does not match or forget.</summary> */
    void replyMustMatchSenderAndCookie()
    {
        NoticeFeed feed;
        feed.read(line(call()));
        QVERIFY(feed.read(line(reply(9, QStringLiteral(":1.172")))).kind == NoticeFeed::Kind::Nothing);
        QVERIFY(feed.read(line(reply(9, QStringLiteral(":1.17")))).kind == NoticeFeed::Kind::Nothing);
        QVERIFY(feed.read(line(reply(8))).kind == NoticeFeed::Kind::Nothing);
        QCOMPARE(feed.waiting(), 1);
        QVERIFY(feed.read(line(reply())).kind == NoticeFeed::Kind::Arrived);
    }

    /** <summary>The same cookie from two senders is two calls, each answered with its own.</summary> */
    void sameCookieTwoSenders()
    {
        NoticeFeed feed;
        feed.read(line(call(9, QStringLiteral(":1.1"), with(3, QStringLiteral("first")))));
        feed.read(line(call(9, QStringLiteral(":1.2"), with(3, QStringLiteral("second")))));
        QCOMPARE(feed.waiting(), 2);
        QCOMPARE(feed.read(line(reply(9, QStringLiteral(":1.2"), 2))).summary, QStringLiteral("second"));
        QCOMPARE(feed.read(line(reply(9, QStringLiteral(":1.1"), 1))).summary, QStringLiteral("first"));
    }

    /** <summary>Senders and cookies whose digits run together stay apart.</summary> */
    void keysDoNotCollide()
    {
        NoticeFeed feed;
        feed.read(line(call(23, QStringLiteral(":1.1"), with(3, QStringLiteral("first")))));
        feed.read(line(call(3, QStringLiteral(":1.12"), with(3, QStringLiteral("second")))));
        QCOMPARE(feed.waiting(), 2);
        QCOMPARE(feed.read(line(reply(23, QStringLiteral(":1.1")))).summary, QStringLiteral("first"));
        QCOMPARE(feed.read(line(reply(3, QStringLiteral(":1.12")))).summary, QStringLiteral("second"));
    }

    /** <summary>A second call with the same sender and cookie takes the first one's place.</summary> */
    void secondCallReplacesFirst()
    {
        NoticeFeed feed;
        feed.read(line(call()));
        feed.read(line(call(9, QStringLiteral(":1.171"), with(3, QStringLiteral("newer")))));
        QCOMPARE(feed.waiting(), 1);
        QCOMPARE(feed.read(line(reply())).summary, QStringLiteral("newer"));
        QCOMPARE(feed.waiting(), 0);
        QVERIFY(feed.read(line(reply())).kind == NoticeFeed::Kind::Nothing);
    }

    /** <summary>A call is answered only once.</summary> */
    void answeredOnce()
    {
        NoticeFeed feed;
        feed.read(line(call()));
        QVERIFY(feed.read(line(reply())).kind == NoticeFeed::Kind::Arrived);
        QCOMPARE(feed.waiting(), 0);
        QVERIFY(feed.read(line(reply())).kind == NoticeFeed::Kind::Nothing);
    }

    /** <summary>An error answering a call forgets it.</summary> */
    void errorForgets()
    {
        NoticeFeed feed;
        feed.read(line(call()));
        QJsonObject error = reply();
        error.insert(QStringLiteral("type"), QStringLiteral("error"));
        QVERIFY(feed.read(line(error)).kind == NoticeFeed::Kind::Nothing);
        QCOMPARE(feed.waiting(), 0);
        QVERIFY(feed.read(line(reply())).kind == NoticeFeed::Kind::Nothing);
    }

    /** <summary>An error for another sender forgets nothing.</summary> */
    void errorForAnotherKeeps()
    {
        NoticeFeed feed;
        feed.read(line(call()));
        QJsonObject error = reply(9, QStringLiteral(":1.999"));
        error.insert(QStringLiteral("type"), QStringLiteral("error"));
        feed.read(line(error));
        QCOMPARE(feed.waiting(), 1);
    }

    /** <summary>Supplies first arguments that are not a whole number above 0.</summary> */
    void badIds_data()
    {
        QTest::addColumn<QByteArray>("number");
        QTest::newRow("zero") << QByteArray("0");
        QTest::newRow("negative") << QByteArray("-1");
        QTest::newRow("fraction") << QByteArray("1.5");
        QTest::newRow("text") << QByteArray("\"42\"");
        QTest::newRow("true") << QByteArray("true");
        QTest::newRow("null") << QByteArray("null");
        QTest::newRow("list") << QByteArray("[42]");
    }

    /** <summary>A reply with a bad number is Nothing and still forgets the call.</summary> */
    void badIds()
    {
        QFETCH(QByteArray, number);
        NoticeFeed feed;
        feed.read(line(call()));
        const QByteArray text = line(reply()).replace("[42]", "[" + number + "]");
        QVERIFY(feed.read(text).kind == NoticeFeed::Kind::Nothing);
        QCOMPARE(feed.waiting(), 0);
    }

    /** <summary>The largest unsigned 32 bit number is a good id.</summary> */
    void largestId()
    {
        NoticeFeed feed;
        feed.read(line(call()));
        const NoticeFeed::Event e =
            feed.read(line(reply(9, QStringLiteral(":1.171"), QJsonValue(qint64(4294967295LL)))));
        QVERIFY(e.kind == NoticeFeed::Kind::Arrived);
        QCOMPARE(e.id, 4294967295u);
    }

    /** <summary>NotificationClosed gives Closed with the id and nothing else.</summary> */
    void closedSignal()
    {
        NoticeFeed feed;
        const NoticeFeed::Event e = feed.read(line(closed(42)) + '\n');
        QVERIFY(e.kind == NoticeFeed::Kind::Closed);
        QCOMPARE(e.id, 42u);
        QCOMPARE(e.replacesId, 0u);
        QVERIFY(e.app.isEmpty() && e.icon.isEmpty() && e.summary.isEmpty() && e.body.isEmpty());
        QVERIFY(e.actions.isEmpty() && e.desktopEntry.isEmpty());
    }

    /** <summary>A closing signal with a bad number, name or type is Nothing.</summary> */
    void badClosedSignals()
    {
        NoticeFeed feed;
        for (const QJsonValue &id : {QJsonValue(0), QJsonValue(-3), QJsonValue(2.5),
                                     QJsonValue(QStringLiteral("42")), QJsonValue()})
            QVERIFY(feed.read(line(closed(id))).kind == NoticeFeed::Kind::Nothing);

        const QList<std::pair<QString, QString>> changes{
            {QStringLiteral("type"), QStringLiteral("method_call")},
            {QStringLiteral("interface"), QStringLiteral("org.invented.Other")},
            {QStringLiteral("member"), QStringLiteral("ActionInvoked")}};
        for (const auto &[key, value] : changes) {
            QJsonObject o = closed(42);
            o.insert(key, value);
            QVERIFY2(feed.read(line(o)).kind == NoticeFeed::Kind::Nothing, qPrintable(key));
        }

        QJsonObject bare = closed(42);
        bare.remove(QStringLiteral("payload"));
        QVERIFY(feed.read(line(bare)).kind == NoticeFeed::Kind::Nothing);
    }

    /** <summary>At most mostWaiting calls are held and the oldest is dropped first.</summary> */
    void oldestDroppedFirst()
    {
        NoticeFeed feed;
        for (int i = 1; i <= NoticeFeed::mostWaiting; ++i)
            feed.read(line(call(i)));
        QCOMPARE(feed.waiting(), NoticeFeed::mostWaiting);
        feed.read(line(call(NoticeFeed::mostWaiting + 1)));
        QCOMPARE(feed.waiting(), NoticeFeed::mostWaiting);
        QVERIFY(feed.read(line(reply(1))).kind == NoticeFeed::Kind::Nothing);
        QVERIFY(feed.read(line(reply(2))).kind == NoticeFeed::Kind::Arrived);
        QVERIFY(feed.read(line(reply(NoticeFeed::mostWaiting + 1))).kind == NoticeFeed::Kind::Arrived);
    }

    /** <summary>A flood of calls leaves only the newest mostWaiting.</summary> */
    void flood()
    {
        NoticeFeed feed;
        for (int i = 1; i <= 500; ++i)
            feed.read(line(call(i)));
        QCOMPARE(feed.waiting(), NoticeFeed::mostWaiting);
        QVERIFY(feed.read(line(reply(450))).kind == NoticeFeed::Kind::Nothing);
        QVERIFY(feed.read(line(reply(451))).kind == NoticeFeed::Kind::Arrived);
    }

    /** <summary>A line of exactly longestLine bytes is read.</summary> */
    void longestLineRead()
    {
        const QByteArray text = callOfLength(NoticeFeed::longestLine);
        QCOMPARE(text.size(), NoticeFeed::longestLine);
        NoticeFeed feed;
        feed.read(text);
        QCOMPARE(feed.waiting(), 1);
    }

    /** <summary>A longer call is dropped unread.</summary> */
    void tooLongCallDropped()
    {
        const QByteArray text = callOfLength(NoticeFeed::longestLine + 1);
        NoticeFeed feed;
        QVERIFY(feed.read(text).kind == NoticeFeed::Kind::Nothing);
        QCOMPARE(feed.waiting(), 0);
    }

    /** <summary>A reply that is too long is not read, so the call stays held.</summary> */
    void tooLongReplyDropped()
    {
        NoticeFeed feed;
        feed.read(line(call()));
        QJsonObject r = reply();
        r.insert(QStringLiteral("padding"), QString(NoticeFeed::longestLine, QLatin1Char('a')));
        QVERIFY(feed.read(line(r)).kind == NoticeFeed::Kind::Nothing);
        QCOMPARE(feed.waiting(), 1);
    }

    /** <summary>reset forgets every held call and the feed goes on working.</summary> */
    void resetForgets()
    {
        NoticeFeed feed;
        feed.read(line(call(1)));
        feed.read(line(call(2)));
        feed.reset();
        QCOMPARE(feed.waiting(), 0);
        QVERIFY(feed.read(line(reply(1))).kind == NoticeFeed::Kind::Nothing);
        feed.read(line(call(3)));
        QCOMPARE(feed.waiting(), 1);
        QVERIFY(feed.read(line(reply(3))).kind == NoticeFeed::Kind::Arrived);
    }

    /** <summary>Supplies hints and whether each is safe.</summary> */
    void entries_data()
    {
        QTest::addColumn<QString>("entry");
        QTest::addColumn<bool>("good");

        /** <summary>Adds one row.</summary> <param name="name">Row name.</param> <param name="entry">The hint.</param> <param name="good">Whether it is safe.</param> */
        const auto row = [](const char *name, const QString &entry, bool good) {
            QTest::newRow(name) << entry << good;
        };
        /** <summary>Makes text from UTF 8.</summary> <param name="s">The bytes.</param> <returns>The text.</returns> */
        const auto u = [](const char *s) { return QString::fromUtf8(s); };

        row("one letter", u("a"), true);
        row("one digit", u("7"), true);
        row("underscore first", u("_x"), true);
        row("dotted", u("org.invented.Teapot"), true);
        row("all kinds", u("A9._-z"), true);
        row("255", QString(255, QLatin1Char('a')), true);
        row("256", QString(256, QLatin1Char('a')), false);
        row("empty", QString(), false);
        row("option", u("-x"), false);
        row("long option", u("--help"), false);
        row("leading dot", u(".hidden"), false);
        row("dot dot", u(".."), false);
        row("slash", u("a/b"), false);
        row("climbing", u("../x"), false);
        row("absolute", u("/opt/x"), false);
        row("backslash", u("a\\b"), false);
        row("space", u("a b"), false);
        row("trailing newline", u("abc\n"), false);
        row("leading space", u(" abc"), false);
        row("colon", u("a:b"), false);
        row("at", u("a@b"), false);
        row("percent", u("a%20"), false);
        row("semicolon", u("a;b"), false);
        row("accent", u("caf\xc3\xa9"), false);
        row("accent first", u("\xc3\xa9t"), false);
        row("fullwidth digit", u("a\xef\xbc\x91"), false);
        row("embedded NUL", QStringLiteral("ab") + QChar(u'\0') + QStringLiteral("c"), false);
    }

    /** <summary>validEntry accepts only safe launcher entry names.</summary> */
    void entries()
    {
        QFETCH(QString, entry);
        QFETCH(bool, good);
        QCOMPARE(NoticeFeed::validEntry(entry), good);
    }
};

QTEST_APPLESS_MAIN(TstSpecNoticeFeed)
#include "tst_spec_noticefeed.moc"
