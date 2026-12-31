/**
 * <summary>
 * Entry point of Wobbledock: starts Qt, reads the command line, opens the
 * settings, loads the docks and, when asked, measures the first of them.
 * </summary>
 * <remarks>
 * Runs at most once per session, however many docks it shows. On the first
 * start under the present name it copies the user's settings across from where they lived under the
 * product's earlier name. It then hands the settings file to a store, which
 * owns it, watches it and knows which docks are in use, and loads Root, which
 * makes one window for each of them. It asks the desktop for the application icon by name, for the settings
 * window's title bar; showing that icon needs Qt's SVG image plugin, which
 * is why the package depends on it. Eight options exist only for measuring and testing and are
 * harmless otherwise: "demo-sweep" moves a pretend pointer back and forth
 * along the dock so the zoom can be timed with nobody at the mouse,
 * "quit-after" ends the program after a number of seconds, "report" prints
 * how many rows the dock holds, as counts only and never names, "verbose"
 * logs menu and drag events, "demo-menu" opens the menu by itself for a
 * screenshot, "demo-drag" drags the first icon two places along and back
 * with pretend mouse events (sendMouse, rowCentre and queueDrag below),
 * leaving the order as it found it, "demo-reveal" pretends a touch on the
 * screen edge so autohide can be shown in a screenshot, and "demo-settings"
 * opens the settings window at start and has it save a picture of itself.
 * One more is for the updater: "wait-for-lock" makes a newly installed copy,
 * started by the old one as it quits, wait up to fifteen seconds for the old
 * one to let go of the one-dock-per-session lock instead of leaving at once.
 * Three environment variables read in this file do the same kind of job:
 * WOBBLEDOCK_SETTINGS_FILE points the dock at another settings file,
 * WOBBLEDOCK_KDEGLOBALS points the "animations off" check at another file,
 * and WOBBLEDOCK_NO_AUTOSTART stops the dock registering to start at login;
 * WOBBLEDOCK_VERBOSE_PANEL logs what is done to Plasma's panel. It also
 * makes the program's tray icon and the follower of the option that moves
 * Plasma's panel out of the way. Another, WOBBLEDOCK_FRAMELOG, is read elsewhere and switches on the frame
 * timing report, and two more, WOBBLEDOCK_UPDATE_FEED and
 * WOBBLEDOCK_UPDATE_TRUST, are read by the updater and point it at a test
 * server on this machine (Updater.h). Since 3.4.0 it makes the updater,
 * which holds back any quit while an install is under way (Updater.h). The version falls back to "dev" when the build did not
 * define WOBBLEDOCK_VERSION.
 * </remarks>
 */
#include "DesktopMotion.h"
#include "DockSettings.h"
#include "DockStore.h"
#include "FrameMeter.h"
#include "CinnamonPanel.h"
#include "PlasmaPanel.h"
#include "ProgramTray.h"
#include "QuitPrompt.h"
#include "ScreenFollower.h"
#include "Surfaces.h"
#include "Updater.h"

#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QDir>
#include <QFileInfo>
#include <QApplication>
#include <QIcon>
#include <QLockFile>
#include <QMouseEvent>
#include <QPointF>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>

#ifndef WOBBLEDOCK_VERSION
#define WOBBLEDOCK_VERSION "dev"
#endif

