/**
 * <summary>
 * Lets QML ask the person to choose a picture file, with the desktop's own
 * file chooser.
 * </summary>
 * <remarks>
 * Used for the three pictures a person may choose: a dock item's icon, a dock
 * item's background and the background of the menu of applications. The
 * chooser is a window of its own, never attached to the dock, since the dock
 * is a layer shell surface that an ordinary window cannot belong to. It does
 * not block: pick() returns at once and picked() arrives later, or never if
 * the chooser is closed without a choice. What is chosen is only reported
 * here; the settings clean the path and decide whether to keep it
 * (ItemImages.h).
 * </remarks>
 */
#pragma once

#include <QObject>
#include <QPointer>
#include <QString>
#include <QtQml/qqmlregistration.h>

class QFileDialog;

/**
 * <summary>QML element that opens a file chooser for pictures and reports the file chosen.</summary>
 * <remarks>One chooser at a time for each element: asking again while one is open brings that one forward with the new title. The caller keeps note of what the picture is for.</remarks>
 */
class ImagePicker : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    /** <summary>Whether this element's chooser is open now.</summary> */
    Q_PROPERTY(bool open READ isOpen NOTIFY openChanged)

public:
    /**
     * <summary>Creates the element with no chooser open.</summary>
     * <param name="parent">Usual QObject parent.</param>
     */
    explicit ImagePicker(QObject *parent = nullptr);
    /** <summary>Closes the chooser if it is still open, so none outlives whatever asked for it.</summary> */
    ~ImagePicker() override;

    /** <summary>The open property's value.</summary> <returns>True while the chooser is showing.</returns> */
    bool isOpen() const;

    /**
     * <summary>Opens the chooser, or brings it forward if it is already open.</summary>
     * <param name="title">The chooser's window title, saying what the picture is for.</param>
     * <remarks>It starts in the person's pictures folder and offers the kinds of picture this Qt can read, with every file as a second choice.</remarks>
     */
    Q_INVOKABLE void pick(const QString &title);

Q_SIGNALS:
    /**
     * <summary>A file was chosen.</summary>
     * <param name="path">Its absolute path. Not checked to be a picture that can be read.</param>
     */
    void picked(const QString &path);
    /** <summary>The chooser opened or closed.</summary> */
    void openChanged();

private:
    /** <summary>The chooser while it is open. It removes itself when closed.</summary> */
    QPointer<QFileDialog> m_dialog;
};
