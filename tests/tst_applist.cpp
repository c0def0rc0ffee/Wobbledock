/**
 * <summary>Unit tests for the list rule in src/AppList.h.</summary>
 * <remarks>
 * Written from the list rule (plan section 17.7) alone. AppList::entryFromText
 * and AppList::groupOrder are pure. AppList::programInstalled and
 * AppList::entriesInFolders read the disk, so their tests build real folders,
 * files and links inside a temporary folder. Cases the rule is silent on are
 * deliberately not tested.
 * </remarks>
 */
#include <QtTest>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>

#include <functional>
#include <optional>

#include "AppList.h"

namespace
{
/** <summary>The largest file size, in bytes, that entriesInFolders still reads.</summary> */
constexpr qint64 kLimit = 1024 * 1024;

/** <summary>The three keys every kept entry needs, as lines of text.</summary> */
const QString kStd = QStringLiteral("Type=Application\nName=Editor\nExec=editor\n");

/** <summary>A test that says every program is installed.</summary> */
const AppList::InstalledTest kYes = [](const QString &) { return true; };

/** <summary>A test that says no program is installed.</summary> */
const AppList::InstalledTest kNo = [](const QString &) { return false; };
} // namespace

/** <summary>Tests for the list rule.</summary> */
class TstAppList : public QObject
{
    Q_OBJECT

private:
    /**
     * <summary>Wraps lines in the desktop entry group header.</summary>
     * <param name="body">The lines of the group.</param>
     * <returns>The full text.</returns>
     */
    static QString group(const QString &body) { return QStringLiteral("[Desktop Entry]\n") + body; }

    /**
     * <summary>Reads text with the always installed test.</summary>
     * <param name="text">The launcher file text.</param>
     * <param name="language">The session language.</param>
     * <returns>The entry, or nothing.</returns>
     */
    static std::optional<AppList::Entry> parse(const QString &text, const QString &language = QString())
    {
        return AppList::entryFromText(text, QStringLiteral("editor.desktop"), QStringLiteral("/usr/share/applications/editor.desktop"),
                                      language, kYes);
    }

    /**
     * <summary>Says whether the standard keys plus extra lines give an entry.</summary>
     * <param name="extra">Extra lines added after the standard keys.</param>
     * <returns>True when an entry results.</returns>
     */
    static bool kept(const QString &extra) { return parse(group(kStd + extra)).has_value(); }

    /**
     * <summary>Gives the groups of a standard entry with the given Categories value.</summary>
     * <param name="categories">The Categories value, or null for no Categories key.</param>
     * <returns>The groups, empty if the entry was left out.</returns>
     */
    static QStringList groupsOf(const QString &categories)
    {
        const QString extra = categories.isNull() ? QString() : QStringLiteral("Categories=") + categories + QLatin1Char('\n');
        const auto e = parse(group(kStd + extra));
        return e ? e->groups : QStringList{QStringLiteral("LEFT OUT")};
    }

    /**
     * <summary>Gives the name of an entry made from a group body with a language.</summary>
     * <param name="body">The group lines after the header.</param>
     * <param name="language">The session language.</param>
     * <returns>The name, or the word MISSING when no entry resulted.</returns>
     */
    static QString nameOf(const QString &body, const QString &language)
    {
        const auto e = parse(group(QStringLiteral("Type=Application\nExec=editor\n") + body), language);
        return e ? e->name : QStringLiteral("MISSING");
    }

    /**
     * <summary>Writes a file, making its folder first.</summary>
     * <param name="path">The absolute path.</param>
     * <param name="data">The bytes to write.</param>
     * <returns>True when the file was written.</returns>
     */
    static bool writeFile(const QString &path, const QByteArray &data)
    {
        QDir().mkpath(QFileInfo(path).absolutePath());
        QFile f(path);
        if (!f.open(QIODevice::WriteOnly))
            return false;
        return f.write(data) == data.size();
    }

    /**
     * <summary>Writes a launcher file with a name.</summary>
     * <param name="path">The absolute path.</param>
     * <param name="name">The Name value.</param>
     * <returns>True when written.</returns>
     */
    static bool writeEntry(const QString &path, const QString &name)
    {
        return writeFile(path, group(QStringLiteral("Type=Application\nExec=editor\nName=") + name + QLatin1Char('\n')).toUtf8());
    }

    /**
     * <summary>Writes a program file with or without the executable permission.</summary>
     * <param name="path">The absolute path.</param>
     * <param name="runnable">True to make it executable.</param>
     * <returns>True when written and the permissions set.</returns>
     */
    static bool writeProgram(const QString &path, bool runnable)
    {
        if (!writeFile(path, "#!/bin/sh\n"))
            return false;
        QFileDevice::Permissions p = QFileDevice::ReadOwner | QFileDevice::WriteOwner;
        if (runnable)
            p |= QFileDevice::ExeOwner;
        return QFile::setPermissions(path, p);
    }

    /**
     * <summary>Makes a valid entry padded with a comment line to an exact size.</summary>
     * <param name="size">The wanted size in bytes.</param>
     * <returns>The file contents.</returns>
     */
    static QByteArray paddedEntry(qint64 size)
    {
        QByteArray data = group(kStd).toUtf8();
        data += "#";
        data += QByteArray(static_cast<qsizetype>(size - data.size() - 1), 'x');
        data += "\n";
        return data;
    }

    /**
     * <summary>Lists the ids of a result.</summary>
     * <param name="list">The entries.</param>
     * <returns>The ids in order.</returns>
     */
    static QStringList ids(const QList<AppList::Entry> &list)
    {
        QStringList out;
        for (const AppList::Entry &e : list)
            out << e.id;
        return out;
    }

    /**
     * <summary>Lists the names of a result.</summary>
     * <param name="list">The entries.</param>
     * <returns>The names in order.</returns>
     */
    static QStringList names(const QList<AppList::Entry> &list)
    {
        QStringList out;
        for (const AppList::Entry &e : list)
            out << e.name;
        return out;
    }

private Q_SLOTS:
    /** <summary>The twelve group names come in the order shown.</summary> */
    void groupOrderIsTheTwelveNames()
    {
        const QStringList want{QStringLiteral("Development"), QStringLiteral("Education"), QStringLiteral("Games"),
                               QStringLiteral("Graphics"),    QStringLiteral("Help"),      QStringLiteral("Internet"),
                               QStringLiteral("Multimedia"),  QStringLiteral("Office"),    QStringLiteral("Science and Maths"),
                               QStringLiteral("System"),      QStringLiteral("Utilities"), QStringLiteral("Other")};
        QCOMPARE(AppList::groupOrder(), want);
    }

    /** <summary>A plain valid text gives an entry with every field set.</summary> */
    void plainEntryGivesAllFields()
    {
        const auto e = parse(group(kStd + QStringLiteral("Icon=editor-icon\nCategories=Utility;\n")));
        QVERIFY(e.has_value());
        QCOMPARE(e->id, QStringLiteral("editor.desktop"));
        QCOMPARE(e->path, QStringLiteral("/usr/share/applications/editor.desktop"));
        QCOMPARE(e->name, QStringLiteral("Editor"));
        QCOMPARE(e->icon, QStringLiteral("editor-icon"));
        QCOMPARE(e->groups, QStringList{QStringLiteral("Utilities")});
    }

    /** <summary>The id and path are copied into the entry exactly as given.</summary> */
    void idAndPathAreCopiedAsGiven()
    {
        const auto e = AppList::entryFromText(group(kStd), QStringLiteral("Odd Id.desktop"), QStringLiteral("some/relative path/x"),
                                              QString(), kYes);
        QVERIFY(e.has_value());
        QCOMPARE(e->id, QStringLiteral("Odd Id.desktop"));
        QCOMPARE(e->path, QStringLiteral("some/relative path/x"));
    }

    /** <summary>Step 2 point 1: Type must be Application.</summary> */
    void leftOutWhenTypeIsNotApplication()
    {
        QVERIFY(kept(QString()));
        QVERIFY(!parse(group(QStringLiteral("Type=Directory\nName=Editor\nExec=editor\n"))).has_value());
        QVERIFY(!parse(group(QStringLiteral("Type=Link\nName=Editor\nExec=editor\n"))).has_value());
    }

    /** <summary>Step 2 point 2: NoDisplay true or Hidden true leaves the entry out, other values do not.</summary> */
    void leftOutWhenNoDisplayOrHiddenIsTrue()
    {
        QVERIFY(!kept(QStringLiteral("NoDisplay=true\n")));
        QVERIFY(!kept(QStringLiteral("Hidden=true\n")));
        QVERIFY(kept(QStringLiteral("NoDisplay=false\n")));
        QVERIFY(kept(QStringLiteral("Hidden=false\n")));
        QVERIFY(kept(QStringLiteral("NoDisplay=True\n")));
        QVERIFY(kept(QStringLiteral("Hidden=TRUE\n")));
        QVERIFY(kept(QStringLiteral("NoDisplay=1\n")));
        QVERIFY(kept(QStringLiteral("Hidden=yes\n")));
        QVERIFY(kept(QStringLiteral("NoDisplay=truex\n")));
    }

