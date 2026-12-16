/**
 * <summary>
 * The dock's settings: reads and writes the plain text settings file and
 * offers each value to QML.
 * </summary>
 * <remarks>
 * The file is an INI file with one group, "Dock". It is the single owner of
 * the pinned launcher list (PLAN.md section 5.4): nothing else stores it.
 * Every value is checked on the way in, so a hand edited file can never put
 * the dock in a broken state; a value out of range is pulled back into
 * range, a value that is not a number becomes the default, and a word that
 * is not one of the choices on offer becomes the default choice (PLAN.md
 * section 11.3 for the three placement keys). The two effects, zoom and
 * swing, each have a yes or no key, read strictly: only true, yes, on and 1
 * mean yes and only false, no, off and 0 mean no, where Qt's own reading
 * would take nearly any word as yes (PLAN.md sections 12.5 and 12.11). The
 * older "start with the session" key is still read Qt's way, which was left
 * alone so as not to change how existing files are understood. The swing's
 * four numbers are keys too, and every range a slider needs is offered as a
 * read only property. A change made through a setter is written to the file
 * at once. The "start with the
 * session" setting is carried out here too, by keeping an autostart entry
 * in step with it; that entry is switched off by marking it hidden, never
 * by removing it.
 *
 * Since there can be several docks (PLAN.md section 19.9), an object of this
 * class holds one dock's values and reads and writes one part of the file:
 * "Dock" for the first dock, "Dock2" and so on for the rest. Made from a path
 * alone it is the first dock in a file of its own and behaves exactly as it
 * always did. Made for a DockStore it belongs to that store: it then leaves
 * "start with the session" and the autostart entry alone, since those are the
 * program's and the store's to write, and it writes nothing at all if the
 * store has found it must not.
 * </remarks>
 */
#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QUrl>

class QFileSystemWatcher;

/** <summary>The settings object shared by the whole program. Created once in main.</summary> */
class DockSettings : public QObject
{
    Q_OBJECT

