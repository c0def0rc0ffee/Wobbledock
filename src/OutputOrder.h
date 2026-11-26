/**
 * <summary>
 * Listens to Plasma's own ordering of the screens, so the dock can sit on
 * the screen the user has made first in System Settings.
 * </summary>
 * <remarks>
 * Qt's "primary screen" on Wayland is simply the first screen the
 * compositor announced, which is not the user's choice (measured on 26th
 * November 2026, see JOURNAL.md). Plasma publishes the real order through
 * its kde_output_order_v1 Wayland protocol, which any program may read.
 * This file is only built when the protocol description is installed; see
 * ScreenFollower for what happens without it.
 * </remarks>
 */
#pragma once

#include <QStringList>
#include <QtWaylandClient/QWaylandClientExtensionTemplate>

#include "qwayland-kde-output-order-v1.h"

/**
 * <summary>The compositor's list of screen names, most important first.</summary>
 * <remarks>
 * The list arrives as a burst of names followed by "done", and again each
 * time the user reorders or plugs screens. order() is only replaced on
 * "done", so a reader never sees half a list. Stays empty on a compositor
 * that does not offer the protocol.
 * </remarks>
 */
class OutputOrder : public QWaylandClientExtensionTemplate<OutputOrder>, public QtWayland::kde_output_order_v1
{
    Q_OBJECT

public:
    /**
     * <summary>Asks for version 1 of the protocol and binds it as soon as the compositor offers it.</summary>
     * <remarks>Binding is asynchronous: nothing has arrived when this returns. Wait for orderChanged.</remarks>
     */
    OutputOrder();
    /** <summary>Releases the protocol object, but only if it was ever bound.</summary> */
    ~OutputOrder() override;

    /** <summary>Screen names as the compositor last sent them, first priority first. Empty until the first "done".</summary> */
    QStringList order() const { return m_order; }

Q_SIGNALS:
    /** <summary>A complete new order has arrived.</summary> */
    void orderChanged();

protected:
    /** <summary>One screen name of the list being sent.</summary> */
    void kde_output_order_v1_output(const QString &output_name) override;
    /** <summary>The list is complete.</summary> */
    void kde_output_order_v1_done() override;

private:
    QStringList m_pending;
    QStringList m_order;
};
