/**
 * <summary>Unit tests for which thread src/IconItem.h asks an icon for its picture on.</summary>
 * <remarks>
 * Plasma's icon loader fails at random when asked from a render thread
 * (docs/GOTCHAS.md item 90), so paint must never reach the icon. The icon
 * here is a stand in that notes the thread of every request, which makes the
 * rule testable without Plasma, a display or any luck with timing.
 * </remarks>
 */
#include <QtTest>

#include <QIconEngine>
#include <QImage>
#include <QPainter>
#include <QThread>

#include <memory>

#include "IconItem.h"

namespace {

/** <summary>What the stand in icon was asked for, shared by all its copies.</summary> */
struct Requests {
    /** <summary>Requests made on the test's own thread, which is the GUI thread.</summary> */
    int onGui = 0;
    /** <summary>Requests made on any other thread.</summary> */
    int elsewhere = 0;
};

/** <summary>An icon engine that is a plain red square and counts who asks for it.</summary> */
class CountingEngine : public QIconEngine
{
public:
    /**
     * <summary>Creates an engine that reports to the given counters.</summary>
     * <param name="requests">Counters, which must outlive the engine.</param>
     */
    explicit CountingEngine(Requests *requests)
        : m_requests(requests)
    {
    }

    /** <summary>Counts the request and fills the rectangle with red.</summary> */
    void paint(QPainter *painter, const QRect &rect, QIcon::Mode, QIcon::State) override
    {
        count();
        painter->fillRect(rect, Qt::red);
    }

    /** <summary>Counts the request and returns a red square of the size asked for.</summary> */
    QPixmap pixmap(const QSize &size, QIcon::Mode, QIcon::State) override
    {
        count();
        QPixmap square(size);
        square.fill(Qt::red);
        return square;
    }

    /** <summary>A copy that reports to the same counters.</summary> */
    QIconEngine *clone() const override { return new CountingEngine(m_requests); }

private:
    /** <summary>Adds one to the counter for the current thread.</summary> */
    void count() { ++(QThread::currentThread() == qApp->thread() ? m_requests->onGui : m_requests->elsewhere); }

    Requests *m_requests;
};

/** <summary>An IconItem whose polish step the test can run itself, as there is no window to run it.</summary> */
class PolishedIcon : public IconItem
{
public:
    using IconItem::updatePolish;
};

/**
 * <summary>Paints the item on a thread of its own while this one waits, as Qt Quick does.</summary>
 * <param name="item">The item to paint.</param>
 * <returns>What it drew, on a clear background.</returns>
 */
QImage paintedElsewhere(IconItem &item)
{
    QImage canvas(32, 32, QImage::Format_ARGB32_Premultiplied);
    canvas.fill(Qt::transparent);
    const std::unique_ptr<QThread> thread(QThread::create([&] {
        QPainter painter(&canvas);
        item.paint(&painter);
    }));
    thread->start();
    thread->wait();
    return canvas;
}

} // namespace

/** <summary>Tests for IconItem.</summary> */
class TstIconItem : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    /** <summary>The icon is asked for its picture on the GUI thread only, and that picture is what paint draws.</summary> */
    void paint_neverAsksTheIcon()
    {
        Requests requests;
        PolishedIcon item;
        item.setSize(QSizeF(32, 32));
        item.setSource(QIcon(new CountingEngine(&requests)));
        item.updatePolish();
        QVERIFY(requests.onGui > 0);

        const QImage drawn = paintedElsewhere(item);
        QCOMPARE(requests.elsewhere, 0);
        QCOMPARE(drawn.pixelColor(16, 16), QColor(Qt::red));
    }

    /** <summary>Painting before anything was prepared draws nothing and does not fail.</summary> */
    void paint_beforePolishIsClear()
    {
        Requests requests;
        PolishedIcon item;
        item.setSize(QSizeF(32, 32));
        item.setSource(QIcon(new CountingEngine(&requests)));

        const QImage drawn = paintedElsewhere(item);
        QCOMPARE(requests.elsewhere, 0);
        QCOMPARE(drawn.pixelColor(16, 16).alpha(), 0);
    }
};

QTEST_MAIN(TstIconItem)
#include "tst_iconitem.moc"
