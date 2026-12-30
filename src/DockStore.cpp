/**
 * <summary>Implementation of the owner of the settings file.</summary>
 * <remarks>See DockStore.h. Which docks exist and which one is added are decided in DockList.cpp.</remarks>
 */
#include "DockStore.h"

#include "DockList.h"
#include "PanelRules.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QSettings>

namespace {

/** <summary>The part of the file that lists the docks in use. Not "General", which the settings library keeps for itself.</summary> */
const QString kListPart = QStringLiteral("Docks");
/** <summary>The key holding the list, inside that part.</summary> */
const QString kListKey = QStringLiteral("Docks/inUse");
/** <summary>Where "start with the session" has always been kept: the first dock's part.</summary> */
const QString kStartKey = QStringLiteral("Dock/startWithSession");
/** <summary>Whether the program shows its own tray icon. In a part of its own, which older versions do not read and leave alone.</summary> */
const QString kTrayKey = QStringLiteral("Program/trayIcon");
/** <summary>Whether Plasma's main panel is moved out of the way while the program runs.</summary> */
const QString kHidePanelKey = QStringLiteral("Program/hidePlasmaPanel");
/** <summary>The edge Plasma's main panel is moved to while it is out of the way.</summary> */
const QString kPanelEdgeKey = QStringLiteral("Program/plasmaPanelEdge");
/** <summary>What Plasma's panels were before they were moved, to put them back.</summary> */
const QString kPanelSavedKey = QStringLiteral("Program/plasmaPanelSaved");
/** <summary>What Cinnamon's panels were before they were moved, to put them back.</summary> */
const QString kCinnamonSavedKey = QStringLiteral("Program/cinnamonPanelSaved");
/** <summary>Whether the program looks for a new version once a day. Since 3.4.0.</summary> */
const QString kCheckUpdatesKey = QStringLiteral("Program/checkForUpdates");
/** <summary>The version the user said "Not this version" to. Since 3.4.0.</summary> */
const QString kSkippedUpdateKey = QStringLiteral("Program/skippedUpdate");

} // namespace

QString DockStore::copyAsidePath(const QString &filePath)
{
    return filePath + QStringLiteral(".before-3.0.0");
}

DockStore::DockStore(const QString &filePath, const QString &autostartPath, const QString &execPath, QObject *parent)
    : QObject(parent)
    , m_filePath(filePath)
    , m_autostartPath(autostartPath)
    , m_execPath(execPath)
{
    const bool existed = QFileInfo::exists(m_filePath);
    QDir().mkpath(QFileInfo(m_filePath).absolutePath());

    QStringList listed;
    bool hasList = false;
    if (existed) {
        const QSettings settings(m_filePath, QSettings::IniFormat);
        hasList = settings.childGroups().contains(kListPart);
        listed = settings.value(kListKey).toStringList();
        m_startWithSession = settings.value(kStartKey, true).toBool();
        m_trayIcon = DockSettings::readYesNo(settings.value(kTrayKey).toString(), true);
        m_hidePlasmaPanel = DockSettings::readYesNo(settings.value(kHidePanelKey).toString(), false);
        m_plasmaPanelEdge = Wobbledock::PanelRules::cleanHideEdge(settings.value(kPanelEdgeKey).toString());
        m_plasmaPanelSaved = settings.value(kPanelSavedKey).toString();
        m_cinnamonPanelSaved = settings.value(kCinnamonSavedKey).toString();
        m_checkForUpdates = DockSettings::readYesNo(settings.value(kCheckUpdatesKey).toString(), true);
        m_skippedUpdate = settings.value(kSkippedUpdateKey).toString().trimmed();
    }

    // Before anything is written to a file from before several docks, it is
    // copied aside, once. If that cannot be done, nothing is written at all.
    // Only a real file counts as a copy already made; anything else at that
    // name is not one, and the copy is then tried and seen to fail.
    if (DockList::needsCopyAside(existed, hasList, QFileInfo(copyAsidePath(m_filePath)).isFile())) {
        if (!QFile::copy(m_filePath, copyAsidePath(m_filePath))) {
            m_writable = false;
            qWarning("wobbledock: the settings file could not be copied aside, so it is not written this time");
        }
    }

    const QStringList names = hasList ? DockList::inUse(listed) : DockList::inUse({});
    for (const QString &name : names) {
        m_docks.append(make(name));
    }
    workOutZones();
    if (m_writable) {
        DockSettings::writeAutostart(m_autostartPath, m_execPath, m_startWithSession);
    }
}

