/**
 * <summary>Reads notifications from a bus monitor's lines: see NoticeFeed.h.</summary>
 */
#include "NoticeFeed.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <cmath>
#include <limits>
#include <optional>

namespace Wobbledock {

namespace {

/** <summary>The standard notifications interface.</summary> */
const QString noticeInterface = QStringLiteral("org.freedesktop.Notifications");

/** <summary>A whole number that fits the bus's unsigned 32 bit kind.</summary> <param name="value">The JSON value.</param> <returns>The number, or nothing when it is not a number, not whole or out of range.</returns> */
std::optional<uint> number(const QJsonValue &value)
{
    if (!value.isDouble()) {
        return std::nullopt;
    }
    const double d = value.toDouble();
    if (!(d >= 0) || d > std::numeric_limits<uint>::max() || d != std::floor(d)) {
        return std::nullopt;
    }
    return static_cast<uint>(d);
}

/** <summary>What names a call among those held.</summary> <param name="sender">The caller's bus name.</param> <param name="cookie">Its number for the call.</param> <returns>The key. A bus name never holds a space.</returns> */
QString keyOf(const QString &sender, uint cookie)
{
    return QString::number(cookie) + QLatin1Char(' ') + sender;
}

/** <summary>Reads a Notify call's arguments.</summary> <param name="data">The arguments.</param> <returns>The notification without its number, or nothing when one is missing or of the wrong kind.</returns> */
std::optional<NoticeFeed::Event> readCall(const QJsonArray &data)
{
    if (data.size() < 8) {
        return std::nullopt;
    }
    const std::optional<uint> replaces = number(data.at(1));
    if (!data.at(0).isString() || !replaces || !data.at(2).isString() || !data.at(3).isString() || !data.at(4).isString() || !data.at(5).isArray()
        || !data.at(6).isObject()) {
        return std::nullopt;
    }
    NoticeFeed::Event event;
    event.kind = NoticeFeed::Kind::Arrived;
    event.app = data.at(0).toString().left(NoticeFeed::longestApp);
    event.replacesId = *replaces;
    event.icon = data.at(2).toString();
    if (event.icon.size() > NoticeFeed::longestIcon) {
        event.icon.clear();
    }
    event.summary = data.at(3).toString().left(NoticeFeed::longestSummary);
    event.body = data.at(4).toString().left(NoticeFeed::longestBody);
    const QJsonArray actions = data.at(5).toArray();
    for (const QJsonValue &action : actions) {
        if (!action.isString()) {
            return std::nullopt;
        }
        if (event.actions.size() < NoticeFeed::mostActions) {
            event.actions << action.toString().left(NoticeFeed::longestApp);
        }
    }
    event.desktopEntry = data.at(6).toObject().value(QLatin1String("desktop-entry")).toObject().value(QLatin1String("data")).toString();
    if (event.desktopEntry.size() > 255) {
        event.desktopEntry.clear();
    }
    return event;
}

} // namespace

NoticeFeed::Event NoticeFeed::read(const QByteArray &line)
{
    if (line.size() > longestLine) {
        return {};
    }
    const QJsonDocument document = QJsonDocument::fromJson(line);
    if (!document.isObject()) {
        return {};
    }
    const QJsonObject message = document.object();
    const QString type = message.value(QLatin1String("type")).toString();
    const QJsonArray data = message.value(QLatin1String("payload")).toObject().value(QLatin1String("data")).toArray();

    if (type == QLatin1String("method_return") || type == QLatin1String("error")) {
        const std::optional<uint> answers = number(message.value(QLatin1String("reply_cookie")));
        const QString caller = message.value(QLatin1String("destination")).toString();
        if (!answers || caller.isEmpty()) {
            return {};
        }
        const QString key = keyOf(caller, *answers);
        const auto held = m_waiting.constFind(key);
        if (held == m_waiting.constEnd()) {
            return {};
        }
        Event event = *held;
        m_waiting.erase(held);
        m_order.removeOne(key);
        const std::optional<uint> id = number(data.at(0));
        if (type == QLatin1String("error") || !id || *id == 0) {
            return {};
        }
        event.id = *id;
        return event;
    }

    if (message.value(QLatin1String("interface")).toString() != noticeInterface) {
        return {};
    }
    const QString member = message.value(QLatin1String("member")).toString();
    if (type == QLatin1String("signal") && member == QLatin1String("NotificationClosed")) {
        const std::optional<uint> id = number(data.at(0));
        if (!id || *id == 0) {
            return {};
        }
        Event event;
        event.kind = Kind::Closed;
        event.id = *id;
        return event;
    }
    if (type == QLatin1String("method_call") && member == QLatin1String("Notify")) {
        const QString sender = message.value(QLatin1String("sender")).toString();
        const std::optional<uint> cookie = number(message.value(QLatin1String("cookie")));
        const std::optional<Event> event = readCall(data);
        if (sender.isEmpty() || !cookie || !event) {
            return {};
        }
        const QString key = keyOf(sender, *cookie);
        m_order.removeOne(key);
        m_order.append(key);
        m_waiting.insert(key, *event);
        while (m_order.size() > mostWaiting) {
            m_waiting.remove(m_order.takeFirst());
        }
    }
    return {};
}

void NoticeFeed::reset()
{
    m_waiting.clear();
    m_order.clear();
}

bool NoticeFeed::validEntry(const QString &entry)
{
    if (entry.isEmpty() || entry.size() > 255) {
        return false;
    }
    for (qsizetype i = 0; i < entry.size(); ++i) {
        const char16_t c = entry.at(i).unicode();
        const bool plain = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
        if (!plain && (i == 0 || (c != '.' && c != '-'))) {
            return false;
        }
    }
    return true;
}

} // namespace Wobbledock
