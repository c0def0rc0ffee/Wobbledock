/**
 * <summary>Implementation of the rules for the start button menu's list of applications.</summary>
 * <remarks>See AppList.h and PLAN.md section 17.7.</remarks>
 */
#include "AppList.h"

#include "DesktopRules.h"

#include <algorithm>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QSet>

namespace {

/** <summary>The largest launcher file that is read, in bytes (1 MiB).</summary> */
constexpr qint64 kMaxEntryBytes = 1024 * 1024;

/**
 * <summary>Reads the keys of the first "[Desktop Entry]" group.</summary>
 * <param name="text">The whole text of a launcher file.</param>
 * <returns>Each key with its value, spaces round the equals sign removed. A repeated key keeps its first value.</returns>
 * <remarks>Comment lines and carriage returns are ignored; keys before any group header and in later groups are not read.</remarks>
 */
QHash<QString, QString> firstGroup(const QString &text)
{
    QHash<QString, QString> keys;
    bool inEntry = false;
    const QStringList lines = text.split(QLatin1Char('\n'));
    for (const QString &raw : lines) {
        const QString line = raw.trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('#'))) {
            continue;
        }
        if (line.startsWith(QLatin1Char('[')) && line.endsWith(QLatin1Char(']'))) {
            if (inEntry) {
                break;
            }
            inEntry = line == QLatin1String("[Desktop Entry]");
            continue;
        }
        if (!inEntry) {
            continue;
        }
        const qsizetype equals = line.indexOf(QLatin1Char('='));
        if (equals < 1) {
            continue;
        }
        const QString key = line.left(equals).trimmed();
        if (!keys.contains(key)) {
            keys.insert(key, line.mid(equals + 1).trimmed());
        }
    }
    return keys;
}

/**
 * <summary>Splits a semicolon separated value.</summary>
 * <param name="value">The value as written.</param>
 * <returns>Its items, in their exact case, with empty ones dropped.</returns>
 */
QSet<QString> listItems(const QString &value)
{
    QSet<QString> items;
    const QStringList parts = value.split(QLatin1Char(';'), Qt::SkipEmptyParts);
    for (const QString &part : parts) {
        const QString item = part.trimmed();
        if (!item.isEmpty()) {
            items.insert(item);
        }
    }
    return items;
}

/**
 * <summary>Says whether a set of categories holds any of some names.</summary>
 * <param name="categories">The entry's categories.</param>
 * <param name="names">The names to look for.</param>
 * <returns>True when at least one is there.</returns>
 */
bool hasAny(const QSet<QString> &categories, std::initializer_list<const char *> names)
{
    return std::any_of(names.begin(), names.end(), [&categories](const char *name) {
        return categories.contains(QLatin1String(name));
    });
}

/**
 * <summary>Works out the groups an entry belongs to, per the table in PLAN.md 17.7 step 5.</summary>
 * <param name="categories">The entry's categories.</param>
 * <returns>The group names in the order of groupOrder; "Other" alone when it fits no group.</returns>
 */
QStringList groupsFor(const QSet<QString> &categories)
{
    QStringList groups;
    if (hasAny(categories, {"Development"})) {
        groups.append(QStringLiteral("Development"));
    }
    if (hasAny(categories, {"Education"})) {
        groups.append(QStringLiteral("Education"));
    }
    if (hasAny(categories, {"Game"})) {
        groups.append(QStringLiteral("Games"));
    }
    if (hasAny(categories, {"Graphics"})) {
        groups.append(QStringLiteral("Graphics"));
    }
    if (hasAny(categories, {"Documentation"})) {
        groups.append(QStringLiteral("Help"));
    }
    if (hasAny(categories, {"Network"})) {
        groups.append(QStringLiteral("Internet"));
    }
    if (hasAny(categories, {"AudioVideo"})) {
        groups.append(QStringLiteral("Multimedia"));
    }
    if (hasAny(categories, {"Office"})) {
        groups.append(QStringLiteral("Office"));
    }
    if (hasAny(categories, {"Astronomy", "Biology", "Chemistry", "Geology", "MedicalSoftware", "Physics", "Math", "Science"})
        && !hasAny(categories, {"Education"})) {
        groups.append(QStringLiteral("Science and Maths"));
    }
    if (hasAny(categories, {"Settings", "System"})) {
        groups.append(QStringLiteral("System"));
    }
    if (hasAny(categories, {"Utility", "TextEditor", "Accessibility", "X-KDE-Utilities-Desktop", "X-KDE-Utilities-File",
                            "X-KDE-Utilities-Peripherals", "X-KDE-Utilities-PIM"})) {
        groups.append(QStringLiteral("Utilities"));
    }
    if (groups.isEmpty()) {
        groups.append(QStringLiteral("Other"));
    }
    return groups;
}

