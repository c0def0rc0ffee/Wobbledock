/**
 * <summary>Spec only tests for DesktopRules: desktop names, OnlyShowIn and NotShowIn, and default launchers.</summary>
 * <remarks>
 * Written from the comments in DesktopRules.h and PLAN.md sections 25.3 and
 * 25.11 item 4 alone, without reading any implementation. Where the wording
 * leaves a case open, the test leaves it out rather than guess.
 * </remarks>
 */
#include <QtTest>

#include "DesktopRules.h"

using namespace Wobbledock::DesktopRules;

/** <summary>Spec tests for desktopNames, isKde, shownOn and defaultLaunchers.</summary> */
class TstSpecDesktopRules : public QObject
{
    Q_OBJECT

private:
    /** <summary>The two launchers every start has first.</summary> <returns>The file manager and browser addresses.</returns> */
    static QStringList commonStart()
    {
        return {QStringLiteral("preferred://filemanager"), QStringLiteral("preferred://browser")};
    }

private slots:
    /** <summary>An empty value gives no names.</summary> */
    void desktopNamesEmpty()
    {
        QVERIFY(desktopNames(QString()).isEmpty());
        QVERIFY(desktopNames(QStringLiteral("")).isEmpty());
    }

    /** <summary>A single name comes back as one item.</summary> */
    void desktopNamesSingle()
    {
        QCOMPARE(desktopNames(QStringLiteral("KDE")), QStringList{QStringLiteral("KDE")});
        QCOMPARE(desktopNames(QStringLiteral("X-Cinnamon")), QStringList{QStringLiteral("X-Cinnamon")});
    }

    /** <summary>Names are split at a colon and kept in order, with case unchanged.</summary> */
    void desktopNamesSplitInOrder()
    {
        QCOMPARE(desktopNames(QStringLiteral("ubuntu:GNOME")),
                 (QStringList{QStringLiteral("ubuntu"), QStringLiteral("GNOME")}));
        QCOMPARE(desktopNames(QStringLiteral("a:B:c")),
                 (QStringList{QStringLiteral("a"), QStringLiteral("B"), QStringLiteral("c")}));
    }

    /** <summary>Spaces round each name are taken off.</summary> */
    void desktopNamesTrimsSpaces()
    {
        QCOMPARE(desktopNames(QStringLiteral("  ubuntu : GNOME  ")),
                 (QStringList{QStringLiteral("ubuntu"), QStringLiteral("GNOME")}));
    }

    /** <summary>Empty names, from doubled, leading or trailing colons, are left out.</summary> */
    void desktopNamesDropsEmptyItems()
    {
        QCOMPARE(desktopNames(QStringLiteral(":a::b:")), (QStringList{QStringLiteral("a"), QStringLiteral("b")}));
        QVERIFY(desktopNames(QStringLiteral(":")).isEmpty());
        QVERIFY(desktopNames(QStringLiteral(" : ")).isEmpty());
    }

    /** <summary>A name that is only spaces is an empty name and is left out.</summary> */
    void desktopNamesWhitespaceOnlyItemDropped()
    {
        QCOMPARE(desktopNames(QStringLiteral("a:   :b")), (QStringList{QStringLiteral("a"), QStringLiteral("b")}));
    }

    /** <summary>isKde is true when any name is exactly KDE.</summary> */
    void isKdeTrueForKde()
    {
        QVERIFY(isKde({QStringLiteral("KDE")}));
        QVERIFY(isKde({QStringLiteral("ubuntu"), QStringLiteral("KDE")}));
    }

    /** <summary>isKde is false for other desktops, an empty list, and any other spelling of KDE.</summary> */
    void isKdeFalseOtherwise()
    {
        QVERIFY(!isKde({}));
        QVERIFY(!isKde({QStringLiteral("X-Cinnamon")}));
        QVERIFY(!isKde({QStringLiteral("GNOME"), QStringLiteral("ubuntu")}));
        QVERIFY(!isKde({QStringLiteral("kde")}));
        QVERIFY(!isKde({QStringLiteral("Kde")}));
        QVERIFY(!isKde({QStringLiteral("KDE5")}));
    }

    /** <summary>An entry with neither key is shown everywhere, including with no desktop names.</summary> */
    void shownOnNoKeysShown()
    {
        QVERIFY(shownOn({}, false, {}, {QStringLiteral("KDE")}));
        QVERIFY(shownOn({}, false, {}, {QStringLiteral("X-Cinnamon")}));
        QVERIFY(shownOn({}, false, {}, {}));
    }

    /** <summary>OnlyShowIn shows the entry when any item equals any desktop name.</summary> */
    void shownOnOnlyShowInMatch()
    {
        QVERIFY(shownOn({QStringLiteral("KDE")}, true, {}, {QStringLiteral("KDE")}));
        QVERIFY(shownOn({QStringLiteral("GNOME"), QStringLiteral("X-Cinnamon")}, true, {},
                        {QStringLiteral("ubuntu"), QStringLiteral("X-Cinnamon")}));
    }

