/**
 * <summary>Implementation of the dock's placement on Wayland and on X11: see DockSurface.h.</summary>
 * <remarks>
 * The Wayland half only passes values to LayerShellQt, as the QML did before
 * 3.5.0. The X11 half follows what the layer shell protocol promises a
 * surface, so the QML that sets the values does not need to know which
 * session it is in. Strut and work area values are the X server's physical
 * pixels from the top left of the whole screen area; everything Qt is told
 * is in its own logical units, and the two are converted by each screen's
 * own ratio of native to logical size.
 * </remarks>
 */
#include "DockSurface.h"

#include "Platform.h"

#include <QGuiApplication>
#include <QPlatformSurfaceEvent>
#include <QScreen>

#ifdef WOBBLEDOCK_HAVE_LAYERSHELL
#include <LayerShellQt/Window>
#endif

#ifdef WOBBLEDOCK_HAVE_X11
#include "X11Atoms.h"
#include <QtGui/qpa/qplatformscreen.h>
#include <QtGui/qpa/qplatformwindow_p.h>
#include <cmath>
#endif

DockSurface::DockSurface(QObject *parent)
    : QObject(parent)
{
#ifdef WOBBLEDOCK_HAVE_X11
    if (Platform::instance()->x11()) {
        if (X11Atoms *x = X11Atoms::get()) {
            // The work area and the desktop number decide where a dock that
            // keeps clear of other panels may go.
            connect(x, &X11Atoms::propertyChanged, this, [this, x](uint32_t window, uint32_t atom) {
                if (window != x->root()) {
                    return;
                }
                const QByteArray name = x->atomName(atom);
                if (name == "_NET_WORKAREA" || name.startsWith("_GTK_WORKAREAS") || name == "_NET_CURRENT_DESKTOP") {
                    apply();
                }
            });
        }
    }
#endif
}

void DockSurface::setWindow(QQuickWindow *window)
{
    if (m_window == window) {
        return;
    }
    if (m_window) {
        disconnect(m_window, nullptr, this, nullptr);
    }
    m_window = window;
    if (m_window && Platform::instance()->x11()) {
        m_window->installEventFilter(this);
        // The window's depth comes from QML, its screen from ScreenFollower,
        // and the window manager reads some values only at map time: each
        // means placing again.
        connect(m_window, &QWindow::widthChanged, this, &DockSurface::apply);
        connect(m_window, &QWindow::heightChanged, this, &DockSurface::apply);
        connect(m_window, &QWindow::screenChanged, this, [this] {
            apply();
            Q_EMIT screenChanged();
        });
        connect(m_window, &QWindow::visibleChanged, this, [this](bool visible) {
            if (visible) {
                apply();
            }
        });
    }
    Q_EMIT windowChanged();
    apply();
}

void DockSurface::setAnchors(int anchors)
{
    if (m_anchors != anchors) {
        m_anchors = anchors;
        Q_EMIT changed();
        apply();
    }
}

void DockSurface::setMarginLeft(int value)
{
    if (m_marginLeft != value) {
        m_marginLeft = value;
        Q_EMIT changed();
        apply();
    }
}

void DockSurface::setMarginTop(int value)
{
    if (m_marginTop != value) {
        m_marginTop = value;
        Q_EMIT changed();
        apply();
    }
}

void DockSurface::setMarginRight(int value)
{
    if (m_marginRight != value) {
        m_marginRight = value;
        Q_EMIT changed();
        apply();
    }
}

void DockSurface::setMarginBottom(int value)
{
    if (m_marginBottom != value) {
        m_marginBottom = value;
        Q_EMIT changed();
        apply();
    }
}

void DockSurface::setLayer(Layer layer)
{
    if (m_layer != layer) {
        m_layer = layer;
        Q_EMIT changed();
        apply();
    }
}

void DockSurface::setExclusiveZone(int zone)
{
    if (m_zone != zone) {
        m_zone = zone;
        Q_EMIT changed();
        apply();
    }
}

void DockSurface::setKeyboard(bool keyboard)
{
    if (m_keyboard != keyboard) {
        m_keyboard = keyboard;
        Q_EMIT changed();
        apply();
    }
}

void DockSurface::setScope(const QString &scope)
{
    if (m_scope != scope) {
        m_scope = scope;
        Q_EMIT changed();
        apply();
    }
}

void DockSurface::setRole(Role role)
{
    if (m_role != role) {
        m_role = role;
        Q_EMIT changed();
        apply();
    }
}

