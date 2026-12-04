/**
 * <summary>The program's own tray icon: see ProgramTray.h.</summary>
 */
#include "ProgramTray.h"

#include "DockStore.h"
#include "Updater.h"

#ifdef WOBBLEDOCK_HAVE_KSNI
#include <KStatusNotifierItem>
#else
#include <QSystemTrayIcon>
#endif

#include <QAction>
#include <QMenu>

ProgramTray::ProgramTray(DockStore *store, QObject *parent)
    : QObject(parent)
    , m_store(store)
{
    connect(m_store, &DockStore::trayIconChanged, this, &ProgramTray::follow);
    follow();
}

void ProgramTray::follow()
{
    if (!m_store->trayIcon()) {
        // Destroying the item takes it off the bus, and so out of the tray.
        delete m_item;
        return;
    }
    if (m_item) {
        return;
    }
    auto *menu = new QMenu();
    QAction *settings = menu->addAction(QIcon::fromTheme(QStringLiteral("configure")), tr("Settings…"));
    connect(settings, &QAction::triggered, this, &ProgramTray::settingsRequested);
    QAction *add = menu->addAction(QIcon::fromTheme(QStringLiteral("list-add")), tr("Add a dock"));
    add->setEnabled(m_store->writable());
    connect(add, &QAction::triggered, this, &ProgramTray::addDockRequested);
    m_toggle = menu->addAction(QString());
    connect(m_toggle, &QAction::triggered, this, &ProgramTray::toggleDocksRequested);
    m_update = menu->addAction(QIcon::fromTheme(QStringLiteral("update-none")), QString());
    connect(m_update, &QAction::triggered, this, [this] {
        if (!m_updater) {
            return;
        }
        if (m_updater->canInstall()) {
            m_updater->install();
        } else {
            m_updater->openReleasePage();
        }
    });
    menu->addSeparator();
    QAction *quit = menu->addAction(QIcon::fromTheme(QStringLiteral("application-exit")), tr("Quit Wobbledock"));
    connect(quit, &QAction::triggered, this, &ProgramTray::quitRequested);
#ifdef WOBBLEDOCK_HAVE_KSNI
    auto *item = new KStatusNotifierItem(QStringLiteral("wobbledock"), this);
    item->setCategory(KStatusNotifierItem::ApplicationStatus);
    item->setStatus(KStatusNotifierItem::Active);
    item->setTitle(tr("Wobbledock"));
    item->setIconByName(QStringLiteral("wobbledock"));
    item->setToolTipIconByName(QStringLiteral("wobbledock"));
    item->setToolTipTitle(tr("Wobbledock"));
    // The standard entries would add a Quit that skips putting Plasma's
    // panel back; the menu has its own.
    item->setStandardActionsEnabled(false);
    // The item owns the menu from here.
    item->setContextMenu(menu);

    connect(item, &KStatusNotifierItem::activateRequested, this, &ProgramTray::settingsRequested);
    connect(item, &KStatusNotifierItem::secondaryActivateRequested, this, &ProgramTray::toggleDocksRequested);
#else
    // Qt's own tray icon, for a build without KDE Frameworks. It has no
    // standard entries, and does not own its menu, so the menu goes with it.
    // Qt's tray icon refuses to show with no icon, so a build run before
    // its icon is installed falls back to a generic one.
    QIcon icon = QIcon::fromTheme(QStringLiteral("wobbledock"));
    if (icon.isNull()) {
        icon = QIcon::fromTheme(QStringLiteral("application-x-executable"));
    }
    auto *item = new QSystemTrayIcon(icon, this);
    item->setContextMenu(menu);
    connect(item, &QObject::destroyed, menu, &QObject::deleteLater);
    connect(item, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::Trigger) {
            Q_EMIT settingsRequested();
        } else if (reason == QSystemTrayIcon::MiddleClick) {
            Q_EMIT toggleDocksRequested();
        }
    });
    item->show();
#endif
    m_item = item;
    wordToggle();
    wordUpdate();
}

void ProgramTray::setUpdater(Updater *updater)
{
    m_updater = updater;
    connect(m_updater, &Updater::changed, this, &ProgramTray::wordUpdate);
    wordUpdate();
}

void ProgramTray::wordUpdate()
{
    if (!m_update) {
        return;
    }
    const bool out = m_updater && m_updater->state() == QStringLiteral("available");
    m_update->setVisible(out);
    if (out) {
        m_update->setText(m_updater->canInstall() ? tr("Update to version %1").arg(m_updater->latestVersion())
                                                  : tr("Version %1 is out: release page").arg(m_updater->latestVersion()));
    }
}

void ProgramTray::setDocksHidden(bool hidden)
{
    if (hidden == m_docksHidden) {
        return;
    }
    m_docksHidden = hidden;
    wordToggle();
    Q_EMIT docksHiddenChanged();
}

void ProgramTray::wordToggle()
{
    if (!m_toggle || !m_item) {
        return;
    }
    m_toggle->setText(m_docksHidden ? tr("Show the docks") : tr("Hide the docks"));
    // The tooltip says which, so the state can be heard without opening the menu.
    const QString tip = m_docksHidden ? tr("The docks are hidden. Left click for settings; Show the docks is in the menu, or middle click.")
                                      : tr("Left click for settings. The menu, or a middle click, hides the docks.");
#ifdef WOBBLEDOCK_HAVE_KSNI
    static_cast<KStatusNotifierItem *>(m_item.data())->setToolTipSubTitle(tip);
#else
    static_cast<QSystemTrayIcon *>(m_item.data())->setToolTip(tr("Wobbledock") + QLatin1Char('\n') + tip);
#endif
    m_toggle->setIcon(QIcon::fromTheme(m_docksHidden ? QStringLiteral("view-visible") : QStringLiteral("view-hidden")));
}
