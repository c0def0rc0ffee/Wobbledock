/**
 * <summary>Implementation of the window to launcher entry rules: see WindowMatch.h.</summary>
 * <remarks>
 * Exec lines are read by the desktop entry specification's quoting rules,
 * simplified to what matching needs: the program's name. Nothing here is
 * ever run.
 * </remarks>
 */
#include "WindowMatch.h"

#include <QRegularExpression>

namespace Wobbledock {
namespace WindowMatch {

namespace {

/**
 * <summary>Splits an Exec line, or a shell script inside one, into arguments.</summary>
 * <param name="text">The line.</param>
 * <returns>The arguments with double and single quotes taken off and backslash escapes inside double quotes undone. Empty when a quote is left open.</returns>
 * <remarks>Single quotes are not part of the desktop entry rules, but are what an "sh -c" script uses, and the same splitter reads both.</remarks>
 */
QStringList split(const QString &text)
{
    QStringList out;
    QString current;
    bool inWord = false;
    QChar quote;
    for (qsizetype i = 0; i < text.size(); ++i) {
        const QChar c = text.at(i);
        if (!quote.isNull()) {
            if (c == quote) {
                quote = QChar();
            } else if (quote == QLatin1Char('"') && c == QLatin1Char('\\') && i + 1 < text.size()) {
                current += text.at(++i);
            } else {
                current += c;
            }
            continue;
        }
        if (c == QLatin1Char('"') || c == QLatin1Char('\'')) {
            quote = c;
            inWord = true;
        } else if (c.isSpace()) {
            if (inWord) {
                out << current;
                current.clear();
                inWord = false;
            }
        } else {
            current += c;
            inWord = true;
        }
    }
    if (!quote.isNull()) {
        return {};
    }
    if (inWord) {
        out << current;
    }
    return out;
}

/** <summary>The part of a path after its last slash.</summary> <param name="path">A path or a bare name.</param> <returns>The base name.</returns> */
QString baseName(const QString &path)
{
    return path.mid(path.lastIndexOf(QLatin1Char('/')) + 1);
}

/** <summary>A base name without a script or archive extension such as ".py" or ".jar".</summary> <param name="name">A base name.</param> <returns>The name with one trailing extension taken off, or as it was when it has none or is only an extension.</returns> */
QString withoutExtension(const QString &name)
{
    const qsizetype dot = name.lastIndexOf(QLatin1Char('.'));
    return dot > 0 ? name.left(dot) : name;
}

/** <summary>Whether an argument is a field code such as %U or %%.</summary> <param name="arg">One argument.</param> <returns>True for a two character argument starting with "%".</returns> */
bool isFieldCode(const QString &arg)
{
    return arg.size() == 2 && arg.at(0) == QLatin1Char('%');
}

/**
 * <summary>The program a list of arguments starts, once wrappers are taken away.</summary>
 * <param name="args">Arguments, the first being a program.</param>
 * <param name="depth">How many "sh -c" scripts have been opened already, to stop a script that wraps itself for ever.</param>
 * <returns>The base name, as execProgram describes.</returns>
 */
QString programOf(QStringList args, int depth)
{
    args.removeIf(isFieldCode);
    if (args.isEmpty()) {
        return {};
    }
    // env, with its options and NAME=value assignments.
    if (baseName(args.first()) == QLatin1String("env")) {
        args.removeFirst();
        while (!args.isEmpty() && (args.first().startsWith(QLatin1Char('-')) || args.first().contains(QLatin1Char('=')))) {
            args.removeFirst();
        }
        if (args.isEmpty()) {
            return {};
        }
    }
    const QString first = baseName(args.first());
    // sh -c 'script': read the script the same way.
    static const QStringList shells = {QStringLiteral("sh"), QStringLiteral("bash"), QStringLiteral("dash")};
    if (shells.contains(first) && args.size() >= 3 && args.at(1) == QLatin1String("-c")) {
        if (depth >= 3) {
            return {};
        }
        // "exec" in a script only replaces the shell with the program.
        QStringList script = split(args.at(2));
        if (!script.isEmpty() && script.first() == QLatin1String("exec")) {
            script.removeFirst();
        }
        return programOf(script, depth + 1);
    }
    return commandProgram(args);
}

/**
 * <summary>Picks the winner among the entries one rule matched.</summary>
 * <param name="hits">Indexes into entries, in entries' order.</param>
 * <param name="entries">Every entry.</param>
 * <param name="pinnedIds">Pinned entry ids.</param>
 * <returns>The first pinned hit's id, or else the first hit's id.</returns>
 */
QString pick(const QList<qsizetype> &hits, const QList<Entry> &entries, const QStringList &pinnedIds)
{
    for (qsizetype i : hits) {
        if (pinnedIds.contains(entries.at(i).id)) {
            return entries.at(i).id;
        }
    }
    return entries.at(hits.first()).id;
}

/** <summary>An entry id without its ".desktop" ending.</summary> <param name="id">The id.</param> <returns>The stem.</returns> */
QString stem(const QString &id)
{
    const QString suffix = QStringLiteral(".desktop");
    return id.endsWith(suffix) ? id.chopped(suffix.size()) : id;
}

} // namespace

bool pidTrusted(qint64 pid, const QString &clientMachine, const QString &thisMachine)
{
    return pid > 2 && !clientMachine.isEmpty() && clientMachine.compare(thisMachine, Qt::CaseInsensitive) == 0;
}

bool isInterpreter(const QString &name)
{
    static const QStringList names = {
        QStringLiteral("sh"),     QStringLiteral("bash"),    QStringLiteral("dash"),   QStringLiteral("zsh"),
        QStringLiteral("env"),    QStringLiteral("python"),  QStringLiteral("python2"), QStringLiteral("python3"),
        QStringLiteral("perl"),   QStringLiteral("ruby"),    QStringLiteral("node"),   QStringLiteral("nodejs"),
        QStringLiteral("java"),   QStringLiteral("mono"),    QStringLiteral("gjs"),    QStringLiteral("wine"),
        QStringLiteral("flatpak"),
    };
    const QString lower = name.toLower();
    if (names.contains(lower)) {
        return true;
    }
    static const QRegularExpression pythonVersion(QStringLiteral("^python3\\.\\d+$"));
    return pythonVersion.match(lower).hasMatch();
}

QString execProgram(const QString &exec)
{
    return programOf(split(exec), 0);
}

QString commandProgram(const QStringList &commandLine)
{
    if (commandLine.isEmpty()) {
        return {};
    }
    const QString first = baseName(commandLine.first());
    if (!isInterpreter(first)) {
        return first;
    }
    for (qsizetype i = 1; i < commandLine.size(); ++i) {
        if (!commandLine.at(i).startsWith(QLatin1Char('-'))) {
            return withoutExtension(baseName(commandLine.at(i)));
        }
    }
    return {};
}

QString match(const Window &window, const QList<Entry> &entries, const QStringList &pinnedIds)
{
    const auto same = [](const QString &a, const QString &b) {
        return !a.isEmpty() && !b.isEmpty() && a.compare(b, Qt::CaseInsensitive) == 0;
    };
    const auto either = [&](const QString &value) { return same(value, window.wmClass) || same(value, window.instance); };

    QList<qsizetype> hits;
    // 1. StartupWMClass.
    for (qsizetype i = 0; i < entries.size(); ++i) {
        if (either(entries.at(i).startupWMClass)) {
            hits << i;
        }
    }
    if (!hits.isEmpty()) {
        return pick(hits, entries, pinnedIds);
    }
    // 2. The id, whole or its last dotted part.
    for (qsizetype i = 0; i < entries.size(); ++i) {
        const QString s = stem(entries.at(i).id);
        const QString last = s.mid(s.lastIndexOf(QLatin1Char('.')) + 1);
        if (either(s) || either(last)) {
            hits << i;
        }
    }
    if (!hits.isEmpty()) {
        return pick(hits, entries, pinnedIds);
    }
    // 3. The program the entry starts.
    const QString instance = isInterpreter(window.instance) ? QString() : window.instance;
    const QString running = commandProgram(window.commandLine);
    for (qsizetype i = 0; i < entries.size(); ++i) {
        const QString program = execProgram(entries.at(i).exec);
        if (!program.isEmpty() && (same(program, instance) || same(program, running))) {
            hits << i;
        }
    }
    if (!hits.isEmpty()) {
        return pick(hits, entries, pinnedIds);
    }
    return {};
}

} // namespace WindowMatch
} // namespace Wobbledock
