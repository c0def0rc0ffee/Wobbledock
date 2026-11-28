/**
 * <summary>
 * The two power buttons of the start button's menu: asks the desktop to show
 * its own "restart" or "shut down" confirmation screen.
 * </summary>
 * <remarks>
 * PLAN.md section 17.10. The dock never restarts or shuts anything down. It
 * sends one request to the desktop's log out service, and the desktop shows
 * its own screen, where the user confirms or cancels. The service that acts
 * without asking is never used.
 *
 * Which request a button stands for is worked out by a pure function, so it
 * is tested as text. Sending is refused outright while the environment holds
 * "WOBBLEDOCK_NO_POWER"; the development script and every test set it, so a
 * request can only ever leave an installed build, at a person's click.
 * </remarks>
 */
#pragma once

#include <functional>

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

/**
 * <summary>What QML uses for the menu's power row.</summary>
 * <remarks>Holds only whether the desktop's service was there when last looked for.</remarks>
 */
class SessionActions : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    /** <summary>Whether the desktop's log out service was there when refresh() last looked. The power row is shown only when it was.</summary> */
    Q_PROPERTY(bool available READ available NOTIFY availableChanged)

public:
    /** <summary>One request to the desktop, as the four names that address it.</summary> */
    struct Call {
        /** <summary>The service's name on the session bus.</summary> */
        QString service;
        /** <summary>The object's path.</summary> */
        QString path;
        /** <summary>The interface's name.</summary> */
        QString interface;
        /** <summary>The method's name.</summary> */
        QString method;

        /** <summary>Whether this names a request at all. An unknown action gives one that does not.</summary> */
        bool isValid() const { return !method.isEmpty(); }
    };

    /** <summary>What carries a request to the desktop. Returns whether it was handed over.</summary> */
    using Sender = std::function<bool(const Call &call)>;

    /**
     * <summary>Replaces what carries a request to the desktop.</summary>
     * <param name="sender">Called in place of the session bus for every request this object sends.</param>
     * <remarks>For tests, which put a recorder here so that the path past the switch can be exercised without anything reaching the desktop.</remarks>
     */
    void setSender(Sender sender);

    /**
     * <summary>Creates the object. Nothing is looked for until refresh() is called.</summary>
     * <param name="parent">Usual QObject parent.</param>
     */
    explicit SessionActions(QObject *parent = nullptr);

    bool available() const { return m_available; }

    /**
     * <summary>The request an action stands for.</summary>
     * <param name="action">"restart" or "shutDown", exactly.</param>
     * <returns>The desktop's request that shows the matching confirmation screen, or one that is not valid for any other word.</returns>
     * <remarks>Pure. Only requests that ask the user first are ever returned.</remarks>
     */
    static Call callFor(const QString &action);

    /**
     * <summary>Whether this process may send a request at all.</summary>
     * <returns>False while the environment holds "WOBBLEDOCK_NO_POWER", whatever its value.</returns>
     */
    static bool sendingAllowed();

    /**
     * <summary>Looks whether the desktop's log out service is there, without starting it.</summary>
     * <remarks>It counts as there when it is running or when the session can start it on request.</remarks>
     */
    Q_INVOKABLE void refresh();

    /**
     * <summary>Asks the desktop to show its confirmation screen for an action.</summary>
     * <param name="action">"restart" or "shutDown".</param>
     * <returns>True when the request was sent; false for an unknown action, or when sending is not allowed, in which case one line in the log says what would have been sent.</returns>
     * <remarks>Does not wait for an answer: what happens next is between the user and the desktop's own screen.</remarks>
     */
    Q_INVOKABLE bool request(const QString &action);

Q_SIGNALS:
    /** <summary>Whether the service is there changed.</summary> */
    void availableChanged();

private:
    bool m_available = false;
    Sender m_sender;
};