QScreen *DockSurface::screen() const
{
#ifdef WOBBLEDOCK_HAVE_LAYERSHELL
    if (m_window && Platform::instance()->wayland()) {
        if (LayerShellQt::Window *layer = LayerShellQt::Window::get(m_window)) {
            return layer->screen();
        }
    }
#endif
    return m_window ? m_window->screen() : nullptr;
}

void DockSurface::setScreen(QScreen *screen)
{
    if (m_screen == screen) {
        return;
    }
    m_screen = screen;
    apply();
    Q_EMIT screenChanged();
}

bool DockSurface::eventFilter(QObject *watched, QEvent *event)
{
    const bool created = event->type() == QEvent::PlatformSurface
                         && static_cast<QPlatformSurfaceEvent *>(event)->surfaceEventType() == QPlatformSurfaceEvent::SurfaceCreated;
    const bool exposedAnew = event->type() == QEvent::Expose && m_window && m_window->handle() && m_window->winId() != m_lastNative;
    if (watched == m_window && (created || exposedAnew)) {
        // A new native window has none of the type, strut or workspace set
        // on the old one. Set them once Qt has finished making it.
        QMetaObject::invokeMethod(this, &DockSurface::apply, Qt::QueuedConnection);
    }
    return QObject::eventFilter(watched, event);
}

void DockSurface::componentComplete()
{
    m_complete = true;
    apply();
}

void DockSurface::apply()
{
    if (!m_complete || !m_window || m_applying) {
        return;
    }
#ifdef WOBBLEDOCK_HAVE_LAYERSHELL
    if (Platform::instance()->wayland()) {
        // The same calls the layer shell's QML attached properties make.
        LayerShellQt::Window *layer = LayerShellQt::Window::get(m_window);
        if (!layer) {
            return;
        }
        layer->setAnchors(LayerShellQt::Window::Anchors(m_anchors));
        layer->setMargins(QMargins(m_marginLeft, m_marginTop, m_marginRight, m_marginBottom));
        layer->setLayer(m_layer == LayerBottom ? LayerShellQt::Window::LayerBottom : LayerShellQt::Window::LayerTop);
        layer->setExclusiveZone(m_zone);
        layer->setKeyboardInteractivity(m_keyboard ? LayerShellQt::Window::KeyboardInteractivityOnDemand
                                                   : LayerShellQt::Window::KeyboardInteractivityNone);
        if (!m_scope.isEmpty()) {
            layer->setScope(m_scope);
        }
        if (m_screen) {
            layer->setScreen(m_screen);
        }
        return;
    }
#endif
#ifdef WOBBLEDOCK_HAVE_X11
    if (Platform::instance()->x11()) {
        applyX11();
    }
#endif
}

#ifdef WOBBLEDOCK_HAVE_X11

namespace {

/** <summary>How many native pixels one logical unit is on a screen.</summary> <param name="screen">The screen.</param> <returns>The ratio, 1 when it cannot be told.</returns> */
double nativeRatio(QScreen *screen)
{
    const QRect logical = screen->geometry();
    const QRect native = screen->handle() ? screen->handle()->geometry() : logical;
    return logical.width() > 0 ? double(native.width()) / logical.width() : 1.0;
}

/** <summary>A screen's rectangle in the X server's pixels.</summary> <param name="screen">The screen.</param> <returns>Its native geometry.</returns> */
QRect nativeRect(QScreen *screen)
{
    return screen->handle() ? screen->handle()->geometry() : screen->geometry();
}

} // namespace

QRect DockSurface::area(QScreen *screen) const
{
    const QRect logical = screen->geometry();
    if (m_zone != 0) {
        return logical;
    }
    X11Atoms *x = X11Atoms::get();
    if (!x) {
        return logical;
    }
    const QRect native = nativeRect(screen);
    QRect work;
    // Per monitor work areas, which Muffin and Mutter publish for each
    // desktop; the one for this screen is the one that overlaps it most.
    const QList<uint32_t> current = x->cardinals(x->root(), "_NET_CURRENT_DESKTOP");
    const QByteArray perMonitor = "_GTK_WORKAREAS_D" + QByteArray::number(current.isEmpty() ? 0 : current.first());
    const QList<uint32_t> rects = x->cardinals(x->root(), perMonitor.constData());
    int best = 0;
    for (qsizetype i = 0; i + 3 < rects.size(); i += 4) {
        const QRect r(int(rects.at(i)), int(rects.at(i + 1)), int(rects.at(i + 2)), int(rects.at(i + 3)));
        const QRect overlap = r.intersected(native);
        if (overlap.width() * overlap.height() > best) {
            best = overlap.width() * overlap.height();
            work = overlap;
        }
    }
    if (work.isEmpty()) {
        // The older single work area: one rectangle per desktop, over every
        // monitor together, which is right for one monitor and safe for more.
        const QList<uint32_t> all = x->cardinals(x->root(), "_NET_WORKAREA");
        const int desktop = current.isEmpty() ? 0 : int(current.first());
        if (all.size() >= (desktop + 1) * 4) {
            const int i = desktop * 4;
            work = QRect(int(all.at(i)), int(all.at(i + 1)), int(all.at(i + 2)), int(all.at(i + 3))).intersected(native);
        }
    }
    if (work.isEmpty()) {
        return logical;
    }
    const double ratio = nativeRatio(screen);
    return QRect(logical.x() + int(std::lround((work.x() - native.x()) / ratio)), logical.y() + int(std::lround((work.y() - native.y()) / ratio)),
                 int(std::lround(work.width() / ratio)), int(std::lround(work.height() / ratio)));
}