DockSettings *DockStore::make(const QString &part)
{
    // A dock that was in use earlier in this run keeps its one object.
    for (DockSettings *made : std::as_const(m_made)) {
        if (made->part() == part) {
            made->reload();
            return made;
        }
    }
    auto *dock = new DockSettings(m_filePath, part, m_writable, this);
    // Every dock's settings object still offers "start with the session",
    // because the settings window asks whichever dock it is showing. All of
    // them show the store's one value, and a change made through any of them
    // is the store's to carry out.
    dock->setStartWithSession(m_startWithSession);
    connect(dock, &DockSettings::startWithSessionChanged, this, [this, dock] {
        setStartWithSession(dock->startWithSession());
    });
    // A dock that moves to another edge or changes how it sits with windows
    // changes what its neighbours on that edge are told as well.
    connect(dock, &DockSettings::edgeChanged, this, &DockStore::workOutZones);
    connect(dock, &DockSettings::modeChanged, this, &DockStore::workOutZones);
    // Which of two stacked docks gives way to the other follows the distance.
    connect(dock, &DockSettings::edgeDistanceChanged, this, [this, dock] {
        if (!stackOf(dock->part()).isEmpty()) {
            bumpStacks();
        }
    });
    // And so does one sent to another screen. Until its window has reported
    // from there, what it last reported is forgotten and the settings' own
    // screen name stands in.
    connect(dock, &DockSettings::screenChanged, this, [this, dock] {
        m_screens.remove(dock->part());
        workOutZones();
    });
    m_made.append(dock);
    return dock;
}

QList<QObject *> DockStore::dockObjects() const
{
    QList<QObject *> objects;
    objects.reserve(m_docks.size());
    for (DockSettings *dock : m_docks) {
        objects.append(dock);
    }
    return objects;
}

QStringList DockStore::inUse() const
{
    QStringList names;
    for (const DockSettings *dock : m_docks) {
        names.append(dock->part());
    }
    return names;
}

void DockStore::setPlacement(QObject *dock, const QString &screenName, int depth)
{
    const auto *settings = qobject_cast<DockSettings *>(dock);
    if (!settings) {
        return;
    }
    m_screens.insert(settings->part(), screenName);
    m_depths.insert(settings->part(), depth);
    workOutZones();
}

void DockStore::setDepth(QObject *dock, int depth)
{
    const auto *settings = qobject_cast<DockSettings *>(dock);
    if (!settings) {
        return;
    }
    m_depths.insert(settings->part(), depth);
    workOutZones();
}

int DockStore::zoneFor(QObject *dock) const
{
    const auto *settings = qobject_cast<DockSettings *>(dock);
    return settings ? m_zones.value(settings->part(), 0) : 0;
}

void DockStore::setSpan(QObject *dock, qreal start, qreal length)
{
    const auto *settings = qobject_cast<DockSettings *>(dock);
    if (!settings) {
        return;
    }
    const QPair<qreal, qreal> span(start, length);
    if (m_spans.value(settings->part()) == span && m_spans.contains(settings->part())) {
        return;
    }
    m_spans.insert(settings->part(), span);
    workOutStacks();
}

void DockStore::setActivity(QObject *dock, bool onEdge, bool held, const QRectF &area)
{
    const auto *settings = qobject_cast<DockSettings *>(dock);
    if (!settings) {
        return;
    }
    const Activity now{onEdge, held, area};
    if (m_activity.value(settings->part()) == now && m_activity.contains(settings->part())) {
        return;
    }
    m_activity.insert(settings->part(), now);
    // A dock alone tells nobody.
    if (!stackOf(settings->part()).isEmpty()) {
        bumpStacks();
    }
}

