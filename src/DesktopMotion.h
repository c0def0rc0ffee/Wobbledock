/**
 * <summary>
 * Whether the user has switched animations off for the whole desktop, so
 * that Wobbledock's swing can stay still for them too.
 * </summary>
 * <remarks>
 * Plasma records its animation speed in the user's kdeglobals file, group
 * "KDE", key "AnimationDurationFactor". Checked against Plasma 6.6 on 26th
 * November 2026: with the speed set to Instant the key is written as 0, and
 * at the default speed the key is not in the file at all, so 0 means off
 * and a missing key means on. The file is only ever read, never
 * written. It is read when asked, not watched: at start, and each time the
 * settings window opens.
 * </remarks>
 */
#pragma once

#include <QObject>
#include <QString>

/** <summary>The desktop's "animations off" state, for the dock and the settings window.</summary> */
class DesktopMotion : public QObject
{
    Q_OBJECT

    /** <summary>True when the desktop has animations switched off, as last read.</summary> */
    Q_PROPERTY(bool animationsOff READ animationsOff NOTIFY animationsOffChanged)

public:
    /**
     * <summary>Reads the state once from the given file.</summary>
     * <param name="filePath">The kdeglobals file to read. Need not exist.</param>
     * <param name="parent">Usual QObject parent.</param>
     */
    explicit DesktopMotion(const QString &filePath, QObject *parent = nullptr);

    /** <summary>The usual place for the file: kdeglobals in the user's configuration folder.</summary> */
    static QString defaultFilePath();

    /**
     * <summary>Whether a kdeglobals file says animations are off.</summary>
     * <param name="filePath">The file to read.</param>
     * <returns>
     * True only when the key is present and is a number equal to zero. A
     * missing file, a missing key, text that is not a number and any other
     * number all mean animations are on.
     * </returns>
     * <remarks>Errs towards "on": Wobbledock never stills its swing on a guess.</remarks>
     */
    static bool animationsOffIn(const QString &filePath);

    bool animationsOff() const { return m_off; }

    /** <summary>Reads the file again and announces a change if there is one.</summary> */
    Q_INVOKABLE void refresh();

Q_SIGNALS:
    /** <summary>The state changed between two reads.</summary> */
    void animationsOffChanged();

private:
    QString m_filePath;
    bool m_off = false;
};
