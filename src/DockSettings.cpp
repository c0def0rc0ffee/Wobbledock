/**
 * <summary>Implementation of the settings file handling.</summary>
 * <remarks>See DockSettings.h for the rules on ranges, ownership and the autostart entry.</remarks>
 */
#include "DockSettings.h"

#include "DockList.h"
#include "ItemImages.h"
#include "LauncherList.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QSettings>
#include <QStandardPaths>
#include <QTextStream>

#include <algorithm>
#include <cmath>

namespace {

const QString groupName = QStringLiteral("Dock");

/**
 * <summary>Reads one number from the file, guarding against text that is not a number.</summary>
 * <param name="settings">Open settings, already inside the group.</param>
 * <param name="key">Key to read.</param>
 * <param name="fallback">Value to use when the key is missing or not a finite number.</param>
 * <returns>The stored number or the fallback. Not yet pulled into range.</returns>
 */
qreal readNumber(const QSettings &settings, const QString &key, qreal fallback)
{
    bool ok = false;
    const double value = settings.value(key, fallback).toDouble(&ok);
    return ok && std::isfinite(value) ? value : fallback;
}

/**
 * <summary>Cleans a setting that must be one of a few words.</summary>
 * <param name="raw">The text as read or as passed to a setter.</param>
 * <param name="choices">The words allowed, in lower case. The first is the default.</param>
 * <returns>The matching word in lower case, ignoring letter case and spaces around it, or the default.</returns>
 */
QString cleanChoice(const QString &raw, const QStringList &choices)
{
    const QString folded = raw.trimmed().toLower();
    return choices.contains(folded) ? folded : choices.constFirst();
}

/**
 * <summary>Reads a setting that is a yes or a no.</summary>
 * <param name="raw">The text as read from the file.</param>
 * <param name="fallback">What to return for a missing key, an empty value or any text that is not one of the eight words.</param>
 * <returns>True for true, yes, on or 1; false for false, no, off or 0; ignoring letter case and white space around it.</returns>
 * <remarks>Stricter than Qt's own conversion on purpose, which takes every word but a few as true, so that "no" would mean yes.</remarks>
 */
bool cleanYesNo(const QString &raw, bool fallback)
{
    const QString folded = raw.trimmed().toLower();
    static const QStringList yes{QStringLiteral("true"), QStringLiteral("yes"), QStringLiteral("on"), QStringLiteral("1")};
    static const QStringList no{QStringLiteral("false"), QStringLiteral("no"), QStringLiteral("off"), QStringLiteral("0")};
    if (yes.contains(folded)) {
        return true;
    }
    if (no.contains(folded)) {
        return false;
    }
    return fallback;
}

/**
 * <summary>Reads the choice of running applications, by the file's rule or by a choice's own name.</summary>
 * <param name="raw">The value as read from the file or as passed to the setter.</param>
 * <param name="fallback">What to return for an empty or unknown value.</param>
 * <returns>"all", "none" or "screen".</returns>
 * <remarks>
 * The rule for the file (DockList::runningChoice) knows the yes and no words
 * and "screen". The program itself and a person editing the file may also
 * write "all" and "none", which are the names the choices go by everywhere
 * else, so those two are taken here first.
 * </remarks>
 */
QString runningFrom(const QString &raw, const QString &fallback)
{
    const QString folded = raw.trimmed().toLower();
    if (folded == QLatin1String("all") || folded == QLatin1String("none")) {
        return folded;
    }
    return DockList::runningChoice(raw, fallback);
}

// For both lists the first entry is the default, which is what cleanChoice
// falls back to.
const QStringList modeChoices{QStringLiteral("reserve"), QStringLiteral("front"), QStringLiteral("autohide"),
                               QStringLiteral("behind")};
const QStringList edgeChoices{QStringLiteral("bottom"), QStringLiteral("top"), QStringLiteral("left"), QStringLiteral("right")};
// Which side of an icon stays put while it swings. "edge" is the side nearest
// the dock's screen edge, whichever that is.
const QStringList swingFromChoices{QStringLiteral("edge"), QStringLiteral("top"), QStringLiteral("bottom"), QStringLiteral("left"),
                                   QStringLiteral("right")};
/** <summary>The ends of a dock a clock may sit at. The first is the default.</summary> */
const QStringList clockPlaceChoices{QStringLiteral("right"), QStringLiteral("left")};
/** <summary>The ends of a dock any other docklet may sit at. The first is the default.</summary> */
const QStringList placeChoices{QStringLiteral("right"), QStringLiteral("left")};
/** <summary>How the clock may be drawn. The first is the default.</summary> */
const QStringList clockStyleChoices{QStringLiteral("analogue"), QStringLiteral("digital"), QStringLiteral("wide"),
                                     QStringLiteral("extrawide")};

} // namespace

DockSettings::DockSettings(const QString &filePath, const QString &autostartPath, const QString &execPath, QObject *parent)
    : QObject(parent)
    , m_filePath(filePath)
    , m_autostartPath(autostartPath)
    , m_execPath(execPath)
    , m_launchers(LauncherList::defaults())
{
    const bool existed = QFileInfo::exists(m_filePath);
    QDir().mkpath(QFileInfo(m_filePath).absolutePath());
    if (existed) {
        reload();
    }
    // Written on every start, not only the first: a file with out of range
    // or missing values is put right where its owner can see it.
    save();
    applyAutostart();
}