    /** <summary>Pinned launchers in dock order, as launcher addresses. Always sanitised.</summary> */
    Q_PROPERTY(QStringList launchers READ launchers WRITE setLaunchers NOTIFY launchersChanged)
    /** <summary>Icon size at rest, in pixels. Kept within minimumBase and maximumBase.</summary> */
    Q_PROPERTY(qreal baseSize READ baseSize WRITE setBaseSize NOTIFY baseSizeChanged)
    /** <summary>Icon size under the pointer, in pixels. Never below baseSize, never above maximumMax.</summary> */
    Q_PROPERTY(qreal maxSize READ maxSize WRITE setMaxSize NOTIFY maxSizeChanged)
    /** <summary>Distance from the pointer at which an icon is back at rest, in pixels.</summary> */
    Q_PROPERTY(qreal spread READ spread WRITE setSpread NOTIFY spreadChanged)
    /** <summary>Whether the dock starts when the user logs in.</summary> */
    Q_PROPERTY(bool startWithSession READ startWithSession WRITE setStartWithSession NOTIFY startWithSessionChanged)
    /** <summary>How the dock sits with windows: "reserve", "front", "autohide" or "behind", which is drawn behind windows except while in use. Always one of those, in lower case.</summary> */
    Q_PROPERTY(QString mode READ mode WRITE setMode NOTIFY modeChanged)
    /** <summary>Which edge of the screen the dock is on: "bottom", "top", "left" or "right". Always one of those, in lower case.</summary> */
    Q_PROPERTY(QString edge READ edge WRITE setEdge NOTIFY edgeChanged)
    /** <summary>Name of the screen the dock should be on, as the desktop reports it. Empty means the first screen in the desktop's own order.</summary> */
    Q_PROPERTY(QString screen READ screen WRITE setScreen NOTIFY screenChanged)
    /** <summary>Smallest icon size allowed at rest, for a slider's lower end.</summary> */
    Q_PROPERTY(qreal baseMinimum READ baseMinimum CONSTANT)
    /** <summary>Largest icon size allowed at rest.</summary> */
    Q_PROPERTY(qreal baseMaximum READ baseMaximum CONSTANT)
    /** <summary>Largest icon size allowed under the pointer. Its lower end is baseSize, which moves.</summary> */
    Q_PROPERTY(qreal maxMaximum READ maxMaximum CONSTANT)
    /** <summary>Smallest zoom spread allowed.</summary> */
    Q_PROPERTY(qreal spreadMinimum READ spreadMinimum CONSTANT)
    /** <summary>Largest zoom spread allowed.</summary> */
    Q_PROPERTY(qreal spreadMaximum READ spreadMaximum CONSTANT)
    /** <summary>Whether icons swing as the pointer passes over them. On unless switched off.</summary> */
    Q_PROPERTY(bool swing READ swing WRITE setSwing NOTIFY swingChanged)
    /**
     * <summary>Which side of an icon stays put while it swings: "edge", "top", "bottom", "left" or "right".</summary>
     * <remarks>"edge", which a dock has unless told otherwise, is the side nearest the dock's screen edge and follows the dock if it is moved: icons on a top dock hang from the top, icons on a bottom dock stand on the bottom. The other four name a side outright.</remarks>
     */
    Q_PROPERTY(QString swingFrom READ swingFrom WRITE setSwingFrom NOTIFY swingFromChanged)
    /** <summary>Whether icons grow under the pointer. On unless switched off. With it off, maxSize and spread are kept but not used.</summary> */
    Q_PROPERTY(bool zoom READ zoom WRITE setZoom NOTIFY zoomChanged)
    /** <summary>How far one push from rest would lean an icon with no damping, in degrees.</summary> */
    Q_PROPERTY(qreal swingLean READ swingLean WRITE setSwingLean NOTIFY swingLeanChanged)
    /** <summary>How long one full swing there and back takes, in milliseconds.</summary> */
    Q_PROPERTY(qreal swingPeriod READ swingPeriod WRITE setSwingPeriod NOTIFY swingPeriodChanged)
    /** <summary>How soon a swing settles: lower keeps going longer.</summary> */
    Q_PROPERTY(qreal swingDamping READ swingDamping WRITE setSwingDamping NOTIFY swingDampingChanged)
    /** <summary>The furthest an icon may ever lean, in degrees. Never below swingLean.</summary> */
    Q_PROPERTY(qreal swingLimit READ swingLimit WRITE setSwingLimit NOTIFY swingLimitChanged)
    /** <summary>Lower end of swingLean, for a slider.</summary> */
    Q_PROPERTY(qreal swingLeanMinimum READ swingLeanMinimum CONSTANT)
    /** <summary>Upper end of swingLean.</summary> */
    Q_PROPERTY(qreal swingLeanMaximum READ swingLeanMaximum CONSTANT)
    /** <summary>Lower end of swingPeriod.</summary> */
    Q_PROPERTY(qreal swingPeriodMinimum READ swingPeriodMinimum CONSTANT)
    /** <summary>Upper end of swingPeriod.</summary> */
    Q_PROPERTY(qreal swingPeriodMaximum READ swingPeriodMaximum CONSTANT)
    /** <summary>Lower end of swingDamping.</summary> */
    Q_PROPERTY(qreal swingDampingMinimum READ swingDampingMinimum CONSTANT)
    /** <summary>Upper end of swingDamping.</summary> */
    Q_PROPERTY(qreal swingDampingMaximum READ swingDampingMaximum CONSTANT)
    /** <summary>Upper end of swingLimit. Its lower end is swingLean, which moves.</summary> */
    Q_PROPERTY(qreal swingLimitMaximum READ swingLimitMaximum CONSTANT)
    /** <summary>How solid the strip behind the icons is, as a whole number of per cent from 0 (not drawn) to 100. The icons are not affected.</summary> */
    Q_PROPERTY(qreal backgroundOpacity READ backgroundOpacity WRITE setBackgroundOpacity NOTIFY backgroundOpacityChanged)
    /** <summary>Where the dock sits along its edge, as a whole number of per cent from 0 (the left end, or the top end on a side edge) to 100 (the right end, or the bottom). 50, the middle, unless set.</summary> */
    Q_PROPERTY(qreal position READ position WRITE setPosition NOTIFY positionChanged)
    /** <summary>How far the dock stands off its screen edge, in whole pixels from 0 to 200. 6 unless set, the gap every dock had before this was a setting. The gap counts as part of the dock for the pointer.</summary> */
    Q_PROPERTY(qreal edgeDistance READ edgeDistance WRITE setEdgeDistance NOTIFY edgeDistanceChanged)
    /** <summary>How long the pointer must rest on the screen edge before a hidden dock comes out, in whole milliseconds from 0 to 2000. 150 unless set. Used only by an autohiding dock.</summary> */
    Q_PROPERTY(qreal showDelay READ showDelay WRITE setShowDelay NOTIFY showDelayChanged)
    /** <summary>How long an autohiding dock waits, once out of use, before it hides, in whole milliseconds from 100 to 5000. 600 unless set.</summary> */
    Q_PROPERTY(qreal hideDelay READ hideDelay WRITE setHideDelay NOTIFY hideDelayChanged)
    /** <summary>The smallest edgeDistance.</summary> */
    Q_PROPERTY(qreal edgeDistanceMinimum READ edgeDistanceMinimum CONSTANT)
    /** <summary>The largest edgeDistance.</summary> */
    Q_PROPERTY(qreal edgeDistanceMaximum READ edgeDistanceMaximum CONSTANT)
    /** <summary>The smallest showDelay.</summary> */
    Q_PROPERTY(qreal showDelayMinimum READ showDelayMinimum CONSTANT)
    /** <summary>The largest showDelay.</summary> */
    Q_PROPERTY(qreal showDelayMaximum READ showDelayMaximum CONSTANT)
    /** <summary>The smallest hideDelay.</summary> */
    Q_PROPERTY(qreal hideDelayMinimum READ hideDelayMinimum CONSTANT)
    /** <summary>The largest hideDelay.</summary> */
    Q_PROPERTY(qreal hideDelayMaximum READ hideDelayMaximum CONSTANT)
    /** <summary>Whether applications that are running but not pinned get an icon. On unless switched off. Pinned applications always have one. True for both "all" and "screen" of the fuller choice below.</summary> */
    Q_PROPERTY(bool showRunning READ showRunning WRITE setShowRunning NOTIFY showRunningChanged)
    /** <summary>Which running applications that are not pinned get an icon: "all", "screen" for those on this dock's screen, or "none".</summary> */
    Q_PROPERTY(QString running READ running WRITE setRunning NOTIFY runningChanged)
    /** <summary>The name of this dock's part of the settings file: "Dock" for the first, "Dock2" and so on for the rest.</summary> */
    Q_PROPERTY(QString part READ part CONSTANT)
    /** <summary>This dock's number, for showing: 1 for the first.</summary> */
    Q_PROPERTY(int number READ number CONSTANT)
    /** <summary>Whether the dock has a start button at its first end, the left or on a side edge the top, which opens the menu of applications. On unless switched off.</summary> */
    Q_PROPERTY(bool showStartButton READ showStartButton WRITE setShowStartButton NOTIFY showStartButtonChanged)
    /** <summary>Whether the dock has a clock. Off unless switched on.</summary> */
    Q_PROPERTY(bool showClock READ showClock WRITE setShowClock NOTIFY showClockChanged)
    /** <summary>Which end of the dock the clock sits at: "left", after the start button, or "right". "right" unless set. Kept while the clock is off.</summary> */
    Q_PROPERTY(QString clockPlace READ clockPlace WRITE setClockPlace NOTIFY clockPlaceChanged)
    /** <summary>Whether the icon under the pointer glows. Off unless switched on.</summary> */
    Q_PROPERTY(bool hoverGlow READ hoverGlow WRITE setHoverGlow NOTIFY hoverGlowChanged)
    /** <summary>Whether an icon hops once as the pointer arrives on it. Off unless switched on.</summary> */
    Q_PROPERTY(bool hoverBounce READ hoverBounce WRITE setHoverBounce NOTIFY hoverBounceChanged)
    /** <summary>How the clock is drawn: "analogue", a face with hands; "digital", the time in figures; "wide", the time and date in figures across two slots, readable at small sizes; or "extrawide", the same across three slots with the time larger still. "analogue" unless set.</summary> */
    Q_PROPERTY(QString clockStyle READ clockStyle WRITE setClockStyle NOTIFY clockStyleChanged)
    /** <summary>Whether the digital and both wide clocks show the day and date under the time. On unless switched off. Not used by the analogue face.</summary> */
    Q_PROPERTY(bool clockDate READ clockDate WRITE setClockDate NOTIFY clockDateChanged)
    /** <summary>Whether the dock has a show desktop button. Off unless switched on.</summary> */
    Q_PROPERTY(bool showDesktopButton READ showDesktopButton WRITE setShowDesktopButton NOTIFY showDesktopButtonChanged)
    /** <summary>Which end of the dock the show desktop button sits at: "left" or "right". "right" unless set. Kept while the button is off.</summary> */
    Q_PROPERTY(QString desktopPlace READ desktopPlace WRITE setDesktopPlace NOTIFY desktopPlaceChanged)
    /** <summary>Whether the dock shows the system tray, one slot for each item. Off unless switched on.</summary> */
    Q_PROPERTY(bool showTray READ showTray WRITE setShowTray NOTIFY showTrayChanged)
    /** <summary>Whether the tray also has the dock's own icons for the network, USB devices, volume, Bluetooth and battery. On unless switched off. Kept while the tray is off; used on Plasma only.</summary> */
    Q_PROPERTY(bool trayStatus READ trayStatus WRITE setTrayStatus NOTIFY trayStatusChanged)
    /** <summary>Which end of the dock the system tray sits at: "left" or "right". "right" unless set. Kept while the tray is off.</summary> */
    Q_PROPERTY(QString trayPlace READ trayPlace WRITE setTrayPlace NOTIFY trayPlaceChanged)
    /** <summary>Whether the dock has a notifications bell. Off unless switched on.</summary> */
    Q_PROPERTY(bool showNotifications READ showNotifications WRITE setShowNotifications NOTIFY showNotificationsChanged)
    /** <summary>Which end of the dock the notifications bell sits at: "left" or "right". "right" unless set. Kept while the bell is off.</summary> */
    Q_PROPERTY(QString notificationsPlace READ notificationsPlace WRITE setNotificationsPlace NOTIFY notificationsPlaceChanged)
    /** <summary>The settings file as a file address, so QML can open it in an editor.</summary> */
    Q_PROPERTY(QUrl fileUrl READ fileUrl CONSTANT)
    /** <summary>How wide the menu of applications is, in whole pixels. Kept within startMenuWidthMinimum and startMenuWidthMaximum; the menu itself is further held to what its screen has room for.</summary> */
    Q_PROPERTY(qreal startMenuWidth READ startMenuWidth WRITE setStartMenuWidth NOTIFY startMenuWidthChanged)
    /** <summary>How tall the menu of applications is, in whole pixels. Kept within startMenuHeightMinimum and startMenuHeightMaximum; the menu itself is further held to what its screen has room for.</summary> */
    Q_PROPERTY(qreal startMenuHeight READ startMenuHeight WRITE setStartMenuHeight NOTIFY startMenuHeightChanged)
    /** <summary>The narrowest the menu of applications may be.</summary> */
    Q_PROPERTY(qreal startMenuWidthMinimum READ startMenuWidthMinimum CONSTANT)
    /** <summary>The widest the menu of applications may be.</summary> */
    Q_PROPERTY(qreal startMenuWidthMaximum READ startMenuWidthMaximum CONSTANT)
    /** <summary>The shortest the menu of applications may be.</summary> */
    Q_PROPERTY(qreal startMenuHeightMinimum READ startMenuHeightMinimum CONSTANT)
    /** <summary>The tallest the menu of applications may be.</summary> */
    Q_PROPERTY(qreal startMenuHeightMaximum READ startMenuHeightMaximum CONSTANT)
    /** <summary>The picture drawn behind the menu of applications, as an absolute path, or empty for the menu's own dark panel. Cleaned by ItemImages::cleanPath. Whether the file can be read is not checked here.</summary> */
    Q_PROPERTY(QString startMenuBackground READ startMenuBackground WRITE setStartMenuBackground NOTIFY startMenuBackgroundChanged)
    /** <summary>startMenuBackground as a file address for QML to draw, or an empty address when there is none or when the path names something that is there but is not an ordinary file.</summary> */
    Q_PROPERTY(QUrl startMenuBackgroundUrl READ startMenuBackgroundUrl NOTIFY startMenuBackgroundChanged)
    /** <summary>Which dock items have a picture of their own in place of their icon, one "key=/path" entry each (ItemImages.h). Always sanitised.</summary> */
    Q_PROPERTY(QStringList itemIcons READ itemIcons WRITE setItemIcons NOTIFY itemIconsChanged)
    /** <summary>Which dock items have a picture of their own behind their icon, one "key=/path" entry each (ItemImages.h). Always sanitised.</summary> */
    Q_PROPERTY(QStringList itemBackgrounds READ itemBackgrounds WRITE setItemBackgrounds NOTIFY itemBackgroundsChanged)
    /** <summary>The key the start button's pictures are kept under in itemIcons and itemBackgrounds.</summary> */
    Q_PROPERTY(QString startButtonKey READ startButtonKey CONSTANT)

public:
    // Defaults and bounds, all in logical pixels. A value from the file or a
    // setter outside its bounds is pulled to the nearest bound, never refused.
    static constexpr qreal defaultBase = 48.0;
    static constexpr qreal defaultMax = 96.0;
    static constexpr qreal defaultSpread = 150.0;
    static constexpr qreal minimumBase = 16.0;
    static constexpr qreal maximumBase = 128.0;
    static constexpr qreal maximumMax = 256.0;
    static constexpr qreal minimumSpread = 20.0;
    static constexpr qreal maximumSpread = 600.0;
    // The swing's numbers: degrees, milliseconds, a plain ratio, degrees.
    static constexpr qreal defaultSwingLean = 14.0;
    static constexpr qreal minimumSwingLean = 2.0;
    static constexpr qreal maximumSwingLean = 30.0;
    static constexpr qreal defaultSwingPeriod = 700.0;
    static constexpr qreal minimumSwingPeriod = 300.0;
    static constexpr qreal maximumSwingPeriod = 2000.0;
    static constexpr qreal defaultSwingDamping = 0.18;
    static constexpr qreal minimumSwingDamping = 0.02;
    static constexpr qreal maximumSwingDamping = 0.6;
    static constexpr qreal defaultSwingLimit = 16.0;
    static constexpr qreal maximumSwingLimit = 45.0;
    // The strip's opacity, in per cent. The default is what the strip was
    // before it became a setting.
    static constexpr qreal defaultBackgroundOpacity = 72.0;
    static constexpr qreal minimumBackgroundOpacity = 0.0;
    static constexpr qreal maximumBackgroundOpacity = 100.0;
    // Where the dock sits along its edge, in per cent. The default is the
    // middle, where every dock sat before this was a setting.
    /** <summary>The middle of the edge.</summary> */
    static constexpr qreal defaultPosition = 50.0;
    /** <summary>The left end of the edge.</summary> */
    static constexpr qreal minimumPosition = 0.0;
    /** <summary>The right end of the edge.</summary> */
    static constexpr qreal maximumPosition = 100.0;
    /** <summary>The gap between the dock and its screen edge unless set, in pixels: what every dock had before 3.6.0.</summary> */
    static constexpr qreal defaultEdgeDistance = 6.0;
    /** <summary>Touching the edge.</summary> */
    static constexpr qreal minimumEdgeDistance = 0.0;
    /** <summary>The furthest a dock may stand off its edge. The surface grows by the gap, so this also bounds the room it takes.</summary> */
    static constexpr qreal maximumEdgeDistance = 200.0;
    /** <summary>The wait on the edge before a hidden dock shows unless set, in milliseconds: the fixed wait before 3.6.0.</summary> */
    static constexpr qreal defaultShowDelay = 150.0;
    /** <summary>At once.</summary> */
    static constexpr qreal minimumShowDelay = 0.0;
    /** <summary>Two seconds, past which a dock that will not come out reads as broken.</summary> */
    static constexpr qreal maximumShowDelay = 2000.0;
    /** <summary>The wait before an unused dock hides unless set, in milliseconds: the fixed wait before 3.6.0.</summary> */
    static constexpr qreal defaultHideDelay = 600.0;
    /** <summary>Not nought: a dock that hid the moment the pointer slipped off it could not be used.</summary> */
    static constexpr qreal minimumHideDelay = 100.0;
    /** <summary>Five seconds.</summary> */
    static constexpr qreal maximumHideDelay = 5000.0;
    /** <summary>The menu of applications' width unless set, in logical pixels: what every menu was before its size became a setting, so a file from an older version opens the menu as it always was.</summary> */
    static constexpr qreal defaultStartMenuWidth = 640.0;
    /** <summary>Room for the groups and two applications across.</summary> */
    static constexpr qreal minimumStartMenuWidth = 440.0;
    /** <summary>The widest the menu may be asked to be, in logical pixels. Also the widest its window is ever made, which bounds the memory its surface takes on a very large screen.</summary> */
    static constexpr qreal maximumStartMenuWidth = 2000.0;
    /** <summary>The menu's height unless set, in logical pixels: what every menu was before its size became a setting.</summary> */
    static constexpr qreal defaultStartMenuHeight = 480.0;
    /** <summary>Room for the search box, two rows of applications and the foot.</summary> */
    static constexpr qreal minimumStartMenuHeight = 300.0;
    /** <summary>The tallest the menu may be asked to be, in logical pixels, and the tallest its window is ever made, for the same reason as the width.</summary> */
    static constexpr qreal maximumStartMenuHeight = 1400.0;