QString DockStore::stackOf(const QString &part) const
{
    return m_stacks.value(part);
}

bool DockStore::stackOnEdge(QObject *dock) const
{
    const auto *settings = qobject_cast<DockSettings *>(dock);
    const QString stack = settings ? stackOf(settings->part()) : QString();
    if (stack.isEmpty()) {
        return false;
    }
    for (const DockSettings *other : m_docks) {
        if (other != settings && stackOf(other->part()) == stack && m_activity.value(other->part()).onEdge) {
            return true;
        }
    }
    return false;
}

bool DockStore::stackHeld(QObject *dock) const
{
    const auto *settings = qobject_cast<DockSettings *>(dock);
    const QString stack = settings ? stackOf(settings->part()) : QString();
    if (stack.isEmpty()) {
        return false;
    }
    for (const DockSettings *other : m_docks) {
        if (other != settings && stackOf(other->part()) == stack && m_activity.value(other->part()).held) {
            return true;
        }
    }
    return false;
}

QVariantList DockStore::stackCovers(QObject *dock) const
{
    const auto *settings = qobject_cast<DockSettings *>(dock);
    const QString stack = settings ? stackOf(settings->part()) : QString();
    QVariantList covers;
    if (stack.isEmpty()) {
        return covers;
    }
    const qsizetype mine = m_docks.indexOf(settings);
    for (qsizetype i = 0; i < m_docks.size(); ++i) {
        const DockSettings *other = m_docks.at(i);
        if (other == settings || stackOf(other->part()) != stack) {
            continue;
        }
        // Of any two, exactly one is nearer: the smaller distance, and on a
        // tie the one earlier in the list.
        const bool nearer = other->edgeDistance() < settings->edgeDistance()
            || (other->edgeDistance() == settings->edgeDistance() && i < mine);
        const QRectF area = m_activity.value(other->part()).area;
        if (nearer && area.width() > 0 && area.height() > 0) {
            covers.append(area);
        }
    }
    return covers;
}

QVariantList DockStore::subtract(const QRectF &area, const QVariantList &holes) const
{
    QList<QRectF> rects;
    for (const QVariant &hole : holes) {
        if (hole.canConvert<QRectF>()) {
            rects.append(hole.toRectF());
        }
    }
    QVariantList left;
    for (const QRectF &piece : DockList::subtract(area, rects)) {
        left.append(piece);
    }
    return left;
}

void DockStore::bumpStacks()
{
    ++m_stackRevision;
    Q_EMIT stacksChanged();
}

void DockStore::workOutStacks()
{
    QList<DockList::StackPlace> places;
    places.reserve(m_docks.size());
    for (const DockSettings *dock : std::as_const(m_docks)) {
        const QPair<qreal, qreal> span = m_spans.value(dock->part());
        places.append({m_screens.value(dock->part(), dock->screen()), dock->edge(), span.first, span.second});
    }
    const QList<int> answers = DockList::stacks(places);
    QHash<QString, QString> stacks;
    for (qsizetype i = 0; i < answers.size(); ++i) {
        if (answers.at(i) >= 0) {
            stacks.insert(m_docks.at(i)->part(), m_docks.at(answers.at(i))->part());
        }
    }
    if (stacks != m_stacks) {
        m_stacks = stacks;
        bumpStacks();
    }
}

void DockStore::workOutZones()
{
    QList<DockList::Placement> placements;
    placements.reserve(m_docks.size());
    for (const DockSettings *dock : std::as_const(m_docks)) {
        // Until a window has said where it really is, the settings' own
        // screen name stands in.
        placements.append({dock->part(), m_screens.value(dock->part(), dock->screen()), dock->edge(), dock->mode(),
                           m_depths.value(dock->part(), 0)});
    }
    const QList<DockList::Reservation> answers = DockList::reservations(placements);
    QHash<QString, int> zones;
    for (qsizetype i = 0; i < placements.size(); ++i) {
        zones.insert(placements.at(i).name, answers.at(i).zone);
    }
    if (zones != m_zones) {
        m_zones = zones;
        Q_EMIT zonesChanged();
    }
    // Whatever moves a dock between edges, screens or the list of docks in
    // use can change which docks are stacked too.
    workOutStacks();
}