DockSettings::DockSettings(const QString &filePath, const QString &part, bool writable, QObject *parent)
    : QObject(parent)
    , m_filePath(filePath)
    , m_group(part)
    , m_owned(true)
    , m_writable(writable)
{
    const bool first = part == groupName;
    // The first dock starts as it always has. Any other starts with nothing
    // pinned and with the running applications of its own screen.
    m_launchers = first ? LauncherList::defaults() : QStringList();
    m_runningDefault = first ? QStringLiteral("all") : QStringLiteral("screen");
    m_running = m_runningDefault;
    if (QFileInfo::exists(m_filePath) && QSettings(m_filePath, QSettings::IniFormat).childGroups().contains(m_group)) {
        reload();
    }
    save();
}

int DockSettings::number() const
{
    return DockList::number(m_group);
}

QString DockSettings::defaultFilePath()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/wobbledock/wobbledockrc");
}

QString DockSettings::legacyFilePath()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/tuxdock/tuxdockrc");
}

bool DockSettings::carryOver(const QString &newPath, const QString &oldPath)
{
    if (QFileInfo::exists(newPath) || !QFileInfo::exists(oldPath)) {
        return false;
    }
    QDir().mkpath(QFileInfo(newPath).absolutePath());
    // A copy, never a move: the old file stays where it was.
    return QFile::copy(oldPath, newPath);
}

QString DockSettings::defaultAutostartPath()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/autostart/wobbledock.desktop");
}

