/**
 * <summary>
 * Stands between the desktop's window list and the dock and, when asked,
 * leaves out every application that is running but not pinned.
 * </summary>
 * <remarks>
 * PLAN.md section 16.10. Everything in the dock that counts rows (the strip's
 * width, the zoom, drag to reorder, the gap for a drop) counts the rows of
 * this model, so a row left out here is left out everywhere at once. The
 * order of the rows is never changed. Whether a row is pinned is asked of the
 * window list itself, through its own "launcherPosition", so the answer is
 * the same one the right click menu uses.
 * </remarks>
 */
#pragma once

#include <QSortFilterProxyModel>
#include <QtQml/qqmlregistration.h>

/**
 * <summary>A filter over the window list: every row, or pinned applications only.</summary>
 * <remarks>
 * The source model must give its roles the names "IsLauncher" and
 * "LauncherUrlWithoutIcon" and have an invokable
 * "int launcherPosition(QUrl)" that answers -1 for an application that is
 * not pinned. If it also has a "launcherListChanged()" signal the filter is
 * applied again whenever that fires. A source without these lets every row
 * through.
 * </remarks>
 */
class PinnedFilter : public QSortFilterProxyModel
{
    Q_OBJECT
    QML_ELEMENT

    /** <summary>When true, only pinned applications have rows. When false, every row of the source passes.</summary> */
    Q_PROPERTY(bool pinnedOnly READ pinnedOnly WRITE setPinnedOnly NOTIFY pinnedOnlyChanged)
    /** <summary>The number of rows that pass.</summary> */
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    /**
     * <summary>Creates a filter that lets every row through.</summary>
     * <param name="parent">Usual QObject parent.</param>
     */
    explicit PinnedFilter(QObject *parent = nullptr);

    bool pinnedOnly() const { return m_pinnedOnly; }
    /**
     * <summary>Switches between every row and pinned applications only.</summary>
     * <param name="only">True for pinned applications only.</param>
     */
    void setPinnedOnly(bool only);

    int count() const { return rowCount(); }

    /**
     * <summary>Sets the model to filter and finds the roles and the signal it needs there.</summary>
     * <param name="source">The window list, or any model shaped like it.</param>
     */
    void setSourceModel(QAbstractItemModel *source) override;

    /**
     * <summary>Turns one of this model's row numbers into the source's.</summary>
     * <param name="row">A row number of this model.</param>
     * <returns>The same row's number in the source, or -1 when there is no such row.</returns>
     */
    Q_INVOKABLE int sourceRow(int row) const;

    /**
     * <summary>Turns a place between this model's rows into a place between the source's.</summary>
     * <param name="place">0 for before the first row, up to the row count for after the last.</param>
     * <returns>
     * The source row number that place stands before: the source row of the
     * row at that place, or one past the source row of the last row for the
     * place after it. 0 when this model has no rows.
     * </returns>
     */
    Q_INVOKABLE int sourcePlace(int place) const;

Q_SIGNALS:
    /** <summary>The choice between every row and pinned only changed.</summary> */
    void pinnedOnlyChanged();
    /** <summary>The number of rows that pass changed.</summary> */
    void countChanged();

protected:
    /**
     * <summary>Decides whether one row of the source passes.</summary>
     * <param name="sourceRow">The row's number in the source.</param>
     * <param name="sourceParent">The row's parent in the source. Rows below the top level always pass.</param>
     * <returns>True when every row passes, when the row is a bare launcher, or when its application is pinned.</returns>
     */
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;

private Q_SLOTS:
    /** <summary>Applies the filter again. Called when the source's list of pinned applications changes.</summary> */
    void refilter();
    /**
     * <summary>Applies the filter again when a row's launcher flag or launcher address changes.</summary>
     * <param name="topLeft">First changed cell. Not used.</param>
     * <param name="bottomRight">Last changed cell. Not used.</param>
     * <param name="roles">The roles that changed; empty means any of them may have.</param>
     * <remarks>Qt's own filter only watches one role for changes, and neither of these two is it.</remarks>
     */
    void sourceDataChanged(const QModelIndex &topLeft, const QModelIndex &bottomRight, const QList<int> &roles);

private:
    bool m_pinnedOnly = false;
    int m_isLauncherRole = -1;
    int m_launcherUrlRole = -1;
    int m_lastCount = 0;
};
