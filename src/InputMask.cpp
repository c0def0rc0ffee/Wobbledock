/**
 * <summary>Implementation of the input region helper.</summary>
 * <remarks>See InputMask.h for why the region matters and why an empty list is ignored.</remarks>
 */
#include "InputMask.h"

#include "Platform.h"

#include <QPlatformSurfaceEvent>
#include <QRectF>

#ifdef WOBBLEDOCK_HAVE_X11
#include "X11Atoms.h"
#include <xcb/shape.h>
#include <xcb/xcb.h>
#include <cmath>
#endif

namespace {
/** <summary>Running total of masks sent to the compositor, for the frame meter's report.</summary> */
int s_applyCount = 0;
}

InputMask::InputMask(QObject *parent)
    : QObject(parent)
{
}

void InputMask::setWindow(QQuickWindow *window)
{
    if (m_window == window) {
        return;
    }
    if (m_window) {
        disconnect(m_window, nullptr, this, nullptr);
    }
    m_window = window;
    m_lastRegion = QRegion();
    if (m_window && Platform::instance()->x11()) {
        m_window->installEventFilter(this);
        // On X11 the shape belongs to the native window, which the window
        // manager may see afresh when it is shown again: send it again then.
        connect(m_window, &QWindow::visibleChanged, this, [this](bool visible) {
            if (visible) {
                m_lastRegion = QRegion();
                apply();
            }
        });
    }
    Q_EMIT windowChanged();
    apply();
}

void InputMask::setRects(const QVariantList &rects)
{
    if (m_rects == rects) {
        return;
    }
    m_rects = rects;
    Q_EMIT rectsChanged();
    apply();
}

bool InputMask::eventFilter(QObject *watched, QEvent *event)
{
    const bool created = event->type() == QEvent::PlatformSurface
                         && static_cast<QPlatformSurfaceEvent *>(event)->surfaceEventType() == QPlatformSurfaceEvent::SurfaceCreated;
    const bool exposedAnew = event->type() == QEvent::Expose && m_window && m_window->handle() && m_window->winId() != m_lastNative;
    if (watched == m_window && (created || exposedAnew)) {
        // Shape the new native window once Qt has finished with it.
        QMetaObject::invokeMethod(this, [this] {
            m_lastRegion = QRegion();
            apply();
        }, Qt::QueuedConnection);
    }
    return QObject::eventFilter(watched, event);
}

int InputMask::applyCount()
{
    return s_applyCount;
}

void InputMask::apply()
{
    if (!m_window || m_rects.isEmpty()) {
        return;
    }

    QRegion region;
    for (const QVariant &value : std::as_const(m_rects)) {
        const QRect rect = value.toRectF().toAlignedRect();
        if (rect.isValid()) {
            region += rect;
        }
    }
    if (region.isEmpty() || region == m_lastRegion) {
        return;
    }

    m_lastRegion = region;
#ifdef WOBBLEDOCK_HAVE_X11
    if (Platform::instance()->x11()) {
        // QWindow::setMask on X11 sets the bounding shape, which also cuts
        // off the drawing of an icon zoomed into the headroom; measured on
        // 2nd December 2026 (PLAN.md section 25.5). The input shape alone
        // lets clicks through and leaves the drawing whole. In the X
        // server's pixels.
        X11Atoms *x = X11Atoms::get();
        if (x) {
            const qreal ratio = m_window->devicePixelRatio();
            QList<xcb_rectangle_t> rects;
            for (const QRect &r : region) {
                const int left = int(std::floor(r.x() * ratio));
                const int top = int(std::floor(r.y() * ratio));
                const int right = int(std::ceil((r.x() + r.width()) * ratio));
                const int bottom = int(std::ceil((r.y() + r.height()) * ratio));
                rects.append({int16_t(left), int16_t(top), uint16_t(right - left), uint16_t(bottom - top)});
            }
            m_lastNative = m_window->winId();
            xcb_shape_rectangles(x->connection(), XCB_SHAPE_SO_SET, XCB_SHAPE_SK_INPUT, XCB_CLIP_ORDERING_UNSORTED,
                                 uint32_t(m_lastNative), 0, 0, uint32_t(rects.size()), rects.constData());
            x->flush();
        }
        if (qEnvironmentVariableIsSet("WOBBLEDOCK_FRAMELOG")) {
            const QRect box = region.boundingRect();
            qInfo("INPUTSHAPE qwindow=%p window=0x%llx rects=%d box=%d,%d %dx%d", static_cast<void *>(m_window.data()), static_cast<unsigned long long>(m_window->winId()), int(region.rectCount()),
                  box.x(), box.y(), box.width(), box.height());
        }
        ++s_applyCount;
        return;
    }
#endif
    m_window->setMask(region);
    ++s_applyCount;
}