void DockSettings::reload()
{
    QSettings settings(m_filePath, QSettings::IniFormat);
    // Known limit, measured on 26th November 2026: Qt decides whether the
    // file changed by its size and its modification time. A replacement of
    // exactly the same size written within the same tick of the system
    // clock (a few milliseconds) is therefore read back as the old content.
    // No person saves twice that fast; a test can, and
    // tests/tst_docksettings_watch.cpp waits between saves for this reason.
    settings.beginGroup(m_group);

    // A missing key means "never set", which gets the defaults. A key that is
    // present but empty means the user has unpinned everything. Only the
    // first dock has pinned applications by default.
    const QStringList launchers = settings.contains(QStringLiteral("launchers"))
        ? LauncherList::sanitise(settings.value(QStringLiteral("launchers")).toStringList())
        : (m_group == groupName ? LauncherList::defaults() : QStringList());
    const qreal base = std::clamp(readNumber(settings, QStringLiteral("baseSize"), defaultBase), minimumBase, maximumBase);
    const qreal max = std::clamp(readNumber(settings, QStringLiteral("maxSize"), defaultMax), base, maximumMax);
    const qreal spread = std::clamp(readNumber(settings, QStringLiteral("spread"), defaultSpread), minimumSpread, maximumSpread);
    // A dock that belongs to a store leaves this key to the store.
    const bool start = m_owned ? m_startWithSession : settings.value(QStringLiteral("startWithSession"), true).toBool();
    const QString mode = cleanChoice(settings.value(QStringLiteral("mode")).toString(), modeChoices);
    const QString edge = cleanChoice(settings.value(QStringLiteral("edge")).toString(), edgeChoices);
    const QString screen = settings.value(QStringLiteral("screen")).toString().trimmed();
    const bool swing = cleanYesNo(settings.value(QStringLiteral("swing")).toString(), true);
    const QString swingFrom = cleanChoice(settings.value(QStringLiteral("swingFrom")).toString(), swingFromChoices);
    const bool zoom = cleanYesNo(settings.value(QStringLiteral("zoom")).toString(), true);
    const qreal opacity = std::clamp(std::round(readNumber(settings, QStringLiteral("backgroundOpacity"), defaultBackgroundOpacity)),
                                     minimumBackgroundOpacity, maximumBackgroundOpacity);
    const qreal position =
        std::clamp(std::round(readNumber(settings, QStringLiteral("position"), defaultPosition)), minimumPosition, maximumPosition);
    const qreal edgeDistance = std::clamp(std::round(readNumber(settings, QStringLiteral("edgeDistance"), defaultEdgeDistance)),
                                          minimumEdgeDistance, maximumEdgeDistance);
    const qreal showDelay =
        std::clamp(std::round(readNumber(settings, QStringLiteral("showDelay"), defaultShowDelay)), minimumShowDelay, maximumShowDelay);
    const qreal hideDelay =
        std::clamp(std::round(readNumber(settings, QStringLiteral("hideDelay"), defaultHideDelay)), minimumHideDelay, maximumHideDelay);
    const QString running = runningFrom(settings.value(QStringLiteral("showRunning")).toString(), m_runningDefault);
    const bool showStartButton = cleanYesNo(settings.value(QStringLiteral("showStartButton")).toString(), true);
    const bool showClock = cleanYesNo(settings.value(QStringLiteral("showClock")).toString(), false);
    const QString clockPlace = cleanChoice(settings.value(QStringLiteral("clockPlace")).toString(), clockPlaceChoices);
    const bool hoverGlow = cleanYesNo(settings.value(QStringLiteral("hoverGlow")).toString(), false);
    const bool hoverBounce = cleanYesNo(settings.value(QStringLiteral("hoverBounce")).toString(), false);
    const QString clockStyle = cleanChoice(settings.value(QStringLiteral("clockStyle")).toString(), clockStyleChoices);
    const bool clockDate = cleanYesNo(settings.value(QStringLiteral("clockDate")).toString(), true);
    const bool showDesktopButton = cleanYesNo(settings.value(QStringLiteral("showDesktopButton")).toString(), false);
    const QString desktopPlace = cleanChoice(settings.value(QStringLiteral("desktopPlace")).toString(), placeChoices);
    const bool showTray = cleanYesNo(settings.value(QStringLiteral("showTray")).toString(), false);
    const bool trayStatus = cleanYesNo(settings.value(QStringLiteral("trayStatus")).toString(), true);
    const QString trayPlace = cleanChoice(settings.value(QStringLiteral("trayPlace")).toString(), placeChoices);
    const bool showNotifications = cleanYesNo(settings.value(QStringLiteral("showNotifications")).toString(), false);
    const QString notificationsPlace = cleanChoice(settings.value(QStringLiteral("notificationsPlace")).toString(), placeChoices);
    const qreal lean = std::clamp(readNumber(settings, QStringLiteral("swingLean"), defaultSwingLean), minimumSwingLean, maximumSwingLean);
    const qreal period =
        std::clamp(readNumber(settings, QStringLiteral("swingPeriod"), defaultSwingPeriod), minimumSwingPeriod, maximumSwingPeriod);
    const qreal damping =
        std::clamp(readNumber(settings, QStringLiteral("swingDamping"), defaultSwingDamping), minimumSwingDamping, maximumSwingDamping);
    // Never below the lean, whatever order the two lines come in.
    const qreal limit = std::clamp(readNumber(settings, QStringLiteral("swingLimit"), defaultSwingLimit), lean, maximumSwingLimit);
    const qreal menuWidth = std::clamp(std::round(readNumber(settings, QStringLiteral("startMenuWidth"), defaultStartMenuWidth)),
                                       minimumStartMenuWidth, maximumStartMenuWidth);
    const qreal menuHeight = std::clamp(std::round(readNumber(settings, QStringLiteral("startMenuHeight"), defaultStartMenuHeight)),
                                        minimumStartMenuHeight, maximumStartMenuHeight);
    const QString menuBackground = ItemImages::cleanPath(settings.value(QStringLiteral("startMenuBackground")).toString());
    const QStringList itemIcons = ItemImages::sanitise(settings.value(QStringLiteral("itemIcons")).toStringList());
    const QStringList itemBackgrounds = ItemImages::sanitise(settings.value(QStringLiteral("itemBackgrounds")).toStringList());

    if (launchers != m_launchers) {
        m_launchers = launchers;
        Q_EMIT launchersChanged();
    }
    if (base != m_base) {
        m_base = base;
        Q_EMIT baseSizeChanged();
    }
    if (max != m_max) {
        m_max = max;
        Q_EMIT maxSizeChanged();
    }
    if (spread != m_spread) {
        m_spread = spread;
        Q_EMIT spreadChanged();
    }
    if (start != m_startWithSession) {
        m_startWithSession = start;
        Q_EMIT startWithSessionChanged();
        applyAutostart();
    }
    if (mode != m_mode) {
        m_mode = mode;
        Q_EMIT modeChanged();
    }
    if (edge != m_edge) {
        m_edge = edge;
        Q_EMIT edgeChanged();
    }
    if (screen != m_screen) {
        m_screen = screen;
        Q_EMIT screenChanged();
    }
    if (swing != m_swing) {
        m_swing = swing;
        Q_EMIT swingChanged();
    }
    if (swingFrom != m_swingFrom) {
        m_swingFrom = swingFrom;
        Q_EMIT swingFromChanged();
    }
    if (zoom != m_zoom) {
        m_zoom = zoom;
        Q_EMIT zoomChanged();
    }
    if (opacity != m_backgroundOpacity) {
        m_backgroundOpacity = opacity;
        Q_EMIT backgroundOpacityChanged();
    }
    if (position != m_position) {
        m_position = position;
        Q_EMIT positionChanged();
    }
    if (edgeDistance != m_edgeDistance) {
        m_edgeDistance = edgeDistance;
        Q_EMIT edgeDistanceChanged();
    }
    if (showDelay != m_showDelay) {
        m_showDelay = showDelay;
        Q_EMIT showDelayChanged();
    }
    if (hideDelay != m_hideDelay) {
        m_hideDelay = hideDelay;
        Q_EMIT hideDelayChanged();
    }
    if (running != m_running) {
        const bool shown = showRunning();
        m_running = running;
        Q_EMIT runningChanged();
        if (shown != showRunning()) {
            Q_EMIT showRunningChanged();
        }
    }
    if (showStartButton != m_showStartButton) {
        m_showStartButton = showStartButton;
        Q_EMIT showStartButtonChanged();
    }
    if (showClock != m_showClock) {
        m_showClock = showClock;
        Q_EMIT showClockChanged();
    }
    if (clockPlace != m_clockPlace) {
        m_clockPlace = clockPlace;
        Q_EMIT clockPlaceChanged();
    }
    if (hoverGlow != m_hoverGlow) {
        m_hoverGlow = hoverGlow;
        Q_EMIT hoverGlowChanged();
    }
    if (hoverBounce != m_hoverBounce) {
        m_hoverBounce = hoverBounce;
        Q_EMIT hoverBounceChanged();
    }
    if (clockStyle != m_clockStyle) {
        m_clockStyle = clockStyle;
        Q_EMIT clockStyleChanged();
    }
    if (clockDate != m_clockDate) {
        m_clockDate = clockDate;
        Q_EMIT clockDateChanged();
    }
    if (showDesktopButton != m_showDesktopButton) {
        m_showDesktopButton = showDesktopButton;
        Q_EMIT showDesktopButtonChanged();
    }
    if (desktopPlace != m_desktopPlace) {
        m_desktopPlace = desktopPlace;
        Q_EMIT desktopPlaceChanged();
    }
    if (showTray != m_showTray) {
        m_showTray = showTray;
        Q_EMIT showTrayChanged();
    }
    if (trayStatus != m_trayStatus) {
        m_trayStatus = trayStatus;
        Q_EMIT trayStatusChanged();
    }
    if (trayPlace != m_trayPlace) {
        m_trayPlace = trayPlace;
        Q_EMIT trayPlaceChanged();
    }
    if (showNotifications != m_showNotifications) {
        m_showNotifications = showNotifications;
        Q_EMIT showNotificationsChanged();
    }
    if (notificationsPlace != m_notificationsPlace) {
        m_notificationsPlace = notificationsPlace;
        Q_EMIT notificationsPlaceChanged();
    }
    if (lean != m_swingLean) {
        m_swingLean = lean;
        Q_EMIT swingLeanChanged();
    }
    if (period != m_swingPeriod) {
        m_swingPeriod = period;
        Q_EMIT swingPeriodChanged();
    }
    if (damping != m_swingDamping) {
        m_swingDamping = damping;
        Q_EMIT swingDampingChanged();
    }
    if (limit != m_swingLimit) {
        m_swingLimit = limit;
        Q_EMIT swingLimitChanged();
    }
    if (menuWidth != m_startMenuWidth) {
        m_startMenuWidth = menuWidth;
        Q_EMIT startMenuWidthChanged();
    }
    if (menuHeight != m_startMenuHeight) {
        m_startMenuHeight = menuHeight;
        Q_EMIT startMenuHeightChanged();
    }
    if (menuBackground != m_startMenuBackground) {
        m_startMenuBackground = menuBackground;
        Q_EMIT startMenuBackgroundChanged();
    }
    if (itemIcons != m_itemIcons) {
        m_itemIcons = itemIcons;
        Q_EMIT itemIconsChanged();
    }
    if (itemBackgrounds != m_itemBackgrounds) {
        m_itemBackgrounds = itemBackgrounds;
        Q_EMIT itemBackgroundsChanged();
    }
}