    /**
     * <summary>Loads the settings, creating the file with defaults if it does not exist.</summary>
     * <param name="filePath">Where the settings file lives. Its folder is created if needed.</param>
     * <param name="autostartPath">
     * Where the autostart entry lives, or empty to leave session start alone
     * entirely. Tests and development runs pass empty.
     * </param>
     * <param name="execPath">Absolute path of the program to start with the session. Only used with autostartPath.</param>
     * <param name="parent">Usual QObject parent.</param>
     */
    explicit DockSettings(const QString &filePath, const QString &autostartPath = QString(), const QString &execPath = QString(),
                          QObject *parent = nullptr);

    /**
     * <summary>Makes the settings of one dock that belongs to a store.</summary>
     * <param name="filePath">The settings file, which the store owns.</param>
     * <param name="part">The dock's part of the file: "Dock", "Dock2" and so on.</param>
     * <param name="writable">False when the store has found the file must not be written; nothing is then ever saved.</param>
     * <param name="parent">Usual QObject parent.</param>
     * <remarks>
     * The part is read if the file has it. A dock other than the first starts
     * with nothing pinned and showing the running applications of its own
     * screen; the first starts as it always has. "Start with the session" and
     * the autostart entry are not touched. The file is not watched: the store
     * watches it and calls reload().
     * </remarks>
     */
    DockSettings(const QString &filePath, const QString &part, bool writable, QObject *parent);

