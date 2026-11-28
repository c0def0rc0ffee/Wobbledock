/**
 * <summary>
 * The bridge between QML and two of the tested rules: which slot of a dock
 * holds what (DockSlots), and the clock's hands and timing (ClockHands).
 * </summary>
 * <remarks>
 * Neither class here decides anything. DockSlotMap hands the dock's four
 * facts to DockSlots and offers the answers as properties, so the drawing
 * code never works the order out for itself. ClockTime reads the machine's
 * local time when ClockHands says to look again and offers the hour, the
 * minute and the two angles; it is the only place in the program that reads
 * the time for the clock. PLAN.md section 21.5.
 * </remarks>
 */
#pragma once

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

    /** <summary>How many slots come before the first row: 0, 1 or 2.</summary> */
    Q_PROPERTY(int lead READ lead NOTIFY changed)
    /** <summary>How many slots come after the last row: 0 or 1.</summary> */
    Q_PROPERTY(int trail READ trail NOTIFY changed)
    /** <summary>How many slots there are in all.</summary> */
    Q_PROPERTY(int count READ count NOTIFY changed)
    /** <summary>The start button's slot, or -1 when it does not show.</summary> */
    Q_PROPERTY(int startSlot READ startSlot NOTIFY changed)
    /** <summary>The clock's slot, or -1 when it does not show.</summary> */
    Q_PROPERTY(int clockSlot READ clockSlot NOTIFY changed)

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

    /**
     * <summary>The row a slot holds.</summary>
     * <param name="slot">Slot number from 0 at the left.</param>
     * <returns>The row's number, or -1 when the slot is the start button, the clock, or not a slot at all.</returns>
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
    /** <summary>Application rows.</summary> */
    int m_rows = 0;
    /** <summary>Whether the start button shows.</summary> */
    bool m_showStart = false;
    /** <summary>Whether the clock shows.</summary> */
    bool m_showClock = false;
    /** <summary>Whether the clock's place is the left end.</summary> */
    bool m_clockAtLeft = false;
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