void DockSettings::watchFile()
{
    if (m_watcher) {
        return;
    }
    m_watcher = new QFileSystemWatcher(this);
    m_watcher->addPath(m_filePath);
    // The folder is watched as well, for the moment between an editor
    // removing the old file and putting the new one in place.
    m_watcher->addPath(QFileInfo(m_filePath).absolutePath());

    // Many editors save by writing a new file and renaming it over the old
    // one. The watch is then still listed but points at the old, vanished
    // file and never fires again. So after every change the watch is taken
    // off and put back, whatever the watcher says it is watching. Found by
    // tests/tst_docksettings_watch.cpp.
    const auto rewatch = [this] {
        m_watcher->removePath(m_filePath);
        if (QFileInfo::exists(m_filePath)) {
            m_watcher->addPath(m_filePath);
        }
    };
    connect(m_watcher, &QFileSystemWatcher::fileChanged, this, [this, rewatch] {
        rewatch();
        reload();
    });
    connect(m_watcher, &QFileSystemWatcher::directoryChanged, this, [this, rewatch] {
        rewatch();
        if (QFileInfo::exists(m_filePath)) {
            reload();
        }
    });
}

void DockSettings::setLaunchers(const QStringList &launchers)
{
    const QStringList clean = LauncherList::sanitise(launchers);
    if (clean == m_launchers) {
        return;
    }
    m_launchers = clean;
    save();
    Q_EMIT launchersChanged();
}

void DockSettings::setBaseSize(qreal size)
{
    const qreal clamped = std::clamp(std::isfinite(size) ? size : defaultBase, minimumBase, maximumBase);
    if (clamped == m_base) {
        return;
    }
    m_base = clamped;
    const bool raisedMax = m_max < m_base;
    if (raisedMax) {
        m_max = m_base;
    }
    save();
    Q_EMIT baseSizeChanged();
    if (raisedMax) {
        Q_EMIT maxSizeChanged();
    }
}

void DockSettings::setMaxSize(qreal size)
{
    const qreal clamped = std::clamp(std::isfinite(size) ? size : defaultMax, m_base, maximumMax);
    if (clamped == m_max) {
        return;
    }
    m_max = clamped;
    save();
    Q_EMIT maxSizeChanged();
}

