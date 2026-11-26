/**
 * <summary>
 * Lets QML show icons from the user's installed icon theme by name, as
 * "image://themeicon/NAME".
 * </summary>
 * <remarks>
 * No longer built: IconItem took over in milestone 1, and this file is kept
 * only as a record. The icons shown on the dock all come from the theme the
 * desktop is already using; the one piece of artwork the product ships is
 * its own application icon. A name the theme does not have
 * falls back to a standard placeholder, so a missing icon never leaves a
 * hole in the dock (PLAN.md section 4).
 * </remarks>
 */
#pragma once

#include <QQuickImageProvider>

/**
 * <summary>Image provider that looks an icon name up in the current icon theme.</summary>
 * <remarks>
 * The id may also be an absolute file path, which desktop entries sometimes
 * give in place of a name. The pixmap is rendered at the size QML asks for
 * through sourceSize, so ask for the largest size the icon will ever be
 * drawn at and let the scene graph scale it down.
 * </remarks>
 */
class ThemeIconProvider : public QQuickImageProvider
{
public:
    /** <summary>Registers as a pixmap provider. The QML engine takes ownership once it is added.</summary> */
    ThemeIconProvider();

    /**
     * <summary>Renders one icon.</summary>
     * <param name="id">Icon name, or an absolute path to an image file.</param>
     * <param name="size">Set to the size actually produced.</param>
     * <param name="requestedSize">Size asked for by QML. Invalid means use the default.</param>
     * <returns>The icon, or the placeholder icon when the name is unknown.</returns>
     */
    QPixmap requestPixmap(const QString &id, QSize *size, const QSize &requestedSize) override;

    /** <summary>Name of the standard icon used when one cannot be found.</summary> */
    static QString placeholderName();
};
