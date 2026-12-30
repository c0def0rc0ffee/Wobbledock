/**
 * <summary>Moves Plasma's main panel out of the way and back: see PlasmaPanel.h.</summary>
 */
#include "PlasmaPanel.h"

#include "DockStore.h"
#include "PanelRules.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>

namespace {

/** <summary>Plasma's shell on the session bus.</summary> */
const QString kService = QStringLiteral("org.kde.plasmashell");
/** <summary>The object that runs desktop scripts.</summary> */
const QString kPath = QStringLiteral("/PlasmaShell");
/** <summary>Its interface.</summary> */
const QString kInterface = QStringLiteral("org.kde.PlasmaShell");

/**
 * <summary>The call that runs a desktop script.</summary>
 * <param name="script">The script.</param>
 * <returns>The message, ready to send.</returns>
 */
QDBusMessage scriptCall(const QString &script)
{
    QDBusMessage call = QDBusMessage::createMethodCall(kService, kPath, kInterface, QStringLiteral("evaluateScript"));
    call << script;
    return call;
}

} // namespace

using namespace Wobbledock;

PlasmaPanel::PlasmaPanel(DockStore *store, bool verbose, QObject *parent)
    : QObject(parent)
    , m_store(store)
    , m_verbose(verbose)
{
}

void PlasmaPanel::start()
{
    m_watcher = new QDBusServiceWatcher(kService, QDBusConnection::sessionBus(), QDBusServiceWatcher::WatchForRegistration, this);
    connect(m_watcher, &QDBusServiceWatcher::serviceRegistered, this, &PlasmaPanel::sync);
    connect(m_store, &DockStore::hidePlasmaPanelChanged, this, &PlasmaPanel::sync);
    // A new edge moves a panel already out of the way across to it.
    connect(m_store, &DockStore::plasmaPanelEdgeChanged, this, &PlasmaPanel::sync);
    sync();
}

void PlasmaPanel::runScript(const QString &script, const std::function<void(bool, const QString &)> &done)
{
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(scriptCall(script)), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [done](QDBusPendingCallWatcher *w) {
        const QDBusPendingReply<QString> reply = *w;
        w->deleteLater();
        done(!reply.isError(), reply.isError() ? QString() : reply.value());
    });
}

void PlasmaPanel::finished()
{
    m_busy = false;
    if (m_again) {
        m_again = false;
        sync();
    }
}

void PlasmaPanel::sync()
{
    if (m_busy) {
        m_again = true;
        return;
    }
    // Without a file to keep the record in, a panel could be moved with no
    // safe way back, so nothing is moved at all.
    if (!m_store->writable()) {
        return;
    }
    const QString saved = m_store->plasmaPanelSaved();
    if (!m_store->hidePlasmaPanel()) {
        if (saved.isEmpty()) {
            return;
        }
        // Switched off, or off at a start after the program was stopped
        // with the panel still moved: put it back.
        m_busy = true;
        runScript(PanelRules::applyScript(PanelRules::decodeSaved(saved)), [this](bool ok, const QString &) {
            if (ok) {
                m_store->setPlasmaPanelSaved(QString());
            }
            if (m_verbose) {
                qInfo("wobbledock: PANEL put back ok=%d", ok);
            }
            finished();
        });
        return;
    }

    m_busy = true;
    runScript(PanelRules::listScript(), [this](bool ok, const QString &output) {
        if (!ok) {
            // Plasma is not there yet; the watcher brings us back when it is.
            if (m_verbose) {
                qInfo("wobbledock: PANEL Plasma not answering, waiting for it");
            }
            finished();
            return;
        }
        const QList<PanelRules::Panel> all = PanelRules::parseList(output);
        QList<PanelRules::Panel> chosen;
        const QString saved = m_store->plasmaPanelSaved();
        if (saved.isEmpty()) {
            // Remembered before anything is moved, and only what was chosen.
            const QString record = PanelRules::encodeSaved(PanelRules::mainPanels(all));
            m_store->setPlasmaPanelSaved(record);
            // Only what was recorded is moved: a panel the record could not
            // hold, for a word it does not know, is left where it is.
            const QList<PanelRules::Move> recorded = PanelRules::decodeSaved(record);
            for (const PanelRules::Panel &panel : PanelRules::mainPanels(all)) {
                for (const PanelRules::Move &move : recorded) {
                    if (move.id == panel.id) {
                        chosen.append(panel);
                    }
                }
            }
        } else {
            // Already moved by an earlier run, or Plasma restarted: the
            // record of what they were is kept as it is, and the same
            // panels are moved again in case anything put them back.
            const QList<PanelRules::Move> before = PanelRules::decodeSaved(saved);
            for (const PanelRules::Panel &panel : all) {
                for (const PanelRules::Move &move : before) {
                    if (move.id == panel.id) {
                        chosen.append(panel);
                    }
                }
            }
        }
        if (chosen.isEmpty()) {
            if (m_verbose) {
                qInfo("wobbledock: PANEL no main panel to move");
            }
            finished();
            return;
        }
        QList<PanelRules::Move> moves;
        const QList<PanelRules::Move> wanted = PanelRules::outOfTheWay(chosen, all, m_store->plasmaPanelEdge());
        for (const PanelRules::Move &move : wanted) {
            // A panel already where it should be is not touched again.
            bool already = false;
            for (const PanelRules::Panel &panel : chosen) {
                already = already
                    || (panel.id == move.id && panel.location == move.location && panel.hiding == move.hiding
                        && (move.height < 0 || panel.height == move.height));
            }
            if (!already) {
                moves.append(move);
            }
        }
        if (moves.isEmpty()) {
            finished();
            return;
        }
        runScript(PanelRules::applyScript(moves), [this](bool moved, const QString &) {
            if (m_verbose) {
                qInfo("wobbledock: PANEL moved out of the way ok=%d", moved);
            }
            finished();
        });
    });
}

void PlasmaPanel::putBackNow()
{
    const QString saved = m_store->plasmaPanelSaved();
    if (saved.isEmpty()) {
        return;
    }
    const QString script = PanelRules::applyScript(PanelRules::decodeSaved(saved));
    const QDBusMessage reply = QDBusConnection::sessionBus().call(scriptCall(script), QDBus::Block, 2000);
    const bool ok = reply.type() == QDBusMessage::ReplyMessage;
    if (ok) {
        m_store->setPlasmaPanelSaved(QString());
    }
    if (m_verbose) {
        qInfo("wobbledock: PANEL put back at quit ok=%d", ok);
    }
}