void DockSettings::setSpread(qreal spread)
{
    const qreal clamped = std::clamp(std::isfinite(spread) ? spread : defaultSpread, minimumSpread, maximumSpread);
    if (clamped == m_spread) {
        return;
    }
    m_spread = clamped;
    save();
    Q_EMIT spreadChanged();
}

void DockSettings::setStartWithSession(bool start)
{
    if (start == m_startWithSession) {
        return;
    }
    m_startWithSession = start;
    save();
    applyAutostart();
    Q_EMIT startWithSessionChanged();
}

void DockSettings::setMode(const QString &mode)
{
    const QString clean = cleanChoice(mode, modeChoices);
    if (clean == m_mode) {
        return;
    }
    m_mode = clean;
    save();
    Q_EMIT modeChanged();
}

void DockSettings::setEdge(const QString &edge)
{
    const QString clean = cleanChoice(edge, edgeChoices);
    if (clean == m_edge) {
        return;
    }
    m_edge = clean;
    save();
    Q_EMIT edgeChanged();
}

void DockSettings::setScreen(const QString &screen)
{
    const QString clean = screen.trimmed();
    if (clean == m_screen) {
        return;
    }
    m_screen = clean;
    save();
    Q_EMIT screenChanged();
}

void DockSettings::setSwing(bool swing)
{
    if (swing == m_swing) {
        return;
    }
    m_swing = swing;
    save();
    Q_EMIT swingChanged();
}

void DockSettings::setSwingFrom(const QString &side)
{
    const QString clean = cleanChoice(side, swingFromChoices);
    if (clean == m_swingFrom) {
        return;
    }
    m_swingFrom = clean;
    save();
    Q_EMIT swingFromChanged();
}

void DockSettings::setZoom(bool zoom)
{
    if (zoom == m_zoom) {
        return;
    }
    m_zoom = zoom;
    save();
    Q_EMIT zoomChanged();
}

void DockSettings::setBackgroundOpacity(qreal percent)
{
    const qreal clamped = std::clamp(std::round(std::isfinite(percent) ? percent : defaultBackgroundOpacity), minimumBackgroundOpacity,
                                     maximumBackgroundOpacity);
    if (clamped == m_backgroundOpacity) {
        return;
    }
    m_backgroundOpacity = clamped;
    save();
    Q_EMIT backgroundOpacityChanged();
}

/** <summary>See the declaration. Saves and announces only a real change.</summary> */
void DockSettings::setPosition(qreal percent)
{
    const qreal clamped = std::clamp(std::round(std::isfinite(percent) ? percent : defaultPosition), minimumPosition, maximumPosition);
    if (clamped == m_position) {
        return;
    }
    m_position = clamped;
    save();
    Q_EMIT positionChanged();
}

void DockSettings::setShowRunning(bool show)
{
    if (show == showRunning()) {
        return;
    }
    // Switched on from off, a dock goes back to the choice it starts with.
    setRunning(show ? m_runningDefault : QStringLiteral("none"));
}

void DockSettings::setRunning(const QString &choice)
{
    const QString clean = runningFrom(choice, m_running);
    if (clean == m_running) {
        return;
    }
    const bool shown = showRunning();
    m_running = clean;
    save();
    Q_EMIT runningChanged();
    if (shown != showRunning()) {
        Q_EMIT showRunningChanged();
    }
}

/** <summary>See the declaration. Saves and announces only a real change.</summary> */
void DockSettings::setShowClock(bool show)
{
    if (show == m_showClock) {
        return;
    }
    m_showClock = show;
    save();
    Q_EMIT showClockChanged();
}

/** <summary>See the declaration. Saves and announces only a real change.</summary> */
void DockSettings::setClockPlace(const QString &place)
{
    const QString clean = cleanChoice(place, clockPlaceChoices);
    if (clean == m_clockPlace) {
        return;
    }
    m_clockPlace = clean;
    save();
    Q_EMIT clockPlaceChanged();
}

/** <summary>See the declaration. Saves and announces only a real change.</summary> */
void DockSettings::setHoverGlow(bool value)
{
    if (value == m_hoverGlow) {
        return;
    }
    m_hoverGlow = value;
    save();
    Q_EMIT hoverGlowChanged();
}

/** <summary>See the declaration. Saves and announces only a real change.</summary> */
void DockSettings::setHoverBounce(bool value)
{
    if (value == m_hoverBounce) {
        return;
    }
    m_hoverBounce = value;
    save();
    Q_EMIT hoverBounceChanged();
}

/** <summary>See the declaration. Saves and announces only a real change.</summary> */
void DockSettings::setClockStyle(const QString &value)
{
    const QString clean = cleanChoice(value, clockStyleChoices);
    if (clean == m_clockStyle) {
        return;
    }
    m_clockStyle = clean;
    save();
    Q_EMIT clockStyleChanged();
}

/** <summary>See the declaration. Saves and announces only a real change.</summary> */
void DockSettings::setClockDate(bool value)
{
    if (value == m_clockDate) {
        return;
    }
    m_clockDate = value;
    save();
    Q_EMIT clockDateChanged();
}

/** <summary>See the declaration. Saves and announces only a real change.</summary> */
void DockSettings::setShowDesktopButton(bool value)
{
    if (value == m_showDesktopButton) {
        return;
    }
    m_showDesktopButton = value;
    save();
    Q_EMIT showDesktopButtonChanged();
}

