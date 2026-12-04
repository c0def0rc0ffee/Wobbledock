/**
 * <summary>Implementation of the X11 helpers: see X11Atoms.h.</summary>
 * <remarks>
 * Requests are sent and their replies waited for one at a time. The dock asks
 * for a handful of properties when a window comes or changes, so the round
 * trips cost far less than the bookkeeping batching them would.
 * </remarks>
 */
#include "X11Atoms.h"

#include <QAbstractNativeEventFilter>
#include <QCoreApplication>
#include <QGuiApplication>

#include <xcb/xcb.h>

#include <cstdlib>
#include <cstring>

/** <summary>Hands the X server's property notify events to the helper. Installed once, by X11Atoms::get().</summary> */
class X11EventFilter : public QAbstractNativeEventFilter
{
public:
    /** <summary>Creates the filter for one helper.</summary> <param name="atoms">The helper, which outlives the filter.</param> */
    explicit X11EventFilter(X11Atoms *atoms)
        : m_atoms(atoms)
    {
    }

    /**
     * <summary>Looks at each event and passes property changes and moves or resizes on.</summary>
     * <remarks>While WOBBLEDOCK_FRAMELOG is set it also logs focus in and out events, with window ids only, for debugging focus on X11.</remarks>
     * <param name="eventType">"xcb_generic_event_t" for X11 events.</param>
     * <param name="message">The event.</param>
     * <param name="result">Not used.</param>
     * <returns>Always false: Qt still handles every event itself.</returns>
     */
    bool nativeEventFilter(const QByteArray &eventType, void *message, qintptr *result) override
    {
        Q_UNUSED(result)
        if (eventType != "xcb_generic_event_t") {
            return false;
        }
        auto *event = static_cast<xcb_generic_event_t *>(message);
        const uint8_t type = event->response_type & ~0x80;
        if (type == XCB_PROPERTY_NOTIFY) {
            auto *property = reinterpret_cast<xcb_property_notify_event_t *>(event);
            m_atoms->notify(property->window, property->atom);
        } else if ((type == XCB_FOCUS_IN || type == XCB_FOCUS_OUT) && qEnvironmentVariableIsSet("WOBBLEDOCK_FRAMELOG")) {
            auto *focus = reinterpret_cast<xcb_focus_in_event_t *>(event);
            qInfo("XFOCUS %s window=0x%x detail=%d mode=%d", type == XCB_FOCUS_IN ? "in" : "out", focus->event, focus->detail, focus->mode);
        } else if (type == XCB_CONFIGURE_NOTIFY) {
            auto *configure = reinterpret_cast<xcb_configure_notify_event_t *>(event);
            m_atoms->notifyGeometry(configure->window);
        }
        return false;
    }

private:
    X11Atoms *m_atoms;
};

X11Atoms *X11Atoms::get()
{
    static X11Atoms *one = nullptr;
    if (one) {
        return one;
    }
    auto *x11 = qGuiApp ? qGuiApp->nativeInterface<QNativeInterface::QX11Application>() : nullptr;
    if (!x11 || !x11->connection()) {
        return nullptr;
    }
    xcb_connection_t *connection = x11->connection();
    const xcb_screen_t *screen = xcb_setup_roots_iterator(xcb_get_setup(connection)).data;
    one = new X11Atoms(connection, screen->root);
    one->setParent(QCoreApplication::instance());

    // Hear about the root window's properties: the window list, the active
    // window, the work area, show desktop. Added to what Qt selects there.
    one->watch(screen->root);
    xcb_flush(connection);
    // The filter lives as long as the program; there is only ever one.
    QCoreApplication::instance()->installNativeEventFilter(new X11EventFilter(one));
    return one;
}

X11Atoms::X11Atoms(xcb_connection_t *connection, uint32_t root)
    : m_connection(connection)
    , m_root(root)
{
}

QSize X11Atoms::rootSize() const
{
    const xcb_screen_t *screen = xcb_setup_roots_iterator(xcb_get_setup(m_connection)).data;
    return QSize(screen->width_in_pixels, screen->height_in_pixels);
}

uint32_t X11Atoms::atom(const char *name)
{
    const QByteArray key(name);
    const auto found = m_atoms.constFind(key);
    if (found != m_atoms.constEnd()) {
        return *found;
    }
    xcb_intern_atom_reply_t *reply =
        xcb_intern_atom_reply(m_connection, xcb_intern_atom(m_connection, 0, uint16_t(key.size()), key.constData()), nullptr);
    const uint32_t value = reply ? reply->atom : 0;
    std::free(reply);
    if (value) {
        m_atoms.insert(key, value);
        m_names.insert(value, key);
    }
    return value;
}