    /** <summary>OnlyShowIn hides the entry when no item equals any desktop name.</summary> */
    void shownOnOnlyShowInNoMatch()
    {
        QVERIFY(!shownOn({QStringLiteral("KDE")}, true, {}, {QStringLiteral("X-Cinnamon")}));
        QVERIFY(!shownOn({QStringLiteral("GNOME"), QStringLiteral("Unity")}, true, {},
                         {QStringLiteral("X-Cinnamon")}));
    }

    /** <summary>An OnlyShowIn key that is present but empty matches nothing, so the entry is hidden.</summary> */
    void shownOnEmptyOnlyShowInKeyHides()
    {
        QVERIFY(!shownOn({}, true, {}, {QStringLiteral("KDE")}));
    }

    /** <summary>NotShowIn hides the entry when any item equals any desktop name.</summary> */
    void shownOnNotShowInMatchHides()
    {
        QVERIFY(!shownOn({}, false, {QStringLiteral("X-Cinnamon")}, {QStringLiteral("X-Cinnamon")}));
        QVERIFY(!shownOn({}, false, {QStringLiteral("GNOME"), QStringLiteral("KDE")},
                         {QStringLiteral("ubuntu"), QStringLiteral("KDE")}));
    }

    /** <summary>NotShowIn leaves the entry shown when no item equals any desktop name.</summary> */
    void shownOnNotShowInNoMatchShows()
    {
        QVERIFY(shownOn({}, false, {QStringLiteral("GNOME")}, {QStringLiteral("X-Cinnamon")}));
    }

    /** <summary>An entry that passes OnlyShowIn is still hidden when NotShowIn names the desktop.</summary> */
    void shownOnNotShowInOverridesOnlyShowIn()
    {
        QVERIFY(!shownOn({QStringLiteral("KDE")}, true, {QStringLiteral("KDE")}, {QStringLiteral("KDE")}));
    }

    /** <summary>An entry that passes both keys is shown.</summary> */
    void shownOnBothKeysPassShown()
    {
        QVERIFY(shownOn({QStringLiteral("KDE"), QStringLiteral("GNOME")}, true, {QStringLiteral("Unity")},
                        {QStringLiteral("GNOME")}));
    }

    /** <summary>Names are compared exactly, so case differences do not match.</summary> */
    void shownOnComparesExactly()
    {
        QVERIFY(!shownOn({QStringLiteral("kde")}, true, {}, {QStringLiteral("KDE")}));
        QVERIFY(shownOn({}, false, {QStringLiteral("kde")}, {QStringLiteral("KDE")}));
    }

    /** <summary>With no desktop names, an entry with an OnlyShowIn key is never shown.</summary> */
    void shownOnNoNamesOnlyShowInNeverShown()
    {
        QVERIFY(!shownOn({QStringLiteral("KDE")}, true, {}, {}));
        QVERIFY(!shownOn({}, true, {}, {}));
    }

    /** <summary>With no desktop names, NotShowIn excludes nothing.</summary> */
    void shownOnNoNamesNotShowInExcludesNothing()
    {
        QVERIFY(shownOn({}, false, {QStringLiteral("KDE"), QStringLiteral("GNOME")}, {}));
    }

    /** <summary>On KDE the defaults are exactly the four of version 3.4.0, with nothing installed.</summary> */
    void defaultsKdeExactWithNothingInstalled()
    {
        const QStringList expected{QStringLiteral("preferred://filemanager"), QStringLiteral("preferred://browser"),
                                   QStringLiteral("applications:org.kde.konsole.desktop"),
                                   QStringLiteral("applications:systemsettings.desktop")};
        QCOMPARE(defaultLaunchers({QStringLiteral("KDE")}, {}), expected);
    }

    /** <summary>On KDE the defaults ignore what is installed.</summary> */
    void defaultsKdeIgnoreInstalled()
    {
        const QStringList expected{QStringLiteral("preferred://filemanager"), QStringLiteral("preferred://browser"),
                                   QStringLiteral("applications:org.kde.konsole.desktop"),
                                   QStringLiteral("applications:systemsettings.desktop")};
        const QStringList installed{QStringLiteral("org.gnome.Terminal.desktop"), QStringLiteral("xterm.desktop"),
                                    QStringLiteral("cinnamon-settings.desktop")};
        QCOMPARE(defaultLaunchers({QStringLiteral("KDE")}, installed), expected);
    }

    /** <summary>Elsewhere with nothing installed, only the file manager and browser are offered.</summary> */
    void defaultsOtherNothingInstalled()
    {
        QCOMPARE(defaultLaunchers({QStringLiteral("X-Cinnamon")}, {}), commonStart());
        QCOMPARE(defaultLaunchers({QStringLiteral("X-Cinnamon")}, {QStringLiteral("unrelated.desktop")}), commonStart());
    }

