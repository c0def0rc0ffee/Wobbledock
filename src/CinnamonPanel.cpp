/**
 * <summary>Moves Cinnamon's main panel out of the way and back: see CinnamonPanel.h.</summary>
 */
#include "CinnamonPanel.h"

#include "CinnamonPanelRules.h"
#include "DesktopRules.h"
#include "DockStore.h"

#include <QProcess>

using namespace Wobbledock;

namespace {

/** <summary>Where Cinnamon keeps its panels.</summary> */
const QString kSchema = QStringLiteral("org.cinnamon");
/** <summary>Which panels there are and where.</summary> */
const QString kEnabled = QStringLiteral("panels-enabled");
/** <summary>How each hides.</summary> */
const QString kAutohide = QStringLiteral("panels-autohide");
/** <summary>What stands on each.</summary> */
const QString kApplets = QStringLiteral("enabled-applets");

/** <summary>How long one run of gsettings is waited for, in milliseconds. A write waits for the disk, which on a busy machine can take over a second.</summary> */
constexpr int kPatience = 3000;

/** <summary>Runs gsettings and waits, kPatience at the most.</summary> <param name="arguments">Its arguments, given to it directly and not through a shell.</param> <returns>What it printed, or nothing when it failed.</returns> */
std::optional<QString> gsettings(const QStringList &arguments)
{
    QProcess process;
    process.start(QStringLiteral("gsettings"), arguments);
    if (!process.waitForFinished(kPatience) || process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
        return std::nullopt;
    }
    return QString::fromUtf8(process.readAllStandardOutput());
}

} // namespace

CinnamonPanel::CinnamonPanel(DockStore *store, bool verbose, QObject *parent)
    : QObject(parent)
    , m_store(store)
    , m_verbose(verbose)
{
}

void CinnamonPanel::start()
{
    if (!DesktopRules::isCinnamon(DesktopRules::desktopNames(qEnvironmentVariable("XDG_CURRENT_DESKTOP")))) {
        return;
    }
    m_active = true;
    connect(m_store, &DockStore::hidePlasmaPanelChanged, this, &CinnamonPanel::sync);
    connect(m_store, &DockStore::plasmaPanelEdgeChanged, this, &CinnamonPanel::sync);
    sync();
}

std::optional<QStringList> CinnamonPanel::read(const QString &key) const
{
    const std::optional<QString> text = gsettings({QStringLiteral("get"), kSchema, key});
    return text ? CinnamonPanelRules::parseList(*text) : std::nullopt;
}

bool CinnamonPanel::write(const QString &key, const QStringList &wanted) const
{
    // Written even when it reads as right already: an earlier write that was
    // given up on may still be on its way, and would land after the reading.
    return gsettings({QStringLiteral("set"), kSchema, key, CinnamonPanelRules::formatList(wanted)}).has_value() && read(key) == wanted;
}

void CinnamonPanel::sync()
{
    // Without a file to keep the record in there would be no safe way back.
    if (!m_store->writable()) {
        return;
    }
    if (!m_store->hidePlasmaPanel()) {
        putBackNow();
        return;
    }
    const std::optional<QStringList> enabled = read(kEnabled);
    const std::optional<QStringList> autohide = read(kAutohide);
    const std::optional<QStringList> applets = read(kApplets);
    if (!enabled || !autohide || !applets) {
        qWarning("wobbledock: Cinnamon's panel settings could not be read, so its panel is left alone");
        return;
    }
    const QList<CinnamonPanelRules::Panel> all = CinnamonPanelRules::panels(*enabled, *autohide);
    QList<CinnamonPanelRules::Panel> chosen;
    if (m_store->cinnamonPanelSaved().isEmpty()) {
        chosen = CinnamonPanelRules::mainPanels(all, *applets);
        // Remembered before anything is moved.
        m_store->setCinnamonPanelSaved(CinnamonPanelRules::encodeSaved(chosen));
    } else {
        // Already moved: the record is kept, and the same panels move again.
        const QList<CinnamonPanelRules::Panel> before = CinnamonPanelRules::decodeSaved(m_store->cinnamonPanelSaved());
        for (const CinnamonPanelRules::Panel &panel : all) {
            for (const CinnamonPanelRules::Panel &was : before) {
                if (was.id == panel.id) {
                    chosen << panel;
                    break;
                }
            }
        }
    }
    if (chosen.isEmpty()) {
        return;
    }
    const QList<CinnamonPanelRules::Panel> wanted = CinnamonPanelRules::outOfTheWay(chosen, all, m_store->plasmaPanelEdge());
    const bool moved = write(kEnabled, CinnamonPanelRules::withEdges(*enabled, wanted));
    const bool hidden = write(kAutohide, CinnamonPanelRules::withHiding(*autohide, wanted));
    if (m_verbose) {
        qInfo("wobbledock: PANEL Cinnamon's panel moved out of the way, panels=%d ok=%d", static_cast<int>(wanted.size()), moved && hidden);
    }
}

void CinnamonPanel::putBackNow()
{
    if (!m_active || m_store->cinnamonPanelSaved().isEmpty()) {
        return;
    }
    const QList<CinnamonPanelRules::Panel> before = CinnamonPanelRules::decodeSaved(m_store->cinnamonPanelSaved());
    const std::optional<QStringList> enabled = read(kEnabled);
    const std::optional<QStringList> autohide = read(kAutohide);
    // The record is kept when anything fails, for the next start to try.
    const bool ok = enabled && autohide && write(kEnabled, CinnamonPanelRules::withEdges(*enabled, before))
        && write(kAutohide, CinnamonPanelRules::withHiding(*autohide, before));
    if (ok) {
        m_store->setCinnamonPanelSaved(QString());
    }
    if (m_verbose) {
        qInfo("wobbledock: PANEL Cinnamon's panel put back ok=%d", ok);
    }
}