/**
 * <summary>Picks the value of a key in the session's language.</summary>
 * <param name="keys">The file's keys.</param>
 * <param name="base">The plain key, such as "Name".</param>
 * <param name="language">The session's language, such as "en_GB", or empty.</param>
 * <returns>
 * The value for the language with its country if that key is there and not
 * empty, else for the language alone if that one is, else the plain key's.
 * Empty when none is there.
 * </returns>
 */
QString localised(const QHash<QString, QString> &keys, const QString &base, const QString &language)
{
    if (!language.isEmpty()) {
        const QString full = keys.value(base + QLatin1Char('[') + language + QLatin1Char(']'));
        if (!full.isEmpty()) {
            return full;
        }
        const qsizetype underscore = language.indexOf(QLatin1Char('_'));
        if (underscore > 0) {
            const QString alone = keys.value(base + QLatin1Char('[') + language.left(underscore) + QLatin1Char(']'));
            if (!alone.isEmpty()) {
                return alone;
            }
        }
    }
    return keys.value(base);
}

/**
 * <summary>Splits a semicolon separated value, keeping its order.</summary>
 * <param name="value">The value as written.</param>
 * <returns>Its items in the order written, each with the spaces round it cut, empty ones dropped, repeats kept.</returns>
 */
QStringList orderedItems(const QString &value)
{
    QStringList items;
    const QStringList parts = value.split(QLatin1Char(';'), Qt::SkipEmptyParts);
    for (const QString &part : parts) {
        const QString item = part.trimmed();
        if (!item.isEmpty()) {
            items.append(item);
        }
    }
    return items;
}

/**
 * <summary>Says whether a word of a name, other than its first, starts with some text.</summary>
 * <param name="name">The name.</param>
 * <param name="needle">The text, not empty.</param>
 * <returns>True when the text is found, without regard to case, straight after a character that is neither a letter nor a digit.</returns>
 */
bool laterWordStartsWith(const QString &name, const QString &needle)
{
    qsizetype from = 1;
    while (true) {
        const qsizetype at = name.indexOf(needle, from, Qt::CaseInsensitive);
        if (at < 0) {
            return false;
        }
        if (!name.at(at - 1).isLetterOrNumber()) {
            return true;
        }
        from = at + 1;
    }
}

/**
 * <summary>Says whether a path is a file that can be run.</summary>
 * <param name="path">A path.</param>
 * <returns>True for a regular file, or a link to one, with run permission.</returns>
 */
bool canBeRun(const QString &path)
{
    const QFileInfo info(path);
    return info.isFile() && info.isExecutable();
}

} // namespace