QStringList DockStore::partsInFile() const
{
    if (!QFileInfo::exists(m_filePath)) {
        return {};
    }
    return QSettings(m_filePath, QSettings::IniFormat).childGroups();
}

bool DockStore::writeList()
{
    if (!m_writable) {
        return false;
    }
    QSettings settings(m_filePath, QSettings::IniFormat);
    const QStringList names = inUse();
    // One dock, the first, is what a file without a list already means; such
    // a file is left without one, so that it stays as an older version wrote it.
    if (!settings.childGroups().contains(kListPart) && names == DockList::inUse({})) {
        return true;
    }
    settings.setValue(kListKey, names);
    settings.sync();
    if (settings.status() == QSettings::AccessError) {
        qWarning("wobbledock: the list of docks could not be saved");
        return false;
    }
    return true;
}

void DockStore::writeEverything()
{
    if (!m_writable) {
        return;
    }
    for (const DockSettings *dock : std::as_const(m_docks)) {
        dock->writeNow();
    }
    writeList();
    QSettings settings(m_filePath, QSettings::IniFormat);
    settings.setValue(kStartKey, m_startWithSession);
    settings.setValue(kTrayKey, m_trayIcon);
    settings.setValue(kHidePanelKey, m_hidePlasmaPanel);
    settings.setValue(kPanelEdgeKey, m_plasmaPanelEdge);
    if (!m_plasmaPanelSaved.isEmpty()) {
        settings.setValue(kPanelSavedKey, m_plasmaPanelSaved);
    }
    if (!m_cinnamonPanelSaved.isEmpty()) {
        settings.setValue(kCinnamonSavedKey, m_cinnamonPanelSaved);
    }
    settings.setValue(kCheckUpdatesKey, m_checkForUpdates);
    if (!m_skippedUpdate.isEmpty()) {
        settings.setValue(kSkippedUpdateKey, m_skippedUpdate);
    }
    settings.sync();
}

void DockStore::writeProgramKey(const QString &key, const QVariant &value)
{
    if (!m_writable) {
        return;
    }
    QSettings settings(m_filePath, QSettings::IniFormat);
    if (value.isNull()) {
        settings.remove(key);
    } else {
        settings.setValue(key, value);
    }
    settings.sync();
}

void DockStore::setTrayIcon(bool shown)
{
    if (shown == m_trayIcon) {
        return;
    }
    m_trayIcon = shown;
    writeProgramKey(kTrayKey, m_trayIcon);
    Q_EMIT trayIconChanged();
}

void DockStore::setHidePlasmaPanel(bool hide)
{
    if (hide == m_hidePlasmaPanel) {
        return;
    }
    m_hidePlasmaPanel = hide;
    writeProgramKey(kHidePanelKey, m_hidePlasmaPanel);
    Q_EMIT hidePlasmaPanelChanged();
}

void DockStore::setPlasmaPanelEdge(const QString &edge)
{
    const QString cleaned = Wobbledock::PanelRules::cleanHideEdge(edge);
    if (cleaned == m_plasmaPanelEdge) {
        return;
    }
    m_plasmaPanelEdge = cleaned;
    writeProgramKey(kPanelEdgeKey, m_plasmaPanelEdge);
    Q_EMIT plasmaPanelEdgeChanged();
}

void DockStore::setCheckForUpdates(bool check)
{
    if (check == m_checkForUpdates) {
        return;
    }
    m_checkForUpdates = check;
    writeProgramKey(kCheckUpdatesKey, m_checkForUpdates);
    Q_EMIT checkForUpdatesChanged();
}

