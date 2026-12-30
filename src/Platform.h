/**
 * <summary>
 * What the program knows about where it is running: the kind of session,
 * the desktop, what this build carries, and which of the desktop's services
 * answered. Exposed to QML as the singleton Platform.
 * </summary>
 * <remarks>
 * PLAN.md section 25.3. The session is Qt's platform name, decided when the
 * program starts and never by a build flag alone: a Plasma build carries both
 * the Wayland and the X11 code and uses whichever the session is. What is
 * true of a whole build (BuildKind, what was compiled in) is a build fact.
 * Nothing is cached: every answer is worked out afresh each time it is asked,
 * from Qt's platform name, the environment or the bus, which are all cheap to
 * read. Only the bus check can change while the program runs.
 * </remarks>
 */
#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

/** <summary>Facts about the running session and this build.</summary> */
class Platform : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    /** <summary>True on Wayland, where the layer shell places the docks.</summary> */
    Q_PROPERTY(bool wayland READ wayland CONSTANT)
    /** <summary>True on X11, where the dock places itself and reads the window list itself.</summary> */
    Q_PROPERTY(bool x11 READ x11 CONSTANT)
    /** <summary>True when the desktop is Plasma, by XDG_CURRENT_DESKTOP.</summary> */
    Q_PROPERTY(bool kde READ kde CONSTANT)
    /** <summary>True when the desktop is Cinnamon, by XDG_CURRENT_DESKTOP.</summary> */
    Q_PROPERTY(bool cinnamon READ cinnamon CONSTANT)
    /** <summary>Whether Plasma's task manager QML module was compiled in and is used for the window list.</summary> */
    Q_PROPERTY(bool kdeTasks READ kdeTasks CONSTANT)
    /** <summary>"plasma" or "x11": which release files belong to this build.</summary> */
    Q_PROPERTY(QString buildKind READ buildKind CONSTANT)

public:
    /** <summary>Creates the object. QML makes the one it uses through create().</summary> <param name="parent">Usual QObject parent.</param> */
    explicit Platform(QObject *parent = nullptr);

    /**
     * <summary>The one object QML uses, shared with C++.</summary>
     * <returns>The program's Platform, made on first use and owned by the application.</returns>
     */
    static Platform *instance();

    /**
     * <summary>What QML's singleton machinery calls.</summary>
     * <param name="qml">The engine asking.</param>
     * <param name="js">Its script engine.</param>
     * <returns>instance(), with C++ ownership so the engine never deletes it.</returns>
     */
    static Platform *create(QQmlEngine *qml, QJSEngine *js);

    /** <summary>Whether the session is Wayland.</summary> <returns>True when Qt's platform name starts with "wayland".</returns> */
    bool wayland() const;
    /** <summary>Whether the session is X11.</summary> <returns>True when Qt's platform name is "xcb" and this build carries the X11 code.</returns> */
    bool x11() const;
    /** <summary>Whether the desktop is Plasma.</summary> <returns>DesktopRules::isKde of the desktop's names, or true when no desktop is named, as before 3.5.0.</returns> */
    bool kde() const;
    /** <summary>Whether the desktop is Cinnamon.</summary> <returns>DesktopRules::isCinnamon of the desktop's names.</returns> */
    bool cinnamon() const;
    /** <summary>The desktop's names, from XDG_CURRENT_DESKTOP.</summary> <returns>Such as ("X-Cinnamon"). Empty when the variable is not set.</returns> */
    QStringList desktopNames() const;
    /**
     * <summary>Whether the window list comes from Plasma's task manager module.</summary>
     * <returns>True when the build found the module at configure time and the session is not X11 with this build's own X11 code. Whether the module is still installed at run time is found out by loading it, in TaskSource.qml.</returns>
     * <remarks>On X11 our own model is used even on Plasma when this build has it, so there is one X11 path to test, not two.</remarks>
     */
    bool kdeTasks() const;
    /** <summary>Which kind of build this is.</summary> <returns>"plasma" or "x11".</returns> */
    QString buildKind() const;

    /**
     * <summary>Whether a name is owned on the session bus right now.</summary>
     * <param name="service">A bus name such as "org.kde.KWin".</param>
     * <returns>True when the bus says it has an owner. False when there is no session bus.</returns>
     */
    Q_INVOKABLE bool hasService(const QString &service) const;

    /**
     * <summary>A new window list for X11, as a QObject QML can use like the task manager's model.</summary>
     * <param name="parent">Its parent, which owns it.</param>
     * <returns>An X11Tasks object, or null when this build has no X11 code or the session is not X11.</returns>
     */
    Q_INVOKABLE QObject *newX11Tasks(QObject *parent) const;
};