namespace AppList {

QStringList groupOrder()
{
    return {
        QStringLiteral("Development"), QStringLiteral("Education"),  QStringLiteral("Games"),
        QStringLiteral("Graphics"),    QStringLiteral("Help"),       QStringLiteral("Internet"),
        QStringLiteral("Multimedia"),  QStringLiteral("Office"),     QStringLiteral("Science and Maths"),
        QStringLiteral("System"),      QStringLiteral("Utilities"),  QStringLiteral("Other"),
    };
}

std::optional<Entry> entryFromText(const QString &text, const QString &id, const QString &path, const QString &language,
                                   const InstalledTest &isInstalled, const QStringList &desktopNames, const QString &qtPlatform)
{
    const QHash<QString, QString> keys = firstGroup(text);
    const QString yes = QStringLiteral("true");

    if (keys.value(QStringLiteral("Type")) != QLatin1String("Application")) {
        return std::nullopt;
    }
    if (keys.value(QStringLiteral("NoDisplay")) == yes || keys.value(QStringLiteral("Hidden")) == yes) {
        return std::nullopt;
    }
    if (!Wobbledock::DesktopRules::shownOn(listItems(keys.value(QStringLiteral("OnlyShowIn"))).values(), keys.contains(QStringLiteral("OnlyShowIn")),
                                           listItems(keys.value(QStringLiteral("NotShowIn"))).values(), desktopNames)) {
        return std::nullopt;
    }
    const QString platforms = QStringLiteral("X-KDE-OnlyShowOnQtPlatforms");
    if (keys.contains(platforms) && !listItems(keys.value(platforms)).contains(qtPlatform)) {
        return std::nullopt;
    }
    const QString tryExec = keys.value(QStringLiteral("TryExec"));
    if (!tryExec.isEmpty() && !(isInstalled && isInstalled(tryExec))) {
        return std::nullopt;
    }
    if (keys.value(QStringLiteral("Exec")).isEmpty()) {
        return std::nullopt;
    }
    const QString name = localised(keys, QStringLiteral("Name"), language);
    if (name.isEmpty()) {
        return std::nullopt;
    }

    Entry entry;
    entry.id = id;
    entry.path = path;
    entry.name = name;
    entry.icon = keys.value(QStringLiteral("Icon"));
    entry.groups = groupsFor(listItems(keys.value(QStringLiteral("Categories"))));
    entry.genericName = localised(keys, QStringLiteral("GenericName"), language);
    entry.keywords = orderedItems(localised(keys, QStringLiteral("Keywords"), language));
    return entry;
}

bool programInstalled(const QString &program, const QStringList &searchPath)
{
    if (program.isEmpty()) {
        return false;
    }
    if (program.startsWith(QLatin1Char('/'))) {
        return canBeRun(program);
    }
    if (program.contains(QLatin1Char('/'))) {
        return false;
    }
    for (const QString &folder : searchPath) {
        if (!folder.isEmpty() && canBeRun(QDir::cleanPath(folder) + QLatin1Char('/') + program)) {
            return true;
        }
    }
    return false;
}

QList<Entry> entriesInFolders(const QStringList &folders, const QString &language, const InstalledTest &isInstalled,
                              const QStringList &desktopNames, const QString &qtPlatform)
{
    QList<Entry> entries;
    QSet<QString> decided;

    for (const QString &given : folders) {
        const QDir folder(QDir::cleanPath(given));
        if (given.isEmpty() || !folder.exists()) {
            continue;
        }
        const QFileInfoList files = folder.entryInfoList(QDir::Files | QDir::Hidden, QDir::Name);
        for (const QFileInfo &info : files) {
            const QString id = info.fileName();
            // The suffix alone is not a name.
            if (!id.endsWith(QLatin1String(".desktop")) || id.size() <= 8 || decided.contains(id)) {
                continue;
            }
            // Whatever happens next, this folder has spoken for the name.
            decided.insert(id);
            if (!info.isFile() || info.size() > kMaxEntryBytes) {
                continue;
            }
            QFile file(info.filePath());
            if (!file.open(QIODevice::ReadOnly)) {
                continue;
            }
            const std::optional<Entry> entry =
                entryFromText(QString::fromUtf8(file.readAll()), id, info.filePath(), language, isInstalled, desktopNames, qtPlatform);
            if (entry) {
                entries.append(*entry);
            }
        }
    }

    std::sort(entries.begin(), entries.end(), [](const Entry &a, const Entry &b) {
        const int byName = a.name.compare(b.name, Qt::CaseInsensitive);
        return byName != 0 ? byName < 0 : a.id < b.id;
    });
    return entries;
}

QList<Entry> search(const QList<Entry> &entries, const QString &text)
{
    const QString needle = text.trimmed();
    if (needle.isEmpty()) {
        return {};
    }
    // One list for each of the five ranks, filled in the order given, so the
    // order within a rank needs no sorting.
    QList<Entry> ranked[5];
    for (const Entry &entry : entries) {
        if (entry.name.startsWith(needle, Qt::CaseInsensitive)) {
            ranked[0].append(entry);
        } else if (laterWordStartsWith(entry.name, needle)) {
            ranked[1].append(entry);
        } else if (entry.name.contains(needle, Qt::CaseInsensitive)) {
            ranked[2].append(entry);
        } else if (entry.genericName.contains(needle, Qt::CaseInsensitive)) {
            ranked[3].append(entry);
        } else {
            for (const QString &keyword : entry.keywords) {
                if (keyword.contains(needle, Qt::CaseInsensitive)) {
                    ranked[4].append(entry);
                    break;
                }
            }
        }
    }
    QList<Entry> found;
    for (const QList<Entry> &rank : ranked) {
        found.append(rank);
    }
    return found;
}

QStringList startCommand(const QString &path, const QString &id, const InstalledTest &hasProgram)
{
    // Only an absolute path: it can then never be taken for an option by
    // the tool it is handed to.
    if (!path.startsWith(QLatin1Char('/')) || !hasProgram) {
        return {};
    }
    const QString first = QStringLiteral("kioclient");
    if (hasProgram(first)) {
        return {first, QStringLiteral("exec"), path};
    }
    const QString second = QStringLiteral("kstart");
    const QString suffix = QStringLiteral(".desktop");
    if (id.size() > suffix.size() && id.endsWith(suffix) && hasProgram(second)) {
        // One argument, so that a name starting with a dash cannot be read
        // as an option of its own.
        return {second, QStringLiteral("--application=") + id.chopped(suffix.size())};
    }
    // GLib's tool, on desktops without KDE's (PLAN.md section 25.3). The
    // path is absolute, so it cannot be read as an option.
    const QString third = QStringLiteral("gio");
    if (hasProgram(third)) {
        return {third, QStringLiteral("launch"), path};
    }
    return {};
}

} // namespace AppList
