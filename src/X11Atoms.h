/**
 * <summary>
 * The small amount of X11 talking the dock does itself: atoms, reading and
 * writing window properties, sending the window manager requests, and
 * hearing when the root window's or a watched window's properties change or
 * a watched window moves or is resized.
 * </summary>
 * <remarks>
 * PLAN.md section 25.3. Only built where xcb was found, and only used when
 * Qt's platform is "xcb". It borrows Qt's own connection to the X server,
 * never opens one of its own, and never polls: changes arrive as property
 * notify events through a native event filter, which this file installs
 * once and shares. Everything here is in the X server's own units, physical
 * pixels from the top left of the whole screen area; callers convert.
 * </remarks>
 */
#pragma once

#include <QByteArray>
#include <QHash>
#include <QList>
#include <QObject>
#include <QRect>
#include <QString>
#include <QStringList>

#include <cstdint>

struct xcb_connection_t;

/** <summary>The X11 helpers. One per program, made on first use.</summary> */
class X11Atoms : public QObject
{
    Q_OBJECT

public:
    /**
     * <summary>The program's helper, made and its event filter installed on first use.</summary>
     * <returns>The helper, or null when Qt is not running on X11.</returns>
     */
    static X11Atoms *get();

    /** <summary>Qt's connection to the X server.</summary> <returns>Never null on a helper that exists.</returns> */
    xcb_connection_t *connection() const { return m_connection; }
    /** <summary>The root window of the default screen.</summary> <returns>Its id.</returns> */
    uint32_t root() const { return m_root; }
    /** <summary>The whole screen area's size in physical pixels, every monitor together.</summary> <returns>The root window's size.</returns> */
    QSize rootSize() const;

    /**
     * <summary>An atom by name, asked for once and remembered.</summary>
     * <param name="name">Such as "_NET_ACTIVE_WINDOW".</param>
     * <returns>The atom, or 0 when the server would not give one.</returns>
     */
    uint32_t atom(const char *name);
    /** <summary>An atom's name, for reading lists of atoms.</summary> <param name="atom">The atom.</param> <returns>Its name, or empty when unknown.</returns> */
    QByteArray atomName(uint32_t atom);

    /**
     * <summary>Reads a property made of 32 bit values: CARDINAL, WINDOW or ATOM lists.</summary>
     * <param name="window">The window.</param>
     * <param name="property">The property's name.</param>
     * <returns>The values, empty when the property is absent or of another format. At most four million values are read, enough for any icon list; anything longer is cut short without warning.</returns>
     */
    QList<uint32_t> cardinals(uint32_t window, const char *property);
    /**
     * <summary>Reads a text property: UTF8_STRING or STRING.</summary>
     * <param name="window">The window.</param>
     * <param name="property">The property's name.</param>
     * <returns>The raw bytes, with any trailing nul left on, so a list such as WM_CLASS can be split by the caller. At most 16 KiB is read; anything longer is cut short without warning.</returns>
     */
    QByteArray bytes(uint32_t window, const char *property);

    /**
     * <summary>Replaces a 32 bit property on a window.</summary>
     * <param name="window">The window, which must exist.</param>
     * <param name="property">The property's name.</param>
     * <param name="type">The type's name: "CARDINAL" or "ATOM".</param>
     * <param name="values">The values.</param>
     * <remarks>Only queued: call flush() when nothing else will.</remarks>
     */
    void setCardinals(uint32_t window, const char *property, const char *type, const QList<uint32_t> &values);
    /** <summary>Removes a property from a window.</summary> <param name="window">The window.</param> <param name="property">The property's name.</param> <remarks>Only queued, like setCardinals.</remarks> */
    void removeProperty(uint32_t window, const char *property);

    /**
     * <summary>Sends the window manager a request about a window, as the EWMH describes.</summary>
     * <param name="window">The window the request is about.</param>
     * <param name="type">The message type, such as "_NET_ACTIVE_WINDOW".</param>
     * <param name="data">Up to five values; missing ones are 0.</param>
     * <remarks>Sent at once: this one flushes.</remarks>
     */
    void sendToRoot(uint32_t window, const char *type, const QList<uint32_t> &data);

    /** <summary>Sends everything queued to the server at once.</summary> */
    void flush();

    /**
     * <summary>Asks to hear about property changes, moves and resizes of a window other than the root.</summary>
     * <param name="window">A client window, as listed by _NET_CLIENT_LIST.</param>
     * <remarks>Adds to what this connection, Qt's, already selects on the window, never replaces it, so this program's own windows keep their focus and key events. Repeating it is harmless. A window that has gone is skipped.</remarks>
     */
    void watch(uint32_t window);

Q_SIGNALS:
    /**
     * <summary>A property changed on the root window or on a watched window.</summary>
     * <param name="window">The window.</param>
     * <param name="atom">The property.</param>
     */
    void propertyChanged(uint32_t window, uint32_t atom);
    /** <summary>A watched window was moved or resized.</summary> <param name="window">The window.</param> */
    void geometryChanged(uint32_t window);

private:
    /** <summary>Made by get() only.</summary> <param name="connection">Qt's connection.</param> <param name="root">The root window.</param> */
    X11Atoms(xcb_connection_t *connection, uint32_t root);
    /** <summary>Called by the event filter for each property notify event.</summary> <param name="window">The window.</param> <param name="atom">The property.</param> */
    void notify(uint32_t window, uint32_t atom) { Q_EMIT propertyChanged(window, atom); }
    /** <summary>Called by the event filter for each configure notify event.</summary> <param name="window">The window.</param> */
    void notifyGeometry(uint32_t window) { Q_EMIT geometryChanged(window); }

    friend class X11EventFilter;

    xcb_connection_t *m_connection;
    uint32_t m_root;
    QHash<QByteArray, uint32_t> m_atoms;
    QHash<uint32_t, QByteArray> m_names;
};