    /** <summary>Step 2 point 3: OnlyShowIn present must list KDE, in exact case, with empty items ignored.</summary> */
    void leftOutWhenOnlyShowInLacksKde()
    {
        QVERIFY(kept(QString()));
        QVERIFY(!kept(QStringLiteral("OnlyShowIn=GNOME;\n")));
        QVERIFY(!kept(QStringLiteral("OnlyShowIn=kde;\n")));
        QVERIFY(!kept(QStringLiteral("OnlyShowIn=KDEX;\n")));
        QVERIFY(kept(QStringLiteral("OnlyShowIn=KDE\n")));
        QVERIFY(kept(QStringLiteral("OnlyShowIn=KDE;\n")));
        QVERIFY(kept(QStringLiteral("OnlyShowIn=GNOME;KDE;\n")));
        QVERIFY(kept(QStringLiteral("OnlyShowIn=GNOME;;KDE\n")));
        QVERIFY(kept(QStringLiteral("OnlyShowIn=;KDE\n")));
    }

    /** <summary>Step 2 point 4: NotShowIn listing KDE leaves the entry out.</summary> */
    void leftOutWhenNotShowInListsKde()
    {
        QVERIFY(!kept(QStringLiteral("NotShowIn=KDE;\n")));
        QVERIFY(!kept(QStringLiteral("NotShowIn=GNOME;KDE\n")));
        QVERIFY(!kept(QStringLiteral("NotShowIn=GNOME;;KDE;\n")));
        QVERIFY(kept(QStringLiteral("NotShowIn=GNOME;\n")));
        QVERIFY(kept(QStringLiteral("NotShowIn=kde;\n")));
        QVERIFY(kept(QStringLiteral("NotShowIn=KDEX;\n")));
    }

    /** <summary>Step 2 point 5: X-KDE-OnlyShowOnQtPlatforms present must list wayland, in exact case.</summary> */
    void leftOutWhenQtPlatformsLackWayland()
    {
        QVERIFY(!kept(QStringLiteral("X-KDE-OnlyShowOnQtPlatforms=xcb;\n")));
        QVERIFY(!kept(QStringLiteral("X-KDE-OnlyShowOnQtPlatforms=Wayland;\n")));
        QVERIFY(kept(QStringLiteral("X-KDE-OnlyShowOnQtPlatforms=wayland\n")));
        QVERIFY(kept(QStringLiteral("X-KDE-OnlyShowOnQtPlatforms=xcb;wayland;\n")));
        QVERIFY(kept(QStringLiteral("X-KDE-OnlyShowOnQtPlatforms=xcb;;wayland\n")));
    }

    /** <summary>Step 2 point 6: a TryExec the test says is missing leaves the entry out, and the value is passed on.</summary> */
    void leftOutWhenTryExecIsNotInstalled()
    {
        const QString text = group(kStd + QStringLiteral("TryExec=/opt/example/editor\n"));
        QString seen;
        const AppList::InstalledTest spy = [&seen](const QString &p) {
            seen = p;
            return false;
        };
        QVERIFY(!AppList::entryFromText(text, QStringLiteral("a.desktop"), QStringLiteral("/p/a.desktop"), QString(), spy).has_value());
        QCOMPARE(seen, QStringLiteral("/opt/example/editor"));
        QVERIFY(AppList::entryFromText(text, QStringLiteral("a.desktop"), QStringLiteral("/p/a.desktop"), QString(), kYes).has_value());
        QVERIFY(!AppList::entryFromText(text, QStringLiteral("a.desktop"), QStringLiteral("/p/a.desktop"), QString(), kNo).has_value());
    }

    /** <summary>The installed test is called once when TryExec is present and not blank.</summary> */
    void installedTestIsCalledOnlyForANonBlankTryExec()
    {
        int calls = 0;
        const AppList::InstalledTest count = [&calls](const QString &) {
            ++calls;
            return true;
        };
        auto run = [&](const QString &extra) {
            calls = 0;
            return AppList::entryFromText(group(kStd + extra), QStringLiteral("a.desktop"), QStringLiteral("/p/a.desktop"), QString(),
                                          count);
        };
        QVERIFY(run(QStringLiteral("TryExec=editor\n")).has_value());
        QCOMPARE(calls, 1);
        QVERIFY(run(QString()).has_value());
        QCOMPARE(calls, 0);
        QVERIFY(run(QStringLiteral("TryExec=\n")).has_value());
        QCOMPARE(calls, 0);
        QVERIFY(run(QStringLiteral("TryExec=   \n")).has_value());
        QCOMPARE(calls, 0);
    }

    /** <summary>A blank TryExec does not leave the entry out even when the test says no.</summary> */
    void blankTryExecIsIgnoredEvenWhenTestSaysNo()
    {
        const auto e = AppList::entryFromText(group(kStd + QStringLiteral("TryExec=\n")), QStringLiteral("a.desktop"),
                                              QStringLiteral("/p/a.desktop"), QString(), kNo);
        QVERIFY(e.has_value());
    }

    /** <summary>Step 2 point 7: Exec missing or blank leaves the entry out.</summary> */
    void leftOutWhenExecIsMissingOrBlank()
    {
        QVERIFY(!parse(group(QStringLiteral("Type=Application\nName=Editor\n"))).has_value());
        QVERIFY(!parse(group(QStringLiteral("Type=Application\nName=Editor\nExec=\n"))).has_value());
        QVERIFY(!parse(group(QStringLiteral("Type=Application\nName=Editor\nExec=   \n"))).has_value());
        QVERIFY(parse(group(QStringLiteral("Type=Application\nName=Editor\nExec=e\n"))).has_value());
    }

    /** <summary>Step 2 point 8: an empty name to show leaves the entry out.</summary> */
    void leftOutWhenNameComesOutEmpty()
    {
        QVERIFY(!parse(group(QStringLiteral("Type=Application\nExec=editor\n"))).has_value());
        QVERIFY(!parse(group(QStringLiteral("Type=Application\nExec=editor\nName=\n"))).has_value());
        QVERIFY(!parse(group(QStringLiteral("Type=Application\nExec=editor\nName=   \n"))).has_value());
        QVERIFY(!parse(group(QStringLiteral("Type=Application\nExec=editor\nName[en_GB]=British\n"))).has_value());
        QVERIFY(parse(group(QStringLiteral("Type=Application\nExec=editor\nName=N\n"))).has_value());
    }

    /** <summary>Step 3: a language with country prefers Name[en_GB].</summary> */
    void nameUsesLanguageWithCountryFirst()
    {
        const QString body = QStringLiteral("Name=Plain\nName[en]=English\nName[en_GB]=British\n");
        QCOMPARE(nameOf(body, QStringLiteral("en_GB")), QStringLiteral("British"));
    }

    /** <summary>Step 3: with no country key it falls back to the language alone.</summary> */
    void nameFallsBackToLanguageAlone()
    {
        const QString body = QStringLiteral("Name=Plain\nName[en]=English\nName[fr]=French\n");
        QCOMPARE(nameOf(body, QStringLiteral("en_GB")), QStringLiteral("English"));
    }

    /** <summary>Step 3: with neither it falls back to the plain key, and other languages are not used.</summary> */
    void nameFallsBackToPlainKey()
    {
        const QString body = QStringLiteral("Name=Plain\nName[fr]=French\nName[en_US]=American\n");
        QCOMPARE(nameOf(body, QStringLiteral("en_GB")), QStringLiteral("Plain"));
    }

    /** <summary>Step 3: a language given alone uses Name[en], then the plain key.</summary> */
    void nameWithLanguageAloneGiven()
    {
        QCOMPARE(nameOf(QStringLiteral("Name=Plain\nName[en]=English\nName[en_GB]=British\n"), QStringLiteral("en")),
                 QStringLiteral("English"));
        QCOMPARE(nameOf(QStringLiteral("Name=Plain\nName[en_GB]=British\n"), QStringLiteral("en")), QStringLiteral("Plain"));
    }

    /** <summary>Step 3: an empty language uses the plain key only.</summary> */
    void nameWithEmptyLanguageUsesPlainKeyOnly()
    {
        QCOMPARE(nameOf(QStringLiteral("Name=Plain\nName[en]=English\nName[en_GB]=British\n"), QString()), QStringLiteral("Plain"));
    }

    /** <summary>Step 3: the language keys are matched in exact case.</summary> */
    void nameLanguageKeysAreExactCase()
    {
        QCOMPARE(nameOf(QStringLiteral("Name=Plain\nName[en_gb]=Lower\n"), QStringLiteral("en_GB")), QStringLiteral("Plain"));
    }

    /** <summary>Step 4: the Icon value is kept as written, name or absolute path.</summary> */
    void iconIsKeptAsWritten()
    {
        const auto a = parse(group(kStd + QStringLiteral("Icon=editor-icon\n")));
        QVERIFY(a.has_value());
        QCOMPARE(a->icon, QStringLiteral("editor-icon"));
        const auto b = parse(group(kStd + QStringLiteral("Icon=/usr/share/pixmaps/editor.png\n")));
        QVERIFY(b.has_value());
        QCOMPARE(b->icon, QStringLiteral("/usr/share/pixmaps/editor.png"));
    }