    /** <summary>A realistic Cinnamon set gives the file manager, browser, terminal and settings, in that order.</summary> */
    void defaultsCinnamonRealistic()
    {
        const QStringList installed{QStringLiteral("firefox.desktop"), QStringLiteral("xterm.desktop"),
                                    QStringLiteral("cinnamon-settings.desktop"), QStringLiteral("nemo.desktop")};
        const QStringList expected{QStringLiteral("preferred://filemanager"), QStringLiteral("preferred://browser"),
                                   QStringLiteral("applications:xterm.desktop"),
                                   QStringLiteral("applications:cinnamon-settings.desktop")};
        QCOMPARE(defaultLaunchers({QStringLiteral("X-Cinnamon")}, installed), expected);
    }

    /** <summary>The first installed terminal in the fixed order is chosen, whatever order the installed list has.</summary> */
    void defaultsTerminalPriority()
    {
        const QStringList names{QStringLiteral("GNOME")};
        QStringList installed{QStringLiteral("xterm.desktop"), QStringLiteral("xfce4-terminal.desktop"),
                              QStringLiteral("org.kde.konsole.desktop"), QStringLiteral("org.gnome.Terminal.desktop")};
        QCOMPARE(defaultLaunchers(names, installed).value(2), QStringLiteral("applications:org.gnome.Terminal.desktop"));

        installed.removeAll(QStringLiteral("org.gnome.Terminal.desktop"));
        QCOMPARE(defaultLaunchers(names, installed).value(2), QStringLiteral("applications:org.kde.konsole.desktop"));

        installed.removeAll(QStringLiteral("org.kde.konsole.desktop"));
        QCOMPARE(defaultLaunchers(names, installed).value(2), QStringLiteral("applications:xfce4-terminal.desktop"));

        installed.removeAll(QStringLiteral("xfce4-terminal.desktop"));
        QCOMPARE(defaultLaunchers(names, installed).value(2), QStringLiteral("applications:xterm.desktop"));
    }

    /** <summary>The first installed settings tool in the fixed order is chosen.</summary> */
    void defaultsSettingsPriority()
    {
        const QStringList names{QStringLiteral("GNOME")};
        QStringList installed{QStringLiteral("systemsettings.desktop"), QStringLiteral("org.gnome.Settings.desktop"),
                              QStringLiteral("cinnamon-settings.desktop")};
        QCOMPARE(defaultLaunchers(names, installed).last(), QStringLiteral("applications:cinnamon-settings.desktop"));

        installed.removeAll(QStringLiteral("cinnamon-settings.desktop"));
        QCOMPARE(defaultLaunchers(names, installed).last(), QStringLiteral("applications:org.gnome.Settings.desktop"));

        installed.removeAll(QStringLiteral("org.gnome.Settings.desktop"));
        QCOMPARE(defaultLaunchers(names, installed).last(), QStringLiteral("applications:systemsettings.desktop"));
    }

    /** <summary>A group with none installed adds nothing, so a terminal alone gives three launchers.</summary> */
    void defaultsTerminalOnly()
    {
        const QStringList expected = commonStart() + QStringList{QStringLiteral("applications:xterm.desktop")};
        QCOMPARE(defaultLaunchers({QStringLiteral("GNOME")}, {QStringLiteral("xterm.desktop")}), expected);
    }

    /** <summary>A group with none installed adds nothing, so a settings tool alone gives three launchers.</summary> */
    void defaultsSettingsOnly()
    {
        const QStringList expected = commonStart() + QStringList{QStringLiteral("applications:org.gnome.Settings.desktop")};
        QCOMPARE(defaultLaunchers({QStringLiteral("GNOME")}, {QStringLiteral("org.gnome.Settings.desktop")}), expected);
    }

    /** <summary>With no desktop names at all, the desktop is not KDE and the installed rules apply.</summary> */
    void defaultsNoNamesIsNotKde()
    {
        QCOMPARE(defaultLaunchers({}, {}), commonStart());
        const QStringList expected = commonStart() + QStringList{QStringLiteral("applications:xterm.desktop")};
        QCOMPARE(defaultLaunchers({}, {QStringLiteral("xterm.desktop")}), expected);
    }

    /** <summary>Elsewhere, a Plasma terminal and settings tool are used when they are what is installed.</summary> */
    void defaultsOtherUsesInstalledKdeTools()
    {
        const QStringList expected = commonStart()
            + QStringList{QStringLiteral("applications:org.kde.konsole.desktop"),
                          QStringLiteral("applications:systemsettings.desktop")};
        QCOMPARE(defaultLaunchers({QStringLiteral("LXQt")},
                                  {QStringLiteral("org.kde.konsole.desktop"), QStringLiteral("systemsettings.desktop")}),
                 expected);
    }

    /** <summary>Elsewhere, KDE tools that are not installed are never listed.</summary> */
    void defaultsOtherNeverListsMissingKdeTools()
    {
        const QStringList result = defaultLaunchers({QStringLiteral("X-Cinnamon")}, {QStringLiteral("xterm.desktop")});
        QVERIFY(!result.contains(QStringLiteral("applications:org.kde.konsole.desktop")));
        QVERIFY(!result.contains(QStringLiteral("applications:systemsettings.desktop")));
    }
};

QTEST_GUILESS_MAIN(TstSpecDesktopRules)
#include "tst_spec_desktoprules.moc"
