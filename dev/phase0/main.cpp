/**
 * <summary>
 * Entry point of the phase 0 proof (PLAN.md section 6). Shows one layer
 * shell surface, reports what the KDE task model can see, and offers a
 * right click menu, so the three risky assumptions are settled by
 * observation before the dock itself is written.
 * </summary>
 * <remarks>
 * Made on 26th November 2026, when the product had an earlier name; the
 * names in it were changed along with everything else when the product was
 * renamed, so it still builds.
 * Throwaway evidence, never packaged. All results are printed as lines
 * starting "PHASE0" so the run script can pick them out. The window list
 * only arrives if KWin has matched this binary's real path to an installed
 * launcher entry that asks for it; dev/run-phase0.sh installs that entry.
 * </remarks>
 */
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

/**
 * <summary>Runs the proof until it quits by menu or by timer.</summary>
 * <param name="argc">Argument count from the system.</param>
 * <param name="argv">Arguments from the system. Only "auto-quit" is understood.</param>
 * <returns>0 on a normal quit, 2 when the QML failed to load.</returns>
 * <remarks>
 * The auto quit value is handed to QML as a context property named
 * autoQuitSeconds, which Phase0.qml reads without declaring it.
 * </remarks>
 */
int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("wobbledock-phase0"));
    // Must equal the launcher entry's file name without ".desktop".
    QGuiApplication::setDesktopFileName(QStringLiteral("wobbledock-phase0"));

    QCommandLineParser parser;
    parser.addHelpOption();
    const QCommandLineOption autoQuit(QStringLiteral("auto-quit"),
                                      QStringLiteral("Report and quit after this many seconds. 0 stays open until Quit is chosen."),
                                      QStringLiteral("seconds"), QStringLiteral("0"));
    parser.addOption(autoQuit);
    parser.process(app);

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("autoQuitSeconds"), parser.value(autoQuit).toInt());
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app, [] { QCoreApplication::exit(2); },
                     Qt::QueuedConnection);
    engine.loadFromModule("WobbledockPhase0", "Phase0");

    qInfo("PHASE0 platform=%s", qPrintable(QGuiApplication::platformName()));
    return app.exec();
}