    /** <summary>The usual place for the settings file: wobbledock/wobbledockrc under the user's configuration folder.</summary> */
    static QString defaultFilePath();

    /**
     * <summary>Writes the autostart entry, switched on or off.</summary>
     * <param name="autostartPath">Where the entry lives. Nothing is done when empty.</param>
     * <param name="execPath">Absolute path of the program to start. Nothing is done when empty.</param>
     * <param name="start">True for an entry that starts the program at login; false marks it hidden.</param>
     * <remarks>An entry that was never written is not created merely to be switched off. The entry is never removed.</remarks>
     */
    static void writeAutostart(const QString &autostartPath, const QString &execPath, bool start);

    /**
     * <summary>Reads a yes or a no from the settings file by the same strict rule as every dock setting.</summary>
     * <param name="raw">The text as read from the file.</param>
     * <param name="fallback">What to return for a missing key, an empty value or any text that is not a yes or a no.</param>
     * <returns>True for true, yes, on or 1; false for false, no, off or 0; ignoring letter case and white space around it.</returns>
     * <remarks>For the store's own keys, so that "no" never means yes there either.</remarks>
     */
    static bool readYesNo(const QString &raw, bool fallback);
    /**
     * <summary>Where the settings file lived when the product was called TuxDock.</summary>
     * <remarks>Only ever read from, by carryOver. Nothing is written or removed there.</remarks>
     */
    static QString legacyFilePath();

    /**
     * <summary>Copies an old settings file to a new place, once.</summary>
     * <param name="newPath">Where the settings file lives now.</param>
     * <param name="oldPath">Where it lived under the product's old name.</param>
     * <returns>True when a copy was made.</returns>
     * <remarks>
     * Does nothing when the new file already exists, so it can only ever
     * take effect on the first start after the rename, and nothing when the
     * old one does not exist. The old file is left exactly as it was. Call
     * it before constructing the settings object, which would otherwise
     * create the new file with defaults and so make the copy too late. The
     * new file's folder is created before the copy is tried, so a copy that
     * fails can leave an empty folder behind; that is harmless, since the
     * settings object would create the same folder a moment later.
     * </remarks>
     */
    static bool carryOver(const QString &newPath, const QString &oldPath);

    /** <summary>The usual place for the autostart entry: autostart/wobbledock.desktop under the user's configuration folder.</summary> */
    static QString defaultAutostartPath();

