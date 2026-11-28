/**
 * <summary>Implementation of the filter that leaves out applications that are running but not pinned.</summary>
 * <remarks>See PinnedFilter.h.</remarks>
 */
#include "PinnedFilter.h"

#include <QMetaObject>
#include <QUrl>

PinnedFilter::PinnedFilter(QObject *parent)
    : QSortFilterProxyModel(parent)
{
    // One place for "the count may have changed", whatever the cause.
    const auto notify = [this]() {
        const int now = rowCount();
        if (now != m_lastCount) {
            m_lastCount = now;
            Q_EMIT countChanged();
        }
    };
    connect(this, &QAbstractItemModel::rowsInserted, this, notify);
    connect(this, &QAbstractItemModel::rowsRemoved, this, notify);
    connect(this, &QAbstractItemModel::modelReset, this, notify);
    connect(this, &QAbstractItemModel::layoutChanged, this, notify);
}

void PinnedFilter::setPinnedOnly(bool only)
{
    if (only == m_pinnedOnly) {
        return;
    }
    m_pinnedOnly = only;
    Q_EMIT pinnedOnlyChanged();
    refilter();
}

void PinnedFilter::setSourceModel(QAbstractItemModel *source)
{
    if (sourceModel()) {
        disconnect(sourceModel(), nullptr, this, SLOT(refilter()));
        disconnect(sourceModel(), &QAbstractItemModel::dataChanged, this, &PinnedFilter::sourceDataChanged);
    }
    m_isLauncherRole = -1;
    m_launcherUrlRole = -1;
    if (source) {
        const QHash<int, QByteArray> names = source->roleNames();
        m_isLauncherRole = names.key(QByteArrayLiteral("IsLauncher"), -1);
        m_launcherUrlRole = names.key(QByteArrayLiteral("LauncherUrlWithoutIcon"), -1);
        // By name, so this file needs nothing of the window list's own code.
        if (source->metaObject()->indexOfSignal("launcherListChanged()") >= 0) {
            connect(source, SIGNAL(launcherListChanged()), this, SLOT(refilter()));
        }
        connect(source, &QAbstractItemModel::dataChanged, this, &PinnedFilter::sourceDataChanged);
    }
    QSortFilterProxyModel::setSourceModel(source);
    refilter();
}

int PinnedFilter::sourceRow(int row) const
{
    const QModelIndex mapped = mapToSource(index(row, 0));
    return mapped.isValid() ? mapped.row() : -1;
}

int PinnedFilter::sourcePlace(int place) const
{
    const int rows = rowCount();
    if (rows <= 0) {
        return 0;
    }
    if (place >= rows) {
        return sourceRow(rows - 1) + 1;
    }
    return sourceRow(place < 0 ? 0 : place);
}

bool PinnedFilter::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{
    if (!m_pinnedOnly || sourceParent.isValid() || !sourceModel()) {
        return true;
    }
    if (m_isLauncherRole < 0 || m_launcherUrlRole < 0) {
        // Not a model this filter understands: hide nothing.
        return true;
    }
    const QModelIndex row = sourceModel()->index(sourceRow, 0, sourceParent);
    if (row.data(m_isLauncherRole).toBool()) {
        return true;
    }
    const QUrl launcher = row.data(m_launcherUrlRole).toUrl();
    if (launcher.isEmpty()) {
        // A window with no launcher address can never have been pinned.
        return false;
    }
    int position = -1;
    const bool asked = QMetaObject::invokeMethod(sourceModel(), "launcherPosition", Qt::DirectConnection, Q_RETURN_ARG(int, position),
                                                 Q_ARG(QUrl, launcher));
    // A source that cannot be asked hides nothing.
    return !asked || position != -1;
}

void PinnedFilter::sourceDataChanged(const QModelIndex &, const QModelIndex &, const QList<int> &roles)
{
    if (!m_pinnedOnly) {
        return;
    }
    if (roles.isEmpty() || roles.contains(m_isLauncherRole) || roles.contains(m_launcherUrlRole)) {
        refilter();
    }
}

void PinnedFilter::refilter()
{
    // Qt 6.10 replaced the older call, and warns about it; the program still
    // builds with 6.8.
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
    beginFilterChange();
    endFilterChange(QSortFilterProxyModel::Direction::Rows);
#else
    invalidateRowsFilter();
#endif
    const int now = rowCount();
    if (now != m_lastCount) {
        m_lastCount = now;
        Q_EMIT countChanged();
    }
}
