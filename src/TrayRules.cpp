/**
 * <summary>The tray's rules that need no desktop: see TrayRules.h.</summary>
 */
#include "TrayRules.h"

#include <QtEndian>

namespace Wobbledock::TrayRules {

ItemAddress addressOf(const QString &entry)
{
    const QString trimmed = entry.trimmed();
    if (trimmed.isEmpty()) {
        return {};
    }
    const qsizetype slash = trimmed.indexOf(QLatin1Char('/'));
    if (slash < 0) {
        return {trimmed, QStringLiteral("/StatusNotifierItem")};
    }
    if (slash == 0) {
        // A path with no bus name cannot be called.
        return {};
    }
    return {trimmed.left(slash), trimmed.mid(slash)};
}

bool shows(const QString &status)
{
    return status.trimmed().compare(QLatin1String("Passive"), Qt::CaseInsensitive) != 0;
}

QByteArray hostOrderPixels(int width, int height, const QByteArray &bytes)
{
    if (width <= 0 || height <= 0) {
        return {};
    }
    const qint64 pixels = qint64(width) * qint64(height);
    // A size that would need more than a quarter of the address space is
    // refused rather than allocated.
    if (pixels > (qint64(1) << 28) || bytes.size() < pixels * 4) {
        return {};
    }
    QByteArray out(static_cast<qsizetype>(pixels * 4), Qt::Uninitialized);
    const auto *in = reinterpret_cast<const uchar *>(bytes.constData());
    auto *to = reinterpret_cast<quint32 *>(out.data());
    for (qint64 i = 0; i < pixels; ++i) {
        to[i] = qFromBigEndian<quint32>(in + i * 4);
    }
    return out;
}

QString cleanLabel(const QString &label)
{
    QString out;
    out.reserve(label.size());
    for (qsizetype i = 0; i < label.size(); ++i) {
        const QChar c = label.at(i);
        if (c == QLatin1Char('_')) {
            // A double underscore is one underscore; a single one is a mark.
            if (i + 1 < label.size() && label.at(i + 1) == QLatin1Char('_')) {
                out += c;
                ++i;
            }
            continue;
        }
        out += c;
    }
    return out;
}

} // namespace Wobbledock::TrayRules
