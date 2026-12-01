/**
 * <summary>
 * The bridge between QML and three of the tested rules: which slot of a dock
 * holds what (DockSlots), the clock's hands and timing (ClockHands), and
 * what a dock's screen edge means for its drawing (EdgeFrame). Since 3.3.0
 * the slot map knows every docklet, not only the start button and the clock.
 * </summary>
 * <remarks>
 * No class here decides anything. DockEdge hands the dock's edge and the
 * chosen swing side to EdgeFrame and offers the answers as properties. DockSlotMap hands the dock's
 * facts to DockSlots and offers the answers as properties, so the drawing
 * code never works the order out for itself. ClockTime reads the machine's
 * local time when ClockHands says to look again and offers the hour, the
 * minute and the two angles; it is the only place in the program that reads
 * the time for the clock. PLAN.md section 21.5.
 * </remarks>
 */
#pragma once

#include "DockSlots.h"

#include <QDate>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

/**
 * <summary>A dock's line of slots, exposed to QML as DockSlotMap.</summary>
 * <remarks>
 * Set the four inputs; read the rest. The outputs all change together, with
 * one signal. A row's slot is its number plus lead, which a binding may use
 * directly; the two functions are for code that runs on an event, since a
 * binding that calls a function is not worked out again when the map changes.
 * </remarks>
 */
class DockSlotMap : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    /** <summary>How many application rows the dock has.</summary> */
    Q_PROPERTY(int rows MEMBER m_rows NOTIFY changed)
    /** <summary>Whether the start button shows.</summary> */
    Q_PROPERTY(bool showStart MEMBER m_showStart NOTIFY changed)
    /** <summary>Whether the clock shows.</summary> */
    Q_PROPERTY(bool showClock MEMBER m_showClock NOTIFY changed)
    /** <summary>The clock's place: true for the left end, false for the right.</summary> */
    Q_PROPERTY(bool clockAtLeft MEMBER m_clockAtLeft NOTIFY changed)
    /** <summary>Whether the clock is the wide one, taking two slots.</summary> */
    Q_PROPERTY(bool clockWide MEMBER m_clockWide NOTIFY changed)
    /** <summary>Whether the clock is the extra wide one, taking three slots. Wins over clockWide.</summary> */
    Q_PROPERTY(bool clockExtraWide MEMBER m_clockExtraWide NOTIFY changed)
    /**
     * <summary>How many slots the clock takes when it shows: 1, 2 for the wide clock or 3 for the extra wide one.</summary>
     * <remarks>From the two style flags alone, so it is 1, 2 or 3 even while the clock is hidden; anything using it to claim slots also checks clockSlot.</remarks>
     */
    Q_PROPERTY(int clockSpan READ clockSpan NOTIFY changed)
    /** <summary>Whether the show desktop button shows.</summary> */
    Q_PROPERTY(bool showDesktop MEMBER m_showDesktop NOTIFY changed)
    /** <summary>The show desktop button's place: true for the left end, false for the right.</summary> */
    Q_PROPERTY(bool desktopAtLeft MEMBER m_desktopAtLeft NOTIFY changed)
    /** <summary>How many items the system tray shows. 0 for no tray slots.</summary> */
    Q_PROPERTY(int trayCount MEMBER m_trayCount NOTIFY changed)
    /** <summary>The tray's place: true for the left end, false for the right.</summary> */
    Q_PROPERTY(bool trayAtLeft MEMBER m_trayAtLeft NOTIFY changed)
    /** <summary>Whether the notifications bell shows.</summary> */
    Q_PROPERTY(bool showNotices MEMBER m_showNotices NOTIFY changed)
    /** <summary>The bell's place: true for the left end, false for the right.</summary> */
    Q_PROPERTY(bool noticesAtLeft MEMBER m_noticesAtLeft NOTIFY changed)

    /** <summary>How many slots come before the first row: the start button and the docklets at the left end.</summary> */
    Q_PROPERTY(int lead READ lead NOTIFY changed)
    /** <summary>How many slots come after the last row: the docklets at the right end.</summary> */
    Q_PROPERTY(int trail READ trail NOTIFY changed)
    /** <summary>How many slots there are in all.</summary> */
    Q_PROPERTY(int count READ count NOTIFY changed)
    /** <summary>The start button's slot, or -1 when it does not show.</summary> */
    Q_PROPERTY(int startSlot READ startSlot NOTIFY changed)
    /** <summary>The clock's slot, the leftmost of two or three for the wide clocks, or -1 when it does not show.</summary> */
    Q_PROPERTY(int clockSlot READ clockSlot NOTIFY changed)
    /** <summary>The show desktop button's slot, or -1 when it does not show.</summary> */
    Q_PROPERTY(int desktopSlot READ desktopSlot NOTIFY changed)
    /** <summary>The tray's leftmost slot, or -1 when it has no items showing.</summary> */
    Q_PROPERTY(int traySlot READ traySlot NOTIFY changed)
    /** <summary>The notifications bell's slot, or -1 when it does not show.</summary> */
    Q_PROPERTY(int noticesSlot READ noticesSlot NOTIFY changed)

