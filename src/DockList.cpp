/**
 * <summary>Implementation of the rules for having several docks.</summary>
 * <remarks>See DockList.h, PLAN.md section 19.9 and, for stacked docks, section 27.</remarks>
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

QList<int> stacks(const QList<StackPlace> &docks)
{
    const qsizetype n = docks.size();
    // Each dock starts as its own stack; two that overlap are joined by
    // giving both the lower of their two first docks, until nothing changes.
    QList<int> first(n);
    for (qsizetype i = 0; i < n; ++i) {
        first[i] = static_cast<int>(i);
    }
    auto overlap = [&docks](qsizetype a, qsizetype b) {
        const StackPlace &p = docks.at(a);
        const StackPlace &q = docks.at(b);
        if (p.screen != q.screen || p.edge != q.edge || p.length <= 0 || q.length <= 0) {
            return false;
        }
        return std::min(p.start + p.length, q.start + q.length) - std::max(p.start, q.start) > 0;
    };
    QList<bool> joined(n, false);
    bool changed = true;
    while (changed) {
        changed = false;
        for (qsizetype i = 0; i < n; ++i) {
            for (qsizetype j = i + 1; j < n; ++j) {
                if (!overlap(i, j)) {
                    continue;
                }
                joined[i] = joined[j] = true;
                const int lower = std::min(first.at(i), first.at(j));
                if (first.at(i) != lower || first.at(j) != lower) {
                    // Everything that was in either stack moves to the lower.
                    const int a = first.at(i);
                    const int b = first.at(j);
                    for (qsizetype k = 0; k < n; ++k) {
                        if (first.at(k) == a || first.at(k) == b) {
                            first[k] = lower;
                        }
                    }
                    changed = true;
                }
            }
        }
    }
    for (qsizetype i = 0; i < n; ++i) {
        if (!joined.at(i)) {
            first[i] = -1;
        }
    }
    return first;
}

QList<QRectF> subtract(const QRectF &area, const QList<QRectF> &holes)
{
    QList<QRectF> pieces;
    if (area.width() > 0 && area.height() > 0) {
        pieces.append(area);
    }
    for (const QRectF &hole : holes) {
        if (hole.width() <= 0 || hole.height() <= 0) {
            continue;
        }
        QList<QRectF> next;
        for (const QRectF &piece : std::as_const(pieces)) {
            const QRectF cut = piece.intersected(hole);
            if (cut.width() <= 0 || cut.height() <= 0) {
                next.append(piece);
                continue;
            }
            // Above and below the hole across the whole piece, then beside it
            // only as tall as the hole, so the parts never overlap.
            const QRectF parts[] = {
                QRectF(piece.left(), piece.top(), piece.width(), cut.top() - piece.top()),
                QRectF(piece.left(), cut.bottom(), piece.width(), piece.bottom() - cut.bottom()),
                QRectF(piece.left(), cut.top(), cut.left() - piece.left(), cut.height()),
                QRectF(cut.right(), cut.top(), piece.right() - cut.right(), cut.height()),
            };
            for (const QRectF &part : parts) {
                if (part.width() > 0 && part.height() > 0) {
                    next.append(part);
                }
            }
        }
        pieces = next;
    }
    return pieces;
}

QRectF edgeFlip(const QRectF &r, bool atTop, double depth)
{
    return atTop ? r : QRectF(r.x(), depth - r.y() - r.height(), r.width(), r.height());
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
