/**
 * <summary>Implementation of the desktop "animations off" check.</summary>
 * <remarks>See DesktopMotion.h for where the setting lives and how sure that is.</remarks>
 */
#include "DesktopMotion.h"

#include <QFileInfo>
#include <QSettings>
#include <QStandardPaths>

DesktopMotion::DesktopMotion(const QString &filePath, QObject *parent)
    : QObject(parent)
    , m_filePath(filePath)
    , m_off(animationsOffIn(filePath))
{
}

QString DesktopMotion::defaultFilePath()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/kdeglobals");
}

bool DesktopMotion::animationsOffIn(const QString &filePath)
{
    if (!QFileInfo::exists(filePath)) {
        return false;
    }
    // Opened read only in effect: nothing is ever set, so nothing is written.
    const QSettings file(filePath, QSettings::IniFormat);
    const QVariant value = file.value(QStringLiteral("KDE/AnimationDurationFactor"));
    if (!value.isValid()) {
        return false;
    }
    bool ok = false;
    const double factor = value.toString().trimmed().toDouble(&ok);
    return ok && factor == 0.0;
}

void DesktopMotion::refresh()
{
    const bool off = animationsOffIn(m_filePath);
    if (off != m_off) {
        m_off = off;
        Q_EMIT animationsOffChanged();
    }
}
