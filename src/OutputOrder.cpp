/**
 * <summary>Implementation of the Plasma screen order listener.</summary>
 * <remarks>See OutputOrder.h.</remarks>
 */
#include "OutputOrder.h"

OutputOrder::OutputOrder()
    : QWaylandClientExtensionTemplate<OutputOrder>(1)
{
    initialize();
}

OutputOrder::~OutputOrder()
{
    if (isInitialized()) {
        destroy();
    }
}

void OutputOrder::kde_output_order_v1_output(const QString &output_name)
{
    m_pending.append(output_name);
}

void OutputOrder::kde_output_order_v1_done()
{
    m_order = m_pending;
    m_pending.clear();
    Q_EMIT orderChanged();
}
