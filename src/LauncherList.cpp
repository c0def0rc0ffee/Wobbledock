/**
 * <summary>Implementation of the launcher list rules.</summary>
 * <remarks>See LauncherList.h.</remarks>
 */
#include "LauncherList.h"

#include "DesktopRules.h"

#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>

namespace {

/** <summary>The largest launcher file that is read, in bytes (1 MiB).</summary> */
constexpr qint64 kMaxEntryBytes = 1024 * 1024;

/**
 * <summary>Tests a launcher file name against PLAN.md 16.9, step 1, point 3.</summary>
 * <param name="name">The name, already percent decoded.</param>
 * <returns>True when it ends in ".desktop" (any case) after a non empty stem and holds no slash, question mark, hash or control character (NUL included).</returns>
 */
bool nameIsUsable(const QString &name)
{
    static const QString suffix = QStringLiteral(".desktop");
    if (name.size() <= suffix.size() || !name.endsWith(suffix, Qt::CaseInsensitive)) {
        return false;
    }
    for (const QChar ch : name) {
        // Control characters, NUL among them, have no place in a launcher's
        // name and would spoil the line it is saved on.
        if (ch == QLatin1Char('/') || ch == QLatin1Char('?') || ch == QLatin1Char('#') || ch.unicode() < 0x20
            || ch.unicode() == 0x7f) {
            return false;
        }
    }
    return true;
}

/**
 * <summary>Undoes percent encoding.</summary>
 * <param name="text">Text that may hold percent escapes.</param>
 * <param name="ok">Set to false when the decoded bytes hold a NUL, else true.</param>
 * <returns>The decoded text, read as UTF-8.</returns>
 */
QString percentDecoded(const QString &text, bool &ok)
{
    const QByteArray bytes = QByteArray::fromPercentEncoding(text.toUtf8());
    ok = !bytes.contains('\0');
    return QString::fromUtf8(bytes);
}

/**
 * <summary>Takes the local path out of what follows "file:" in an address.</summary>
 * <param name="rest">The address after the scheme and its colon.</param>
 * <returns>The path, still percent encoded, or an empty string when the form is refused.</returns>
 * <remarks>Three slashes, one slash and the host "localhost" pass; any other host and no slash do not.</remarks>
 */
QString pathFromFileAddress(const QString &rest)
{
    if (rest.startsWith(QLatin1String("///"))) {
        return rest.mid(2);
    }
    if (rest.startsWith(QLatin1String("//"))) {
        static const QString host = QStringLiteral("localhost");
        const QString afterSlashes = rest.mid(2);
        if (afterSlashes.startsWith(host, Qt::CaseInsensitive) && afterSlashes.mid(host.size()).startsWith(QLatin1Char('/'))) {
            return afterSlashes.mid(host.size());
        }
        return {};
    }
    if (rest.startsWith(QLatin1Char('/'))) {
        return rest;
    }
    return {};
}

/**
 * <summary>Cleans each folder path so it can be compared with a cleaned file path.</summary>
 * <param name="folders">Absolute folder paths, possibly with a trailing slash.</param>
 * <returns>The same folders, cleaned, in the same order.</returns>
 */
QStringList cleanedFolders(const QStringList &folders)
{
    QStringList clean;
    clean.reserve(folders.size());
    for (const QString &folder : folders) {
        clean.append(QDir::cleanPath(folder));
    }
    return clean;
}

} // namespace

namespace LauncherList {

QStringList defaults()
{
    QStringList names = Wobbledock::DesktopRules::desktopNames(qEnvironmentVariable("XDG_CURRENT_DESKTOP"));
    // No desktop named at all is taken as Plasma, as before 3.5.0.
    if (names.isEmpty()) {
        names = {QStringLiteral("KDE")};
    }
    QStringList installed;
    if (!Wobbledock::DesktopRules::isKde(names)) {
        const QStringList folders = QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation);
        for (const QString &folder : folders) {
            installed += QDir(folder).entryList({QStringLiteral("*.desktop")}, QDir::Files);
        }
    }
    return Wobbledock::DesktopRules::defaultLaunchers(names, installed);
}

QStringList sanitise(const QStringList &raw)
{
    QStringList clean;
    for (const QString &entry : raw) {
        const QString trimmed = entry.trimmed();
        // A scheme needs at least one character before the colon.
        if (trimmed.indexOf(QLatin1Char(':')) < 1) {
            continue;
        }
        if (!clean.contains(trimmed)) {
            clean.append(trimmed);
        }
    }
    return clean;
}

