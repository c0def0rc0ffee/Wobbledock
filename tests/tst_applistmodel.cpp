/**
 * <summary>Unit tests for AppListModel, the menu's list of applications.</summary>
 * <remarks>
 * Written from PLAN.md section 17.9. The model is given folders, a language
 * and a search path of the test's own, in a temporary place, so nothing of
 * the machine it runs on is read. No application is ever started: where
 * starting is tested, the tool that would do it is a stand in script that
 * only writes down what it was given.
 * </remarks>
 */
#include <QtTest>

#include "AppListModel.h"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>

/** <summary>Tests for AppListModel.</summary> */
class TstAppListModel : public QObject
{
    Q_OBJECT

    /**
     * <summary>Writes one launcher file.</summary>
     * <param name="path">Where to write it; its folder is made if needed.</param>
     * <param name="name">The application's name.</param>
     * <param name="categories">Its categories, semicolon separated, or empty for none.</param>
     * <returns>True when the file was written.</returns>
     */
    static bool writeApp(const QString &path, const QString &name, const QString &categories)
    {
        QDir().mkpath(QFileInfo(path).absolutePath());
        QFile f(path);
        if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate))
            return false;
        QByteArray text = "[Desktop Entry]\nType=Application\nExec=tool\nIcon=tool-icon\nName=" + name.toUtf8() + "\n";
        if (!categories.isEmpty())
            text += "Categories=" + categories.toUtf8() + "\n";
        return f.write(text) == text.size();
    }

    /**
     * <summary>Makes a model that reads one folder and nothing of the session.</summary>
     * <param name="model">The model to set up.</param>
     * <param name="folder">The application folder to read.</param>
     */
    static void aim(AppListModel &model, const QString &folder)
    {
        model.setProperty("folders", QStringList{folder});
        model.setProperty("language", QStringLiteral("en_GB"));
        model.setProperty("searchPath", QStringList{folder});
    }

    /**
     * <summary>The names the model lists, in order.</summary>
     * <param name="model">The model.</param>
     * <returns>The value of the name role for every row.</returns>
     */
    static QStringList names(const AppListModel &model)
    {
        QStringList out;
        for (int i = 0; i < model.rowCount(); ++i)
            out.append(model.data(model.index(i), AppListModel::NameRole).toString());
        return out;
    }

    /**
     * <summary>Fills a folder with five applications across three groups, one of them in two.</summary>
     * <param name="dir">The folder.</param>
     */
    static void fill(const QString &dir)
    {
        QVERIFY(writeApp(dir + QStringLiteral("/paint.desktop"), QStringLiteral("Paint"), QStringLiteral("Graphics;")));
        QVERIFY(writeApp(dir + QStringLiteral("/chess.desktop"), QStringLiteral("chess"), QStringLiteral("Game;")));
        QVERIFY(writeApp(dir + QStringLiteral("/browser.desktop"), QStringLiteral("Browser"), QStringLiteral("Network;")));
        QVERIFY(writeApp(dir + QStringLiteral("/viewer.desktop"), QStringLiteral("Viewer"), QStringLiteral("Graphics;Network;")));
        QVERIFY(writeApp(dir + QStringLiteral("/oddity.desktop"), QStringLiteral("Oddity"), QString()));
    }