void DockSurface::applyX11()
{
    QScreen *screen = m_screen ? m_screen.data() : m_window->screen();
    if (!screen) {
        return;
    }
    m_applying = true;
    if (m_screen && m_window->screen() != m_screen) {
        m_window->setScreen(m_screen);
    }

    // Flags first: Qt writes the window's state from them when it is shown.
    Qt::WindowFlags flags = m_window->flags() | Qt::FramelessWindowHint;
    flags.setFlag(Qt::WindowDoesNotAcceptFocus, !m_keyboard);
    flags.setFlag(Qt::WindowStaysOnTopHint, m_layer == LayerTop);
    flags.setFlag(Qt::WindowStaysOnBottomHint, m_layer == LayerBottom);
    // Qt marks a tool window to stay off the task bar; the menu is one, and
    // so is a dock while it is an ordinary window behind the others.
    flags.setFlag(Qt::Tool, m_role == Menu || (m_role == Dock && m_layer == LayerBottom));
    if (flags != m_window->flags()) {
        m_window->setFlags(flags);
    }

    // The window's type, through Qt's X11 interface, which keeps it when Qt
    // writes the type again at show time.
    m_window->create();
    // A dock that is to sit behind windows is not marked as a dock while it
    // does: Muffin keeps every dock type window above normal ones whatever
    // its state says, measured on 2nd December 2026 (PLAN.md section 25.5).
    // As a frameless normal window kept below, off the task bar and pager,
    // it goes behind windows as the mode means.
    using XcbType = QNativeInterface::Private::QXcbWindow;
    const bool behind = m_role == Dock && m_layer == LayerBottom;
    if (auto *xcbWindow = m_window->nativeInterface<XcbType>()) {
        xcbWindow->setWindowType(m_role == Menu ? XcbType::Utility : behind ? XcbType::Normal : XcbType::Dock);
    }
    if (X11Atoms *x = X11Atoms::get()) {
        const uint32_t id = uint32_t(m_window->winId());
        // On every workspace.
        x->setCardinals(id, "_NET_WM_DESKTOP", "CARDINAL", {0xFFFFFFFFu});
        // Off the task bar and the pager, which a dock type window is by its
        // type but a dock behind windows, an ordinary window, is not. Asked
        // of the window manager, since Qt writes the state itself at map
        // time: action 1 adds, source 2 is a pager or task bar.
        if (behind && m_window->isVisible()) {
            x->sendToRoot(id, "_NET_WM_STATE", {1, x->atom("_NET_WM_STATE_SKIP_TASKBAR"), x->atom("_NET_WM_STATE_SKIP_PAGER"), 2});
        }
    }

    // Place and size it as the layer shell would: held to the edges named,
    // stretched between two opposite ones, centred where neither is named.
    const QRect a = area(screen);
    int w = m_window->width();
    int h = m_window->height();
    int left;
    int top;
    const bool l = m_anchors & AnchorLeft;
    const bool r = m_anchors & AnchorRight;
    const bool t = m_anchors & AnchorTop;
    const bool b = m_anchors & AnchorBottom;
    if (l && r) {
        w = a.width() - m_marginLeft - m_marginRight;
        left = a.x() + m_marginLeft;
    } else if (l) {
        left = a.x() + m_marginLeft;
    } else if (r) {
        left = a.x() + a.width() - w - m_marginRight;
    } else {
        left = a.x() + (a.width() - w) / 2;
    }
    if (t && b) {
        h = a.height() - m_marginTop - m_marginBottom;
        top = a.y() + m_marginTop;
    } else if (t) {
        top = a.y() + m_marginTop;
    } else if (b) {
        top = a.y() + a.height() - h - m_marginBottom;
    } else {
        top = a.y() + (a.height() - h) / 2;
    }
    const QRect wanted(left, top, qMax(1, w), qMax(1, h));
    if (m_window->geometry() != wanted) {
        m_window->setGeometry(wanted);
    }
    applyStrut(screen);
    m_lastNative = m_window->winId();
    if (qEnvironmentVariableIsSet("WOBBLEDOCK_FRAMELOG")) {
        qInfo("SURFACE window=0x%llx qwindow=%p role=%d at=%d,%d %dx%d", static_cast<unsigned long long>(m_window->winId()),
              static_cast<void *>(m_window.data()), int(m_role), wanted.x(), wanted.y(), wanted.width(), wanted.height());
    }
    if (X11Atoms *x = X11Atoms::get()) {
        x->flush();
    }
    m_applying = false;
}