QByteArray X11Atoms::atomName(uint32_t value)
{
    const auto found = m_names.constFind(value);
    if (found != m_names.constEnd()) {
        return *found;
    }
    xcb_get_atom_name_reply_t *reply = xcb_get_atom_name_reply(m_connection, xcb_get_atom_name(m_connection, value), nullptr);
    QByteArray name;
    if (reply) {
        name = QByteArray(xcb_get_atom_name_name(reply), xcb_get_atom_name_name_length(reply));
        std::free(reply);
        m_names.insert(value, name);
        m_atoms.insert(name, value);
    }
    return name;
}

QList<uint32_t> X11Atoms::cardinals(uint32_t window, const char *property)
{
    QList<uint32_t> out;
    const uint32_t prop = atom(property);
    if (!prop) {
        return out;
    }
    // Long enough for an icon list as well as a window list.
    xcb_get_property_reply_t *reply =
        xcb_get_property_reply(m_connection, xcb_get_property(m_connection, 0, window, prop, XCB_GET_PROPERTY_TYPE_ANY, 0, 1u << 22), nullptr);
    if (reply && reply->format == 32) {
        const int count = xcb_get_property_value_length(reply) / 4;
        const auto *values = static_cast<const uint32_t *>(xcb_get_property_value(reply));
        out.reserve(count);
        for (int i = 0; i < count; ++i) {
            out << values[i];
        }
    }
    std::free(reply);
    return out;
}

QByteArray X11Atoms::bytes(uint32_t window, const char *property)
{
    QByteArray out;
    const uint32_t prop = atom(property);
    if (!prop) {
        return out;
    }
    xcb_get_property_reply_t *reply =
        xcb_get_property_reply(m_connection, xcb_get_property(m_connection, 0, window, prop, XCB_GET_PROPERTY_TYPE_ANY, 0, 4096), nullptr);
    if (reply && reply->format == 8) {
        out = QByteArray(static_cast<const char *>(xcb_get_property_value(reply)), xcb_get_property_value_length(reply));
    }
    std::free(reply);
    return out;
}

void X11Atoms::setCardinals(uint32_t window, const char *property, const char *type, const QList<uint32_t> &values)
{
    xcb_change_property(m_connection, XCB_PROP_MODE_REPLACE, window, atom(property), atom(type), 32, uint32_t(values.size()),
                        values.constData());
}

void X11Atoms::removeProperty(uint32_t window, const char *property)
{
    xcb_delete_property(m_connection, window, atom(property));
}

void X11Atoms::sendToRoot(uint32_t window, const char *type, const QList<uint32_t> &data)
{
    xcb_client_message_event_t event;
    std::memset(&event, 0, sizeof(event));
    event.response_type = XCB_CLIENT_MESSAGE;
    event.format = 32;
    event.window = window;
    event.type = atom(type);
    for (int i = 0; i < 5 && i < data.size(); ++i) {
        event.data.data32[i] = data.at(i);
    }
    xcb_send_event(m_connection, 0, m_root, XCB_EVENT_MASK_SUBSTRUCTURE_NOTIFY | XCB_EVENT_MASK_SUBSTRUCTURE_REDIRECT,
                   reinterpret_cast<const char *>(&event));
    xcb_flush(m_connection);
}

void X11Atoms::flush()
{
    xcb_flush(m_connection);
}

void X11Atoms::watch(uint32_t window)
{
    // An event mask is per connection and per window, and this is Qt's own
    // connection: on one of this program's windows, such as the start menu,
    // replacing the mask would take away the focus and key events Qt asked
    // for (found on 2nd December 2026). So the events wanted are added to
    // whatever this connection already selects on the window.
    xcb_get_window_attributes_reply_t *now =
        xcb_get_window_attributes_reply(m_connection, xcb_get_window_attributes(m_connection, window), nullptr);
    if (!now) {
        return;
    }
    const uint32_t mask = now->your_event_mask | XCB_EVENT_MASK_PROPERTY_CHANGE | XCB_EVENT_MASK_STRUCTURE_NOTIFY;
    std::free(now);
    xcb_change_window_attributes(m_connection, window, XCB_CW_EVENT_MASK, &mask);
}