    QStringList launchers() const { return m_launchers; }
    qreal baseSize() const { return m_base; }
    qreal maxSize() const { return m_max; }
    qreal spread() const { return m_spread; }
    bool startWithSession() const { return m_startWithSession; }
    QString mode() const { return m_mode; }
    bool swing() const { return m_swing; }
    QString swingFrom() const { return m_swingFrom; }
    bool zoom() const { return m_zoom; }
    qreal swingLean() const { return m_swingLean; }
    qreal swingPeriod() const { return m_swingPeriod; }
    qreal swingDamping() const { return m_swingDamping; }
    qreal swingLimit() const { return m_swingLimit; }
    qreal backgroundOpacity() const { return m_backgroundOpacity; }
    /** <summary>Where the dock sits along its edge, 0 to 100.</summary> */
    qreal position() const { return m_position; }
    bool showRunning() const { return m_running != QLatin1String("none"); }
    QString running() const { return m_running; }
    QString part() const { return m_group; }
    int number() const;
    bool showStartButton() const { return m_showStartButton; }
    /** <summary>Whether the dock has a clock.</summary> */
    bool showClock() const { return m_showClock; }
    /** <summary>The clock's end of the dock, "left" or "right".</summary> */
    QString clockPlace() const { return m_clockPlace; }
    /** <summary>The hoverGlow property's value.</summary> */
    bool hoverGlow() const { return m_hoverGlow; }
    /** <summary>The hoverBounce property's value.</summary> */
    bool hoverBounce() const { return m_hoverBounce; }
    /** <summary>The clockStyle property's value.</summary> */
    QString clockStyle() const { return m_clockStyle; }
    /** <summary>The clockDate property's value.</summary> */
    bool clockDate() const { return m_clockDate; }
    /** <summary>The showDesktopButton property's value.</summary> */
    bool showDesktopButton() const { return m_showDesktopButton; }
    /** <summary>The desktopPlace property's value.</summary> */
    QString desktopPlace() const { return m_desktopPlace; }
    /** <summary>The showTray property's value.</summary> */
    bool showTray() const { return m_showTray; }
    /** <summary>The trayStatus property's value.</summary> */
    bool trayStatus() const { return m_trayStatus; }
    /** <summary>The trayPlace property's value.</summary> */
    QString trayPlace() const { return m_trayPlace; }
    /** <summary>The showNotifications property's value.</summary> */
    bool showNotifications() const { return m_showNotifications; }
    /** <summary>The notificationsPlace property's value.</summary> */
    QString notificationsPlace() const { return m_notificationsPlace; }
    qreal swingLeanMinimum() const { return minimumSwingLean; }
    qreal swingLeanMaximum() const { return maximumSwingLean; }
    qreal swingPeriodMinimum() const { return minimumSwingPeriod; }
    qreal swingPeriodMaximum() const { return maximumSwingPeriod; }
    qreal swingDampingMinimum() const { return minimumSwingDamping; }
    qreal swingDampingMaximum() const { return maximumSwingDamping; }
    qreal swingLimitMaximum() const { return maximumSwingLimit; }
    qreal baseMinimum() const { return minimumBase; }
    qreal baseMaximum() const { return maximumBase; }
    qreal maxMaximum() const { return maximumMax; }
    qreal spreadMinimum() const { return minimumSpread; }
    qreal spreadMaximum() const { return maximumSpread; }
    QString edge() const { return m_edge; }
    QString screen() const { return m_screen; }
    QUrl fileUrl() const { return QUrl::fromLocalFile(m_filePath); }
    /** <summary>The startMenuWidth property's value.</summary> */
    qreal startMenuWidth() const { return m_startMenuWidth; }
    /** <summary>The edgeDistance property's value.</summary> */
    qreal edgeDistance() const { return m_edgeDistance; }
    /** <summary>The showDelay property's value.</summary> */
    qreal showDelay() const { return m_showDelay; }
    /** <summary>The hideDelay property's value.</summary> */
    qreal hideDelay() const { return m_hideDelay; }
    /** <summary>The edgeDistanceMinimum property's value, for QML, which cannot read the constant itself.</summary> */
    qreal edgeDistanceMinimum() const { return minimumEdgeDistance; }
    /** <summary>The edgeDistanceMaximum property's value, for QML.</summary> */
    qreal edgeDistanceMaximum() const { return maximumEdgeDistance; }
    /** <summary>The showDelayMinimum property's value, for QML.</summary> */
    qreal showDelayMinimum() const { return minimumShowDelay; }
    /** <summary>The showDelayMaximum property's value, for QML.</summary> */
    qreal showDelayMaximum() const { return maximumShowDelay; }
    /** <summary>The hideDelayMinimum property's value, for QML.</summary> */
    qreal hideDelayMinimum() const { return minimumHideDelay; }
    /** <summary>The hideDelayMaximum property's value, for QML.</summary> */
    qreal hideDelayMaximum() const { return maximumHideDelay; }
    /** <summary>The startMenuHeight property's value.</summary> */
    qreal startMenuHeight() const { return m_startMenuHeight; }
    /** <summary>The startMenuWidthMinimum property's value, for QML, which cannot read the constant itself.</summary> */
    qreal startMenuWidthMinimum() const { return minimumStartMenuWidth; }
    /** <summary>The startMenuWidthMaximum property's value, for QML. The menu's window is never made wider than this.</summary> */
    qreal startMenuWidthMaximum() const { return maximumStartMenuWidth; }
    /** <summary>The startMenuHeightMinimum property's value, for QML.</summary> */
    qreal startMenuHeightMinimum() const { return minimumStartMenuHeight; }
    /** <summary>The startMenuHeightMaximum property's value, for QML. The menu's window is never made taller than this.</summary> */
    qreal startMenuHeightMaximum() const { return maximumStartMenuHeight; }
    /** <summary>The startMenuBackground property's value.</summary> */
    QString startMenuBackground() const { return m_startMenuBackground; }
    /** <summary>The startMenuBackgroundUrl property's value.</summary> */
    QUrl startMenuBackgroundUrl() const;
    /** <summary>The itemIcons property's value.</summary> */
    QStringList itemIcons() const { return m_itemIcons; }
    /** <summary>The itemBackgrounds property's value.</summary> */
    QStringList itemBackgrounds() const { return m_itemBackgrounds; }
    /** <summary>The startButtonKey property's value.</summary> */
    QString startButtonKey() const;

    /**
     * <summary>Replaces the pinned launchers and saves.</summary>
     * <param name="launchers">The new list. Sanitised before it is stored, so what is read back may differ.</param>
     */
    void setLaunchers(const QStringList &launchers);
    /**
     * <summary>Sets the resting icon size and saves.</summary>
     * <param name="size">Wanted size. Pulled into range; maxSize is raised with it if it would fall below.</param>
     */
    void setBaseSize(qreal size);
    /**
     * <summary>Sets the zoomed icon size and saves.</summary>
     * <param name="size">Wanted size. Never stored below baseSize or above maximumMax.</param>
     */
    void setMaxSize(qreal size);
    /**
     * <summary>Sets the zoom spread and saves.</summary>
     * <param name="spread">Wanted distance. Pulled into range.</param>
     */
    void setSpread(qreal spread);
    /**
     * <summary>Turns starting with the session on or off, saves, and updates the autostart entry.</summary>
     * <param name="start">True to start at login.</param>
     */
    void setStartWithSession(bool start);

