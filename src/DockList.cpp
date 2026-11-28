/**
 * <summary>Implementation of the rules for having several docks.</summary>
 * <remarks>See DockList.h and PLAN.md section 19.9.</remarks>
 */
#include "DockList.h"

#include <algorithm>
#include <limits>

namespace {

/** <summary>The first dock's part, and the start of every other dock's.</summary> */
const QString kBase = QStringLiteral("Dock");

} // namespace

namespace DockList {

int number(const QString &name)
{
    if (name == kBase) {
        return 1;
    }
    if (!name.startsWith(kBase) || name.size() == kBase.size()) {
        return 0;
    }
    const QString digits = name.mid(kBase.size());
    // No leading zero, so that each dock has one name and no other.
    if (digits.at(0) == QLatin1Char('0')) {
        return 0;
    }
    for (const QChar ch : digits) {
        if (ch < QLatin1Char('0') || ch > QLatin1Char('9')) {
            return 0;
        }
    }
    bool ok = false;
    const int value = digits.toInt(&ok);
    return ok && value >= 2 ? value : 0;
}

QString nameFor(int number)
{
    if (number < 1) {
        return {};
    }
    return number == 1 ? kBase : kBase + QString::number(number);
}

QStringList inUse(const QStringList &listed)
{
    QStringList docks;
    for (const QString &item : listed) {
        const QString name = item.trimmed();
        if (number(name) > 0 && !docks.contains(name)) {
            docks.append(name);
        }
    }
    if (docks.isEmpty()) {
        docks.append(kBase);
    }
    return docks;
}

QString toAdd(const QStringList &inUse, const QStringList &partsInFile)
{
    int lowestKept = 0;
    int highest = 0;
    for (const QString &part : partsInFile) {
        const int n = number(part);
        if (n == 0) {
            continue;
        }
        highest = std::max(highest, n);
        if (!inUse.contains(part) && (lowestKept == 0 || n < lowestKept)) {
            lowestKept = n;
        }
    }
    if (lowestKept > 0) {
        return nameFor(lowestKept);
    }
    for (const QString &name : inUse) {
        highest = std::max(highest, number(name));
    }
    if (highest >= std::numeric_limits<int>::max()) {
        return {};
    }
    return nameFor(highest + 1);
}

bool mayRemove(const QStringList &inUse, const QString &name)
{
    return inUse.size() > 1 && inUse.contains(name);
}

QStringList without(const QStringList &inUse, const QString &name)
{
    if (!mayRemove(inUse, name)) {
        return inUse;
    }
    QStringList rest = inUse;
    rest.removeAll(name);
    return rest;
}

QStringList withAdded(const QStringList &inUse, const QString &name)
{
    if (number(name) == 0 || inUse.contains(name)) {
        return inUse;
    }
    QStringList more = inUse;
    more.append(name);
    return more;
}

QList<Reservation> reservations(const QList<Placement> &docks)
{
    const QString reserve = QStringLiteral("reserve");
    QList<Reservation> answers(docks.size());

    for (qsizetype i = 0; i < docks.size(); ++i) {
        // Each group is worked out once, when its first dock is met.
        bool earlier = false;
        for (qsizetype j = 0; j < i && !earlier; ++j) {
            earlier = docks.at(j).screen == docks.at(i).screen && docks.at(j).edge == docks.at(i).edge;
        }
        if (earlier) {
            continue;
        }

        qsizetype carrier = -1;
        int deepest = 0;
        for (qsizetype j = i; j < docks.size(); ++j) {
            const Placement &dock = docks.at(j);
            if (dock.screen != docks.at(i).screen || dock.edge != docks.at(i).edge || dock.mode != reserve) {
                continue;
            }
            if (carrier < 0) {
                carrier = j;
            }
            deepest = std::max(deepest, std::max(dock.depth, 1));
        }
        if (carrier < 0) {
            // Nobody on this edge keeps its own space: plain surfaces, as ever.
            continue;
        }
        for (qsizetype j = i; j < docks.size(); ++j) {
            if (docks.at(j).screen == docks.at(i).screen && docks.at(j).edge == docks.at(i).edge) {
                answers[j].zone = j == carrier ? deepest : -1;
            }
        }
    }
    return answers;
}

QString runningChoice(const QString &raw, const QString &fallback)
{
    const QString folded = raw.trimmed().toLower();
    static const QStringList yes{QStringLiteral("true"), QStringLiteral("yes"), QStringLiteral("on"), QStringLiteral("1")};
    static const QStringList no{QStringLiteral("false"), QStringLiteral("no"), QStringLiteral("off"), QStringLiteral("0")};
    if (yes.contains(folded)) {
        return QStringLiteral("all");
    }
    if (no.contains(folded)) {
        return QStringLiteral("none");
    }
    if (folded == QLatin1String("screen")) {
        return QStringLiteral("screen");
    }
    return fallback;
}

bool needsCopyAside(bool fileExists, bool hasDocksPart, bool copyExists)
{
    return fileExists && !hasDocksPart && !copyExists;
}

} // namespace DockList