void DockStore::setSkippedUpdate(const QString &version)
{
    const QString v = version.trimmed();
    if (v == m_skippedUpdate) {
        return;
    }
    m_skippedUpdate = v;
    writeProgramKey(kSkippedUpdateKey, v.isEmpty() ? QVariant() : QVariant(v));
    Q_EMIT skippedUpdateChanged();
}

void DockStore::setPlasmaPanelSaved(const QString &saved)
{
    if (saved == m_plasmaPanelSaved) {
        return;
    }
    m_plasmaPanelSaved = saved;
    writeProgramKey(kPanelSavedKey, saved.isEmpty() ? QVariant() : QVariant(saved));
}

void DockStore::setCinnamonPanelSaved(const QString &saved)
{
    if (saved == m_cinnamonPanelSaved) {
        return;
    }
    m_cinnamonPanelSaved = saved;
    writeProgramKey(kCinnamonSavedKey, saved.isEmpty() ? QVariant() : QVariant(saved));
}

void DockStore::setStartWithSession(bool start)
{
    if (start == m_startWithSession) {
        return;
    }
    m_startWithSession = start;
    if (m_writable) {
        QSettings settings(m_filePath, QSettings::IniFormat);
        settings.setValue(kStartKey, m_startWithSession);
        settings.sync();
        DockSettings::writeAutostart(m_autostartPath, m_execPath, m_startWithSession);
    }
    // Every dock's object shows the same value.
    for (DockSettings *dock : std::as_const(m_docks)) {
        dock->setStartWithSession(m_startWithSession);
    }
    Q_EMIT startWithSessionChanged();
}

QObject *DockStore::addDock()
{
    if (!m_writable) {
        return nullptr;
    }
    const QStringList parts = partsInFile();
    const QString name = DockList::toAdd(inUse(), parts);
    if (name.isEmpty() || inUse().contains(name)) {
        return nullptr;
    }
    const bool cameBack = parts.contains(name);

    // Worked out before the new dock exists, so that it is not counted.
    bool bottomTaken = false;
    for (const DockSettings *dock : std::as_const(m_docks)) {
        if (dock->screen().isEmpty() && dock->edge() == QLatin1String("bottom")) {
            bottomTaken = true;
        }
    }

    DockSettings *dock = make(name);
    m_docks.append(dock);
    if (!cameBack && bottomTaken) {
        // A new dock goes where no dock is yet, if it can.
        dock->setEdge(QStringLiteral("top"));
    }
    if (!writeList()) {
        // Not saved, so not added: the dock would be gone at the next start.
        m_docks.removeAll(dock);
        // Setting its edge may have had it counted; it no longer is.
        workOutZones();
        return nullptr;
    }
    workOutZones();
    Q_EMIT docksChanged();
    return dock;
}

bool DockStore::mayRemove(QObject *dock) const
{
    const auto *settings = qobject_cast<DockSettings *>(dock);
    return m_writable && settings && m_docks.contains(const_cast<DockSettings *>(settings))
        && DockList::mayRemove(inUse(), settings->part());
}

bool DockStore::removeDock(QObject *dock)
{
    if (!m_writable || !mayRemove(dock)) {
        return false;
    }
    auto *settings = qobject_cast<DockSettings *>(dock);
    const qsizetype at = m_docks.indexOf(settings);
    m_docks.removeAll(settings);
    if (!writeList()) {
        // Not saved, so not removed.
        m_docks.insert(at, settings);
        return false;
    }
    // The object is kept, out of use, so that nothing still holding it is
    // left with a dead one. Where its window was is forgotten: if the dock
    // comes back, the screens may not be as they were.
    m_screens.remove(settings->part());
    m_depths.remove(settings->part());
    // What it last said about its stack goes too, so that a dock added again
    // later does not start out holding its old neighbours up.
    m_spans.remove(settings->part());
    m_activity.remove(settings->part());
    workOutZones();
    Q_EMIT docksChanged();
    return true;
}