    /**
     * <summary>Sets how the dock sits with windows and saves.</summary>
     * <param name="mode">"reserve", "front", "autohide" or "behind", in any letter case and with spaces around it. Anything else means "reserve".</param>
     */
    void setMode(const QString &mode);
    /**
     * <summary>Sets which edge the dock is on and saves.</summary>
     * <param name="edge">"bottom", "top", "left" or "right", in any letter case and with spaces around it. Anything else means "bottom".</param>
     */
    void setEdge(const QString &edge);
    /**
     * <summary>Sets the screen the dock should be on and saves.</summary>
     * <param name="screen">A screen's name, kept exactly apart from spaces around it, or empty for the desktop's first screen. Not checked against the screens connected.</param>
     */
    void setScreen(const QString &screen);

    /**
     * <summary>Switches the swing on or off and saves.</summary>
     * <param name="swing">True for icons to swing as the pointer passes.</param>
     */
    void setSwing(bool swing);
    /**
     * <summary>Sets which side of an icon stays put while it swings, and saves.</summary>
     * <param name="side">"edge", "top", "bottom", "left" or "right", in any letter case and with spaces around it. Anything else means "edge".</param>
     */
    void setSwingFrom(const QString &side);
    /**
     * <summary>Switches the zoom on or off and saves.</summary>
     * <param name="zoom">True for icons to grow under the pointer.</param>
     */
    void setZoom(bool zoom);
    /**
     * <summary>Sets how solid the strip behind the icons is and saves.</summary>
     * <param name="percent">Wanted opacity in per cent. Rounded to a whole number and pulled into 0 to 100. Not a finite number means the default.</param>
     */
    void setBackgroundOpacity(qreal percent);
    /**
     * <summary>Sets where the dock sits along its edge and saves.</summary>
     * <param name="percent">0 for the left end, 100 for the right; on a side edge the top and the bottom. Rounded to a whole number and pulled into 0 to 100. Not a finite number means the middle.</param>
     */
    void setPosition(qreal percent);
    /**
     * <summary>Switches icons for running applications that are not pinned on or off and saves.</summary>
     * <param name="show">True to show them, false for pinned applications only.</param>
     * <remarks>The simple form of setRunning. Switched on from off, the dock goes back to the choice it starts with: all of them for the first dock, its own screen's for any other. Switched on when already on, nothing changes, so "screen" is not turned into "all".</remarks>
     */
    void setShowRunning(bool show);
    /**
     * <summary>Sets which running applications that are not pinned get an icon, and saves.</summary>
     * <param name="choice">"all", "screen" or "none", or any word the file accepts for yes or no. Anything else changes nothing.</param>
     */
    void setRunning(const QString &choice);
    /**
     * <summary>Switches the start button on or off and saves.</summary>
     * <param name="show">True for a start button at the first end of the dock.</param>
     */
    void setShowStartButton(bool show);
    /**
     * <summary>Switches the clock on or off and saves.</summary>
     * <param name="show">True for the dock to have a clock.</param>
     */
    void setShowClock(bool show);
    /**
     * <summary>Sets which end of the dock the clock sits at and saves.</summary>
     * <param name="place">"left" or "right", in any letter case. Anything else means "right".</param>
     */
    void setClockPlace(const QString &place);
    /**
     * <summary>Sets hoverGlow and saves.</summary>
     * <param name="value">True for the icon under the pointer to glow.</param>
     */
    void setHoverGlow(bool value);
    /**
     * <summary>Sets hoverBounce and saves.</summary>
     * <param name="value">True for icons to hop as the pointer arrives.</param>
     */
    void setHoverBounce(bool value);
    /**
     * <summary>Sets clockStyle and saves.</summary>
     * <param name="value">"analogue", "digital", "wide" or "extrawide", in any letter case. Anything else means "analogue".</param>
     */
    void setClockStyle(const QString &value);
    /**
     * <summary>Sets clockDate and saves.</summary>
     * <param name="value">True for the date under the time.</param>
     */
    void setClockDate(bool value);
    /**
     * <summary>Sets showDesktopButton and saves.</summary>
     * <param name="value">True for a show desktop button.</param>
     */
    void setShowDesktopButton(bool value);
    /**
     * <summary>Sets desktopPlace and saves.</summary>
     * <param name="value">"left" or "right", in any letter case. Anything else means "right".</param>
     */
    void setDesktopPlace(const QString &value);
    /**
     * <summary>Sets showTray and saves.</summary>
     * <param name="value">True for the system tray.</param>
     */
    void setShowTray(bool value);
    /**
     * <summary>Sets trayStatus and saves.</summary>
     * <param name="value">True for the dock's own status icons in the tray.</param>
     */
    void setTrayStatus(bool value);
    /**
     * <summary>Sets trayPlace and saves.</summary>
     * <param name="value">"left" or "right", in any letter case. Anything else means "right".</param>
     */
    void setTrayPlace(const QString &value);
    /**
     * <summary>Sets showNotifications and saves.</summary>
     * <param name="value">True for a notifications bell.</param>
     */
    void setShowNotifications(bool value);
    /**
     * <summary>Sets notificationsPlace and saves.</summary>
     * <param name="value">"left" or "right", in any letter case. Anything else means "right".</param>
     */
    void setNotificationsPlace(const QString &value);
    /**
     * <summary>Sets how far one push leans an icon and saves.</summary>
     * <param name="degrees">Wanted lean. Pulled into range; swingLimit is raised with it if it would fall below. Not a finite number means the default.</param>
     */
    void setSwingLean(qreal degrees);
    /**
     * <summary>Sets how long one full swing takes and saves.</summary>
     * <param name="milliseconds">Wanted time. Pulled into range. Not a finite number means the default.</param>
     */
    void setSwingPeriod(qreal milliseconds);
    /**
     * <summary>Sets how soon a swing settles and saves.</summary>
     * <param name="damping">Wanted damping. Pulled into range. Not a finite number means the default.</param>
     */
    void setSwingDamping(qreal damping);
    /**
     * <summary>Sets the furthest an icon may ever lean and saves.</summary>
     * <param name="degrees">Wanted limit. Never stored below swingLean or above the maximum. Not a finite number means the default, then held to the same bounds.</param>
     */
    void setSwingLimit(qreal degrees);
    /**
     * <summary>Sets how wide the menu of applications is and saves.</summary>
     * <param name="pixels">Wanted width. Rounded to a whole number and pulled into range. Not a finite number means the default.</param>
     */
    void setStartMenuWidth(qreal pixels);
    /**
     * <summary>Sets how far the dock stands off its screen edge and saves.</summary>
     * <param name="pixels">Wanted gap. Rounded to a whole number and pulled into 0 to 200. Not a finite number means the default of 6.</param>
     */
    void setEdgeDistance(qreal pixels);
    /**
     * <summary>Sets how long the pointer must rest on the edge before a hidden dock shows, and saves.</summary>
     * <param name="milliseconds">Wanted wait. Rounded to a whole number and pulled into 0 to 2000. Not a finite number means the default of 150.</param>
     */
    void setShowDelay(qreal milliseconds);
    /**
     * <summary>Sets how long an unused autohiding dock waits before it hides, and saves.</summary>
     * <param name="milliseconds">Wanted wait. Rounded to a whole number and pulled into 100 to 5000. Not a finite number means the default of 600.</param>
     */
    void setHideDelay(qreal milliseconds);
    /**
     * <summary>Sets how tall the menu of applications is and saves.</summary>
     * <param name="pixels">Wanted height. Rounded to a whole number and pulled into range. Not a finite number means the default.</param>
     */
    void setStartMenuHeight(qreal pixels);
    /**
     * <summary>Sets the picture behind the menu of applications and saves.</summary>
     * <param name="path">An absolute path, or a "file:" address as a file chooser gives it. Empty, or anything ItemImages::cleanPath refuses, means no picture.</param>
     */
    void setStartMenuBackground(const QString &path);
    /**
     * <summary>Replaces the list of items' own icon pictures and saves.</summary>
     * <param name="entries">"key=/path" entries. Sanitised before they are stored, so what is read back may differ.</param>
     */
    void setItemIcons(const QStringList &entries);
    /**
     * <summary>Replaces the list of items' own background pictures and saves.</summary>
     * <param name="entries">"key=/path" entries. Sanitised before they are stored, so what is read back may differ.</param>
     */
    void setItemBackgrounds(const QStringList &entries);
    /**
     * <summary>The picture one item shows in place of its icon.</summary>
     * <param name="key">The item's key: its launcher address, or startButtonKey.</param>
     * <returns>The picture as a file address, or an empty address when the item has none or its path names something that is not an ordinary file.</returns>
     */
    Q_INVOKABLE QUrl itemIcon(const QString &key) const;
    /**
     * <summary>The picture one item shows behind its icon.</summary>
     * <param name="key">The item's key: its launcher address, or startButtonKey.</param>
     * <returns>The picture as a file address, or an empty address when the item has none.</returns>
     */
    Q_INVOKABLE QUrl itemBackground(const QString &key) const;
    /**
     * <summary>Sets or clears the picture one item shows in place of its icon, and saves.</summary>
     * <param name="key">The item's key. One ItemImages::cleanKey refuses changes nothing.</param>
     * <param name="path">An absolute path or a "file:" address. Empty, or anything ItemImages::cleanPath refuses, clears it.</param>
     */
    Q_INVOKABLE void setItemIcon(const QString &key, const QString &path);
    /**
     * <summary>Sets or clears the picture one item shows behind its icon, and saves.</summary>
     * <param name="key">The item's key. One ItemImages::cleanKey refuses changes nothing.</param>
     * <param name="path">An absolute path or a "file:" address. Empty, or anything ItemImages::cleanPath refuses, clears it.</param>
     */
    Q_INVOKABLE void setItemBackground(const QString &key, const QString &path);

