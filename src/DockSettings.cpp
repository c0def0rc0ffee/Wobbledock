/**
 * <summary>Implementation of the settings file handling.</summary>
 * <remarks>See DockSettings.h for the rules on ranges, ownership and the autostart entry.</remarks>
 */
#include "DockSettings.h"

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

// For both lists the first entry is the default, which is what cleanChoice
// falls back to.
const QStringList modeChoices{QStringLiteral("reserve"), QStringLiteral("front"), QStringLiteral("autohide")};
const QStringList edgeChoices{QStringLiteral("bottom"), QStringLiteral("top")};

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
    settings.beginGroup(groupName);

    // A missing key means "never set", which gets the defaults. A key that is
    // present but empty means the user has unpinned everything.
    const QStringList launchers = settings.contains(QStringLiteral("launchers"))
        ? LauncherList::sanitise(settings.value(QStringLiteral("launchers")).toStringList())
        : LauncherList::defaults();
    const qreal base = std::clamp(readNumber(settings, QStringLiteral("baseSize"), defaultBase), minimumBase, maximumBase);
    const qreal max = std::clamp(readNumber(settings, QStringLiteral("maxSize"), defaultMax), base, maximumMax);
    const qreal spread = std::clamp(readNumber(settings, QStringLiteral("spread"), defaultSpread), minimumSpread, maximumSpread);
    const bool start = settings.value(QStringLiteral("startWithSession"), true).toBool();
    const QString mode = cleanChoice(settings.value(QStringLiteral("mode")).toString(), modeChoices);
    const QString edge = cleanChoice(settings.value(QStringLiteral("edge")).toString(), edgeChoices);
    const QString screen = settings.value(QStringLiteral("screen")).toString().trimmed();
    const bool swing = cleanYesNo(settings.value(QStringLiteral("swing")).toString(), true);
    const bool zoom = cleanYesNo(settings.value(QStringLiteral("zoom")).toString(), true);
    const qreal opacity = std::clamp(std::round(readNumber(settings, QStringLiteral("backgroundOpacity"), defaultBackgroundOpacity)),
                                     minimumBackgroundOpacity, maximumBackgroundOpacity);
    const bool showRunning = cleanYesNo(settings.value(QStringLiteral("showRunning")).toString(), true);
    const bool showStartButton = cleanYesNo(settings.value(QStringLiteral("showStartButton")).toString(), true);
    const qreal lean = std::clamp(readNumber(settings, QStringLiteral("swingLean"), defaultSwingLean), minimumSwingLean, maximumSwingLean);
    const qreal period =
        std::clamp(readNumber(settings, QStringLiteral("swingPeriod"), defaultSwingPeriod), minimumSwingPeriod, maximumSwingPeriod);
    const qreal damping =
        std::clamp(readNumber(settings, QStringLiteral("swingDamping"), defaultSwingDamping), minimumSwingDamping, maximumSwingDamping);
    // Never below the lean, whatever order the two lines come in.
    const qreal limit = std::clamp(readNumber(settings, QStringLiteral("swingLimit"), defaultSwingLimit), lean, maximumSwingLimit);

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
    if (zoom != m_zoom) {
        m_zoom = zoom;
        Q_EMIT zoomChanged();
    }
    if (opacity != m_backgroundOpacity) {
        m_backgroundOpacity = opacity;
        Q_EMIT backgroundOpacityChanged();
    }
    if (showRunning != m_showRunning) {
        m_showRunning = showRunning;
        Q_EMIT showRunningChanged();
    }
    if (showStartButton != m_showStartButton) {
        m_showStartButton = showStartButton;
        Q_EMIT showStartButtonChanged();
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

void DockSettings::setShowRunning(bool show)
{
    if (show == m_showRunning) {
        return;
    }
    m_showRunning = show;
    save();
    Q_EMIT showRunningChanged();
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

void DockSettings::resetSizesAndPlacement()
{
    // Base before max: the setters keep max at or above base, so putting a
    // large max back first could be undone by a larger base still in place.
    setBaseSize(defaultBase);
    setMaxSize(defaultMax);
    setSpread(defaultSpread);
    setEdge(edgeChoices.constFirst());
    setScreen(QString());
    setMode(modeChoices.constFirst());
    setSwing(true);
    setZoom(true);
    setBackgroundOpacity(defaultBackgroundOpacity);
    setShowRunning(true);
    setShowStartButton(true);
    // Lean before limit, for the same reason as base before max: with a large
    // lean still in place the default limit would be refused.
    setSwingLean(defaultSwingLean);
    setSwingLimit(defaultSwingLimit);
    setSwingPeriod(defaultSwingPeriod);
    setSwingDamping(defaultSwingDamping);
}

void DockSettings::save() const
{
    QSettings settings(m_filePath, QSettings::IniFormat);
    settings.beginGroup(groupName);
    settings.setValue(QStringLiteral("launchers"), m_launchers);
    settings.setValue(QStringLiteral("baseSize"), m_base);
    settings.setValue(QStringLiteral("maxSize"), m_max);
    settings.setValue(QStringLiteral("spread"), m_spread);
    settings.setValue(QStringLiteral("startWithSession"), m_startWithSession);
    settings.setValue(QStringLiteral("mode"), m_mode);
    settings.setValue(QStringLiteral("edge"), m_edge);
    settings.setValue(QStringLiteral("screen"), m_screen);
    settings.setValue(QStringLiteral("swing"), m_swing);
    settings.setValue(QStringLiteral("zoom"), m_zoom);
    settings.setValue(QStringLiteral("backgroundOpacity"), m_backgroundOpacity);
    settings.setValue(QStringLiteral("showRunning"), m_showRunning);
    settings.setValue(QStringLiteral("showStartButton"), m_showStartButton);
    settings.setValue(QStringLiteral("swingLean"), m_swingLean);
    settings.setValue(QStringLiteral("swingPeriod"), m_swingPeriod);
    settings.setValue(QStringLiteral("swingDamping"), m_swingDamping);
    settings.setValue(QStringLiteral("swingLimit"), m_swingLimit);
    settings.endGroup();
    settings.sync();
}

void DockSettings::applyAutostart() const
{
    if (m_autostartPath.isEmpty() || m_execPath.isEmpty()) {
        return;
    }
    // Nothing to switch off if the entry was never written.
    if (!m_startWithSession && !QFileInfo::exists(m_autostartPath)) {
        return;
    }
    QDir().mkpath(QFileInfo(m_autostartPath).absolutePath());
    QFile file(m_autostartPath);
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
        << "Exec=" << m_execPath << "\n"
        << "X-KDE-autostart-phase=1\n"
        << "Hidden=" << (m_startWithSession ? "false" : "true") << "\n";
}
