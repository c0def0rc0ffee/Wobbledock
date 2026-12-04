/**
 * <summary>The program's own icon in the system tray, with its menu: Settings, Add a dock, Hide or Show the docks, and Quit.</summary>
 * <remarks>
 * Made with KDE's StatusNotifierItem, the way Plasma's own programs put an
 * icon in the tray, where the build has KDE Frameworks; since 3.5.0 a build
 * without them, as on Linux Mint, uses Qt's QSystemTrayIcon, which speaks the
 * same protocol to the same tray (PLAN.md section 25.3). It only asks: each choice is a signal that Root, which
 * owns the windows, carries out. Shown while the store's trayIcon option is
 * on, and taken away, item and all, while it is off. A left click opens the
 * settings, a middle click hides or shows every dock, a right click opens
 * the menu. It is also a way back to a dock that a window covers, for a
 * dock that stays behind windows. Since 3.4.0 the menu also has an entry
 * for a newer version while the updater has found one: it installs it when
 * this copy can, and opens the release page when it cannot.
 * </remarks>
 */
#pragma once

#include <QObject>
#include <QPointer>

class DockStore;
class QAction;
class Updater;

/** <summary>The program's tray icon, for QML as the root's "tray".</summary> */
class ProgramTray : public QObject
{
    Q_OBJECT

    /** <summary>Whether every dock is hidden from the tray icon. Set by Root, which hides them; the menu says Show or Hide by it.</summary> */
    Q_PROPERTY(bool docksHidden READ docksHidden WRITE setDocksHidden NOTIFY docksHiddenChanged)

public:
    /**
     * <summary>Follows a store's trayIcon option, showing the icon at once if it is on.</summary>
     * <param name="store">The store. Must outlive this object.</param>
     * <param name="parent">Usual QObject parent.</param>
     */
    explicit ProgramTray(DockStore *store, QObject *parent = nullptr);

    /** <summary>The docksHidden property's value.</summary> */
    bool docksHidden() const { return m_docksHidden; }
    /**
     * <summary>Records whether every dock is hidden, and words the menu to match.</summary>
     * <param name="hidden">True while they are hidden.</param>
     */
    void setDocksHidden(bool hidden);
    /**
     * <summary>Follows an updater, so the menu offers a newer version while one is out.</summary>
     * <param name="updater">The updater. Must outlive this object.</param>
     */
    void setUpdater(Updater *updater);

Q_SIGNALS:
    /** <summary>The settings were asked for, by a left click or the menu.</summary> */
    void settingsRequested();
    /** <summary>A new dock was asked for from the menu.</summary> */
    void addDockRequested();
    /** <summary>Hiding or showing every dock was asked for, by a middle click or the menu.</summary> */
    void toggleDocksRequested();
    /** <summary>Quitting was asked for from the menu.</summary> */
    void quitRequested();
    /** <summary>docksHidden changed.</summary> */
    void docksHiddenChanged();

private:
    /** <summary>Makes or takes away the item as the store's option says.</summary> */
    void follow();
    /** <summary>Words the hide and show entry by docksHidden.</summary> */
    void wordToggle();
    /** <summary>Shows, words or hides the update entry by what the updater has found.</summary> */
    void wordUpdate();

    /** <summary>The store holding the option.</summary> */
    DockStore *m_store;
    /**
     * <summary>The item while the icon shows; null while it does not.</summary>
     * <remarks>KDE's KStatusNotifierItem where the build has it, otherwise Qt's QSystemTrayIcon, which speaks the same protocol to the same tray (PLAN.md section 25.3).</remarks>
     */
    QPointer<QObject> m_item;
    /** <summary>The menu's hide and show entry, while the item exists.</summary> */
    QPointer<QAction> m_toggle;
    /** <summary>The menu's entry for a newer version, while the item exists. Hidden unless one is out.</summary> */
    QPointer<QAction> m_update;
    /** <summary>The updater, once set.</summary> */
    Updater *m_updater = nullptr;
    /** <summary>Whether every dock is hidden.</summary> */
    bool m_docksHidden = false;
};