    /** <summary>Step 4: a missing Icon gives an empty icon and the entry stays.</summary> */
    void iconIsEmptyWhenMissing()
    {
        const auto e = parse(group(kStd));
        QVERIFY(e.has_value());
        QVERIFY(e->icon.isEmpty());
    }

    /** <summary>Step 5: Development.</summary> */
    void groupDevelopment()
    {
        QCOMPARE(groupsOf(QStringLiteral("Development;")), QStringList{QStringLiteral("Development")});
        QCOMPARE(groupsOf(QStringLiteral("Developer;")), QStringList{QStringLiteral("Other")});
    }

    /** <summary>Step 5: Education.</summary> */
    void groupEducation()
    {
        QCOMPARE(groupsOf(QStringLiteral("Education;")), QStringList{QStringLiteral("Education")});
    }

    /** <summary>Step 5: Games comes from the Game category only.</summary> */
    void groupGames()
    {
        QCOMPARE(groupsOf(QStringLiteral("Game;")), QStringList{QStringLiteral("Games")});
        QCOMPARE(groupsOf(QStringLiteral("Games;")), QStringList{QStringLiteral("Other")});
    }

    /** <summary>Step 5: Graphics.</summary> */
    void groupGraphics()
    {
        QCOMPARE(groupsOf(QStringLiteral("Graphics;")), QStringList{QStringLiteral("Graphics")});
    }

    /** <summary>Step 5: Help comes from Documentation.</summary> */
    void groupHelp()
    {
        QCOMPARE(groupsOf(QStringLiteral("Documentation;")), QStringList{QStringLiteral("Help")});
        QCOMPARE(groupsOf(QStringLiteral("Help;")), QStringList{QStringLiteral("Other")});
    }

    /** <summary>Step 5: Internet comes from Network.</summary> */
    void groupInternet()
    {
        QCOMPARE(groupsOf(QStringLiteral("Network;")), QStringList{QStringLiteral("Internet")});
        QCOMPARE(groupsOf(QStringLiteral("Internet;")), QStringList{QStringLiteral("Other")});
    }

    /** <summary>Step 5: Multimedia comes from AudioVideo.</summary> */
    void groupMultimedia()
    {
        QCOMPARE(groupsOf(QStringLiteral("AudioVideo;")), QStringList{QStringLiteral("Multimedia")});
        QCOMPARE(groupsOf(QStringLiteral("Multimedia;")), QStringList{QStringLiteral("Other")});
    }

    /** <summary>Step 5: Office.</summary> */
    void groupOffice()
    {
        QCOMPARE(groupsOf(QStringLiteral("Office;")), QStringList{QStringLiteral("Office")});
    }

    /** <summary>Step 5: each listed science category puts an entry in Science and Maths.</summary> */
    void groupScienceAndMathsEachCategory()
    {
        const QStringList cats{QStringLiteral("Astronomy"), QStringLiteral("Biology"), QStringLiteral("Chemistry"),
                               QStringLiteral("Geology"),   QStringLiteral("MedicalSoftware"), QStringLiteral("Physics"),
                               QStringLiteral("Math"),      QStringLiteral("Science")};
        for (const QString &c : cats)
            QVERIFY2(groupsOf(c + QLatin1Char(';')) == QStringList{QStringLiteral("Science and Maths")}, qPrintable(c));
        QCOMPARE(groupsOf(QStringLiteral("Maths;")), QStringList{QStringLiteral("Other")});
    }

    /** <summary>Step 5: Science and Maths excludes an entry that is also in Education.</summary> */
    void groupScienceAndMathsNotWithEducation()
    {
        QCOMPARE(groupsOf(QStringLiteral("Science;Education;")), QStringList{QStringLiteral("Education")});
        QCOMPARE(groupsOf(QStringLiteral("Physics;Education;")), QStringList{QStringLiteral("Education")});
        QCOMPARE(groupsOf(QStringLiteral("Education;Math;")), QStringList{QStringLiteral("Education")});
    }

    /** <summary>Step 5: System comes from Settings or System.</summary> */
    void groupSystem()
    {
        QCOMPARE(groupsOf(QStringLiteral("Settings;")), QStringList{QStringLiteral("System")});
        QCOMPARE(groupsOf(QStringLiteral("System;")), QStringList{QStringLiteral("System")});
        QCOMPARE(groupsOf(QStringLiteral("Settings;System;")), QStringList{QStringLiteral("System")});
    }

    /** <summary>Step 5: each listed category puts an entry in Utilities.</summary> */
    void groupUtilitiesEachCategory()
    {
        const QStringList cats{QStringLiteral("Utility"),
                               QStringLiteral("TextEditor"),
                               QStringLiteral("Accessibility"),
                               QStringLiteral("X-KDE-Utilities-Desktop"),
                               QStringLiteral("X-KDE-Utilities-File"),
                               QStringLiteral("X-KDE-Utilities-Peripherals"),
                               QStringLiteral("X-KDE-Utilities-PIM")};
        for (const QString &c : cats)
            QVERIFY2(groupsOf(c + QLatin1Char(';')) == QStringList{QStringLiteral("Utilities")}, qPrintable(c));
        QCOMPARE(groupsOf(QStringLiteral("Utilities;")), QStringList{QStringLiteral("Other")});
        QCOMPARE(groupsOf(QStringLiteral("X-KDE-Utilities;")), QStringList{QStringLiteral("Other")});
    }

    /** <summary>Step 5: an entry with no matching category, or no Categories at all, is in Other.</summary> */
    void groupOther()
    {
        QCOMPARE(groupsOf(QString()), QStringList{QStringLiteral("Other")});
        QCOMPARE(groupsOf(QStringLiteral("")), QStringList{QStringLiteral("Other")});
        QCOMPARE(groupsOf(QStringLiteral("Qt;KDE;")), QStringList{QStringLiteral("Other")});
    }

    /** <summary>Step 5: an entry in a real group is not also in Other.</summary> */
    void otherIsOnlyWhenNoneMatch()
    {
        QVERIFY(!groupsOf(QStringLiteral("Qt;Office;")).contains(QStringLiteral("Other")));
    }

    /** <summary>Step 5: category names are compared in exact case and empty items are ignored.</summary> */
    void categoriesAreExactCaseAndEmptyItemsIgnored()
    {
        QCOMPARE(groupsOf(QStringLiteral("development;")), QStringList{QStringLiteral("Other")});
        QCOMPARE(groupsOf(QStringLiteral(";;Office;;")), QStringList{QStringLiteral("Office")});
        QCOMPARE(groupsOf(QStringLiteral("Office")), QStringList{QStringLiteral("Office")});
    }

    /** <summary>Step 5: an entry in several groups lists them in table order, whatever the written order.</summary> */
    void severalGroupsComeInTableOrder()
    {
        const QStringList want{QStringLiteral("Development"), QStringLiteral("Graphics"), QStringLiteral("Utilities")};
        QCOMPARE(groupsOf(QStringLiteral("Utility;Graphics;Development;")), want);
        QCOMPARE(groupsOf(QStringLiteral("Development;Graphics;Utility;")), want);
        const QStringList more{QStringLiteral("Games"), QStringLiteral("Science and Maths"), QStringLiteral("System")};
        QCOMPARE(groupsOf(QStringLiteral("System;Science;Game;")), more);
    }

    /** <summary>Reading rule: only the first Desktop Entry group counts.</summary> */
    void onlyTheFirstDesktopEntryGroupCounts()
    {
        const auto a = parse(QStringLiteral("[Desktop Entry]\nType=Application\nName=First\nExec=editor\n"
                                            "[Desktop Action New]\nName=Action\nExec=other\n"));
        QVERIFY(a.has_value());
        QCOMPARE(a->name, QStringLiteral("First"));
        const auto b = parse(QStringLiteral("[Desktop Entry]\nType=Application\nName=First\nExec=editor\n"
                                            "[Desktop Entry]\nName=Second\nNoDisplay=true\n"));
        QVERIFY(b.has_value());
        QCOMPARE(b->name, QStringLiteral("First"));
        const auto c = parse(QStringLiteral("[Other Group]\nName=Wrong\nExec=wrong\n[Desktop Entry]\nType=Application\nName=Right\nExec=editor\n"));
        QVERIFY(c.has_value());
        QCOMPARE(c->name, QStringLiteral("Right"));
    }

    /** <summary>Reading rule: a key in a later group is not used to fill a gap in the first.</summary> */
    void keysInLaterGroupsDoNotFillGaps()
    {
        QVERIFY(!parse(QStringLiteral("[Desktop Entry]\nType=Application\nName=Editor\n[Desktop Action New]\nExec=editor\n")).has_value());
    }

    /** <summary>Reading rule: keys before any group header do not count.</summary> */
    void keysBeforeAnyHeaderDoNotCount()
    {
        QVERIFY(!parse(QStringLiteral("Exec=editor\n[Desktop Entry]\nType=Application\nName=Editor\n")).has_value());
        const auto e = parse(QStringLiteral("Name=Wrong\nNoDisplay=true\n[Desktop Entry]\nType=Application\nName=Right\nExec=editor\n"));
        QVERIFY(e.has_value());
        QCOMPARE(e->name, QStringLiteral("Right"));
        QVERIFY(!parse(QStringLiteral("Type=Application\nName=Editor\nExec=editor\n")).has_value());
    }

