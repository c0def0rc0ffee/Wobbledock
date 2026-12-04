/**
 * <summary>Implementation of the rules for chosen pictures.</summary>
 * <remarks>See ItemImages.h for the rules themselves.</remarks>
 */
#include "ItemImages.h"

#include <QDir>
#include <QUrl>

#include <algorithm>

namespace {

/** <summary>The two characters an entry is split at: the end of the key and the start of an absolute path.</summary> */
const QLatin1String divider("=/");

/**
 * <summary>Whether a text holds a control character, such as a new line or a tab.</summary>
 * <param name="text">The text to look through.</param>
 * <returns>True when at least one character is a control character.</returns>
 */
bool hasControl(const QString &text)
{
    return std::any_of(text.cbegin(), text.cend(), [](QChar c) { return c.category() == QChar::Other_Control; });
}

/**
 * <summary>Splits one entry into its key and its path, both cleaned.</summary>
 * <param name="entry">An entry as read.</param>
 * <param name="key">Set to the clean key, or left empty.</param>
 * <param name="path">Set to the clean path, or left empty.</param>
 * <returns>True when both are clean and not empty.</returns>
 */
bool split(const QString &entry, QString &key, QString &path)
{
    const qsizetype at = entry.indexOf(divider);
    if (at < 0) {
        return false;
    }
    key = ItemImages::cleanKey(entry.left(at));
    // The slash belongs to the path.
    path = ItemImages::cleanPath(entry.mid(at + 1));
    return !key.isEmpty() && !path.isEmpty();
}

} // namespace

namespace ItemImages {

QString startButtonKey()
{
    return QStringLiteral("wobbledock:start");
}

QString cleanPath(const QString &raw)
{
    QString path = raw.trimmed();
    if (path.startsWith(QLatin1String("file:"), Qt::CaseInsensitive)) {
        const QUrl address(path);
        // An address that names a machine is refused outright, this machine's
        // own name included: Qt would hand back the machine's name as the
        // first step of the path, which the cleaning below would then keep.
        if (!address.host().isEmpty()) {
            return {};
        }
        path = address.toLocalFile();
    }
    if (!path.startsWith(QLatin1Char('/')) || hasControl(path)) {
        return {};
    }
    path = QDir::cleanPath(path);
    if (path.size() > maximumPathLength) {
        return {};
    }
    return path;
}

QString cleanKey(const QString &raw)
{
    const QString key = raw.trimmed();
    if (key.isEmpty() || key.size() > maximumKeyLength || hasControl(key) || key.contains(divider)) {
        return {};
    }
    return key;
}

QStringList sanitise(const QStringList &entries)
{
    QStringList clean;
    QStringList seen;
    for (const QString &entry : entries) {
        if (clean.size() >= maximumEntries) {
            break;
        }
        QString key;
        QString path;
        if (!split(entry, key, path) || seen.contains(key)) {
            continue;
        }
        seen.append(key);
        clean.append(key + QLatin1Char('=') + path);
    }
    return clean;
}

QString pathFor(const QStringList &entries, const QString &key)
{
    const QString wanted = cleanKey(key);
    if (wanted.isEmpty()) {
        return {};
    }
    for (const QString &entry : entries) {
        QString entryKey;
        QString path;
        if (split(entry, entryKey, path) && entryKey == wanted) {
            return path;
        }
    }
    return {};
}

QStringList with(const QStringList &entries, const QString &key, const QString &path)
{
    QStringList clean = sanitise(entries);
    const QString wanted = cleanKey(key);
    if (wanted.isEmpty()) {
        return clean;
    }
    const QString picture = cleanPath(path);
    const QString prefix = wanted + QLatin1Char('=');
    // A clean entry is its key, "=", and a path that starts with a slash, so
    // the key's own entry is the one that starts with the key and "=/".
    const auto found = std::find_if(clean.begin(), clean.end(), [&](const QString &entry) {
        return entry.startsWith(prefix) && entry.size() > prefix.size() && entry.at(prefix.size()) == QLatin1Char('/')
            && entry.indexOf(divider) == wanted.size();
    });
    if (picture.isEmpty()) {
        if (found != clean.end()) {
            clean.erase(found);
        }
    } else if (found != clean.end()) {
        *found = prefix + picture;
    } else if (clean.size() < maximumEntries) {
        clean.append(prefix + picture);
    }
    return clean;
}

} // namespace ItemImages