namespace {

/**
 * <summary>Sends one pretend left button mouse event to the dock window.</summary>
 * <param name="window">The dock window.</param>
 * <param name="type">Press, move or release.</param>
 * <param name="pos">Position in window coordinates.</param>
 */
void sendMouse(QQuickWindow *window, QEvent::Type type, const QPointF &pos)
{
    const bool release = type == QEvent::MouseButtonRelease;
    const bool move = type == QEvent::MouseMove;
    QMouseEvent event(type, pos, window->mapToGlobal(pos), move ? Qt::NoButton : Qt::LeftButton,
                      release ? Qt::NoButton : Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(window, &event);
}

/**
 * <summary>Asks the dock where a row's icon is.</summary>
 * <param name="dock">The Dock item, found by its object name.</param>
 * <param name="row">Row number.</param>
 * <returns>The middle of that row's icon at rest, in window coordinates.</returns>
 */
QPointF rowCentre(QObject *dock, int row)
{
    QVariant result;
    QMetaObject::invokeMethod(dock, "rowCentre", Q_RETURN_ARG(QVariant, result), Q_ARG(QVariant, row));
    return result.toPointF();
}

/**
 * <summary>Drags one row onto another with pretend mouse events, in small steps over about a second.</summary>
 * <param name="window">The dock window.</param>
 * <param name="dock">The Dock item.</param>
 * <param name="from">Row to pick up.</param>
 * <param name="to">Row to drop it on.</param>
 * <param name="startMs">Delay before the press, so two drags can be queued one after the other.</param>
 * <remarks>
 * Proves the drag wiring inside the program. It does not prove that the
 * compositor delivers a real drag the same way; only a person can.
 * </remarks>
 */
void queueDrag(QQuickWindow *window, QObject *dock, int from, int to, int startMs)
{
    constexpr int steps = 20;
    constexpr int stepMs = 40;
    QTimer::singleShot(startMs, window, [=] { sendMouse(window, QEvent::MouseButtonPress, rowCentre(dock, from)); });
    for (int i = 1; i <= steps; ++i) {
        QTimer::singleShot(startMs + i * stepMs, window, [=] {
            // The start point is taken once per step from where the row was
            // at rest; the end point likewise. Rows keep their places at
            // rest, so these do not drift while the drag runs.
            const QPointF a = rowCentre(dock, from);
            const QPointF b = rowCentre(dock, to);
            sendMouse(window, QEvent::MouseMove, a + (b - a) * (double(i) / steps));
        });
    }
    QTimer::singleShot(startMs + (steps + 2) * stepMs, window, [=] { sendMouse(window, QEvent::MouseButtonRelease, rowCentre(dock, to)); });
}

} // namespace

/**
 * <summary>Starts the dock and runs until it quits.</summary>
 * <param name="argc">Argument count from the system.</param>
 * <param name="argv">Arguments from the system. See the options added below.</param>
 * <returns>
 * 0 on a normal quit, and also when another dock is already running in
 * this session, in which case this one leaves at once. 2 when the QML
 * failed to load or its root object is not a window, which means a broken
 * build and not a user error.
 * </returns>
 * <remarks>
 * The ScreenFollower and FrameMeter are given the application as parent and
 * are never deleted by hand; they go when the application does.
 * </remarks>
 */
int main(int argc, char *argv[])
{
    // A widgets application, not only a graphical one, for the tray icon's
    // menu, which KDE's tray item draws with widgets. Nothing else uses them.
    QApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("wobbledock"));
    QGuiApplication::setApplicationVersion(QStringLiteral(WOBBLEDOCK_VERSION));
    // Must equal the installed launcher entry's file name without ".desktop".
    // KWin uses that entry to decide whether this program may see the
    // window list (PLAN.md section 5.5).
    QGuiApplication::setDesktopFileName(QStringLiteral("wobbledock"));
    // For the settings window's title bar. Found by name in the desktop's icon
    // folders, where the installers put it; if it is not installed the window
    // simply has no icon.
    QGuiApplication::setWindowIcon(QIcon::fromTheme(QStringLiteral("wobbledock")));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("An animated application dock."));
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption demoSweep(QStringLiteral("demo-sweep"),
                                       QStringLiteral("Move a pretend pointer along the dock for this many seconds, then quit. For measuring."),
                                       QStringLiteral("seconds"), QStringLiteral("0"));
    const QCommandLineOption quitAfter(QStringLiteral("quit-after"), QStringLiteral("Quit after this many seconds. For measuring."),
                                       QStringLiteral("seconds"), QStringLiteral("0"));
    const QCommandLineOption report(QStringLiteral("report"),
                                    QStringLiteral("Print how many rows, running applications and launchers the dock holds. Counts only."));
    parser.addOption(demoSweep);
    parser.addOption(quitAfter);
    const QCommandLineOption verbose(QStringLiteral("verbose"),
                                     QStringLiteral("Log menu and drag events with their positions. For testing."));
    const QCommandLineOption demoMenu(QStringLiteral("demo-menu"),
                                      QStringLiteral("Open the menu on the first icon shortly after start. For checking in a screenshot."));
    const QCommandLineOption demoDrag(QStringLiteral("demo-drag"),
                                      QStringLiteral("Drag the first icon two places along and back with pretend mouse events. "
                                                     "The order ends as it began. For testing, and for a dock on the bottom or "
                                                     "top edge only: it aims by the dock's own measurements, which on a side "
                                                     "edge are not the window's."));
    parser.addOption(report);
    parser.addOption(verbose);
    parser.addOption(demoMenu);
    const QCommandLineOption demoReveal(QStringLiteral("demo-reveal"),
                                        QStringLiteral("Pretend the pointer rests on the screen edge from 4 to 6 seconds after start. For testing autohide."));
    const QCommandLineOption demoSettings(QStringLiteral("demo-settings"),
                                          QStringLiteral("Open the settings window at start and save a picture of it to this file. For testing."),
                                          QStringLiteral("file"));
    parser.addOption(demoDrag);
    parser.addOption(demoReveal);
    parser.addOption(demoSettings);
    const QCommandLineOption waitForLock(QStringLiteral("wait-for-lock"),
                                         QStringLiteral("Wait up to fifteen seconds for a running dock to quit, instead of leaving at once. "
                                                        "Used by the updater to start the new version."));
    parser.addOption(waitForLock);
    parser.process(app);

    // One dock per session. The lock lives in the session's runtime folder,
    // which the system clears at logout, and a lock left by a crashed dock
    // is recognised as stale and taken over.
    QString runtimeDir = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (runtimeDir.isEmpty()) {
        runtimeDir = QDir::tempPath();
    }
    QLockFile instanceLock(runtimeDir + QStringLiteral("/wobbledock.lock"));
    instanceLock.setStaleLockTime(0);
    if (!instanceLock.tryLock(parser.isSet(waitForLock) ? 15000 : 0)) {
        qInfo("wobbledock: already running, nothing to do");
        return 0;
    }

    // WOBBLEDOCK_NO_AUTOSTART keeps a development build from registering itself
    // to start at login; dev/run.sh sets it.
    const QString autostartPath = qEnvironmentVariableIsSet("WOBBLEDOCK_NO_AUTOSTART") ? QString() : DockSettings::defaultAutostartPath();
    // WOBBLEDOCK_SETTINGS_FILE points the dock at another settings file, so that
    // tests and screenshots never touch the user's own.
    const QString settingsPath = qEnvironmentVariableIsSet("WOBBLEDOCK_SETTINGS_FILE") ? qEnvironmentVariable("WOBBLEDOCK_SETTINGS_FILE")
                                                                                     : DockSettings::defaultFilePath();
    // The product used to have another name. On the first start under this
    // one, the user's settings are copied across from where they used to be.
    // Never when a test has pointed the dock at a settings file of its own.
    if (!qEnvironmentVariableIsSet("WOBBLEDOCK_SETTINGS_FILE")
        && DockSettings::carryOver(DockSettings::defaultFilePath(), DockSettings::legacyFilePath())) {
        qInfo("wobbledock: settings carried over from the earlier name");
    }
    // The store owns the settings file and knows which docks are in use
    // (PLAN.md section 19.9). A file from before several docks is read as it
    // stands, means one dock, and is copied aside before anything is written
    // to it.
    DockStore store(settingsPath, autostartPath, QFileInfo(QCoreApplication::applicationFilePath()).canonicalFilePath());
    store.watchFile();
    if (!store.writable()) {
        qWarning("wobbledock: settings are shown as they are and changes will not be saved this time");
    }
    // Gives each dock's window a screen follower of its own.
    Surfaces surfaces;

    // The program's own tray icon, while the option is on, and Plasma's
    // main panel moved out of the way, while that option is on. The panel
    // is put back on a normal quit; a program stopped without quitting
    // leaves it for the next start to deal with (PlasmaPanel.h).
    ProgramTray tray(&store);
    PlasmaPanel panel(&store, qEnvironmentVariableIsSet("WOBBLEDOCK_VERBOSE_PANEL"));
    panel.start();
    QObject::connect(&app, &QCoreApplication::aboutToQuit, &panel, &PlasmaPanel::putBackNow);
    // The same option on Cinnamon. Each does nothing on the other's desktop.
    CinnamonPanel cinnamonPanel(&store, qEnvironmentVariableIsSet("WOBBLEDOCK_VERBOSE_PANEL"));
    cinnamonPanel.start();
    QObject::connect(&app, &QCoreApplication::aboutToQuit, &cinnamonPanel, &CinnamonPanel::putBackNow);
    // Both Quit entries, the tray's here and each dock's through QML, ask
    // first (QuitPrompt.h). Only its Quit button ends the program.
    QuitPrompt quitPrompt;
    QObject::connect(&tray, &ProgramTray::quitRequested, &quitPrompt, &QuitPrompt::ask);

    // Looks for a new version once a day while the option is on, and
    // installs it when asked (PLAN.md section 24).
    Updater updater(&store, QFileInfo(QCoreApplication::applicationFilePath()).canonicalFilePath(), QStringLiteral(WOBBLEDOCK_VERSION));
    tray.setUpdater(&updater);

    // WOBBLEDOCK_KDEGLOBALS points the animations check at another file, for the
    // same reason WOBBLEDOCK_SETTINGS_FILE exists.
    DesktopMotion motion(qEnvironmentVariableIsSet("WOBBLEDOCK_KDEGLOBALS") ? qEnvironmentVariable("WOBBLEDOCK_KDEGLOBALS")
                                                                         : DesktopMotion::defaultFilePath());

    QQmlApplicationEngine engine;
    engine.setInitialProperties({
        {QStringLiteral("demoSweepSeconds"), parser.value(demoSweep).toInt()},
        {QStringLiteral("quitAfterSeconds"), parser.value(quitAfter).toInt()},
        {QStringLiteral("reportCounts"), parser.isSet(report)},
        {QStringLiteral("verbose"), parser.isSet(verbose)},
        {QStringLiteral("demoMenu"), parser.isSet(demoMenu)},
        {QStringLiteral("demoReveal"), parser.isSet(demoReveal)},
        {QStringLiteral("demoSettings"), parser.value(demoSettings)},
        {QStringLiteral("store"), QVariant::fromValue<QObject *>(&store)},
        {QStringLiteral("surfaces"), QVariant::fromValue<QObject *>(&surfaces)},
        {QStringLiteral("motion"), QVariant::fromValue<QObject *>(&motion)},
        {QStringLiteral("tray"), QVariant::fromValue<QObject *>(&tray)},
        {QStringLiteral("quitPrompt"), QVariant::fromValue<QObject *>(&quitPrompt)},
        {QStringLiteral("updater"), QVariant::fromValue<QObject *>(&updater)},
    });
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app, [] { QCoreApplication::exit(2); },
                     Qt::QueuedConnection);
    // Root makes one window for each dock in use. Each window is created
    // hidden and hands itself to Surfaces, whose follower shows it once it
    // knows which screen the dock belongs on.
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    engine.loadFromModule("Wobbledock", "Root");
#else
    // Qt 6.4 has no loadFromModule (PLAN.md section 25). The module's files
    // sit under the resource prefix src/CMakeLists.txt states, which is the
    // same place later Qt versions put them.
    engine.addImportPath(QStringLiteral("qrc:/qt/qml"));
    engine.load(QUrl(QStringLiteral("qrc:/qt/qml/Wobbledock/qml/Root.qml")));
#endif

    // The options for measuring and for pictures act on the first dock.
    QQuickWindow *window = engine.rootObjects().isEmpty() ? nullptr : surfaces.first();
    if (!window) {
        return 2;
    }

    if (parser.isSet(demoDrag)) {
        if (QObject *dock = window->findChild<QObject *>(QStringLiteral("dock"))) {
            // Out and back, so the user's order is left as it was.
            queueDrag(window, dock, 0, 2, 2500);
            queueDrag(window, dock, 2, 0, 4500);
        }
    }

    if (FrameMeter::wanted()) {
        auto *meter = new FrameMeter(window, &app);
        QObject::connect(&app, &QCoreApplication::aboutToQuit, meter, &FrameMeter::report);
    }

    updater.start();
    return app.exec();
}