    /** <summary>Reading rule: keys are matched exactly, so a different case or a longer key does not count.</summary> */
    void keysAreMatchedExactly()
    {
        QVERIFY(!parse(group(QStringLiteral("Type=Application\nname=Editor\nExec=editor\n"))).has_value());
        QVERIFY(!parse(group(QStringLiteral("Type=Application\nName=Editor\nexec=editor\n"))).has_value());
        QVERIFY(!parse(group(QStringLiteral("Type=Application\nName=Editor\nExecs=editor\n"))).has_value());
        QVERIFY(!parse(group(QStringLiteral("Type=Application\nNames=Editor\nExec=editor\n"))).has_value());
        QVERIFY(kept(QStringLiteral("nodisplay=true\nHIDDEN=true\n")));
    }

    /** <summary>Reading rule: spaces round the equals sign are ignored.</summary> */
    void spacesRoundEqualsAreIgnored()
    {
        const auto e = parse(group(QStringLiteral("Type = Application\nName = Editor\nExec   =   editor\nIcon =  ico\n")));
        QVERIFY(e.has_value());
        QCOMPARE(e->name, QStringLiteral("Editor"));
        QCOMPARE(e->icon, QStringLiteral("ico"));
        QVERIFY(!kept(QStringLiteral("NoDisplay = true\n")));
    }

    /** <summary>Reading rule: a line starting with a hash is skipped.</summary> */
    void commentLinesAreSkipped()
    {
        QVERIFY(!parse(group(QStringLiteral("Type=Application\nName=Editor\n#Exec=editor\n"))).has_value());
        QVERIFY(kept(QStringLiteral("#NoDisplay=true\n#Hidden=true\n")));
        const auto e = parse(group(QStringLiteral("#Name=Wrong\nType=Application\nName=Right\nExec=editor\n")));
        QVERIFY(e.has_value());
        QCOMPARE(e->name, QStringLiteral("Right"));
    }

    /** <summary>Reading rule: a carriage return at the end of a line is ignored.</summary> */
    void carriageReturnsAreIgnored()
    {
        const auto e = parse(QStringLiteral("[Desktop Entry]\r\nType=Application\r\nName=Editor\r\nExec=editor\r\nIcon=ico\r\n"
                                            "Categories=Office;\r\nNoDisplay=false\r\n"));
        QVERIFY(e.has_value());
        QCOMPARE(e->name, QStringLiteral("Editor"));
        QCOMPARE(e->icon, QStringLiteral("ico"));
        QCOMPARE(e->groups, QStringList{QStringLiteral("Office")});
        QVERIFY(!parse(QStringLiteral("[Desktop Entry]\r\nType=Application\r\nName=Editor\r\nExec=editor\r\nNoDisplay=true\r\n"))
                     .has_value());
    }

    /** <summary>Reading rule: when a key is repeated the first one counts.</summary> */
    void repeatedKeyFirstOneCounts()
    {
        const auto e = parse(group(QStringLiteral("Type=Application\nName=First\nName=Second\nExec=editor\nIcon=one\nIcon=two\n")));
        QVERIFY(e.has_value());
        QCOMPARE(e->name, QStringLiteral("First"));
        QCOMPARE(e->icon, QStringLiteral("one"));
        QVERIFY(kept(QStringLiteral("NoDisplay=false\nNoDisplay=true\n")));
        QVERIFY(!kept(QStringLiteral("NoDisplay=true\nNoDisplay=false\n")));
    }

    /** <summary>Reading rule: true means exactly true.</summary> */
    void trueMeansExactlyTrue()
    {
        QVERIFY(!kept(QStringLiteral("Hidden=true\n")));
        QVERIFY(kept(QStringLiteral("Hidden=True\n")));
        QVERIFY(kept(QStringLiteral("Hidden=TRUE\n")));
        QVERIFY(kept(QStringLiteral("Hidden=true1\n")));
        QVERIFY(kept(QStringLiteral("NoDisplay=1\n")));
    }

    /** <summary>Empty text gives nothing.</summary> */
    void emptyTextGivesNothing()
    {
        QVERIFY(!parse(QString()).has_value());
        QVERIFY(!parse(QStringLiteral("[Desktop Entry]\n")).has_value());
    }

