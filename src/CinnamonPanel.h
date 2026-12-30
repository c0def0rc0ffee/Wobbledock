/**
 * <summary>Moves Cinnamon's main panel out of the docks' way while the program runs, and puts it back, through Cinnamon's own settings.</summary>
 * <remarks>
 * The Cinnamon half of the option PlasmaPanel carries out on Plasma; the
 * rules are CinnamonPanelRules', tested on their own. Does nothing at all on
 * any other desktop. As there, what the panels were is written to the
 * settings file before anything is moved, under a key of its own since the
 * two desktops number their panels differently, and a program stopped
 * without quitting leaves the panel for the next start to deal with. The
 * record is forgotten only once the settings read back as they were, except
 * that a panel whose old edge another has taken since stays where it is.
 *
 * The settings are read and written with the gsettings tool, one short run
 * at a time and each waited for, three seconds at the most, though one takes
 * some hundredths as a rule. That happens only at
 * the start, at the quit and when the option is changed, never while a dock
 * is moving.
 * </remarks>
 */
#pragma once

#include <QObject>
#include <QStringList>

#include <optional>

class DockStore;

/** <summary>Carries out the store's "move the panel out of the way" option on Cinnamon.</summary> */
class CinnamonPanel : public QObject
{
    Q_OBJECT

public:
    /**
     * <summary>Follows a store's option. Does nothing until start() is called.</summary>
     * <param name="store">The store holding the option and the record of what the panels were. Must outlive this object.</param>
     * <param name="verbose">Whether to log what is done, for testing.</param>
     * <param name="parent">Usual QObject parent.</param>
     */
    explicit CinnamonPanel(DockStore *store, bool verbose, QObject *parent = nullptr);

    /** <summary>On Cinnamon, starts following the option and carries it out now.</summary> */
    void start();
    /** <summary>Puts the panels back as they were and forgets the record. For the program quitting. Does nothing when nothing was moved or start() found another desktop.</summary> */
    void putBackNow();

private:
    /** <summary>Moves the panels out of the way, or puts them back, as the option now says.</summary> */
    void sync();
    /**
     * <summary>Reads one of Cinnamon's lists.</summary>
     * <param name="key">Its key in org.cinnamon.</param>
     * <returns>The items, or nothing when it could not be read in full.</returns>
     */
    std::optional<QStringList> read(const QString &key) const;
    /**
     * <summary>Writes one of Cinnamon's lists and reads it back.</summary>
     * <param name="key">Its key in org.cinnamon.</param>
     * <param name="wanted">The list wanted.</param>
     * <returns>True only when it reads back as wanted.</returns>
     */
    bool write(const QString &key, const QStringList &wanted) const;

    /** <summary>The store holding the option and the record.</summary> */
    DockStore *m_store;
    /** <summary>Whether to log what is done.</summary> */
    bool m_verbose;
    /** <summary>Whether this is Cinnamon and start() was called.</summary> */
    bool m_active = false;
};