/** <summary>See the declaration. Saves and announces only a real change.</summary> */
void DockSettings::setDesktopPlace(const QString &value)
{
    const QString clean = cleanChoice(value, placeChoices);
    if (clean == m_desktopPlace) {
        return;
    }
    m_desktopPlace = clean;
    save();
    Q_EMIT desktopPlaceChanged();
}

/** <summary>See the declaration. Saves and announces only a real change.</summary> */
void DockSettings::setShowTray(bool value)
{
    if (value == m_showTray) {
        return;
    }
    m_showTray = value;
    save();
    Q_EMIT showTrayChanged();
}

/** <summary>See the declaration. Saves and announces only a real change.</summary> */
void DockSettings::setTrayStatus(bool value)
{
    if (value == m_trayStatus) {
        return;
    }
    m_trayStatus = value;
    save();
    Q_EMIT trayStatusChanged();
}

/** <summary>See the declaration. Saves and announces only a real change.</summary> */
void DockSettings::setTrayPlace(const QString &value)
{
    const QString clean = cleanChoice(value, placeChoices);
    if (clean == m_trayPlace) {
        return;
    }
    m_trayPlace = clean;
    save();
    Q_EMIT trayPlaceChanged();
}

/** <summary>See the declaration. Saves and announces only a real change.</summary> */
void DockSettings::setShowNotifications(bool value)
{
    if (value == m_showNotifications) {
        return;
    }
    m_showNotifications = value;
    save();
    Q_EMIT showNotificationsChanged();
}

/** <summary>See the declaration. Saves and announces only a real change.</summary> */
void DockSettings::setNotificationsPlace(const QString &value)
{
    const QString clean = cleanChoice(value, placeChoices);
    if (clean == m_notificationsPlace) {
        return;
    }
    m_notificationsPlace = clean;
    save();
    Q_EMIT notificationsPlaceChanged();
}

void DockSettings::setShowStartButton(bool show)
{
    if (show == m_showStartButton) {
        return;
    }
    m_showStartButton = show;
    save();
    Q_EMIT showStartButtonChanged();
}

void DockSettings::setSwingLean(qreal degrees)
{
    const qreal clamped = std::clamp(std::isfinite(degrees) ? degrees : defaultSwingLean, minimumSwingLean, maximumSwingLean);
    if (clamped == m_swingLean) {
        return;
    }
    m_swingLean = clamped;
    // The limit is never below the lean, so a bigger lean carries it along.
    const bool raisedLimit = m_swingLimit < m_swingLean;
    if (raisedLimit) {
        m_swingLimit = m_swingLean;
    }
    save();
    Q_EMIT swingLeanChanged();
    if (raisedLimit) {
        Q_EMIT swingLimitChanged();
    }
}

void DockSettings::setSwingPeriod(qreal milliseconds)
{
    const qreal clamped =
        std::clamp(std::isfinite(milliseconds) ? milliseconds : defaultSwingPeriod, minimumSwingPeriod, maximumSwingPeriod);
    if (clamped == m_swingPeriod) {
        return;
    }
    m_swingPeriod = clamped;
    save();
    Q_EMIT swingPeriodChanged();
}

void DockSettings::setSwingDamping(qreal damping)
{
    const qreal clamped = std::clamp(std::isfinite(damping) ? damping : defaultSwingDamping, minimumSwingDamping, maximumSwingDamping);
    if (clamped == m_swingDamping) {
        return;
    }
    m_swingDamping = clamped;
    save();
    Q_EMIT swingDampingChanged();
}

void DockSettings::setSwingLimit(qreal degrees)
{
    const qreal clamped = std::clamp(std::isfinite(degrees) ? degrees : defaultSwingLimit, m_swingLean, maximumSwingLimit);
    if (clamped == m_swingLimit) {
        return;
    }
    m_swingLimit = clamped;
    save();
    Q_EMIT swingLimitChanged();
}

void DockSettings::setStartMenuWidth(qreal pixels)
{
    const qreal clamped = std::clamp(std::round(std::isfinite(pixels) ? pixels : defaultStartMenuWidth), minimumStartMenuWidth,
                                     maximumStartMenuWidth);
    if (clamped == m_startMenuWidth) {
        return;
    }
    m_startMenuWidth = clamped;
    save();
    Q_EMIT startMenuWidthChanged();
}

/** <summary>See the declaration. Saves and announces only a real change.</summary> */
void DockSettings::setEdgeDistance(qreal pixels)
{
    const qreal clamped =
        std::clamp(std::round(std::isfinite(pixels) ? pixels : defaultEdgeDistance), minimumEdgeDistance, maximumEdgeDistance);
    if (clamped == m_edgeDistance) {
        return;
    }
    m_edgeDistance = clamped;
    save();
    Q_EMIT edgeDistanceChanged();
}

/** <summary>See the declaration. Saves and announces only a real change.</summary> */
void DockSettings::setShowDelay(qreal milliseconds)
{
    const qreal clamped =
        std::clamp(std::round(std::isfinite(milliseconds) ? milliseconds : defaultShowDelay), minimumShowDelay, maximumShowDelay);
    if (clamped == m_showDelay) {
        return;
    }
    m_showDelay = clamped;
    save();
    Q_EMIT showDelayChanged();
}