public:
    /**
     * <summary>Creates a map for a dock with no rows, no start button and no clock.</summary>
     * <param name="parent">Usual QObject parent.</param>
     */
    explicit DockSlotMap(QObject *parent = nullptr);

    /** <summary>The lead property's value.</summary> */
    int lead() const;
    /** <summary>The trail property's value.</summary> */
    int trail() const;
    /** <summary>The count property's value.</summary> */
    int count() const;
    /** <summary>The startSlot property's value.</summary> */
    int startSlot() const;
    /** <summary>The clockSlot property's value.</summary> */
    int clockSlot() const;
    /** <summary>The clockSpan property's value.</summary> */
    int clockSpan() const;
    /** <summary>The desktopSlot property's value.</summary> */
    int desktopSlot() const;
    /** <summary>The traySlot property's value.</summary> */
    int traySlot() const;
    /** <summary>The noticesSlot property's value.</summary> */
    int noticesSlot() const;
    /**
     * <summary>Which tray item a slot holds.</summary>
     * <param name="slot">Slot number from 0 at the left.</param>
     * <returns>The item's number from 0, or -1 when the slot is not a tray slot.</returns>
     */
    Q_INVOKABLE int trayIndexAt(int slot) const;

    /**
     * <summary>The row a slot holds.</summary>
     * <param name="slot">Slot number from 0 at the left.</param>
     * <returns>The row's number, or -1 when the slot is the start button, a docklet, or not a slot at all.</returns>
     */
    Q_INVOKABLE int rowAt(int slot) const;
    /**
     * <summary>The slot a row is at.</summary>
     * <param name="row">Row number from 0.</param>
     * <returns>The slot's number, or -1 when there is no such row.</returns>
     */
    Q_INVOKABLE int slotOfRow(int row) const;

Q_SIGNALS:
    /** <summary>An input changed, and so every output may have.</summary> */
    void changed();

private:
    /** <summary>The tested rule's line of slots for the inputs as they are now.</summary> <returns>The line.</returns> */
    Wobbledock::DockSlots line() const;

    /** <summary>Application rows.</summary> */
    int m_rows = 0;
    /** <summary>Whether the start button shows.</summary> */
    bool m_showStart = false;
    /** <summary>Whether the clock shows.</summary> */
    bool m_showClock = false;
    /** <summary>Whether the clock's place is the left end.</summary> */
    bool m_clockAtLeft = false;
    /** <summary>Whether the clock is the wide one.</summary> */
    bool m_clockWide = false;
    /** <summary>Whether the clock is the extra wide one.</summary> */
    bool m_clockExtraWide = false;
    /** <summary>Whether the show desktop button shows.</summary> */
    bool m_showDesktop = false;
    /** <summary>Whether the show desktop button's place is the left end.</summary> */
    bool m_desktopAtLeft = false;
    /** <summary>How many tray items show.</summary> */
    int m_trayCount = 0;
    /** <summary>Whether the tray's place is the left end.</summary> */
    bool m_trayAtLeft = false;
    /** <summary>Whether the notifications bell shows.</summary> */
    bool m_showNotices = false;
    /** <summary>Whether the bell's place is the left end.</summary> */
    bool m_noticesAtLeft = false;
};

/**
 * <summary>The time of day for a clock face, exposed to QML as ClockTime.</summary>
 * <remarks>
 * While running it looks at the machine's local time on every minute as it
 * turns and at least every ten seconds, and announces a change only when
 * the hour, the minute or the date it finds differs from the one it holds. The ten
 * seconds are for after the machine has been asleep, during which Qt's
 * timers are understood not to count the time; that has not been tested
 * here. While not running it does nothing at all, so a dock without a
 * clock costs nothing.
 * </remarks>
 */
class ClockTime : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    /** <summary>Whether the clock is in use. Switching it on looks at the time at once.</summary> */
    Q_PROPERTY(bool running READ running WRITE setRunning NOTIFY runningChanged)
    /** <summary>The hour of the local time last found, 0 to 23.</summary> */
    Q_PROPERTY(int hour READ hour NOTIFY timeChanged)
    /** <summary>The minute of the local time last found, 0 to 59.</summary> */
    Q_PROPERTY(int minute READ minute NOTIFY timeChanged)
    /** <summary>Where the hour hand points, in degrees clockwise from straight up.</summary> */
    Q_PROPERTY(double hourAngle READ hourAngle NOTIFY timeChanged)
    /** <summary>Where the minute hand points, in degrees clockwise from straight up.</summary> */
    Q_PROPERTY(double minuteAngle READ minuteAngle NOTIFY timeChanged)
    /** <summary>The time in figures, in the desktop's own short form, for a screen reader and for the panel a click opens.</summary> */
    Q_PROPERTY(QString text READ text NOTIFY timeChanged)
    /** <summary>The day and the date in full, in the desktop's own long form, as of the last look.</summary> */
    Q_PROPERTY(QString dateText READ dateText NOTIFY timeChanged)
    /** <summary>The day of the week and of the month, short, in the desktop's own language, such as "Mon 30": for the digital clock's face.</summary> */
    Q_PROPERTY(QString shortDateText READ shortDateText NOTIFY timeChanged)
    /** <summary>The day, the date and the month, short, in the desktop's own language, such as "Mon 30 Nov": for the wide clock's face, which has the room.</summary> */
    Q_PROPERTY(QString mediumDateText READ mediumDateText NOTIFY timeChanged)

