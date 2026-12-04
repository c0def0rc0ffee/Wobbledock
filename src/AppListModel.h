/**
 * <summary>
 * The list of applications as the start button's menu shows it: the groups
 * that have something in them, and the applications of the group chosen.
 * </summary>
 * <remarks>
 * PLAN.md section 17.9. All the decisions about what is an application and
 * which group it is in are AppList's, which is tested by itself; this class
 * reads the folders, keeps the result, filters it by the chosen group and
 * starts an application when asked. It reads the disk only in reload().
 * </remarks>
 */
#pragma once

#include "AppList.h"

#include <QAbstractListModel>
#include <QList>
#include <QString>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

/**
 * <summary>What QML uses for the menu: a list model of the chosen group's applications, and the groups on offer.</summary>
 * <remarks>
 * Empty until reload() is called. The three "where to look" properties are
 * empty by default, which means the session's own: its application folders,
 * its language and its search path. Tests set them to something of their own.
 * </remarks>
 */
class AppListModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT

    /** <summary>The groups on offer, by their AppList names: "All Applications" first, then every group that has at least one application, in AppList's order.</summary> */
    Q_PROPERTY(QStringList groups READ groups NOTIFY groupsChanged)
    /** <summary>The group whose applications the model lists. "All Applications" unless set. A name that is not on offer lists nothing.</summary> */
    Q_PROPERTY(QString group READ group WRITE setGroup NOTIFY groupChanged)
    /** <summary>The number of applications listed.</summary> */
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    /** <summary>What has been typed in the search box. While anything is left of it once the ends are cut, the model lists the matches from every group, best first, and the chosen group is set aside.</summary> */
    Q_PROPERTY(QString searchText READ searchText WRITE setSearchText NOTIFY searchTextChanged)
    /** <summary>Whether a search is under way, which is whenever the search text is more than white space.</summary> */
    Q_PROPERTY(bool searching READ searching NOTIFY searchingChanged)
    /** <summary>The application folders to read, in order of precedence. Empty means the session's own.</summary> */
    Q_PROPERTY(QStringList folders MEMBER m_folders)
    /** <summary>The language for names, such as "en_GB". Empty means the session's own.</summary> */
    Q_PROPERTY(QString language MEMBER m_language)
    /** <summary>The folders programs are looked for in. Empty means the session's own search path.</summary> */
    Q_PROPERTY(QStringList searchPath MEMBER m_searchPath)

public:
    /** <summary>The roles a row offers to QML, by these names.</summary> */
    enum Roles {
        /** <summary>The name to show.</summary> */
        NameRole = Qt::UserRole + 1,
        /** <summary>The icon: a theme name, an absolute path, or empty.</summary> */
        IconRole,
        /** <summary>The launcher file's path.</summary> */
        PathRole,
        /** <summary>The launcher file's name.</summary> */
        IdRole,
        /** <summary>The launcher file as a "file:" address, fully encoded, which is what a drag to the dock carries.</summary> */
        UrlRole,
    };

    /** <summary>The name of the group that holds every application.</summary> */
    static QString allGroup();

    /**
     * <summary>Creates an empty model.</summary>
     * <param name="parent">Usual QObject parent.</param>
     */
    explicit AppListModel(QObject *parent = nullptr);

    QStringList groups() const { return m_groups; }
    QString group() const { return m_group; }
    /**
     * <summary>Chooses the group to list.</summary>
     * <param name="group">A group name from "groups".</param>
     */
    void setGroup(const QString &group);
    int count() const { return static_cast<int>(m_shown.size()); }
    QString searchText() const { return m_searchText; }
    /**
     * <summary>Sets what has been typed in the search box and lists the matches.</summary>
     * <param name="text">The text as typed. Empty, or white space only, ends the search and lists the chosen group again.</param>
     */
    void setSearchText(const QString &text);
    bool searching() const { return !m_searchText.trimmed().isEmpty(); }

    /**
     * <summary>The number of applications listed.</summary>
     * <param name="parent">Unused; the model is flat.</param>
     * <returns>The row count, or 0 for any valid parent.</returns>
     */
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    /**
     * <summary>One value of one application.</summary>
     * <param name="index">The row.</param>
     * <param name="role">One of Roles, or the display role for the name.</param>
     * <returns>The value, or nothing for a row or role that does not exist.</returns>
     */
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    /** <summary>The role names QML uses: "name", "icon", "path", "id" and "url".</summary> */
    QHash<int, QByteArray> roleNames() const override;

    /**
     * <summary>Reads the application folders again and rebuilds the groups and the list.</summary>
     * <remarks>The chosen group is kept. Reads the disk: one small file per application.</remarks>
     */
    Q_INVOKABLE void reload();

    /**
     * <summary>Starts the application in a row.</summary>
     * <param name="row">A row of the list as it is now.</param>
     * <returns>True when a start was handed to the desktop's tool; false for a row that does not exist or when no tool is installed.</returns>
     * <remarks>The tool is looked for, and run from, the search path in use. It is given the dock's environment less the dock's own "WOBBLEDOCK_" switches.</remarks>
     */
    Q_INVOKABLE bool start(int row);

Q_SIGNALS:
    /** <summary>The groups on offer changed.</summary> */
    void groupsChanged();
    /** <summary>The chosen group changed.</summary> */
    void groupChanged();
    /** <summary>The number of applications listed changed.</summary> */
    void countChanged();
    /** <summary>The search text changed.</summary> */
    void searchTextChanged();
    /** <summary>A search began or ended.</summary> */
    void searchingChanged();

private:
    /** <summary>Rebuilds the listed applications from everything read: the matches when a search is under way, else the chosen group.</summary> */
    void applyGroup();
    /** <summary>The search path in use: the one set, or the session's.</summary> */
    QStringList searchPathInUse() const;

    QStringList m_folders;
    QString m_language;
    QStringList m_searchPath;
    QList<AppList::Entry> m_all;
    QList<AppList::Entry> m_shown;
    QStringList m_groups;
    QString m_group;
    QString m_searchText;
};
