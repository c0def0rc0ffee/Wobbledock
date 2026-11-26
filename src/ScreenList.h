/**
 * <summary>
 * The screens connected right now, for the settings window to offer as
 * choices.
 * </summary>
 * <remarks>
 * Each screen is given by the name the desktop reports, which is what the
 * "screen" setting stores, and a label a person can read. The list follows
 * screens being plugged in, unplugged and resized. It knows nothing about
 * which screen the dock is on or which one is saved; the settings window
 * adds the "first screen" choice and any saved screen that is not connected.
 * </remarks>
 */
#pragma once

#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

class QScreen;

/** <summary>A live list of connected screens, exposed to QML as ScreenList.</summary> */
class ScreenList : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    /**
     * <summary>One entry per connected screen, in the order Qt reports them.</summary>
     * <remarks>Each entry is a map with "name", the screen's name, and "label", the name followed by its size in pixels.</remarks>
     */
    Q_PROPERTY(QVariantList screens READ screens NOTIFY screensChanged)

public:
    /**
     * <summary>Builds the list and starts following changes.</summary>
     * <param name="parent">Usual QObject parent.</param>
     */
    explicit ScreenList(QObject *parent = nullptr);

    QVariantList screens() const { return m_screens; }

Q_SIGNALS:
    /** <summary>A screen was added, removed or resized.</summary> */
    void screensChanged();

private:
    /** <summary>Rebuilds the list from the screens connected now.</summary> */
    void refresh();
    /** <summary>Follows one screen's size, so its label stays right.</summary> */
    void watch(QScreen *screen);

    QVariantList m_screens;
};