/** <summary>See the declaration. Saves and announces only a real change.</summary> */
void DockSettings::setHideDelay(qreal milliseconds)
{
    const qreal clamped =
        std::clamp(std::round(std::isfinite(milliseconds) ? milliseconds : defaultHideDelay), minimumHideDelay, maximumHideDelay);
    if (clamped == m_hideDelay) {
        return;
    }
    m_hideDelay = clamped;
    save();
    Q_EMIT hideDelayChanged();
}

void DockSettings::setStartMenuHeight(qreal pixels)
{
    const qreal clamped = std::clamp(std::round(std::isfinite(pixels) ? pixels : defaultStartMenuHeight), minimumStartMenuHeight,
                                     maximumStartMenuHeight);
    if (clamped == m_startMenuHeight) {
        return;
    }
    m_startMenuHeight = clamped;
    save();
    Q_EMIT startMenuHeightChanged();
}

void DockSettings::setStartMenuBackground(const QString &path)
{
    const QString clean = ItemImages::cleanPath(path);
    if (clean == m_startMenuBackground) {
        return;
    }
    m_startMenuBackground = clean;
    save();
    Q_EMIT startMenuBackgroundChanged();
}

QUrl DockSettings::startMenuBackgroundUrl() const
{
    return pictureAddress(m_startMenuBackground);
}

QUrl DockSettings::pictureAddress(const QString &path)
{
    if (path.isEmpty()) {
        return {};
    }
    // Something that is there but is not an ordinary file, such as a folder,
    // a device or a pipe, is never handed on to be read: reading a pipe would
    // hold up the reading of every other picture. A file that is not there
    // is handed on, and simply fails to load until it comes back.
    const QFileInfo info(path);
    if (info.exists() && !info.isFile()) {
        return {};
    }
    return QUrl::fromLocalFile(path);
}

QString DockSettings::startButtonKey() const
{
    return ItemImages::startButtonKey();
}

void DockSettings::setItemIcons(const QStringList &entries)
{
    const QStringList clean = ItemImages::sanitise(entries);
    if (clean == m_itemIcons) {
        return;
    }
    m_itemIcons = clean;
    save();
    Q_EMIT itemIconsChanged();
}

void DockSettings::setItemBackgrounds(const QStringList &entries)
{
    const QStringList clean = ItemImages::sanitise(entries);
    if (clean == m_itemBackgrounds) {
        return;
    }
    m_itemBackgrounds = clean;
    save();
    Q_EMIT itemBackgroundsChanged();
}

QUrl DockSettings::itemIcon(const QString &key) const
{
    return pictureAddress(ItemImages::pathFor(m_itemIcons, key));
}

QUrl DockSettings::itemBackground(const QString &key) const
{
    return pictureAddress(ItemImages::pathFor(m_itemBackgrounds, key));
}

void DockSettings::setItemIcon(const QString &key, const QString &path)
{
    setItemIcons(ItemImages::with(m_itemIcons, key, path));
}

void DockSettings::setItemBackground(const QString &key, const QString &path)
{
    setItemBackgrounds(ItemImages::with(m_itemBackgrounds, key, path));
}

void DockSettings::resetSizesAndPlacement()
{
    // Base before max: the setters keep max at or above base, so putting a
    // large max back first could be undone by a larger base still in place.
    setBaseSize(defaultBase);
    setMaxSize(defaultMax);
    setSpread(defaultSpread);
    // The edge is left as it is: a dock put on a side, or on the top, stays
    // there (the owner, 29th November 2026). Before 3.2.0 it went back to
    // the bottom.
    setScreen(QString());
    setMode(modeChoices.constFirst());
    setSwing(true);
    setSwingFrom(swingFromChoices.constFirst());
    setZoom(true);
    setBackgroundOpacity(defaultBackgroundOpacity);
    setPosition(defaultPosition);
    // The gap from the edge and the two autohide waits are placement too.
    setEdgeDistance(defaultEdgeDistance);
    setShowDelay(defaultShowDelay);
    setHideDelay(defaultHideDelay);
    setRunning(m_runningDefault);
    setShowStartButton(true);
    // The two effects under the pointer go back to off with the others. The
    // docklets, like the clock, are left as they are.
    setHoverGlow(false);
    setHoverBounce(false);
    // Lean before limit, for the same reason as base before max: with a large
    // lean still in place the default limit would be refused.
    setSwingLean(defaultSwingLean);
    setSwingLimit(defaultSwingLimit);
    setSwingPeriod(defaultSwingPeriod);
    setSwingDamping(defaultSwingDamping);
    // The menu of applications goes back to its own size. The pictures the
    // owner chose are left alone, as the pinned launchers are.
    setStartMenuWidth(defaultStartMenuWidth);
    setStartMenuHeight(defaultStartMenuHeight);
}