public:
    /**
     * <summary>Creates a clock that is not running.</summary>
     * <param name="parent">Usual QObject parent.</param>
     */
    explicit ClockTime(QObject *parent = nullptr);

    /** <summary>The running property's value.</summary> */
    bool running() const { return m_running; }
    /**
     * <summary>Starts or stops the clock.</summary>
     * <param name="running">True to look at the time now and keep looking; false to stop.</param>
     */
    void setRunning(bool running);
    /** <summary>The hour property's value.</summary> */
    int hour() const { return m_hour; }
    /** <summary>The minute property's value.</summary> */
    int minute() const { return m_minute; }
    /** <summary>The hourAngle property's value.</summary> */
    double hourAngle() const;
    /** <summary>The minuteAngle property's value.</summary> */
    double minuteAngle() const;
    /** <summary>The text property's value.</summary> */
    QString text() const;
    /** <summary>The dateText property's value.</summary> */
    QString dateText() const;
    /** <summary>The shortDateText property's value.</summary> */
    QString shortDateText() const;
    /** <summary>The mediumDateText property's value.</summary> */
    QString mediumDateText() const;

Q_SIGNALS:
    /** <summary>The clock was started or stopped.</summary> */
    void runningChanged();
    /** <summary>The hour, the minute or the date changed.</summary> */
    void timeChanged();

private:
    /** <summary>Reads the local time, announces it if the minute has changed, and sets the wait for the next look.</summary> */
    void look();

    /** <summary>Whether the clock is in use.</summary> */
    bool m_running = false;
    /** <summary>The hour last found.</summary> */
    int m_hour = 0;
    /** <summary>The minute last found.</summary> */
    int m_minute = 0;
    /** <summary>The date last found.</summary> */
    QDate m_date;
    /** <summary>Fires once for each look; set again by look().</summary> */
    QTimer m_timer;
};

/**
 * <summary>What a dock's screen edge means for its drawing, exposed to QML as DockEdge.</summary>
 * <remarks>
 * Set the edge and the swing side as the settings hold them; read the rest.
 * The dock's drawing knows only a bottom frame and a top frame; a dock on a
 * side edge is one of those turned a quarter turn clockwise (PLAN.md
 * section 22.7). The outputs change together, with one signal.
 * </remarks>
 */
class DockEdge : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    /** <summary>The dock's screen edge: "bottom", "top", "left" or "right".</summary> */
    Q_PROPERTY(QString edge MEMBER m_edge NOTIFY changed)
    /** <summary>The side icons swing from, as the owner chose it, seen on the screen: "edge", "top", "bottom", "left" or "right".</summary> */
    Q_PROPERTY(QString side MEMBER m_side NOTIFY changed)

    /** <summary>The frame the dock is drawn in: "bottom" or "top".</summary> */
    Q_PROPERTY(QString frame READ frame NOTIFY changed)
    /** <summary>Whether the dock is drawn turned a quarter turn clockwise.</summary> */
    Q_PROPERTY(bool turned READ turned NOTIFY changed)
    /** <summary>The swing side in the dock's own frame.</summary> */
    Q_PROPERTY(QString swingSide READ swingSide NOTIFY changed)
    /** <summary>What the end with the start button is called: "left" or "top".</summary> */
    Q_PROPERTY(QString startEnd READ startEnd NOTIFY changed)
    /** <summary>What the other end is called: "right" or "bottom".</summary> */
    Q_PROPERTY(QString otherEnd READ otherEnd NOTIFY changed)

public:
    /**
     * <summary>Creates the rule for a bottom dock swinging from its screen edge side.</summary>
     * <param name="parent">Usual QObject parent.</param>
     */
    explicit DockEdge(QObject *parent = nullptr);

    /** <summary>The frame property's value.</summary> */
    QString frame() const;
    /** <summary>The turned property's value.</summary> */
    bool turned() const;
    /** <summary>The swingSide property's value.</summary> */
    QString swingSide() const;
    /** <summary>The startEnd property's value.</summary> */
    QString startEnd() const;
    /** <summary>The otherEnd property's value.</summary> */
    QString otherEnd() const;

Q_SIGNALS:
    /** <summary>An input changed, and so every output may have.</summary> */
    void changed();

private:
    /** <summary>The dock's screen edge.</summary> */
    QString m_edge = QStringLiteral("bottom");
    /** <summary>The swing side as seen on the screen.</summary> */
    QString m_side = QStringLiteral("edge");
};
