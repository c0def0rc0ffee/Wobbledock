/**
 * <summary>
 * Lets the dock's QML ask whether a drag from another program names an
 * installed application, and if so which launcher to pin.
 * </summary>
 * <remarks>
 * No decision is made here. The rule is LauncherList::dropCandidates and
 * LauncherList::resolveDrop (PLAN.md section 16.9), which are tested by
 * themselves; this class only supplies what those two are deliberately not
 * given: the application folders and the Desktop folder of the session it
 * runs in.
 * </remarks>
 */
#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

/**
 * <summary>What QML uses to turn the addresses a drag carries into a launcher address.</summary>
 * <remarks>Holds no state. One object in the dock is enough.</remarks>
 */
class LauncherDrop : public QObject
{
    Q_OBJECT
    QML_ELEMENT

public:
    /**
     * <summary>Creates the object.</summary>
     * <param name="parent">Usual QObject parent.</param>
     */
    explicit LauncherDrop(QObject *parent = nullptr);

    /**
     * <summary>Finds the installed application a drag stands for.</summary>
     * <param name="addresses">The addresses the drag carries, in order, as text.</param>
     * <returns>
     * "applications:" followed by a launcher file name, or an empty string
     * when the drag names nothing that may be pinned and is to be declined.
     * </returns>
     * <remarks>
     * Reads the disk: at most one small launcher file per address. Call it
     * when a drag enters and again when it is dropped, not on every move.
     * </remarks>
     */
    Q_INVOKABLE QString launcherFor(const QStringList &addresses) const;

    /**
     * <summary>The folders an installed application's launcher file may be in.</summary>
     * <returns>
     * The session's own application folders in its order of precedence,
     * followed by the system wide Flatpak and Snap application folders when
     * the session's list does not already hold them.
     * </returns>
     */
    static QStringList applicationFolders();
};
