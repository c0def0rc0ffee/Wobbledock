/**
 * <summary>Implementation of the connected screen list.</summary>
 * <remarks>See ScreenList.h.</remarks>
 */
#include "ScreenList.h"

#include <QGuiApplication>
#include <QScreen>
#include <QVariantMap>

ScreenList::ScreenList(QObject *parent)
    : QObject(parent)
{
    connect(qGuiApp, &QGuiApplication::screenAdded, this, [this](QScreen *screen) {
        watch(screen);
        refresh();
    });
    connect(qGuiApp, &QGuiApplication::screenRemoved, this, &ScreenList::refresh);
    const QList<QScreen *> connected = QGuiApplication::screens();
    for (QScreen *screen : connected) {
        watch(screen);
    }
    refresh();
}

void ScreenList::watch(QScreen *screen)
{
    connect(screen, &QScreen::geometryChanged, this, &ScreenList::refresh);
}

void ScreenList::refresh()
{
    QVariantList list;
    const QList<QScreen *> connected = QGuiApplication::screens();
    for (const QScreen *screen : connected) {
        // Physical pixels, which is the size a person knows their screen by.
        const QSize size = screen->size() * screen->devicePixelRatio();
        QVariantMap entry;
        entry.insert(QStringLiteral("name"), screen->name());
        entry.insert(QStringLiteral("label"), tr("%1, %2 by %3").arg(screen->name()).arg(size.width()).arg(size.height()));
        list.append(entry);
    }
    if (list != m_screens) {
        m_screens = list;
        Q_EMIT screensChanged();
    }
}
