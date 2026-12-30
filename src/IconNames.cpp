/**
 * <summary>The names other icon themes have for Breeze's icons: see IconNames.h.</summary>
 */
#include "IconNames.h"

#include <QHash>

namespace Wobbledock::IconNames {

namespace {

/** <summary>The stand ins for a Wi-Fi signal icon.</summary> <param name="step">The number in the name, as text.</param> <returns>The list, empty for a number Breeze has no icon for.</returns> */
QStringList wireless(const QString &step)
{
    static const QHash<QString, QString> words{{QStringLiteral("20"), QStringLiteral("weak")},
                                               {QStringLiteral("40"), QStringLiteral("ok")},
                                               {QStringLiteral("60"), QStringLiteral("good")},
                                               {QStringLiteral("80"), QStringLiteral("excellent")},
                                               {QStringLiteral("100"), QStringLiteral("excellent")}};
    const QString word = words.value(step);
    if (word.isEmpty()) {
        return {};
    }
    const QString base = QStringLiteral("network-wireless-signal-") + word;
    return {base + QStringLiteral("-symbolic"), base, QStringLiteral("network-wireless")};
}

/** <summary>The stand ins for a battery icon.</summary> <param name="number">The number in the name, as text.</param> <param name="charging">Whether the name ends in "-charging".</param> <returns>The list, empty for a number that is not 000 to 100 in tens.</returns> */
QStringList battery(const QString &number, bool charging)
{
    if (number.size() != 3) {
        return {};
    }
    for (const QChar c : number) {
        if (c < QLatin1Char('0') || c > QLatin1Char('9')) {
            return {};
        }
    }
    const int level = number.toInt();
    if (level > 100 || level % 10 != 0) {
        return {};
    }
    const QString word = level <= 10 ? QStringLiteral("caution") : level <= 30 ? QStringLiteral("low") : level <= 70 ? QStringLiteral("good") : QStringLiteral("full");
    const QString exact = QStringLiteral("battery-level-") + QString::number(level);
    if (!charging) {
        return {exact + QStringLiteral("-symbolic"), QStringLiteral("battery-") + word};
    }
    return {exact + (level == 100 ? QStringLiteral("-charged-symbolic") : QStringLiteral("-charging-symbolic")),
            QStringLiteral("battery-") + word + QStringLiteral("-charging")};
}

} // namespace

QStringList alternatives(const QString &name)
{
    static const QHash<QString, QStringList> fixed{
        {QStringLiteral("start-here-kde"),
         {QStringLiteral("linuxmint-logo-ring"), QStringLiteral("linuxmint-logo"), QStringLiteral("start-here"), QStringLiteral("start-here-symbolic"),
          QStringLiteral("cinnamon-symbolic")}},
        {QStringLiteral("applications-all"), {QStringLiteral("start-here-symbolic"), QStringLiteral("applications-other")}},
        {QStringLiteral("notifications"),
         {QStringLiteral("xsi-notifications-symbolic"), QStringLiteral("preferences-system-notifications-symbolic"),
          QStringLiteral("preferences-desktop-notification-bell"), QStringLiteral("preferences-desktop-notification")}},
        {QStringLiteral("notifications-disabled"),
         {QStringLiteral("xsi-notifications-disabled-symbolic"), QStringLiteral("notifications-disabled-symbolic")}},
        {QStringLiteral("network-wired-activated"), {QStringLiteral("network-wired")}},
        {QStringLiteral("network-wired-available"), {QStringLiteral("network-wired")}},
        {QStringLiteral("network-unavailable"),
         {QStringLiteral("network-offline"), QStringLiteral("network-wired-disconnected"), QStringLiteral("network-error")}},
        {QStringLiteral("network-limited"), {QStringLiteral("network-error"), QStringLiteral("network-offline")}},
        {QStringLiteral("device-notifier"),
         {QStringLiteral("drive-removable-media-usb"), QStringLiteral("drive-removable-media"), QStringLiteral("media-removable")}},
        {QStringLiteral("network-bluetooth"), {QStringLiteral("bluetooth"), QStringLiteral("bluetooth-symbolic")}},
        {QStringLiteral("network-bluetooth-activated"),
         {QStringLiteral("bluetooth-active"), QStringLiteral("bluetooth"), QStringLiteral("bluetooth-active-symbolic")}},
    };
    if (const auto found = fixed.constFind(name); found != fixed.constEnd()) {
        return *found;
    }
    const QString wifiStart = QStringLiteral("network-wireless-");
    if (name.startsWith(wifiStart)) {
        return wireless(name.mid(wifiStart.size()));
    }
    const QString batteryStart = QStringLiteral("battery-");
    if (name.startsWith(batteryStart)) {
        QString number = name.mid(batteryStart.size());
        const QString chargingEnd = QStringLiteral("-charging");
        const bool charging = number.endsWith(chargingEnd);
        if (charging) {
            number.chop(chargingEnd.size());
        }
        return battery(number, charging);
    }
    return {};
}

} // namespace Wobbledock::IconNames