    /**
     * <summary>Puts the sizes and the placement back to their defaults and saves.</summary>
     * <remarks>
     * Covers the icon size, the size under the pointer, the zoom spread, the
     * position along the edge, the screen, the way of sitting with windows,
     * and both effects:
     * zoom and swing go back to on and the swing's four numbers to their
     * defaults, and the side icons swing from back to the
     * screen edge's. The strip's opacity, the showing of running applications
     * and the start button go back to their defaults as well, and so do the
     * glow and the hop under the pointer, which go back to off. Deliberately
     * leaves the pinned launchers and their order alone, because losing
     * those cannot be undone by pressing a button again, and leaves "start
     * with the session" alone too (PLAN.md section 11.6). Leaves the screen
     * edge alone as well, since 3.2.0: a dock put on a side or on the top
     * stays there (PLAN.md section 22.7). And leaves the clock and every
     * other docklet alone, style and places included. The menu of
     * applications goes back to its own size, but every chosen picture is
     * left alone: an item's icon, an item's background and the menu's
     * background are the owner's own, as the pinned launchers are. Each
     * value that really changes is announced once.
     * </remarks>
     */
    Q_INVOKABLE void resetSizesAndPlacement();

    /**
     * <summary>Reads this dock's part of the file again and announces whatever changed.</summary>
     * <remarks>Used when the file is edited while the dock runs. Reading back the dock's own write changes nothing and announces nothing. A dock that belongs to a store does not read "start with the session" here; the store reads it and tells every dock.</remarks>
     */
    void reload();

    /**
     * <summary>Starts watching the file so that edits made in an editor take effect at once.</summary>
     * <remarks>Needs a running application object, which is why it is not done in the constructor: the tests have none.</remarks>
     */
    void watchFile();

Q_SIGNALS:
    /**
     * <summary>One change signal per property, each emitted only when its value really changed.</summary>
     * <remarks>Two fire as a side effect of another setter: maxSizeChanged when setBaseSize has to raise the zoomed size to keep it at or above the resting size, and swingLimitChanged when setSwingLean has to raise the limit to keep it at or above the lean.</remarks>
     */
    void launchersChanged();
    void baseSizeChanged();
    void maxSizeChanged();
    void spreadChanged();
    void startWithSessionChanged();
    void modeChanged();
    void edgeChanged();
    void screenChanged();
    void swingChanged();
    void swingFromChanged();
    void zoomChanged();
    void backgroundOpacityChanged();
    /** <summary>The position along the edge changed, by a setter or by a reload.</summary> */
    void positionChanged();
    void showRunningChanged();
    void runningChanged();
    void showStartButtonChanged();
    /** <summary>The clock was switched on or off, by a setter or by a reload.</summary> */
    void showClockChanged();
    /** <summary>The clock's end of the dock changed, by a setter or by a reload.</summary> */
    void clockPlaceChanged();
    /** <summary>hoverGlow changed, by a setter or by a reload.</summary> */
    void hoverGlowChanged();
    /** <summary>hoverBounce changed, by a setter or by a reload.</summary> */
    void hoverBounceChanged();
    /** <summary>clockStyle changed, by a setter or by a reload.</summary> */
    void clockStyleChanged();
    /** <summary>clockDate changed, by a setter or by a reload.</summary> */
    void clockDateChanged();
    /** <summary>showDesktopButton changed, by a setter or by a reload.</summary> */
    void showDesktopButtonChanged();
    /** <summary>desktopPlace changed, by a setter or by a reload.</summary> */
    void desktopPlaceChanged();
    /** <summary>showTray changed, by a setter or by a reload.</summary> */
    void showTrayChanged();
    /** <summary>trayStatus changed, by a setter or by a reload.</summary> */
    void trayStatusChanged();
    /** <summary>trayPlace changed, by a setter or by a reload.</summary> */
    void trayPlaceChanged();
    /** <summary>showNotifications changed, by a setter or by a reload.</summary> */
    void showNotificationsChanged();
    /** <summary>notificationsPlace changed, by a setter or by a reload.</summary> */
    void notificationsPlaceChanged();
    void swingLeanChanged();
    void swingPeriodChanged();
    void swingDampingChanged();
    void swingLimitChanged();
    /** <summary>startMenuWidth changed, by a setter or by a reload.</summary> */
    void startMenuWidthChanged();
    /** <summary>edgeDistance changed, by a setter or by a reload.</summary> */
    void edgeDistanceChanged();
    /** <summary>showDelay changed, by a setter or by a reload.</summary> */
    void showDelayChanged();
    /** <summary>hideDelay changed, by a setter or by a reload.</summary> */
    void hideDelayChanged();
    /** <summary>startMenuHeight changed, by a setter or by a reload.</summary> */
    void startMenuHeightChanged();
    /** <summary>startMenuBackground changed, by a setter or by a reload.</summary> */
    void startMenuBackgroundChanged();
    /** <summary>itemIcons changed, by a setter or by a reload.</summary> */
    void itemIconsChanged();
    /** <summary>itemBackgrounds changed, by a setter or by a reload.</summary> */
    void itemBackgroundsChanged();

private:
    /**
     * <summary>Writes this dock's values to its part of the file.</summary>
     * <remarks>
     * Writes nothing at all when the store has found the file must not be
     * written. A dock that belongs to a store leaves "start with the
     * session" out, since that key is the store's. Other parts of the file
     * are left as they are. If the file cannot be written, that is said
     * once in the log.
     * </remarks>
     */
    void save() const;

public:
    /**
     * <summary>Writes this dock's part of the file now, as a change would.</summary>
     * <remarks>For the store, which uses it to put the whole file back when the file has gone missing while the program runs.</remarks>
     */
    void writeNow() const { save(); }

private:
    /**
     * <summary>Turns a chosen picture's path into the file address QML draws from.</summary>
     * <param name="path">A clean absolute path, or empty.</param>
     * <returns>The file address; an empty one for an empty path, and for a path that names something that is there but is not an ordinary file, such as a folder, a device or a pipe.</returns>
     * <remarks>The one place that looks at the disk for a picture, and only to keep a pipe or a device from being read. A file that is not there still gets its address, so the setting outlives a drive that is unplugged.</remarks>
     */
    static QUrl pictureAddress(const QString &path);