    /** <summary>programInstalled: an absolute path to a runnable file passes.</summary> */
    void programInstalledAbsoluteRunnableFile()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString p = dir.filePath(QStringLiteral("tool"));
        QVERIFY(writeProgram(p, true));
        QVERIFY(AppList::programInstalled(p, QStringList()));
        QVERIFY(AppList::programInstalled(p, QStringList{QStringLiteral("/nonexistent/folder")}));
    }

    /** <summary>programInstalled: an absolute path to a file that cannot be run fails.</summary> */
    void programInstalledAbsoluteNotRunnableFails()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString p = dir.filePath(QStringLiteral("tool"));
        QVERIFY(writeProgram(p, false));
        QVERIFY(!AppList::programInstalled(p, QStringList{dir.path()}));
    }

    /** <summary>programInstalled: an absolute path to a folder fails.</summary> */
    void programInstalledAbsoluteFolderFails()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(QDir().mkpath(dir.filePath(QStringLiteral("sub"))));
        QVERIFY(!AppList::programInstalled(dir.filePath(QStringLiteral("sub")), QStringList{dir.path()}));
        QVERIFY(!AppList::programInstalled(dir.path(), QStringList{dir.path()}));
    }

    /** <summary>programInstalled: an absolute path to nothing fails.</summary> */
    void programInstalledAbsoluteMissingFails()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(!AppList::programInstalled(dir.filePath(QStringLiteral("absent")), QStringList{dir.path()}));
    }

    /** <summary>programInstalled: a bare name found in the first search folder passes.</summary> */
    void programInstalledBareNameInFirstFolder()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(writeProgram(dir.filePath(QStringLiteral("one/tool")), true));
        QVERIFY(QDir().mkpath(dir.filePath(QStringLiteral("two"))));
        QVERIFY(AppList::programInstalled(QStringLiteral("tool"), {dir.filePath(QStringLiteral("one")), dir.filePath(QStringLiteral("two"))}));
    }

    /** <summary>programInstalled: a bare name found only in a later search folder passes.</summary> */
    void programInstalledBareNameInLaterFolder()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(QDir().mkpath(dir.filePath(QStringLiteral("one"))));
        QVERIFY(writeProgram(dir.filePath(QStringLiteral("two/tool")), true));
        QVERIFY(AppList::programInstalled(QStringLiteral("tool"), {dir.filePath(QStringLiteral("one")), dir.filePath(QStringLiteral("two"))}));
    }

    /** <summary>programInstalled: a bare name in no search folder fails, including a folder that does not exist.</summary> */
    void programInstalledBareNameInNoFolder()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(QDir().mkpath(dir.filePath(QStringLiteral("one"))));
        QVERIFY(writeProgram(dir.filePath(QStringLiteral("elsewhere/tool")), true));
        QVERIFY(!AppList::programInstalled(QStringLiteral("tool"), {dir.filePath(QStringLiteral("one")), dir.filePath(QStringLiteral("gone"))}));
    }

    /** <summary>programInstalled: a bare name found but not runnable fails.</summary> */
    void programInstalledBareNameNotRunnableFails()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(writeProgram(dir.filePath(QStringLiteral("one/tool")), false));
        QVERIFY(!AppList::programInstalled(QStringLiteral("tool"), {dir.filePath(QStringLiteral("one"))}));
    }

    /** <summary>programInstalled: a bare name that is a folder in the search folder fails.</summary> */
    void programInstalledBareNameThatIsAFolderFails()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(QDir().mkpath(dir.filePath(QStringLiteral("one/tool"))));
        QVERIFY(!AppList::programInstalled(QStringLiteral("tool"), {dir.filePath(QStringLiteral("one"))}));
    }

    /** <summary>programInstalled: the folders are tried in order, so a later runnable file passes after an earlier one that cannot run.</summary> */
    void programInstalledTriesFoldersInOrder()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(writeProgram(dir.filePath(QStringLiteral("one/tool")), false));
        QVERIFY(writeProgram(dir.filePath(QStringLiteral("two/tool")), true));
        QVERIFY(AppList::programInstalled(QStringLiteral("tool"), {dir.filePath(QStringLiteral("one")), dir.filePath(QStringLiteral("two"))}));
        QVERIFY(AppList::programInstalled(QStringLiteral("tool"), {dir.filePath(QStringLiteral("two")), dir.filePath(QStringLiteral("one"))}));
    }

    /** <summary>programInstalled: a relative path with a slash does not pass, even when it would resolve from a search folder.</summary> */
    void programInstalledRelativePathWithSlashFails()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(writeProgram(dir.filePath(QStringLiteral("bin/tool")), true));
        QVERIFY(!AppList::programInstalled(QStringLiteral("bin/tool"), QStringList{dir.path()}));
        QVERIFY(!AppList::programInstalled(QStringLiteral("./tool"), QStringList{dir.filePath(QStringLiteral("bin"))}));
        QVERIFY(!AppList::programInstalled(QStringLiteral("../bin/tool"), QStringList{dir.filePath(QStringLiteral("bin"))}));
    }

    /** <summary>programInstalled: an empty name fails.</summary> */
    void programInstalledEmptyNameFails()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(!AppList::programInstalled(QString(), QStringList{dir.path()}));
    }

    /** <summary>programInstalled: an empty search path fails for a bare name.</summary> */
    void programInstalledEmptySearchPathFailsForBareName()
    {
        QVERIFY(!AppList::programInstalled(QStringLiteral("tool"), QStringList()));
    }

    /** <summary>Step 1: one folder gives its entries with id, path and name.</summary> */
    void folderGivesEntries()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(writeEntry(dir.filePath(QStringLiteral("editor.desktop")), QStringLiteral("Editor")));
        const auto list = AppList::entriesInFolders({dir.path()}, QString(), kYes);
        QCOMPARE(list.size(), 1);
        QCOMPARE(list.at(0).id, QStringLiteral("editor.desktop"));
        QCOMPARE(list.at(0).name, QStringLiteral("Editor"));
        QCOMPARE(QFileInfo(list.at(0).path).canonicalFilePath(), QFileInfo(dir.filePath(QStringLiteral("editor.desktop"))).canonicalFilePath());
        QCOMPARE(list.at(0).groups, QStringList{QStringLiteral("Other")});
    }

    /** <summary>Step 1: files that step 2 leaves out are not in the result.</summary> */
    void folderLeavesOutEntriesStepTwoRejects()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(writeEntry(dir.filePath(QStringLiteral("good.desktop")), QStringLiteral("Good")));
        QVERIFY(writeFile(dir.filePath(QStringLiteral("bad.desktop")), group(kStd + QStringLiteral("NoDisplay=true\n")).toUtf8()));
        QCOMPARE(ids(AppList::entriesInFolders({dir.path()}, QString(), kYes)), QStringList{QStringLiteral("good.desktop")});
    }

    /** <summary>Step 1: with the same file name in two folders the first folder wins.</summary> */
    void sameFileNameFirstFolderWins()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(writeEntry(dir.filePath(QStringLiteral("one/editor.desktop")), QStringLiteral("First")));
        QVERIFY(writeEntry(dir.filePath(QStringLiteral("two/editor.desktop")), QStringLiteral("Second")));
        const QStringList folders{dir.filePath(QStringLiteral("one")), dir.filePath(QStringLiteral("two"))};
        QCOMPARE(names(AppList::entriesInFolders(folders, QString(), kYes)), QStringList{QStringLiteral("First")});
        const QStringList reversed{folders.at(1), folders.at(0)};
        QCOMPARE(names(AppList::entriesInFolders(reversed, QString(), kYes)), QStringList{QStringLiteral("Second")});
    }

    /** <summary>Step 1: different file names in two folders are all listed.</summary> */
    void differentFileNamesInTwoFoldersAreAllListed()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(writeEntry(dir.filePath(QStringLiteral("one/a.desktop")), QStringLiteral("A")));
        QVERIFY(writeEntry(dir.filePath(QStringLiteral("two/b.desktop")), QStringLiteral("B")));
        const auto list = AppList::entriesInFolders({dir.filePath(QStringLiteral("one")), dir.filePath(QStringLiteral("two"))}, QString(), kYes);
        QCOMPARE(ids(list), (QStringList{QStringLiteral("a.desktop"), QStringLiteral("b.desktop")}));
    }

    /** <summary>Step 1: a first folder entry left out by step 2 still hides the same name in a later folder.</summary> */
    void firstFolderEntryLeftOutStillHidesLaterOne()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(writeFile(dir.filePath(QStringLiteral("one/editor.desktop")), group(kStd + QStringLiteral("NoDisplay=true\n")).toUtf8()));
        QVERIFY(writeEntry(dir.filePath(QStringLiteral("two/editor.desktop")), QStringLiteral("Second")));
        const auto list = AppList::entriesInFolders({dir.filePath(QStringLiteral("one")), dir.filePath(QStringLiteral("two"))}, QString(), kYes);
        QVERIFY(list.isEmpty());
    }

    /** <summary>Step 1: a first folder file larger than 1 MiB gives no entry and still hides the later one.</summary> */
    void oversizeFileHidesLaterOne()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(writeFile(dir.filePath(QStringLiteral("one/editor.desktop")), paddedEntry(kLimit + 1)));
        QVERIFY(writeEntry(dir.filePath(QStringLiteral("two/editor.desktop")), QStringLiteral("Second")));
        const auto list = AppList::entriesInFolders({dir.filePath(QStringLiteral("one")), dir.filePath(QStringLiteral("two"))}, QString(), kYes);
        QVERIFY(list.isEmpty());
    }

    /** <summary>Step 1: a file larger than 1 MiB alone gives no entry.</summary> */
    void oversizeFileGivesNoEntry()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(writeFile(dir.filePath(QStringLiteral("big.desktop")), paddedEntry(kLimit + 1)));
        QVERIFY(AppList::entriesInFolders({dir.path()}, QString(), kYes).isEmpty());
    }

    /** <summary>Step 1: a file of exactly 1 MiB still passes the size test.</summary> */
    void exactlyOneMebibytePassesSizeTest()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QByteArray data = paddedEntry(kLimit);
        QCOMPARE(data.size(), static_cast<qsizetype>(kLimit));
        QVERIFY(writeFile(dir.filePath(QStringLiteral("edge.desktop")), data));
        QCOMPARE(ids(AppList::entriesInFolders({dir.path()}, QString(), kYes)), QStringList{QStringLiteral("edge.desktop")});
    }

    /** <summary>Step 1: a file that cannot be read gives no entry and still hides the later one.</summary> */
    void unreadableFileHidesLaterOne()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString first = dir.filePath(QStringLiteral("one/editor.desktop"));
        QVERIFY(writeEntry(first, QStringLiteral("First")));
        QVERIFY(writeEntry(dir.filePath(QStringLiteral("two/editor.desktop")), QStringLiteral("Second")));
        QVERIFY(QFile::setPermissions(first, QFileDevice::Permissions()));
        QFile probe(first);
        if (probe.open(QIODevice::ReadOnly))
            QSKIP("This account can read a file with no permissions, so the case cannot be built.");
        const auto list = AppList::entriesInFolders({dir.filePath(QStringLiteral("one")), dir.filePath(QStringLiteral("two"))}, QString(), kYes);
        QVERIFY(list.isEmpty());
    }

    /** <summary>Step 1: only names ending exactly in the lower case suffix are listed.</summary> */
    void onlyExactDesktopSuffixIsListed()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(writeEntry(dir.filePath(QStringLiteral("ok.desktop")), QStringLiteral("Ok")));
        QVERIFY(writeEntry(dir.filePath(QStringLiteral("upper.DESKTOP")), QStringLiteral("Upper")));
        QVERIFY(writeEntry(dir.filePath(QStringLiteral("mixed.Desktop")), QStringLiteral("Mixed")));
        QVERIFY(writeEntry(dir.filePath(QStringLiteral("backup.desktop.bak")), QStringLiteral("Backup")));
        QVERIFY(writeEntry(dir.filePath(QStringLiteral("plain.txt")), QStringLiteral("Plain")));
        QVERIFY(writeEntry(dir.filePath(QStringLiteral("nodot_desktop")), QStringLiteral("Nodot")));
        QCOMPARE(ids(AppList::entriesInFolders({dir.path()}, QString(), kYes)), QStringList{QStringLiteral("ok.desktop")});
    }

    /** <summary>Step 1: files in a subfolder are ignored.</summary> */
    void filesInSubfolderAreIgnored()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(writeEntry(dir.filePath(QStringLiteral("top.desktop")), QStringLiteral("Top")));
        QVERIFY(writeEntry(dir.filePath(QStringLiteral("sub/deep.desktop")), QStringLiteral("Deep")));
        QCOMPARE(ids(AppList::entriesInFolders({dir.path()}, QString(), kYes)), QStringList{QStringLiteral("top.desktop")});
    }

    /** <summary>Step 1: a folder that does not exist is skipped and the others are still read.</summary> */
    void missingFolderIsSkipped()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(writeEntry(dir.filePath(QStringLiteral("real/a.desktop")), QStringLiteral("A")));
        const auto list = AppList::entriesInFolders(
            {dir.filePath(QStringLiteral("absent")), dir.filePath(QStringLiteral("real")), dir.filePath(QStringLiteral("also/absent"))},
            QString(), kYes);
        QCOMPARE(ids(list), QStringList{QStringLiteral("a.desktop")});
    }

    /** <summary>Step 1: a trailing slash on a folder is ignored.</summary> */
    void trailingSlashIsIgnored()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(writeEntry(dir.filePath(QStringLiteral("a.desktop")), QStringLiteral("A")));
        const auto list = AppList::entriesInFolders({dir.path() + QLatin1Char('/')}, QString(), kYes);
        QCOMPARE(ids(list), QStringList{QStringLiteral("a.desktop")});
        QCOMPARE(QFileInfo(list.at(0).path).canonicalFilePath(), QFileInfo(dir.filePath(QStringLiteral("a.desktop"))).canonicalFilePath());
    }

    /** <summary>Step 1: a link to a regular file counts as a file.</summary> */
    void linkToRegularFileCounts()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(writeEntry(dir.filePath(QStringLiteral("store/real.txt")), QStringLiteral("Linked")));
        QVERIFY(QDir().mkpath(dir.filePath(QStringLiteral("apps"))));
        QVERIFY(QFile::link(dir.filePath(QStringLiteral("store/real.txt")), dir.filePath(QStringLiteral("apps/linked.desktop"))));
        const auto list = AppList::entriesInFolders({dir.filePath(QStringLiteral("apps"))}, QString(), kYes);
        QCOMPARE(ids(list), QStringList{QStringLiteral("linked.desktop")});
        QCOMPARE(names(list), QStringList{QStringLiteral("Linked")});
    }

    /** <summary>Step 1: a folder named like a launcher file is ignored.</summary> */
    void folderNamedLikeLauncherFileIsIgnored()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(QDir().mkpath(dir.filePath(QStringLiteral("dir.desktop"))));
        QVERIFY(writeEntry(dir.filePath(QStringLiteral("file.desktop")), QStringLiteral("File")));
        QCOMPARE(ids(AppList::entriesInFolders({dir.path()}, QString(), kYes)), QStringList{QStringLiteral("file.desktop")});
    }

    /** <summary>Step 6: entries are sorted by name without regard to case.</summary> */
    void sortedByNameWithoutRegardToCase()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(writeEntry(dir.filePath(QStringLiteral("1.desktop")), QStringLiteral("cherry")));
        QVERIFY(writeEntry(dir.filePath(QStringLiteral("2.desktop")), QStringLiteral("Banana")));
        QVERIFY(writeEntry(dir.filePath(QStringLiteral("3.desktop")), QStringLiteral("apple")));
        QVERIFY(writeEntry(dir.filePath(QStringLiteral("4.desktop")), QStringLiteral("Damson")));
        QCOMPARE(names(AppList::entriesInFolders({dir.path()}, QString(), kYes)),
                 (QStringList{QStringLiteral("apple"), QStringLiteral("Banana"), QStringLiteral("cherry"), QStringLiteral("Damson")}));
    }

    /** <summary>Step 6: equal names are ordered by file name, however the case differs.</summary> */
    void equalNamesSortByFileName()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(writeEntry(dir.filePath(QStringLiteral("c.desktop")), QStringLiteral("Same")));
        QVERIFY(writeEntry(dir.filePath(QStringLiteral("a.desktop")), QStringLiteral("Same")));
        QVERIFY(writeEntry(dir.filePath(QStringLiteral("b.desktop")), QStringLiteral("Same")));
        QCOMPARE(ids(AppList::entriesInFolders({dir.path()}, QString(), kYes)),
                 (QStringList{QStringLiteral("a.desktop"), QStringLiteral("b.desktop"), QStringLiteral("c.desktop")}));
    }

    /** <summary>Step 6: names equal apart from case are ordered by file name, not by case.</summary> */
    void namesEqualApartFromCaseSortByFileName()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(writeEntry(dir.filePath(QStringLiteral("a.desktop")), QStringLiteral("same")));
        QVERIFY(writeEntry(dir.filePath(QStringLiteral("b.desktop")), QStringLiteral("Same")));
        QCOMPARE(ids(AppList::entriesInFolders({dir.path()}, QString(), kYes)),
                 (QStringList{QStringLiteral("a.desktop"), QStringLiteral("b.desktop")}));
    }

    /** <summary>Step 6: the order mixes entries from different folders by name.</summary> */
    void sortMixesFolders()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(writeEntry(dir.filePath(QStringLiteral("one/z.desktop")), QStringLiteral("Alpha")));
        QVERIFY(writeEntry(dir.filePath(QStringLiteral("two/y.desktop")), QStringLiteral("Beta")));
        QVERIFY(writeEntry(dir.filePath(QStringLiteral("one/x.desktop")), QStringLiteral("Gamma")));
        const auto list = AppList::entriesInFolders({dir.filePath(QStringLiteral("one")), dir.filePath(QStringLiteral("two"))}, QString(), kYes);
        QCOMPARE(names(list), (QStringList{QStringLiteral("Alpha"), QStringLiteral("Beta"), QStringLiteral("Gamma")}));
    }

    /** <summary>The session language is passed through to the name rule.</summary> */
    void languageIsPassedThrough()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(writeFile(dir.filePath(QStringLiteral("a.desktop")),
                          group(QStringLiteral("Type=Application\nExec=editor\nName=Plain\nName[en]=English\nName[en_GB]=British\n")).toUtf8()));
        QCOMPARE(names(AppList::entriesInFolders({dir.path()}, QStringLiteral("en_GB"), kYes)), QStringList{QStringLiteral("British")});
        QCOMPARE(names(AppList::entriesInFolders({dir.path()}, QStringLiteral("en"), kYes)), QStringList{QStringLiteral("English")});
        QCOMPARE(names(AppList::entriesInFolders({dir.path()}, QString(), kYes)), QStringList{QStringLiteral("Plain")});
    }

    /** <summary>The installed test is passed through to the TryExec step.</summary> */
    void installedTestIsPassedThrough()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(writeFile(dir.filePath(QStringLiteral("a.desktop")), group(kStd + QStringLiteral("TryExec=editor\n")).toUtf8()));
        QCOMPARE(AppList::entriesInFolders({dir.path()}, QString(), kYes).size(), 1);
        QCOMPARE(AppList::entriesInFolders({dir.path()}, QString(), kNo).size(), 0);
        QString seen;
        const AppList::InstalledTest spy = [&seen](const QString &p) {
            seen = p;
            return true;
        };
        QCOMPARE(AppList::entriesInFolders({dir.path()}, QString(), spy).size(), 1);
        QCOMPARE(seen, QStringLiteral("editor"));
    }

    /** <summary>An empty folder list gives an empty result, and so does an empty folder.</summary> */
    void emptyFolderListGivesNothing()
    {
        QVERIFY(AppList::entriesInFolders(QStringList(), QString(), kYes).isEmpty());
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(AppList::entriesInFolders({dir.path()}, QString(), kYes).isEmpty());
    }

    /** <summary>Entry equality compares all five fields.</summary> */
    void entryEqualityComparesAllFields()
    {
        AppList::Entry a;
        a.id = QStringLiteral("a.desktop");
        a.path = QStringLiteral("/p/a.desktop");
        a.name = QStringLiteral("A");
        a.icon = QStringLiteral("i");
        a.groups = QStringList{QStringLiteral("Office")};
        AppList::Entry b = a;
        QVERIFY(a == b);
        b = a;
        b.id = QStringLiteral("b.desktop");
        QVERIFY(!(a == b));
        b = a;
        b.path = QStringLiteral("/p/other");
        QVERIFY(!(a == b));
        b = a;
        b.name = QStringLiteral("B");
        QVERIFY(!(a == b));
        b = a;
        b.icon = QStringLiteral("j");
        QVERIFY(!(a == b));
        b = a;
        b.groups = QStringList{QStringLiteral("Other")};
        QVERIFY(!(a == b));
    }

    // The tests from here on were added after the suite was audited by
    // breaking the rule on purpose: each one names a breach that the tests
    // above let through, or a point the rule is silent on and the code
    // settles (PLAN.md 17.7, "as built").

    /** <summary>Step 6: equal names are ordered by file name even when the files come from different folders in the other order.</summary> */
    void auditTieBreakAcrossFolders()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString one = tmp.filePath(QStringLiteral("one"));
        const QString two = tmp.filePath(QStringLiteral("two"));
        QVERIFY(writeEntry(one + QStringLiteral("/z.desktop"), QStringLiteral("Same")));
        QVERIFY(writeEntry(two + QStringLiteral("/a.desktop"), QStringLiteral("Same")));
        // Enough further equal names that a sort with no tie break could not keep them in order by luck.
        for (int i = 0; i < 20; ++i) {
            const QString id = QStringLiteral("m%1.desktop").arg(19 - i, 2, 10, QLatin1Char('0'));
            QVERIFY(writeEntry((i % 2 ? one : two) + QLatin1Char('/') + id, QStringLiteral("Same")));
        }
        const QList<AppList::Entry> out = AppList::entriesInFolders({one, two}, QString(), kYes);
        QCOMPARE(out.size(), 22);
        for (int i = 1; i < out.size(); ++i)
            QVERIFY2(out.at(i - 1).id < out.at(i).id, qPrintable(out.at(i - 1).id + QStringLiteral(" before ") + out.at(i).id));
        QCOMPARE(out.first().id, QStringLiteral("a.desktop"));
        QCOMPARE(out.last().id, QStringLiteral("z.desktop"));
    }

    /** <summary>Step 5: an entry in every group that can go together lists them in the table's order, which is also the order of groupOrder.</summary> */
    void auditGroupsFollowGroupOrder()
    {
        const QStringList all = groupsOf(QStringLiteral(
            "Utility;System;Science;Office;AudioVideo;Network;Documentation;Graphics;Game;Development"));
        QStringList expected = AppList::groupOrder();
        expected.removeAll(QStringLiteral("Education"));
        expected.removeAll(QStringLiteral("Other"));
        QCOMPARE(all, expected);
        QCOMPARE(groupsOf(QStringLiteral("Game;Education;Development")),
                 (QStringList{QStringLiteral("Development"), QStringLiteral("Education"), QStringLiteral("Games")}));
    }

    /** <summary>Step 2 point 5: a platform item that only contains the word, such as "xwayland", does not count.</summary> */
    void auditPlatformItemMustBeWholeWord()
    {
        QVERIFY(!kept(QStringLiteral("X-KDE-OnlyShowOnQtPlatforms=xwayland;\n")));
        QVERIFY(!kept(QStringLiteral("X-KDE-OnlyShowOnQtPlatforms=wayland-egl\n")));
        QVERIFY(kept(QStringLiteral("X-KDE-OnlyShowOnQtPlatforms=xcb;wayland;\n")));
    }

    /** <summary>Reading: a value may hold an equals sign; the key ends at the first one.</summary> */
    void auditEqualsSignInsideAValue()
    {
        const auto e = parse(group(QStringLiteral("Type=Application\nName=Editor\nExec=env A=1 editor\nIcon=a=b\n")));
        QVERIFY(e.has_value());
        QCOMPARE(e->icon, QStringLiteral("a=b"));
    }

    /** <summary>The whole file is read, as UTF-8: keys after a long comment are found, and a name with an accent comes back as written.</summary> */
    void auditWholeFileIsReadAsUtf8()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString dir = tmp.filePath(QStringLiteral("apps"));
        const QByteArray padding = "# " + QByteArray(100 * 1024, 'x') + "\n";
        QVERIFY(writeFile(dir + QStringLiteral("/late.desktop"),
                          "[Desktop Entry]\n" + padding + QByteArrayLiteral("Type=Application\nExec=editor\nName=Caf\xc3\xa9\n")));
        const QList<AppList::Entry> out = AppList::entriesInFolders({dir}, QString(), kYes);
        QCOMPARE(out.size(), 1);
        QCOMPARE(out.at(0).name, QString::fromUtf8("Caf\xc3\xa9"));
    }

    /** <summary>Reading: only a header that reads exactly "[Desktop Entry]" opens the group.</summary> */
    void auditHeaderMustBeExact()
    {
        QVERIFY(!parse(QStringLiteral("[Desktop Entry Extra]\n") + kStd).has_value());
        QVERIFY(!parse(QStringLiteral("[desktop entry]\n") + kStd).has_value());
        QVERIFY(!parse(QStringLiteral("[ Desktop Entry ]\n") + kStd).has_value());
    }

    /** <summary>Step 1: a name that starts with a dot still ends in ".desktop" and is listed; the suffix alone is not a name.</summary> */
    void auditDotFiles()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString dir = tmp.filePath(QStringLiteral("apps"));
        QVERIFY(writeEntry(dir + QStringLiteral("/.hidden.desktop"), QStringLiteral("Hidden One")));
        QVERIFY(writeEntry(dir + QStringLiteral("/.desktop"), QStringLiteral("No Stem")));
        const QList<AppList::Entry> out = AppList::entriesInFolders({dir}, QString(), kYes);
        QCOMPARE(out.size(), 1);
        QCOMPARE(out.at(0).id, QStringLiteral(".hidden.desktop"));
    }

    /** <summary>Step 1: file names that differ only in case are different names; neither hides the other.</summary> */
    void auditFileNamesDifferingInCaseAreDistinct()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString one = tmp.filePath(QStringLiteral("one"));
        const QString two = tmp.filePath(QStringLiteral("two"));
        QVERIFY(writeEntry(one + QStringLiteral("/Editor.desktop"), QStringLiteral("Upper")));
        QVERIFY(writeEntry(two + QStringLiteral("/editor.desktop"), QStringLiteral("Lower")));
        QCOMPARE(AppList::entriesInFolders({one, two}, QString(), kYes).size(), 2);
    }

    /** <summary>Step 5: only Education keeps an entry out of Science and Maths, and nothing keeps one out of Utilities.</summary> */
    void auditGroupExclusionsAreOnlyTheStatedOne()
    {
        QCOMPARE(groupsOf(QStringLiteral("Science;Office")), (QStringList{QStringLiteral("Office"), QStringLiteral("Science and Maths")}));
        QCOMPARE(groupsOf(QStringLiteral("Science;Utility;Development")),
                 (QStringList{QStringLiteral("Development"), QStringLiteral("Science and Maths"), QStringLiteral("Utilities")}));
        QCOMPARE(groupsOf(QStringLiteral("Education;Utility")), (QStringList{QStringLiteral("Education"), QStringLiteral("Utilities")}));
    }

    /** <summary>Step 5: categories that sound like a group but are not in the table put an entry in no group.</summary> */
    void auditNearMissCategoriesAreOther()
    {
        const QStringList other{QStringLiteral("Other")};
        QCOMPARE(groupsOf(QStringLiteral("WebBrowser;Monitor")), other);
        QCOMPARE(groupsOf(QStringLiteral("Teaching;Languages")), other);
        QCOMPARE(groupsOf(QStringLiteral("2DGraphics;Photography;Viewer")), other);
        QCOMPARE(groupsOf(QStringLiteral("WordProcessor;Spreadsheet")), other);
        QCOMPARE(groupsOf(QStringLiteral("Security;FileManager;TerminalEmulator")), other);
    }

    /** <summary>Step 1 and the "as built" notes: an entry's path is the folder as given, cleaned, with the file name, and a link's path is the link's own.</summary> */
    void auditPathIsCleanedAndLinksAreNotFollowed()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString dir = QDir::cleanPath(tmp.filePath(QStringLiteral("apps")));
        const QString real = tmp.filePath(QStringLiteral("elsewhere/real.desktop"));
        QVERIFY(writeEntry(dir + QStringLiteral("/plain.desktop"), QStringLiteral("Plain")));
        QVERIFY(writeEntry(real, QStringLiteral("Linked")));
        QVERIFY(QFile::link(real, dir + QStringLiteral("/linked.desktop")));
        const QList<AppList::Entry> out = AppList::entriesInFolders({dir + QStringLiteral("//")}, QString(), kYes);
        QCOMPARE(out.size(), 2);
        QCOMPARE(out.at(0).path, dir + QStringLiteral("/linked.desktop"));
        QCOMPARE(out.at(1).path, dir + QStringLiteral("/plain.desktop"));
    }

    /** <summary>As built: a missing Type, a Type in another case, and a show list that is present but empty all leave the entry out.</summary> */
    void asBuiltTypeAndEmptyLists()
    {
        QVERIFY(!parse(group(QStringLiteral("Name=Editor\nExec=editor\n"))).has_value());
        QVERIFY(!parse(group(QStringLiteral("Type=application\nName=Editor\nExec=editor\n"))).has_value());
        QVERIFY(!kept(QStringLiteral("OnlyShowIn=\n")));
        QVERIFY(!kept(QStringLiteral("X-KDE-OnlyShowOnQtPlatforms=\n")));
        QVERIFY(kept(QStringLiteral("NotShowIn=\n")));
    }

    /** <summary>As built: a name for the language that is present but empty falls through to the next one.</summary> */
    void asBuiltEmptyTranslatedNameFallsThrough()
    {
        QCOMPARE(nameOf(QStringLiteral("Name[en_GB]=\nName[en]=English\nName=Plain\n"), QStringLiteral("en_GB")), QStringLiteral("English"));
        QCOMPARE(nameOf(QStringLiteral("Name[en_GB]=\nName[en]=\nName=Plain\n"), QStringLiteral("en_GB")), QStringLiteral("Plain"));
    }

    /** <summary>As built: the installed test is not asked about an entry already left out for an earlier reason, and a test that was never given counts as "not installed".</summary> */
    void asBuiltInstalledTestIsAskedLast()
    {
        int calls = 0;
        const AppList::InstalledTest counting = [&calls](const QString &) {
            ++calls;
            return true;
        };
        const QString id = QStringLiteral("editor.desktop");
        const QString path = QStringLiteral("/usr/share/applications/editor.desktop");
        QVERIFY(!AppList::entryFromText(group(kStd + QStringLiteral("TryExec=editor\nNoDisplay=true\n")), id, path, QString(), counting)
                     .has_value());
        QVERIFY(!AppList::entryFromText(group(kStd + QStringLiteral("TryExec=editor\nOnlyShowIn=Other;\n")), id, path, QString(), counting)
                     .has_value());
        QCOMPARE(calls, 0);
        QVERIFY(!AppList::entryFromText(group(kStd + QStringLiteral("TryExec=editor\n")), id, path, QString(), AppList::InstalledTest())
                     .has_value());
    }

    /** <summary>As built: spaces before a key and after a value are cut, and items of a list are cut too.</summary> */
    void asBuiltSpacesAreCut()
    {
        const auto e = parse(group(QStringLiteral("  Type=Application  \n\tName=Editor \n Exec=editor\n Icon=tool \nCategories= Office ; Game \n")));
        QVERIFY(e.has_value());
        QCOMPARE(e->name, QStringLiteral("Editor"));
        QCOMPARE(e->icon, QStringLiteral("tool"));
        QCOMPARE(e->groups, (QStringList{QStringLiteral("Games"), QStringLiteral("Office")}));
    }

    /** <summary>As built: a folder named like a launcher file, and a link that points nowhere, do not hide a real file of that name in a later folder.</summary> */
    void asBuiltNonFilesDoNotHideLaterFiles()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString one = tmp.filePath(QStringLiteral("one"));
        const QString two = tmp.filePath(QStringLiteral("two"));
        QVERIFY(QDir().mkpath(one + QStringLiteral("/folder.desktop")));
        QVERIFY(QFile::link(tmp.filePath(QStringLiteral("gone/missing.desktop")), one + QStringLiteral("/broken.desktop")));
        QVERIFY(writeEntry(two + QStringLiteral("/folder.desktop"), QStringLiteral("Folder Name")));
        QVERIFY(writeEntry(two + QStringLiteral("/broken.desktop"), QStringLiteral("Broken Name")));
        QCOMPARE(AppList::entriesInFolders({one, two}, QString(), kYes).size(), 2);
    }

    /** <summary>As built: equal names are ordered by file name in exact case, capitals before small letters.</summary> */
    void asBuiltTieBreakIsExactCase()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString dir = tmp.filePath(QStringLiteral("apps"));
        QVERIFY(writeEntry(dir + QStringLiteral("/b.desktop"), QStringLiteral("Same")));
        QVERIFY(writeEntry(dir + QStringLiteral("/B.desktop"), QStringLiteral("Same")));
        QVERIFY(writeEntry(dir + QStringLiteral("/a.desktop"), QStringLiteral("Same")));
        const QList<AppList::Entry> out = AppList::entriesInFolders({dir}, QString(), kYes);
        QCOMPARE(out.size(), 3);
        QCOMPARE(out.at(0).id, QStringLiteral("B.desktop"));
        QCOMPARE(out.at(1).id, QStringLiteral("a.desktop"));
        QCOMPARE(out.at(2).id, QStringLiteral("b.desktop"));
    }

    /** <summary>As built: an empty folder name, in the folder list or in the search path, never means the current folder.</summary> */
    void asBuiltEmptyFolderIsNotTheCurrentFolder()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString old = QDir::currentPath();
        QVERIFY(writeEntry(tmp.filePath(QStringLiteral("here.desktop")), QStringLiteral("Here")));
        const QString tool = tmp.filePath(QStringLiteral("tool"));
        QVERIFY(writeFile(tool, "#!/bin/sh\n"));
        QVERIFY(QFile::setPermissions(tool, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner));
        QVERIFY(QDir::setCurrent(tmp.path()));
        const bool listed = !AppList::entriesInFolders({QString()}, QString(), kYes).isEmpty();
        const bool found = AppList::programInstalled(QStringLiteral("tool"), {QString()});
        QVERIFY(QDir::setCurrent(old));
        QVERIFY(!listed);
        QVERIFY(!found);
    }

    // The start command (PLAN.md section 17.9). No test starts anything.

    /** <summary>With the desktop's own tool installed, the command is that tool, "exec" and the launcher file's path as one argument.</summary> */
    void startCommandUsesTheDesktopToolFirst()
    {
        QStringList asked;
        const AppList::InstalledTest both = [&asked](const QString &program) {
            asked.append(program);
            return true;
        };
        const QString path = QStringLiteral("/usr/share/applications/my editor.desktop");
        QCOMPARE(AppList::startCommand(path, QStringLiteral("my editor.desktop"), both),
                 (QStringList{QStringLiteral("kioclient"), QStringLiteral("exec"), path}));
        // Quotes and dashes inside a path are passed on untouched.
        const QString odd = QStringLiteral("/opt/example/-it's \"odd\".desktop");
        QCOMPARE(AppList::startCommand(odd, QStringLiteral("x.desktop"), kYes).value(2), odd);
        // The second tool is not even asked about when the first is there.
        QCOMPARE(asked, QStringList{QStringLiteral("kioclient")});
    }

    /** <summary>Without the first tool, the second is used with the application's name less its suffix.</summary> */
    void startCommandFallsBackToTheSecondTool()
    {
        const AppList::InstalledTest onlySecond = [](const QString &program) { return program == QLatin1String("kstart"); };
        QCOMPARE(AppList::startCommand(QStringLiteral("/usr/share/applications/org.example.editor.desktop"),
                                       QStringLiteral("org.example.editor.desktop"), onlySecond),
                 (QStringList{QStringLiteral("kstart"), QStringLiteral("--application=org.example.editor")}));
        // A name that starts with a dash stays inside the one argument.
        QCOMPARE(AppList::startCommand(QStringLiteral("/usr/share/applications/-x.desktop"), QStringLiteral("-x.desktop"), onlySecond),
                 (QStringList{QStringLiteral("kstart"), QStringLiteral("--application=-x")}));
    }

    /**
     * <summary>Without either KDE tool, GLib's gio starts the entry by its path; with a KDE tool there, that one is still used.</summary>
     * <remarks>PLAN.md section 25.3. Added after the test audit of 2nd December 2026.</remarks>
     */
    void startCommandFallsBackToGio()
    {
        const QString path = QStringLiteral("/usr/share/applications/org.example.editor.desktop");
        const QString id = QStringLiteral("org.example.editor.desktop");
        const AppList::InstalledTest onlyGio = [](const QString &program) { return program == QLatin1String("gio"); };
        QCOMPARE(AppList::startCommand(path, id, onlyGio), (QStringList{QStringLiteral("gio"), QStringLiteral("launch"), path}));
        const AppList::InstalledTest kstartAndGio = [](const QString &program) {
            return program == QLatin1String("kstart") || program == QLatin1String("gio");
        };
        QCOMPARE(AppList::startCommand(path, id, kstartAndGio).value(0), QStringLiteral("kstart"));
    }

    /**
     * <summary>Entries are read against the desktop and Qt platform passed in, not Plasma's and Wayland's, when they are given.</summary>
     * <remarks>PLAN.md section 25.3: Cinnamon's menu holds Cinnamon's applications. Added after the test audit of 2nd December 2026.</remarks>
     */
    void entriesFollowTheGivenDesktopAndPlatform()
    {
        const QString base = QStringLiteral("[Desktop Entry]\nType=Application\nName=Thing\nExec=thing\n");
        const QString path = QStringLiteral("/usr/share/applications/thing.desktop");
        const QString id = QStringLiteral("thing.desktop");
        const QStringList cinnamon{QStringLiteral("X-Cinnamon")};
        const QString onlyCinnamon = base + QStringLiteral("OnlyShowIn=X-Cinnamon;\n");
        QVERIFY(AppList::entryFromText(onlyCinnamon, id, path, QString(), kYes, cinnamon, QStringLiteral("xcb")).has_value());
        QVERIFY(!AppList::entryFromText(onlyCinnamon, id, path, QString(), kYes).has_value());
        const QString notCinnamon = base + QStringLiteral("NotShowIn=X-Cinnamon;\n");
        QVERIFY(!AppList::entryFromText(notCinnamon, id, path, QString(), kYes, cinnamon, QStringLiteral("xcb")).has_value());
        QVERIFY(AppList::entryFromText(notCinnamon, id, path, QString(), kYes).has_value());
        const QString onlyXcb = base + QStringLiteral("X-KDE-OnlyShowOnQtPlatforms=xcb;\n");
        QVERIFY(AppList::entryFromText(onlyXcb, id, path, QString(), kYes, cinnamon, QStringLiteral("xcb")).has_value());
        QVERIFY(!AppList::entryFromText(onlyXcb, id, path, QString(), kYes).has_value());

        // The folder listing passes both on.
        QTemporaryDir dir;
        QFile file(dir.filePath(id));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(onlyCinnamon.toUtf8());
        file.close();
        QCOMPARE(AppList::entriesInFolders({dir.path()}, QString(), kYes, cinnamon, QStringLiteral("xcb")).size(), 1);
        QCOMPARE(AppList::entriesInFolders({dir.path()}, QString(), kYes).size(), 0);
    }

    /** <summary>With neither tool, with no test, with an empty path, or with a name the second tool cannot use, there is no command.</summary> */
    void startCommandCanBeEmpty()
    {
        const QString path = QStringLiteral("/usr/share/applications/editor.desktop");
        const QString id = QStringLiteral("editor.desktop");
        QVERIFY(AppList::startCommand(path, id, kNo).isEmpty());
        QVERIFY(AppList::startCommand(path, id, AppList::InstalledTest()).isEmpty());
        QVERIFY(AppList::startCommand(QString(), id, kYes).isEmpty());
        // A path that is not absolute could be read as an option by the tool.
        QVERIFY(AppList::startCommand(QStringLiteral("-editor.desktop"), id, kYes).isEmpty());
        QVERIFY(AppList::startCommand(QStringLiteral("apps/editor.desktop"), id, kYes).isEmpty());
        const AppList::InstalledTest onlySecond = [](const QString &program) { return program == QLatin1String("kstart"); };
        QVERIFY(AppList::startCommand(path, QStringLiteral(".desktop"), onlySecond).isEmpty());
        QVERIFY(AppList::startCommand(path, QStringLiteral("editor"), onlySecond).isEmpty());
    }
};

QTEST_APPLESS_MAIN(TstAppList)
#include "tst_applist.moc"