void DockStore::reload()
{
    if (!QFileInfo::exists(m_filePath)) {
        // The file has gone while the program runs. It is put back whole from
        // what the program holds, so that the next change to one dock cannot
        // leave the others, or the list, out of it.
        writeEverything();
        return;
    }
    QStringList names;
    bool start = m_startWithSession;
    bool tray = m_trayIcon;
    bool hidePanel = m_hidePlasmaPanel;
    QString panelEdge = m_plasmaPanelEdge;
    bool checkUpdates = m_checkForUpdates;
    QString skipped = m_skippedUpdate;
    {
        const QSettings settings(m_filePath, QSettings::IniFormat);
        const bool hasList = settings.childGroups().contains(kListPart);
        names = hasList ? DockList::inUse(settings.value(kListKey).toStringList()) : DockList::inUse({});
        start = settings.value(kStartKey, true).toBool();
        tray = DockSettings::readYesNo(settings.value(kTrayKey).toString(), true);
        hidePanel = DockSettings::readYesNo(settings.value(kHidePanelKey).toString(), false);
        panelEdge = Wobbledock::PanelRules::cleanHideEdge(settings.value(kPanelEdgeKey).toString());
        // What the panels were is the program's own record, not a setting:
        // it is read back only to follow a hand edit that clears it.
        m_plasmaPanelSaved = settings.value(kPanelSavedKey).toString();
        m_cinnamonPanelSaved = settings.value(kCinnamonSavedKey).toString();
        checkUpdates = DockSettings::readYesNo(settings.value(kCheckUpdatesKey).toString(), true);
        skipped = settings.value(kSkippedUpdateKey).toString().trimmed();
    }

    bool changed = false;
    // Docks no longer listed go out of use; their parts stay in the file and
    // their objects stay alive. Docks newly listed come, and the order
    // follows the list.
    QList<DockSettings *> ordered;
    for (const QString &name : std::as_const(names)) {
        DockSettings *found = nullptr;
        for (DockSettings *dock : std::as_const(m_docks)) {
            if (dock->part() == name) {
                found = dock;
            }
        }
        if (found) {
            found->reload();
        } else {
            found = make(name);
        }
        ordered.append(found);
    }
    if (ordered != m_docks) {
        changed = true;
    }
    m_docks = ordered;
    workOutZones();
    if (changed) {
        Q_EMIT docksChanged();
    }

    if (start != m_startWithSession) {
        m_startWithSession = start;
        if (m_writable) {
            DockSettings::writeAutostart(m_autostartPath, m_execPath, m_startWithSession);
        }
        for (DockSettings *dock : std::as_const(m_docks)) {
            dock->setStartWithSession(m_startWithSession);
        }
        Q_EMIT startWithSessionChanged();
    }

    if (tray != m_trayIcon) {
        m_trayIcon = tray;
        Q_EMIT trayIconChanged();
    }
    if (hidePanel != m_hidePlasmaPanel) {
        m_hidePlasmaPanel = hidePanel;
        Q_EMIT hidePlasmaPanelChanged();
    }
    if (panelEdge != m_plasmaPanelEdge) {
        m_plasmaPanelEdge = panelEdge;
        Q_EMIT plasmaPanelEdgeChanged();
    }
    if (checkUpdates != m_checkForUpdates) {
        m_checkForUpdates = checkUpdates;
        Q_EMIT checkForUpdatesChanged();
    }
    if (skipped != m_skippedUpdate) {
        m_skippedUpdate = skipped;
        Q_EMIT skippedUpdateChanged();
    }
}

void DockStore::watchFile()
{
    if (m_watcher) {
        return;
    }
    m_watcher = new QFileSystemWatcher(this);
    m_watcher->addPath(m_filePath);
    // The folder is watched as well, for the moment between an editor
    // removing the old file and putting the new one in place.
    m_watcher->addPath(QFileInfo(m_filePath).absolutePath());

    // After every change the watch is taken off and put back: a file saved
    // by writing a new one over it is otherwise never seen to change again.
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
        reload();
    });
}
