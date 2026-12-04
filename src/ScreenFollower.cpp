/**
 * <summary>Implementation of the screen following logic.</summary>
 * <remarks>See ScreenFollower.h for why the window is hidden before it is moved.</remarks>
 */
#include "ScreenFollower.h"

#include <QGuiApplication>
#include <QLoggingCategory>
#include <QQuickWindow>
#include <QScreen>

#ifdef WOBBLEDOCK_HAVE_LAYERSHELL
#include <LayerShellQt/Window>
#endif

#ifdef WOBBLEDOCK_HAVE_OUTPUT_ORDER
#include "OutputOrder.h"
#endif

namespace {
/** <summary>How long to wait for the compositor's screen order before using Qt's primary screen.</summary> */
constexpr int fallbackDelayMs = 400;
}

ScreenFollower::ScreenFollower(QQuickWindow *window, QObject *parent)
    : QObject(parent)
    , m_window(window)
{
#ifdef WOBBLEDOCK_HAVE_OUTPUT_ORDER
    m_order = new OutputOrder;
    connect(m_order, &OutputOrder::orderChanged, this, [this] {
        m_fallbackTimer.stop();
        place();
    });
#endif

    connect(qGuiApp, &QGuiApplication::screenAdded, this, &ScreenFollower::place);
    connect(qGuiApp, &QGuiApplication::screenRemoved, this, &ScreenFollower::place);
    connect(qGuiApp, &QGuiApplication::primaryScreenChanged, this, &ScreenFollower::place);

    m_fallbackTimer.setSingleShot(true);
    connect(&m_fallbackTimer, &QTimer::timeout, this, &ScreenFollower::place);
    m_fallbackTimer.start(builtWithOutputOrder() ? fallbackDelayMs : 0);
}

ScreenFollower::~ScreenFollower()
{
#ifdef WOBBLEDOCK_HAVE_OUTPUT_ORDER
    delete m_order;
#endif
}

bool ScreenFollower::builtWithOutputOrder()
{
#ifdef WOBBLEDOCK_HAVE_OUTPUT_ORDER
    return true;
#else
    return false;
#endif
}

void ScreenFollower::setPreferredScreen(const QString &name)
{
    if (m_preferred == name) {
        return;
    }
    m_preferred = name;
    place();
}

void ScreenFollower::recreate()
{
    if (!m_window || !m_window->isVisible()) {
        return;
    }
    m_window->hide();
    m_window->show();
}

QScreen *ScreenFollower::wantedScreen() const
{
    if (!m_preferred.isEmpty()) {
        const QList<QScreen *> connected = QGuiApplication::screens();
        for (QScreen *screen : connected) {
            if (screen->name() == m_preferred) {
                return screen;
            }
        }
        // Not connected: fall through to the desktop's order, and try again
        // when a screen is added.
    }
#ifdef WOBBLEDOCK_HAVE_OUTPUT_ORDER
    if (m_order) {
        const QStringList names = m_order->order();
        const QList<QScreen *> screens = QGuiApplication::screens();
        // First name in the compositor's order that Qt also knows about.
        for (const QString &name : names) {
            for (QScreen *screen : screens) {
                if (screen->name() == name) {
                    return screen;
                }
            }
        }
    }
#endif
    return QGuiApplication::primaryScreen();
}

void ScreenFollower::place()
{
    if (!m_window) {
        return;
    }
    // Still waiting for the first screen order: do not show on a guess.
    if (m_fallbackTimer.isActive()) {
        return;
    }

    QScreen *target = wantedScreen();
    if (!target) {
        return;
    }

#ifdef WOBBLEDOCK_HAVE_OUTPUT_ORDER
    const bool haveOrder = m_order && !m_order->order().isEmpty();
#else
    const bool haveOrder = false;
#endif
    if (!haveOrder && !m_warned) {
        m_warned = true;
        qWarning("wobbledock: the desktop's screen order is not available, using the first screen Qt reports (%s)",
                 qPrintable(target->name()));
    }

    // Setting the screen on the QWindow alone is not enough: measured on 26th
    // November 2026, the surface still appeared on the screen Qt calls
    // primary. The layer shell library has to be told the screen itself.
    // On X11 (PLAN.md section 25.3) there is no layer shell: the window is
    // simply given the screen, and DockSurface places it there.
#ifdef WOBBLEDOCK_HAVE_LAYERSHELL
    LayerShellQt::Window *layer = QGuiApplication::platformName().startsWith(QLatin1String("wayland")) ? LayerShellQt::Window::get(m_window) : nullptr;
    if (m_window->screen() != target || (layer && layer->screen() != target)) {
        // A layer shell surface cannot change screen while it exists.
        if (m_window->isVisible() && layer) {
            m_window->hide();
        }
        m_window->setScreen(target);
        if (layer) {
            layer->setScreen(target);
        }
    }
#else
    if (m_window->screen() != target) {
        m_window->setScreen(target);
    }
#endif
    if (!m_window->isVisible()) {
        m_window->show();
    }
    if (qEnvironmentVariableIsSet("WOBBLEDOCK_FRAMELOG")) {
        qInfo("SCREEN name=%s fromDesktopOrder=%d", qPrintable(target->name()), haveOrder ? 1 : 0);
    }
}