private Q_SLOTS:
    /** <summary>Before the first reload the model is empty and the chosen group is "All Applications".</summary> */
    void emptyUntilReloaded()
    {
        AppListModel model;
        QCOMPARE(model.rowCount(), 0);
        QCOMPARE(model.count(), 0);
        QVERIFY(model.groups().isEmpty());
        QCOMPARE(model.group(), QStringLiteral("All Applications"));
        QCOMPARE(AppListModel::allGroup(), QStringLiteral("All Applications"));
    }

    /** <summary>After a reload: every application, sorted without regard to case, and only the groups that hold something, "All Applications" first and the rest in the rule's order.</summary> */
    void reloadGivesAllAndTheGroupsInUse()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        fill(tmp.path());
        AppListModel model;
        aim(model, tmp.path());
        QSignalSpy groups(&model, &AppListModel::groupsChanged);
        QSignalSpy counts(&model, &AppListModel::countChanged);
        model.reload();
        QCOMPARE(names(model), (QStringList{QStringLiteral("Browser"), QStringLiteral("chess"), QStringLiteral("Oddity"),
                                            QStringLiteral("Paint"), QStringLiteral("Viewer")}));
        QCOMPARE(model.groups(), (QStringList{QStringLiteral("All Applications"), QStringLiteral("Games"), QStringLiteral("Graphics"),
                                              QStringLiteral("Internet"), QStringLiteral("Other")}));
        QCOMPARE(model.count(), 5);
        QCOMPARE(groups.count(), 1);
        QCOMPARE(counts.count(), 1);
    }

    /** <summary>Choosing a group lists only its applications; one in two groups shows in both.</summary> */
    void choosingAGroupFilters()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        fill(tmp.path());
        AppListModel model;
        aim(model, tmp.path());
        model.reload();
        QSignalSpy chosen(&model, &AppListModel::groupChanged);
        model.setGroup(QStringLiteral("Graphics"));
        QCOMPARE(names(model), (QStringList{QStringLiteral("Paint"), QStringLiteral("Viewer")}));
        model.setGroup(QStringLiteral("Internet"));
        QCOMPARE(names(model), (QStringList{QStringLiteral("Browser"), QStringLiteral("Viewer")}));
        model.setGroup(QStringLiteral("Other"));
        QCOMPARE(names(model), QStringList{QStringLiteral("Oddity")});
        model.setGroup(QStringLiteral("Other"));
        QCOMPARE(chosen.count(), 3);
        model.setGroup(QStringLiteral("All Applications"));
        QCOMPARE(model.count(), 5);
    }

    /** <summary>A group that is not on offer lists nothing, and choosing it is not an error.</summary> */
    void unknownGroupListsNothing()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        fill(tmp.path());
        AppListModel model;
        aim(model, tmp.path());
        model.reload();
        model.setGroup(QStringLiteral("Office"));
        QCOMPARE(model.count(), 0);
        model.setGroup(QStringLiteral("No Such Group"));
        QCOMPARE(model.count(), 0);
    }

    /** <summary>Every role of a row: name, icon, path and id, and the name again as the display role.</summary> */
    void rolesOfARow()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QVERIFY(writeApp(tmp.filePath(QStringLiteral("paint.desktop")), QStringLiteral("Paint"), QStringLiteral("Graphics;")));
        AppListModel model;
        aim(model, tmp.path());
        model.reload();
        const QModelIndex row = model.index(0);
        QCOMPARE(model.data(row, AppListModel::NameRole).toString(), QStringLiteral("Paint"));
        QCOMPARE(model.data(row, Qt::DisplayRole).toString(), QStringLiteral("Paint"));
        QCOMPARE(model.data(row, AppListModel::IconRole).toString(), QStringLiteral("tool-icon"));
        QCOMPARE(model.data(row, AppListModel::IdRole).toString(), QStringLiteral("paint.desktop"));
        QCOMPARE(model.data(row, AppListModel::PathRole).toString(), QDir::cleanPath(tmp.path()) + QStringLiteral("/paint.desktop"));
        QVERIFY(!model.data(model.index(1), AppListModel::NameRole).isValid());
        const QHash<int, QByteArray> roles = model.roleNames();
        QCOMPARE(roles.value(AppListModel::NameRole), QByteArray("name"));
        QCOMPARE(roles.value(AppListModel::IconRole), QByteArray("icon"));
        QCOMPARE(roles.value(AppListModel::PathRole), QByteArray("path"));
        QCOMPARE(roles.value(AppListModel::IdRole), QByteArray("id"));
    }

    /** <summary>A reload picks up an application that was added and drops one that was removed; a group that empties goes, one that fills comes, and the chosen group is kept.</summary> */
    void reloadFollowsTheDisk()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        fill(tmp.path());
        AppListModel model;
        aim(model, tmp.path());
        model.reload();
        model.setGroup(QStringLiteral("Graphics"));
        QVERIFY(QFile::remove(tmp.filePath(QStringLiteral("chess.desktop"))));
        QVERIFY(writeApp(tmp.filePath(QStringLiteral("sheet.desktop")), QStringLiteral("Sheet"), QStringLiteral("Office;")));
        QVERIFY(writeApp(tmp.filePath(QStringLiteral("draw.desktop")), QStringLiteral("Draw"), QStringLiteral("Graphics;")));
        QSignalSpy groups(&model, &AppListModel::groupsChanged);
        model.reload();
        QCOMPARE(model.group(), QStringLiteral("Graphics"));
        QCOMPARE(names(model), (QStringList{QStringLiteral("Draw"), QStringLiteral("Paint"), QStringLiteral("Viewer")}));
        QCOMPARE(model.groups(), (QStringList{QStringLiteral("All Applications"), QStringLiteral("Graphics"), QStringLiteral("Internet"),
                                              QStringLiteral("Office"), QStringLiteral("Other")}));
        QCOMPARE(groups.count(), 1);
        // The same disk read again changes nothing and announces nothing.
        model.reload();
        QCOMPARE(groups.count(), 1);
    }

    /** <summary>The language set on the model reaches the names.</summary> */
    void languageIsUsed()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QFile f(tmp.filePath(QStringLiteral("colour.desktop")));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("[Desktop Entry]\nType=Application\nExec=tool\nName=Color Picker\nName[en_GB]=Colour Picker\n");
        f.close();
        AppListModel model;
        aim(model, tmp.path());
        model.reload();
        QCOMPARE(names(model), QStringList{QStringLiteral("Colour Picker")});
        model.setProperty("language", QStringLiteral("fr_FR"));
        model.reload();
        QCOMPARE(names(model), QStringList{QStringLiteral("Color Picker")});
    }

    /** <summary>The search path set on the model decides whether a program an entry depends on counts as installed.</summary> */
    void searchPathIsUsed()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString apps = tmp.filePath(QStringLiteral("apps"));
        const QString bin = tmp.filePath(QStringLiteral("bin"));
        QVERIFY(QDir().mkpath(apps));
        QVERIFY(QDir().mkpath(bin));
        QFile f(apps + QStringLiteral("/needs.desktop"));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("[Desktop Entry]\nType=Application\nExec=helper\nTryExec=helper\nName=Needs Helper\n");
        f.close();
        AppListModel model;
        model.setProperty("folders", QStringList{apps});
        model.setProperty("language", QStringLiteral("en_GB"));
        model.setProperty("searchPath", QStringList{bin});
        model.reload();
        QCOMPARE(model.count(), 0);
        QFile tool(bin + QStringLiteral("/helper"));
        QVERIFY(tool.open(QIODevice::WriteOnly));
        tool.write("#!/bin/sh\n");
        tool.close();
        QVERIFY(QFile::setPermissions(bin + QStringLiteral("/helper"),
                                      QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner));
        model.reload();
        QCOMPARE(model.count(), 1);
    }

    /** <summary>Asking to start a row that does not exist is refused and starts nothing.</summary> */
    void startRefusesARowThatIsNotThere()
    {
        AppListModel model;
        QVERIFY(!model.start(0));
        QVERIFY(!model.start(-1));
    }

    /** <summary>Choosing a group resets the list once and announces the new count; choosing one with the same number of applications resets without announcing a count.</summary> */
    void choosingAGroupAnnouncesItself()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        fill(tmp.path());
        AppListModel model;
        aim(model, tmp.path());
        model.reload();
        QSignalSpy resets(&model, &QAbstractItemModel::modelReset);
        QSignalSpy counts(&model, &AppListModel::countChanged);
        model.setGroup(QStringLiteral("Graphics"));
        QCOMPARE(resets.count(), 1);
        QCOMPARE(counts.count(), 1);
        model.setGroup(QStringLiteral("Internet"));
        QCOMPARE(resets.count(), 2);
        QCOMPARE(counts.count(), 1);
    }

    /** <summary>When the chosen group empties on a reload it is no longer on offer and the list is empty, though the choice is kept.</summary> */
    void chosenGroupThatVanishesListsNothing()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        fill(tmp.path());
        AppListModel model;
        aim(model, tmp.path());
        model.reload();
        model.setGroup(QStringLiteral("Games"));
        QCOMPARE(model.count(), 1);
        QVERIFY(QFile::remove(tmp.filePath(QStringLiteral("chess.desktop"))));
        model.reload();
        QCOMPARE(model.group(), QStringLiteral("Games"));
        QCOMPARE(model.count(), 0);
        QVERIFY(!model.groups().contains(QStringLiteral("Games")));
    }

    /**
     * <summary>Starting a row runs the tool found on the model's own search path, with "exec" and the launcher file's path, and without the dock's own switches in its environment.</summary>
     * <remarks>The tool here is a stand in script that only writes down what it was given. No application is started.</remarks>
     */
    void startRunsTheToolFromTheSearchPath()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString apps = tmp.filePath(QStringLiteral("my apps"));
        const QString bin = tmp.filePath(QStringLiteral("bin"));
        const QString record = tmp.filePath(QStringLiteral("record.txt"));
        QVERIFY(QDir().mkpath(bin));
        QVERIFY(writeApp(apps + QStringLiteral("/paint.desktop"), QStringLiteral("Paint"), QStringLiteral("Graphics;")));
        QFile tool(bin + QStringLiteral("/kioclient"));
        QVERIFY(tool.open(QIODevice::WriteOnly));
        tool.write("#!/bin/sh\n{ printf 'ARG=%s\\n' \"$@\"; printf 'SWITCH=%s\\n' \"${WOBBLEDOCK_TEST_SWITCH:-none}\"; "
                   "printf 'KEPT=%s\\n' \"${TST_APPLISTMODEL_KEPT:-none}\"; } > \"$TST_APPLISTMODEL_RECORD.part\"\n"
                   "mv \"$TST_APPLISTMODEL_RECORD.part\" \"$TST_APPLISTMODEL_RECORD\"\n");
        tool.close();
        QVERIFY(QFile::setPermissions(bin + QStringLiteral("/kioclient"),
                                      QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner));
        qputenv("TST_APPLISTMODEL_RECORD", record.toLocal8Bit());
        qputenv("TST_APPLISTMODEL_KEPT", "yes");
        qputenv("WOBBLEDOCK_TEST_SWITCH", "leaked");

        AppListModel model;
        model.setProperty("folders", QStringList{apps});
        model.setProperty("language", QStringLiteral("en_GB"));
        model.setProperty("searchPath", QStringList{bin});
        model.reload();
        QCOMPARE(model.count(), 1);
        QVERIFY(model.start(0));
        QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(record), 5000);
        QFile f(record);
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QList<QByteArray> lines = f.readAll().trimmed().split('\n');
        qunsetenv("WOBBLEDOCK_TEST_SWITCH");
        QCOMPARE(lines.size(), 4);
        QCOMPARE(lines.at(0), QByteArray("ARG=exec"));
        QCOMPARE(lines.at(1), QByteArray("ARG=") + (QDir::cleanPath(apps) + QStringLiteral("/paint.desktop")).toLocal8Bit());
        QCOMPARE(lines.at(2), QByteArray("SWITCH=none"));
        QCOMPARE(lines.at(3), QByteArray("KEPT=yes"));
    }

    /** <summary>With no tool on the search path nothing is run and the start is reported as not made.</summary> */
    void startWithNoToolIsRefused()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString apps = tmp.filePath(QStringLiteral("apps"));
        const QString empty = tmp.filePath(QStringLiteral("empty"));
        QVERIFY(QDir().mkpath(empty));
        QVERIFY(writeApp(apps + QStringLiteral("/paint.desktop"), QStringLiteral("Paint"), QStringLiteral("Graphics;")));
        AppListModel model;
        model.setProperty("folders", QStringList{apps});
        model.setProperty("language", QStringLiteral("en_GB"));
        model.setProperty("searchPath", QStringList{empty});
        model.reload();
        QCOMPARE(model.count(), 1);
        QTest::ignoreMessage(QtWarningMsg, "wobbledock: no tool to start an application with was found");
        QVERIFY(!model.start(0));
    }

    /** <summary>Typing in the search lists the matches from every group, best first, whatever group was chosen; clearing it brings the chosen group back (PLAN.md section 17.10).</summary> */
    void searchTextListsMatches()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        fill(tmp.path());
        QVERIFY(writeApp(tmp.filePath(QStringLiteral("repaint.desktop")), QStringLiteral("Repaint Tool"), QStringLiteral("Graphics;")));
        AppListModel model;
        aim(model, tmp.path());
        model.reload();
        model.setGroup(QStringLiteral("Games"));
        QCOMPARE(model.searching(), false);
        QSignalSpy searching(&model, &AppListModel::searchingChanged);
        QSignalSpy text(&model, &AppListModel::searchTextChanged);
        model.setSearchText(QStringLiteral("pai"));
        QCOMPARE(model.searching(), true);
        // "Paint" starts with it; "Repaint Tool" only holds it.
        QCOMPARE(names(model), (QStringList{QStringLiteral("Paint"), QStringLiteral("Repaint Tool")}));
        model.setSearchText(QStringLiteral("pain"));
        QCOMPARE(searching.count(), 1);
        QCOMPARE(text.count(), 2);
        model.setSearchText(QStringLiteral("no such thing"));
        QCOMPARE(model.count(), 0);
        QCOMPARE(model.searching(), true);
        model.setSearchText(QString());
        QCOMPARE(model.searching(), false);
        QCOMPARE(searching.count(), 2);
        QCOMPARE(model.group(), QStringLiteral("Games"));
        QCOMPARE(names(model), QStringList{QStringLiteral("chess")});
    }

    /** <summary>White space alone is not a search, and the same text set twice announces nothing.</summary> */
    void searchTextOfSpacesIsNoSearch()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        fill(tmp.path());
        AppListModel model;
        aim(model, tmp.path());
        model.reload();
        QSignalSpy searching(&model, &AppListModel::searchingChanged);
        QSignalSpy text(&model, &AppListModel::searchTextChanged);
        model.setSearchText(QStringLiteral("   "));
        QCOMPARE(model.searching(), false);
        QCOMPARE(model.count(), 5);
        QCOMPARE(searching.count(), 0);
        QCOMPARE(text.count(), 1);
        model.setSearchText(QStringLiteral("   "));
        QCOMPARE(text.count(), 1);
    }

    /** <summary>A search finds an application by its kind and by a keyword, and a reload while searching keeps the search.</summary> */
    void searchUsesKindAndKeywordsAndSurvivesReload()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QFile f(tmp.filePath(QStringLiteral("surf.desktop")));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("[Desktop Entry]\nType=Application\nExec=tool\nName=Surf\nGenericName=Web Browser\nKeywords=internet;pages;\n");
        f.close();
        QVERIFY(writeApp(tmp.filePath(QStringLiteral("paint.desktop")), QStringLiteral("Paint"), QStringLiteral("Graphics;")));
        AppListModel model;
        aim(model, tmp.path());
        model.reload();
        model.setSearchText(QStringLiteral("browser"));
        QCOMPARE(names(model), QStringList{QStringLiteral("Surf")});
        model.setSearchText(QStringLiteral("PAGES"));
        QCOMPARE(names(model), QStringList{QStringLiteral("Surf")});
        QVERIFY(writeApp(tmp.filePath(QStringLiteral("pager.desktop")), QStringLiteral("Pages Maker"), QStringLiteral("Office;")));
        model.reload();
        QCOMPARE(model.searchText(), QStringLiteral("PAGES"));
        QCOMPARE(names(model), (QStringList{QStringLiteral("Pages Maker"), QStringLiteral("Surf")}));
    }
};

QTEST_APPLESS_MAIN(TstAppListModel)
#include "tst_applistmodel.moc"