    /** <summary>Writes the autostart entry to match startWithSession. Does nothing when no autostart path was given, and nothing for a dock that belongs to a store, which carries that out itself.</summary> */
    void applyAutostart() const;

    QString m_filePath;
    QString m_autostartPath;
    QString m_execPath;
    QFileSystemWatcher *m_watcher = nullptr;

    QStringList m_launchers;
    qreal m_base = defaultBase;
    qreal m_max = defaultMax;
    qreal m_spread = defaultSpread;
    bool m_startWithSession = true;
    QString m_mode = QStringLiteral("reserve");
    QString m_edge = QStringLiteral("bottom");
    QString m_screen;
    bool m_swing = true;
    /** <summary>Which side of an icon stays put while it swings: "edge" for the side nearest the screen edge, or a side by name.</summary> */
    QString m_swingFrom = QStringLiteral("edge");
    bool m_zoom = true;
    qreal m_backgroundOpacity = defaultBackgroundOpacity;
    /** <summary>Where the dock sits along its edge, a whole number from 0 to 100.</summary> */
    qreal m_position = defaultPosition;
    /** <summary>Which running applications that are not pinned get an icon: "all", "screen" or "none".</summary> */
    QString m_running = QStringLiteral("all");
    /** <summary>The choice this dock starts with and goes back to: "all" for the first dock, as it has always been, and "screen" for any other.</summary> */
    QString m_runningDefault = QStringLiteral("all");
    /** <summary>The name of this dock's part of the file.</summary> */
    QString m_group = QStringLiteral("Dock");
    /** <summary>True for a dock that belongs to a store, which then owns "start with the session", the autostart entry and the watching of the file.</summary> */
    bool m_owned = false;
    /** <summary>False when the store has found the file must not be written; nothing is then ever saved.</summary> */
    bool m_writable = true;
    /** <summary>Set once a save has failed, so that it is reported once and not at every change.</summary> */
    mutable bool m_saveFailed = false;
    bool m_showStartButton = true;
    /** <summary>Whether the dock has a clock.</summary> */
    bool m_showClock = false;
    /** <summary>The clock's end of the dock, "left" or "right".</summary> */
    QString m_clockPlace = QStringLiteral("right");
    /** <summary>See the hoverGlow property.</summary> */
    bool m_hoverGlow = false;
    /** <summary>See the hoverBounce property.</summary> */
    bool m_hoverBounce = false;
    /** <summary>See the clockStyle property.</summary> */
    QString m_clockStyle = QStringLiteral("analogue");
    /** <summary>See the clockDate property.</summary> */
    bool m_clockDate = true;
    /** <summary>See the showDesktopButton property.</summary> */
    bool m_showDesktopButton = false;
    /** <summary>See the desktopPlace property.</summary> */
    QString m_desktopPlace = QStringLiteral("right");
    /** <summary>See the showTray property.</summary> */
    bool m_showTray = false;
    /** <summary>See the trayStatus property.</summary> */
    bool m_trayStatus = true;
    /** <summary>See the trayPlace property.</summary> */
    QString m_trayPlace = QStringLiteral("right");
    /** <summary>See the showNotifications property.</summary> */
    bool m_showNotifications = false;
    /** <summary>See the notificationsPlace property.</summary> */
    QString m_notificationsPlace = QStringLiteral("right");
    qreal m_swingLean = defaultSwingLean;
    qreal m_swingPeriod = defaultSwingPeriod;
    qreal m_swingDamping = defaultSwingDamping;
    qreal m_swingLimit = defaultSwingLimit;
    /** <summary>See the startMenuWidth property.</summary> */
    qreal m_startMenuWidth = defaultStartMenuWidth;
    /** <summary>See the edgeDistance property.</summary> */
    qreal m_edgeDistance = defaultEdgeDistance;
    /** <summary>See the showDelay property.</summary> */
    qreal m_showDelay = defaultShowDelay;
    /** <summary>See the hideDelay property.</summary> */
    qreal m_hideDelay = defaultHideDelay;
    /** <summary>See the startMenuHeight property.</summary> */
    qreal m_startMenuHeight = defaultStartMenuHeight;
    /** <summary>See the startMenuBackground property.</summary> */
    QString m_startMenuBackground;
    /** <summary>See the itemIcons property.</summary> */
    QStringList m_itemIcons;
    /** <summary>See the itemBackgrounds property.</summary> */
    QStringList m_itemBackgrounds;
};