QList<DropCandidate> dropCandidates(const QStringList &addresses, const QStringList &applicationFolders,
                                    const QString &desktopFolder)
{
    const QStringList folders = cleanedFolders(applicationFolders);
    const QString desktop = desktopFolder.isEmpty() ? QString() : QDir::cleanPath(desktopFolder);

    QList<DropCandidate> candidates;
    for (const QString &address : addresses) {
        const QString text = address.trimmed();
        if (text.isEmpty()) {
            continue;
        }

        QString path;
        if (text.startsWith(QLatin1Char('/'))) {
            // A plain path is taken as written: it was never percent encoded.
            path = text;
        } else {
            const qsizetype colon = text.indexOf(QLatin1Char(':'));
            if (colon < 1) {
                continue;
            }
            const QString scheme = text.left(colon).toLower();
            const QString rest = text.mid(colon + 1);
            bool ok = false;
            if (scheme == QLatin1String("applications")) {
                const QString name = percentDecoded(rest, ok);
                if (ok && nameIsUsable(name)) {
                    candidates.append({name, QString(), false});
                }
                continue;
            }
            if (scheme != QLatin1String("file")) {
                continue;
            }
            const QString encoded = pathFromFileAddress(rest);
            if (encoded.isEmpty()) {
                continue;
            }
            path = percentDecoded(encoded, ok);
            if (!ok) {
                continue;
            }
        }

        // A trailing slash names a folder, and cleaning would hide it.
        if (path.endsWith(QLatin1Char('/'))) {
            continue;
        }
        path = QDir::cleanPath(path);
        const qsizetype slash = path.lastIndexOf(QLatin1Char('/'));
        if (slash < 0) {
            continue;
        }
        const QString name = path.mid(slash + 1);
        if (!nameIsUsable(name)) {
            continue;
        }
        const QString folder = slash == 0 ? QStringLiteral("/") : path.left(slash);
        if (folders.contains(folder)) {
            candidates.append({name, path, false});
        } else if (!desktop.isEmpty() && folder == desktop) {
            candidates.append({name, path, true});
        }
    }
    return candidates;
}

QString resolveDrop(const QList<DropCandidate> &candidates, const QStringList &applicationFolders)
{
    const QStringList folders = cleanedFolders(applicationFolders);

    for (const DropCandidate &candidate : candidates) {
        QString name = candidate.fileName;

        if (candidate.fromDesktop) {
            const QFileInfo dragged(candidate.localPath);
            if (dragged.isSymLink()) {
                // A link stands for the file it points to, and only when that
                // file is itself an installed launcher.
                const QString real = dragged.canonicalFilePath();
                if (real.isEmpty()) {
                    continue;
                }
                const QFileInfo target(real);
                bool installed = false;
                for (const QString &folder : folders) {
                    const QString realFolder = QDir(folder).canonicalPath();
                    if (!realFolder.isEmpty() && realFolder == target.path()) {
                        installed = true;
                        break;
                    }
                }
                if (!installed || !nameIsUsable(target.fileName())) {
                    continue;
                }
                name = target.fileName();
            }
            // A copy keeps its own name; its contents are never read.
        }

        // The first folder holding the name supplies the file to check. A
        // failure there drops the candidate; later folders are not tried.
        for (const QString &folder : folders) {
            const QFileInfo entry(folder + QLatin1Char('/') + name);
            if (!entry.exists()) {
                continue;
            }
            if (!entry.isFile() || entry.size() > kMaxEntryBytes) {
                break;
            }
            QFile file(entry.filePath());
            if (!file.open(QIODevice::ReadOnly)) {
                break;
            }
            if (isApplicationEntry(QString::fromUtf8(file.readAll()))) {
                return QStringLiteral("applications:") + name;
            }
            break;
        }
    }
    return {};
}

bool isApplicationEntry(const QString &text)
{
    bool inEntry = false;
    bool haveType = false;
    bool haveExec = false;
    bool haveHidden = false;
    bool typeOk = false;
    bool execOk = false;
    bool hidden = false;

    const QStringList lines = text.split(QLatin1Char('\n'));
    for (const QString &raw : lines) {
        const QString line = raw.trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('#'))) {
            continue;
        }
        if (line.startsWith(QLatin1Char('[')) && line.endsWith(QLatin1Char(']'))) {
            if (inEntry) {
                // Only the first "[Desktop Entry]" group counts.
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
        const QString value = line.mid(equals + 1).trimmed();
        if (key == QLatin1String("Type") && !haveType) {
            haveType = true;
            typeOk = value == QLatin1String("Application");
        } else if (key == QLatin1String("Exec") && !haveExec) {
            haveExec = true;
            execOk = !value.isEmpty();
        } else if (key == QLatin1String("Hidden") && !haveHidden) {
            haveHidden = true;
            hidden = value == QLatin1String("true");
        }
    }
    return typeOk && execOk && !hidden;
}

} // namespace LauncherList
