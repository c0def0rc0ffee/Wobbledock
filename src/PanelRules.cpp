/**
 * <summary>The rules for moving Plasma's panel out of the way and back: see PanelRules.h.</summary>
 */
#include "PanelRules.h"

#include <QStringList>

namespace Wobbledock {
namespace PanelRules {

namespace {

/** <summary>The edges a panel can be on, as Plasma's scripting names them.</summary> */
const QStringList kLocations{QStringLiteral("top"), QStringLiteral("bottom"), QStringLiteral("left"), QStringLiteral("right"),
                             QStringLiteral("floating")};
/** <summary>The edges a panel can be moved to, to be out of the way. The first is the one used when none is chosen.</summary> */
const QStringList kHideEdges{QStringLiteral("top"), QStringLiteral("bottom"), QStringLiteral("left"), QStringLiteral("right")};
/** <summary>The ways a panel can sit with windows, as Plasma's scripting names them.</summary> */
const QStringList kHidings{QStringLiteral("none"), QStringLiteral("autohide"), QStringLiteral("dodgewindows"),
                           QStringLiteral("windowsgobelow"), QStringLiteral("windowsbelow"), QStringLiteral("windowscover")};

/**
 * <summary>Whether a move is safe to put in a script.</summary>
 * <param name="move">The move.</param>
 * <returns>True when its number is not negative and both its words are on the fixed lists.</returns>
 */
bool validMove(const Move &move)
{
    return move.id >= 0 && validLocation(move.location) && validHiding(move.hiding);
}

} // namespace

bool validLocation(const QString &location)
{
    return kLocations.contains(location);
}

bool validHideEdge(const QString &edge)
{
    return kHideEdges.contains(edge);
}

QString cleanHideEdge(const QString &word)
{
    const QString edge = word.trimmed().toLower();
    return validHideEdge(edge) ? edge : kHideEdges.first();
}

bool validHiding(const QString &hiding)
{
    return kHidings.contains(hiding);
}

bool validHeight(int height)
{
    return height >= kThinnest && height <= 500;
}

QString listScript()
{
    return QStringLiteral(
        "panels().forEach(function (p) {"
        " var tasks = p.widgets().some(function (w) {"
        " return w.type === \"org.kde.plasma.taskmanager\" || w.type === \"org.kde.plasma.icontasks\"; });"
        " print(p.id + \"|\" + p.location + \"|\" + p.hiding + \"|\" + p.screen + \"|\" + (tasks ? 1 : 0) + \"|\" + p.height + \"\\n\"); });");
}

QList<Panel> parseList(const QString &output)
{
    QList<Panel> panels;
    const QStringList lines = output.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    for (const QString &line : lines) {
        const QStringList fields = line.trimmed().split(QLatin1Char('|'));
        if (fields.size() != 6) {
            continue;
        }
        bool idOk = false;
        bool screenOk = false;
        Panel panel;
        panel.id = fields.at(0).toInt(&idOk);
        panel.location = fields.at(1);
        panel.hiding = fields.at(2);
        panel.screen = fields.at(3).toInt(&screenOk);
        panel.hasTasks = fields.at(4) == QLatin1String("1");
        bool heightOk = false;
        panel.height = fields.at(5).toInt(&heightOk);
        if (!heightOk || panel.height <= 0) {
            panel.height = -1;
        }
        if (!idOk || panel.id < 0) {
            continue;
        }
        if (!screenOk) {
            panel.screen = -1;
        }
        panels.append(panel);
    }
    return panels;
}

QList<Panel> mainPanels(const QList<Panel> &all)
{
    QList<Panel> chosen;
    for (const Panel &panel : all) {
        if (panel.hasTasks) {
            chosen.append(panel);
        }
    }
    return chosen;
}

QList<Move> outOfTheWay(const QList<Panel> &chosen, const QList<Panel> &all, const QString &edge)
{
    QList<Move> moves;
    const QString target = cleanHideEdge(edge);
    QList<int> taken;
    // The screens whose target edge holds a panel that is not being moved.
    for (const Panel &panel : all) {
        bool moving = false;
        for (const Panel &c : chosen) {
            moving = moving || c.id == panel.id;
        }
        if (!moving && panel.location == target) {
            taken.append(panel.screen);
        }
    }
    for (const Panel &panel : chosen) {
        Move move;
        move.id = panel.id;
        move.hiding = QStringLiteral("autohide");
        move.height = panel.height > kThinnest ? kThinnest : -1;
        if (taken.contains(panel.screen) && validLocation(panel.location)) {
            move.location = panel.location;
        } else {
            move.location = target;
            // A second chosen panel on the same screen does not join it there.
            taken.append(panel.screen);
        }
        moves.append(move);
    }
    return moves;
}

QString encodeSaved(const QList<Panel> &panels)
{
    QStringList entries;
    for (const Panel &panel : panels) {
        if (panel.id < 0 || !validLocation(panel.location) || !validHiding(panel.hiding)) {
            continue;
        }
        entries.append(QStringLiteral("%1,%2,%3,%4").arg(panel.id).arg(panel.location, panel.hiding).arg(validHeight(panel.height) ? panel.height : -1));
    }
    return entries.join(QLatin1Char(';'));
}

QList<Move> decodeSaved(const QString &saved)
{
    QList<Move> moves;
    const QStringList entries = saved.split(QLatin1Char(';'), Qt::SkipEmptyParts);
    for (const QString &entry : entries) {
        const QStringList fields = entry.trimmed().split(QLatin1Char(','));
        if (fields.size() != 3 && fields.size() != 4) {
            continue;
        }
        bool ok = false;
        Move move;
        move.id = fields.at(0).trimmed().toInt(&ok);
        move.location = fields.at(1).trimmed();
        move.hiding = fields.at(2).trimmed();
        if (fields.size() == 4) {
            bool heightOk = false;
            const int height = fields.at(3).trimmed().toInt(&heightOk);
            move.height = heightOk && validHeight(height) ? height : -1;
        }
        if (ok && validMove(move)) {
            moves.append(move);
        }
    }
    return moves;
}

QString applyScript(const QList<Move> &moves)
{
    QString script;
    for (const Move &move : moves) {
        if (!validMove(move)) {
            continue;
        }
        const QString thickness = validHeight(move.height) ? QStringLiteral(" p.height = %1;").arg(move.height) : QString();
        script += QStringLiteral("(function () { var p = panelById(%1); if (p) { p.location = \"%2\";%3 p.hiding = \"%4\"; } })();\n")
                      .arg(move.id)
                      .arg(move.location, thickness, move.hiding);
    }
    return script;
}

} // namespace PanelRules
} // namespace Wobbledock