void DockSurface::applyStrut(QScreen *screen)
{
    X11Atoms *x = X11Atoms::get();
    if (!x) {
        return;
    }
    const uint32_t id = uint32_t(m_window->winId());
    // Written only when it differs from what this native window already
    // has: the window manager recomputes the work area on every strut it is
    // given, and the work area changing makes this run again.
    const auto writeStrut = [&](const QList<uint32_t> &strut) {
        if (strut == m_lastStrut && id == m_strutWindow) {
            return;
        }
        m_lastStrut = strut;
        m_strutWindow = id;
        if (strut.isEmpty()) {
            x->removeProperty(id, "_NET_WM_STRUT_PARTIAL");
            x->removeProperty(id, "_NET_WM_STRUT");
        } else {
            x->setCardinals(id, "_NET_WM_STRUT_PARTIAL", "CARDINAL", strut);
            x->setCardinals(id, "_NET_WM_STRUT", "CARDINAL", strut.mid(0, 4));
        }
    };
    // The edge the window keeps space on: the one named whose opposite is not.
    int edge = 0;
    if ((m_anchors & AnchorBottom) && !(m_anchors & AnchorTop)) {
        edge = AnchorBottom;
    } else if ((m_anchors & AnchorTop) && !(m_anchors & AnchorBottom)) {
        edge = AnchorTop;
    } else if ((m_anchors & AnchorLeft) && !(m_anchors & AnchorRight)) {
        edge = AnchorLeft;
    } else if ((m_anchors & AnchorRight) && !(m_anchors & AnchorLeft)) {
        edge = AnchorRight;
    }
    if (m_zone <= 0 || edge == 0 || m_role == Menu) {
        writeStrut({});
        return;
    }
    const QRect n = nativeRect(screen);
    // A strut is only honoured on an edge of the whole screen area: another
    // monitor beyond this edge, beside this one, would lose its space too.
    const auto beyond = [&](const QRect &other) {
        switch (edge) {
        case AnchorBottom:
            return other.top() > n.bottom() && other.left() <= n.right() && other.right() >= n.left();
        case AnchorTop:
            return other.bottom() < n.top() && other.left() <= n.right() && other.right() >= n.left();
        case AnchorLeft:
            return other.right() < n.left() && other.top() <= n.bottom() && other.bottom() >= n.top();
        default:
            return other.left() > n.right() && other.top() <= n.bottom() && other.bottom() >= n.top();
        }
    };
    const QList<QScreen *> screens = QGuiApplication::screens();
    for (QScreen *other : screens) {
        if (other != screen && beyond(nativeRect(other))) {
            writeStrut({});
            if (!(m_warnedStrut & edge)) {
                m_warnedStrut |= edge;
                qWarning("wobbledock: another screen lies beyond this dock's edge, so the dock cannot keep space of its own there on X11");
            }
            return;
        }
    }
    const QSize root = x->rootSize();
    const uint32_t depth = uint32_t(std::lround(m_zone * nativeRatio(screen)));
    QList<uint32_t> strut(12, 0);
    switch (edge) {
    case AnchorLeft:
        strut[0] = uint32_t(n.left()) + depth;
        strut[4] = uint32_t(n.top());
        strut[5] = uint32_t(n.bottom());
        break;
    case AnchorRight:
        strut[1] = uint32_t(root.width() - 1 - n.right()) + depth;
        strut[6] = uint32_t(n.top());
        strut[7] = uint32_t(n.bottom());
        break;
    case AnchorTop:
        strut[2] = uint32_t(n.top()) + depth;
        strut[8] = uint32_t(n.left());
        strut[9] = uint32_t(n.right());
        break;
    default:
        strut[3] = uint32_t(root.height() - 1 - n.bottom()) + depth;
        strut[10] = uint32_t(n.left());
        strut[11] = uint32_t(n.right());
        break;
    }
    writeStrut(strut);
}

#endif
