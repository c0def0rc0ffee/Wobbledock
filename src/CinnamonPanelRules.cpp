/**
 * <summary>The rules for moving Cinnamon's panel out of the way and back: see CinnamonPanelRules.h.</summary>
 */
#include "CinnamonPanelRules.h"

#include "PanelRules.h"

namespace Wobbledock::CinnamonPanelRules {

namespace {

/** <summary>Whether a word is a way Cinnamon's panels hide.</summary> <param name="hiding">The word.</param> <returns>True for true, false and intel, exactly as written.</returns> */
bool validHiding(const QString &hiding)
{
    return hiding == QLatin1String("true") || hiding == QLatin1String("false") || hiding == QLatin1String("intel");
}

/** <summary>Reads a whole number of 0 or more made of digits alone.</summary> <param name="text">The text.</param> <returns>The number, or -1.</returns> */
int whole(const QString &text)
{
    for (const QChar c : text) {
        if (c < QLatin1Char('0') || c > QLatin1Char('9')) {
            return -1;
        }
    }
    bool ok = false;
    const int value = text.toInt(&ok);
    return ok ? value : -1;
}

/** <summary>Reads an item of panels-enabled.</summary> <param name="item">The item.</param> <returns>The panel without its hiding, or one with id -1 when it is not well formed.</returns> */
Panel readEnabled(const QString &item)
{
    const QStringList fields = item.split(QLatin1Char(':'));
    if (fields.size() != 3 || whole(fields.at(0)) < 0 || whole(fields.at(1)) < 0 || !PanelRules::validHideEdge(fields.at(2))) {
        return {};
    }
    return {whole(fields.at(0)), whole(fields.at(1)), fields.at(2), {}};
}

/** <summary>Whether a character may stand in a list's item.</summary> <param name="c">The character.</param> <returns>True for those that need no escaping and that Cinnamon's lists use.</returns> */
bool plain(QChar c)
{
    const char16_t u = c.unicode();
    return (u >= 'a' && u <= 'z') || (u >= 'A' && u <= 'Z') || (u >= '0' && u <= '9') || QStringLiteral(":.@_- ").contains(c);
}

} // namespace

std::optional<QStringList> parseList(const QString &text)
{
    QString rest = text.trimmed();
    if (rest.startsWith(QLatin1String("@as "))) {
        rest = rest.mid(4).trimmed();
    }
    if (rest.size() < 2 || !rest.startsWith(QLatin1Char('[')) || !rest.endsWith(QLatin1Char(']'))) {
        return std::nullopt;
    }
    rest = rest.mid(1, rest.size() - 2);
    QStringList items;
    qsizetype at = 0;
    const auto skipSpaces = [&]() {
        while (at < rest.size() && rest.at(at) == QLatin1Char(' ')) {
            ++at;
        }
    };
    skipSpaces();
    if (at == rest.size()) {
        return items;
    }
    while (true) {
        skipSpaces();
        if (at >= rest.size() || (rest.at(at) != QLatin1Char('\'') && rest.at(at) != QLatin1Char('"'))) {
            return std::nullopt;
        }
        const QChar quote = rest.at(at++);
        QString item;
        while (at < rest.size() && rest.at(at) != quote) {
            if (!plain(rest.at(at))) {
                return std::nullopt;
            }
            item += rest.at(at++);
        }
        if (at >= rest.size()) {
            return std::nullopt;
        }
        ++at;
        items << item;
        skipSpaces();
        if (at == rest.size()) {
            return items;
        }
        if (rest.at(at++) != QLatin1Char(',')) {
            return std::nullopt;
        }
    }
}

QString formatList(const QStringList &items)
{
    QStringList quoted;
    for (const QString &item : items) {
        quoted << QLatin1Char('\'') + item + QLatin1Char('\'');
    }
    return QLatin1Char('[') + quoted.join(QStringLiteral(", ")) + QLatin1Char(']');
}

QList<Panel> panels(const QStringList &enabled, const QStringList &autohide)
{
    QList<Panel> out;
    for (const QString &item : enabled) {
        Panel panel = readEnabled(item);
        if (panel.id < 0) {
            continue;
        }
        panel.hiding = QStringLiteral("false");
        for (const QString &how : autohide) {
            const QStringList fields = how.split(QLatin1Char(':'));
            if (fields.size() == 2 && whole(fields.at(0)) == panel.id && validHiding(fields.at(1))) {
                panel.hiding = fields.at(1);
                break;
            }
        }
        out << panel;
    }
    return out;
}

QList<Panel> mainPanels(const QList<Panel> &all, const QStringList &applets)
{
    QList<Panel> out;
    for (const Panel &panel : all) {
        const QString mine = QStringLiteral("panel%1").arg(panel.id);
        for (const QString &applet : applets) {
            const QStringList fields = applet.split(QLatin1Char(':'));
            if (fields.size() < 4 || fields.at(0) != mine) {
                continue;
            }
            const QString name = fields.at(3).toLower();
            if (name.contains(QLatin1String("window-list")) || name.contains(QLatin1String("windowlist"))
                || name.contains(QLatin1String("icingtaskmanager"))) {
                out << panel;
                break;
            }
        }
    }
    return out;
}

QList<Panel> outOfTheWay(const QList<Panel> &chosen, const QList<Panel> &all, const QString &edge)
{
    const QString target = PanelRules::cleanHideEdge(edge);
    // The monitors whose target edge is spoken for.
    QList<int> taken;
    for (const Panel &panel : all) {
        bool moving = false;
        for (const Panel &c : chosen) {
            moving = moving || c.id == panel.id;
        }
        // A chosen panel already there keeps the edge from any other.
        if (panel.edge == target && !moving) {
            taken << panel.monitor;
        }
    }
    QList<Panel> out;
    for (Panel panel : chosen) {
        bool blocked = taken.contains(panel.monitor);
        for (const Panel &other : chosen) {
            blocked = blocked || (other.id != panel.id && other.monitor == panel.monitor && other.edge == target);
        }
        if (panel.edge != target && !blocked) {
            panel.edge = target;
            taken << panel.monitor;
        }
        panel.hiding = QStringLiteral("true");
        out << panel;
    }
    return out;
}

QStringList withEdges(const QStringList &enabled, const QList<Panel> &wanted)
{
    QStringList out = enabled;
    for (const Panel &want : wanted) {
        if (want.id < 0 || !PanelRules::validHideEdge(want.edge)) {
            continue;
        }
        for (qsizetype i = 0; i < out.size(); ++i) {
            const Panel now = readEnabled(out.at(i));
            if (now.id != want.id || now.edge == want.edge) {
                continue;
            }
            bool taken = false;
            for (qsizetype j = 0; j < out.size(); ++j) {
                const Panel other = readEnabled(out.at(j));
                taken = taken || (j != i && other.id >= 0 && other.monitor == now.monitor && other.edge == want.edge);
            }
            if (!taken) {
                out[i] = QStringLiteral("%1:%2:%3").arg(now.id).arg(now.monitor).arg(want.edge);
            }
        }
    }
    return out;
}

QStringList withHiding(const QStringList &autohide, const QList<Panel> &wanted)
{
    QStringList out = autohide;
    for (const Panel &want : wanted) {
        if (want.id < 0 || !validHiding(want.hiding)) {
            continue;
        }
        const QString item = QStringLiteral("%1:%2").arg(want.id).arg(want.hiding);
        bool found = false;
        for (QString &have : out) {
            const QStringList fields = have.split(QLatin1Char(':'));
            if (fields.size() == 2 && whole(fields.at(0)) == want.id) {
                have = item;
                found = true;
            }
        }
        if (!found) {
            out << item;
        }
    }
    return out;
}

QString encodeSaved(const QList<Panel> &panels)
{
    QStringList entries;
    for (const Panel &panel : panels) {
        if (panel.id >= 0 && PanelRules::validHideEdge(panel.edge) && validHiding(panel.hiding)) {
            entries << QStringLiteral("%1,%2,%3").arg(panel.id).arg(panel.edge, panel.hiding);
        }
    }
    return entries.join(QLatin1Char(';'));
}

QList<Panel> decodeSaved(const QString &saved)
{
    QList<Panel> out;
    const QStringList entries = saved.split(QLatin1Char(';'), Qt::SkipEmptyParts);
    for (const QString &entry : entries) {
        const QStringList fields = entry.split(QLatin1Char(','));
        if (fields.size() != 3) {
            continue;
        }
        const Panel panel{whole(fields.at(0).trimmed()), -1, fields.at(1).trimmed(), fields.at(2).trimmed()};
        if (panel.id >= 0 && PanelRules::validHideEdge(panel.edge) && validHiding(panel.hiding)) {
            out << panel;
        }
    }
    return out;
}

} // namespace Wobbledock::CinnamonPanelRules
