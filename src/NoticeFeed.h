/**
 * <summary>
 * Reads notifications out of what a session bus monitor prints, for desktops
 * such as Cinnamon whose notification server has no way to be watched.
 * </summary>
 * <remarks>
 * The monitor is `busctl --user monitor --json=short`, which prints one bus
 * message a line; NoticeHub runs it and hands each line here. Text in and
 * notifications out, with no bus in it, so it is tested without a desktop.
 *
 * A notification is only believed once the server has answered it: the
 * Notify call is held back until the reply that carries the server's number
 * for it. So a call the server refused is never shown, and neither is one
 * sent to a program that is not the server. That last part rests on the
 * monitor's match rules, set in NoticeHub: the bus itself passes on only
 * replies and closing signals whose sender owns the server's name, so no
 * sender is checked again here. On Cinnamon that owner is the whole of the
 * cinnamon program, so its replies to other calls come too; they answer no
 * held call and are dropped. Everything else the monitor prints is
 * dropped, and nothing here is ever written to a file or a log.
 *
 * The fields of a line that are used, all others being ignored:
 * "type" ("method_call", "method_return", "error" or "signal"), "sender" and
 * "destination" (bus names, as text), "cookie" (the message's number, unique
 * to its sender), "reply_cookie" (on a return or an error, the cookie of the
 * call it answers), "interface", "member", and "payload", an object whose
 * "data" is the list of arguments. A "a{sv}" argument is an object of
 * {"type": ..., "data": ...} by key.
 * </remarks>
 */
#pragma once

#include <QByteArray>
#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>

namespace Wobbledock {

/** <summary>Turns a bus monitor's lines into notifications that arrived and closed.</summary> */
class NoticeFeed
{
public:
    /** <summary>The most calls held while waiting for the server's answer. The oldest is dropped first.</summary> */
    static constexpr int mostWaiting = 50;
    /** <summary>The longest line read, in bytes. A longer one is dropped unread; pictures sent inside a notification make long lines.</summary> */
    static constexpr int longestLine = 8 * 1024 * 1024;

    /** <summary>The most of a program's name that is kept, in characters.</summary> */
    static constexpr int longestApp = 200;
    /** <summary>The most of a heading that is kept.</summary> */
    static constexpr int longestSummary = 1000;
    /** <summary>The most of a text that is kept.</summary> */
    static constexpr int longestBody = 4000;
    /** <summary>The longest icon kept; a longer one is taken as none, since half a name is no name.</summary> */
    static constexpr int longestIcon = 4096;
    /** <summary>The most texts kept of the actions, being keys and labels in turn, each cut at longestApp.</summary> */
    static constexpr int mostActions = 40;

    /** <summary>What a line turned out to say.</summary> */
    enum class Kind {
        /** <summary>Nothing to act on.</summary> */
        Nothing,
        /** <summary>The server has taken a notification.</summary> */
        Arrived,
        /** <summary>The server has closed one.</summary> */
        Closed
    };

    /** <summary>One line's news.</summary> */
    struct Event {
        /** <summary>What happened. Only id is set for Closed.</summary> */
        Kind kind = Kind::Nothing;
        /** <summary>The server's number for the notification.</summary> */
        uint id = 0;
        /** <summary>The number of the one it replaces, or 0.</summary> */
        uint replacesId = 0;
        /** <summary>The sending program's name.</summary> */
        QString app;
        /** <summary>An icon name, path or file address, as sent. May be empty.</summary> */
        QString icon;
        /** <summary>The heading, as sent.</summary> */
        QString summary;
        /** <summary>The text, as sent, which may hold markup.</summary> */
        QString body;
        /** <summary>The actions, as pairs of key and label.</summary> */
        QStringList actions;
        /** <summary>The "desktop-entry" hint as sent, or empty when it is absent or not text.</summary> */
        QString desktopEntry;
    };

    /**
     * <summary>Reads one line.</summary>
     * <param name="line">The line, with or without its line ending.</param>
     * <returns>
     * Arrived for the "method_return" that answers a held Notify call: its
     * destination is that call's sender, its reply_cookie that call's
     * cookie, and its first argument is the number, a whole number above 0.
     * Closed for the signal NotificationClosed of the interface
     * org.freedesktop.Notifications whose first argument is a whole number
     * above 0. Nothing for all else: a Notify call itself, an "error" that
     * answers one (which forgets it), a line that is not a JSON object, is
     * too long, or has arguments missing or of the wrong kind. A held call
     * is forgotten once answered, whatever the answer. A second call with the
     * sender and cookie of one still held takes its place.
     * </returns>
     * <remarks>
     * A Notify call is a "method_call" to the member Notify of
     * org.freedesktop.Notifications with a sender, a cookie and at least
     * eight arguments: app (text), replaces (number), icon, summary and body
     * (text), actions (a list of text), hints (an object) and timeout. A
     * line that merely lacks something this does not use is still read. Each
     * text is cut to its limit above before it is held, so that a sender
     * cannot fill the dock's memory; a "desktop-entry" over 255 characters is
     * taken as none.
     * </remarks>
     */
    Event read(const QByteArray &line);

    /** <summary>Forgets every held call, for when the monitor starts again.</summary> */
    void reset();

    /** <summary>How many calls are waiting for the server's answer.</summary> <returns>0 to mostWaiting.</returns> */
    int waiting() const { return static_cast<int>(m_order.size()); }

    /**
     * <summary>Whether a "desktop-entry" hint is safe to look up as a launcher entry's file name.</summary>
     * <param name="entry">The hint, without ".desktop".</param>
     * <returns>True for 1 to 255 characters, each a letter or digit of ASCII, ".", "_" or "-", the first being a letter, a digit or "_". So never a path and never something a program could take for an option.</returns>
     */
    static bool validEntry(const QString &entry);

private:
    /** <summary>The held calls, by sender and cookie.</summary> */
    QHash<QString, Event> m_waiting;
    /** <summary>Their keys, oldest first.</summary> */
    QStringList m_order;
};

} // namespace Wobbledock