void DockSettings::save() const
{
    if (!m_writable) {
        return;
    }
    QSettings settings(m_filePath, QSettings::IniFormat);
    settings.beginGroup(m_group);
    settings.setValue(QStringLiteral("launchers"), m_launchers);
    settings.setValue(QStringLiteral("baseSize"), m_base);
    settings.setValue(QStringLiteral("maxSize"), m_max);
    settings.setValue(QStringLiteral("spread"), m_spread);
    if (!m_owned) {
        settings.setValue(QStringLiteral("startWithSession"), m_startWithSession);
    }
    settings.setValue(QStringLiteral("mode"), m_mode);
    settings.setValue(QStringLiteral("edge"), m_edge);
    settings.setValue(QStringLiteral("screen"), m_screen);
    settings.setValue(QStringLiteral("swing"), m_swing);
    settings.setValue(QStringLiteral("swingFrom"), m_swingFrom);
    settings.setValue(QStringLiteral("zoom"), m_zoom);
    settings.setValue(QStringLiteral("backgroundOpacity"), m_backgroundOpacity);
    settings.setValue(QStringLiteral("position"), m_position);
    settings.setValue(QStringLiteral("edgeDistance"), m_edgeDistance);
    settings.setValue(QStringLiteral("showDelay"), m_showDelay);
    settings.setValue(QStringLiteral("hideDelay"), m_hideDelay);
    // Written as the older yes or no where it can be, so that a version from
    // before the third choice reads the file as it always did.
    if (m_running == QLatin1String("screen")) {
        settings.setValue(QStringLiteral("showRunning"), m_running);
    } else {
        settings.setValue(QStringLiteral("showRunning"), m_running == QLatin1String("all"));
    }
    settings.setValue(QStringLiteral("showStartButton"), m_showStartButton);
    settings.setValue(QStringLiteral("showClock"), m_showClock);
    settings.setValue(QStringLiteral("clockPlace"), m_clockPlace);
    settings.setValue(QStringLiteral("hoverGlow"), m_hoverGlow);
    settings.setValue(QStringLiteral("hoverBounce"), m_hoverBounce);
    settings.setValue(QStringLiteral("clockStyle"), m_clockStyle);
    settings.setValue(QStringLiteral("clockDate"), m_clockDate);
    settings.setValue(QStringLiteral("showDesktopButton"), m_showDesktopButton);
    settings.setValue(QStringLiteral("desktopPlace"), m_desktopPlace);
    settings.setValue(QStringLiteral("showTray"), m_showTray);
    settings.setValue(QStringLiteral("trayStatus"), m_trayStatus);
    settings.setValue(QStringLiteral("trayPlace"), m_trayPlace);
    settings.setValue(QStringLiteral("showNotifications"), m_showNotifications);
    settings.setValue(QStringLiteral("notificationsPlace"), m_notificationsPlace);
    settings.setValue(QStringLiteral("swingLean"), m_swingLean);
    settings.setValue(QStringLiteral("swingPeriod"), m_swingPeriod);
    settings.setValue(QStringLiteral("swingDamping"), m_swingDamping);
    settings.setValue(QStringLiteral("swingLimit"), m_swingLimit);
    settings.setValue(QStringLiteral("startMenuWidth"), m_startMenuWidth);
    settings.setValue(QStringLiteral("startMenuHeight"), m_startMenuHeight);
    settings.setValue(QStringLiteral("startMenuBackground"), m_startMenuBackground);
    // An empty list is written as an empty value. Handed over as a list it
    // would be written as a marker that means nothing to a person reading
    // the file.
    settings.setValue(QStringLiteral("itemIcons"), m_itemIcons.isEmpty() ? QVariant(QString()) : QVariant(m_itemIcons));
    settings.setValue(QStringLiteral("itemBackgrounds"), m_itemBackgrounds.isEmpty() ? QVariant(QString()) : QVariant(m_itemBackgrounds));
    settings.endGroup();
    settings.sync();
    // Said once and not at every save: a file that cannot be written stays so.
    // Only a failure to write counts. A file with a line the library could
    // not make sense of is still read and written, as it always was.
    if (settings.status() == QSettings::AccessError && !m_saveFailed) {
        m_saveFailed = true;
        qWarning("wobbledock: the settings could not be saved; changes will be lost when the dock closes");
    }
}

void DockSettings::applyAutostart() const
{
    if (m_owned) {
        return;
    }
    writeAutostart(m_autostartPath, m_execPath, m_startWithSession);
}

bool DockSettings::readYesNo(const QString &raw, bool fallback)
{
    return cleanYesNo(raw, fallback);
}

void DockSettings::writeAutostart(const QString &autostartPath, const QString &execPath, bool start)
{
    if (autostartPath.isEmpty() || execPath.isEmpty()) {
        return;
    }
    // Nothing to switch off if the entry was never written.
    if (!start && !QFileInfo::exists(autostartPath)) {
        return;
    }
    QDir().mkpath(QFileInfo(autostartPath).absolutePath());
    QFile file(autostartPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        qWarning("wobbledock: could not write the session start entry");
        return;
    }
    // "Hidden=true" is the standard way to switch an autostart entry off. The
    // file itself is always left in place.
    QTextStream out(&file);
    out << "[Desktop Entry]\n"
        << "Type=Application\n"
        << "Name=Wobbledock\n"
        << "Exec=" << execPath << "\n"
        << "X-KDE-autostart-phase=1\n"
        << "Hidden=" << (start ? "false" : "true") << "\n";
}
