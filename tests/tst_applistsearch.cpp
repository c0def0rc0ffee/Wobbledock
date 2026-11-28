/**
 * <summary>Unit tests for the search rule in src/AppList.h.</summary>
 * <remarks>
 * Written from the search rule (plan section 17.11) alone, with the launcher
 * text rules of section 17.7 for the two new entry fields. AppList::entryFromText
 * and AppList::search are pure. Search tests build entries directly, so they do
 * not depend on file parsing. Cases the rule is silent on are deliberately not
 * tested.
 * </remarks>
 */
#include <QtTest>

#include <QList>
#include <QString>
#include <QStringList>

#include <functional>
#include <optional>

#include "AppList.h"

namespace
{
/** <summary>A test that says every program is installed.</summary> */
const AppList::InstalledTest kYes = [](const QString &) { return true; };
} // namespace

/** <summary>Tests for the two new entry fields and for the search.</summary> */
class TstAppListSearch : public QObject
{
    Q_OBJECT

private:
    /**
     * <summary>Wraps lines in the desktop entry group header, after the three standard keys.</summary>
     * <param name="extra">Extra lines added after the standard keys.</param>
     * <returns>The full launcher text.</returns>
     */
    static QString text(const QString &extra)
    {
        return QStringLiteral("[Desktop Entry]\nType=Application\nName=Editor\nExec=editor\n") + extra;
    }

    /**
     * <summary>Reads launcher text with the always installed test.</summary>
     * <param name="body">The launcher file text.</param>
     * <param name="language">The session language.</param>
     * <returns>The entry, or nothing.</returns>
     */
    static std::optional<AppList::Entry> parse(const QString &body, const QString &language = QString())
    {
        return AppList::entryFromText(body, QStringLiteral("editor.desktop"), QStringLiteral("/usr/share/applications/editor.desktop"),
                                      language, kYes);
    }

    /**
     * <summary>Gives the generic name read from extra lines.</summary>
     * <param name="extra">Extra lines added after the standard keys.</param>
     * <param name="language">The session language.</param>
     * <returns>The generic name, or the word MISSING when no entry resulted.</returns>
     */
    static QString genericOf(const QString &extra, const QString &language)
    {
        const auto e = parse(text(extra), language);
        return e ? e->genericName : QStringLiteral("MISSING");
    }

    /**
     * <summary>Gives the keywords read from extra lines.</summary>
     * <param name="extra">Extra lines added after the standard keys.</param>
     * <param name="language">The session language.</param>
     * <returns>The keywords, or a one item list holding MISSING when no entry resulted.</returns>
     */
    static QStringList keywordsOf(const QString &extra, const QString &language)
    {
        const auto e = parse(text(extra), language);
        return e ? e->keywords : QStringList{QStringLiteral("MISSING")};
    }

    /**
     * <summary>Builds an entry for the search tests.</summary>
     * <param name="name">The name.</param>
     * <param name="generic">The generic name.</param>
     * <param name="keywords">The keywords.</param>
     * <param name="id">The id, which also gives the path and a unique identity.</param>
     * <returns>The entry.</returns>
     */
    static AppList::Entry make(const QString &name, const QString &generic = QString(), const QStringList &keywords = QStringList(),
                               const QString &id = QStringLiteral("x"))
    {
        AppList::Entry e;
        e.id = id;
        e.path = QStringLiteral("/apps/") + id;
        e.name = name;
        e.icon = QStringLiteral("icon-") + id;
        e.groups = QStringList{QStringLiteral("Other")};
        e.genericName = generic;
        e.keywords = keywords;
        return e;
    }

    /**
     * <summary>Gives the ids of a result, in order.</summary>
     * <param name="list">The result.</param>
     * <returns>The ids.</returns>
     */
    static QStringList ids(const QList<AppList::Entry> &list)
    {
        QStringList out;
        for (const AppList::Entry &e : list)
            out << e.id;
        return out;
    }

    /**
     * <summary>Works out the rank an entry earns for some text.</summary>
     * <remarks>
     * Five probe entries, one for each rank, are searched together with the entry,
     * which goes last. The entry sits after the probe of its own rank, so the last
     * probe before it gives its rank. The text must be plain letters.
     * </remarks>
     * <param name="entry">The entry, whose id must be x.</param>
     * <param name="typed">The text to search for.</param>
     * <returns>The rank from 1 to 5, or 0 when the entry is not in the result.</returns>
     */
    static int rankOf(const AppList::Entry &entry, const QString &typed)
    {
        const QString t = typed.trimmed();
        const QString q = QStringLiteral("q") + t;
        const QList<AppList::Entry> all{
            make(QStringLiteral("n"), QString(), QStringList{q}, QStringLiteral("p5")),
            make(QStringLiteral("n"), q, QStringList(), QStringLiteral("p4")),
            make(q, QString(), QStringList(), QStringLiteral("p3")),
            make(QStringLiteral("a ") + t, QString(), QStringList(), QStringLiteral("p2")),
            make(t + QStringLiteral("x"), QString(), QStringList(), QStringLiteral("p1")),
            entry,
        };
        const QStringList order = ids(AppList::search(all, typed));
        const int at = order.indexOf(QStringLiteral("x"));
        if (at < 0)
            return 0;
        for (int i = at - 1; i >= 0; --i) {
            if (order.at(i).startsWith(QLatin1Char('p')))
                return order.at(i).mid(1).toInt();
        }
        return 0;
    }

private slots:
    // ---- genericName ----

    /** <summary>A generic name for the language with country is picked first.</summary> */
    void genericNameUsesLanguageWithCountry()
    {
        const QString extra = QStringLiteral("GenericName=Plain\nGenericName[en]=Lang\nGenericName[en_GB]=Both\n");
        QCOMPARE(genericOf(extra, QStringLiteral("en_GB")), QStringLiteral("Both"));
    }

    /** <summary>With the language alone, the key for that language is picked, then the plain key.</summary> */
    void genericNameUsesLanguageAlone()
    {
        const QString extra = QStringLiteral("GenericName=Plain\nGenericName[en]=Lang\nGenericName[en_GB]=Both\n");
        QCOMPARE(genericOf(extra, QStringLiteral("en")), QStringLiteral("Lang"));
    }

    /** <summary>With an empty language only the plain key is used.</summary> */
    void genericNameWithEmptyLanguageUsesPlainKey()
    {
        const QString extra = QStringLiteral("GenericName[en_GB]=Both\nGenericName[en]=Lang\nGenericName=Plain\n");
        QCOMPARE(genericOf(extra, QString()), QStringLiteral("Plain"));
        QCOMPARE(genericOf(QStringLiteral("GenericName[en]=Lang\n"), QString()), QString());
    }

    /** <summary>Each fall back step is taken when the better key is missing.</summary> */
    void genericNameFallsBack()
    {
        QCOMPARE(genericOf(QStringLiteral("GenericName=Plain\nGenericName[en]=Lang\n"), QStringLiteral("en_GB")),
                 QStringLiteral("Lang"));
        QCOMPARE(genericOf(QStringLiteral("GenericName=Plain\n"), QStringLiteral("en_GB")), QStringLiteral("Plain"));
        QCOMPARE(genericOf(QStringLiteral("GenericName=Plain\nGenericName[en_GB]=Both\n"), QStringLiteral("en")),
                 QStringLiteral("Plain"));
    }

    /** <summary>A translated key that is present but empty falls through to the next.</summary> */
    void genericNameEmptyTranslationFallsThrough()
    {
        QCOMPARE(genericOf(QStringLiteral("GenericName[en_GB]=\nGenericName[en]=Lang\nGenericName=Plain\n"), QStringLiteral("en_GB")),
                 QStringLiteral("Lang"));
        QCOMPARE(genericOf(QStringLiteral("GenericName[en_GB]=\nGenericName[en]=\nGenericName=Plain\n"), QStringLiteral("en_GB")),
                 QStringLiteral("Plain"));
    }

    /** <summary>With no generic name at all the field is empty.</summary> */
    void genericNameNoneGivesEmpty()
    {
        QCOMPARE(genericOf(QString(), QStringLiteral("en_GB")), QString());
        QVERIFY(genericOf(QString(), QStringLiteral("en_GB")).isEmpty());
    }

    /** <summary>A missing or empty generic name never leaves the entry out.</summary> */
    void genericNameMissingOrEmptyKeepsEntry()
    {
        QVERIFY(parse(text(QString()), QStringLiteral("en_GB")).has_value());
        QVERIFY(parse(text(QStringLiteral("GenericName=\n")), QStringLiteral("en_GB")).has_value());
        QVERIFY(parse(text(QStringLiteral("GenericName[en_GB]=\n")), QStringLiteral("en_GB")).has_value());
    }

    // ---- keywords ----

    /** <summary>Keywords use the same fall back: first key present and not empty.</summary> */
    void keywordsFallBack()
    {
        const QString all = QStringLiteral("Keywords=plain;\nKeywords[en]=lang;\nKeywords[en_GB]=both;\n");
        QCOMPARE(keywordsOf(all, QStringLiteral("en_GB")), (QStringList{QStringLiteral("both")}));
        QCOMPARE(keywordsOf(all, QStringLiteral("en")), (QStringList{QStringLiteral("lang")}));
        QCOMPARE(keywordsOf(all, QString()), (QStringList{QStringLiteral("plain")}));
        QCOMPARE(keywordsOf(QStringLiteral("Keywords=plain\nKeywords[en]=lang\n"), QStringLiteral("en_GB")),
                 (QStringList{QStringLiteral("lang")}));
        QCOMPARE(keywordsOf(QStringLiteral("Keywords=plain\n"), QStringLiteral("en_GB")), (QStringList{QStringLiteral("plain")}));
    }

    /** <summary>A translated keywords key that is present but empty falls through.</summary> */
    void keywordsEmptyTranslationFallsThrough()
    {
        QCOMPARE(keywordsOf(QStringLiteral("Keywords[en_GB]=\nKeywords[en]=lang\nKeywords=plain\n"), QStringLiteral("en_GB")),
                 (QStringList{QStringLiteral("lang")}));
        QCOMPARE(keywordsOf(QStringLiteral("Keywords[en_GB]=\nKeywords[en]=\nKeywords=plain\n"), QStringLiteral("en_GB")),
                 (QStringList{QStringLiteral("plain")}));
    }

    /** <summary>Keywords are split at semicolons, with spaces cut, empty items dropped, order and repeats kept.</summary> */
    void keywordsAreSplitAndTidied()
    {
        QCOMPARE(keywordsOf(QStringLiteral("Keywords=one;two;three\n"), QString()),
                 (QStringList{QStringLiteral("one"), QStringLiteral("two"), QStringLiteral("three")}));
        QCOMPARE(keywordsOf(QStringLiteral("Keywords=  one ; two  ;three  ;\n"), QString()),
                 (QStringList{QStringLiteral("one"), QStringLiteral("two"), QStringLiteral("three")}));
        QCOMPARE(keywordsOf(QStringLiteral("Keywords=;;one;;   ;two;;\n"), QString()),
                 (QStringList{QStringLiteral("one"), QStringLiteral("two")}));
        QCOMPARE(keywordsOf(QStringLiteral("Keywords=zeta;alpha;mid\n"), QString()),
                 (QStringList{QStringLiteral("zeta"), QStringLiteral("alpha"), QStringLiteral("mid")}));
        QCOMPARE(keywordsOf(QStringLiteral("Keywords=same;other;same\n"), QString()),
                 (QStringList{QStringLiteral("same"), QStringLiteral("other"), QStringLiteral("same")}));
    }

    /** <summary>With no keywords the list is empty, and the entry is still kept.</summary> */
    void keywordsNoneGivesEmptyList()
    {
        const auto none = parse(text(QString()), QStringLiteral("en_GB"));
        QVERIFY(none.has_value());
        QVERIFY(none->keywords.isEmpty());
        const auto blank = parse(text(QStringLiteral("Keywords=\n")), QStringLiteral("en_GB"));
        QVERIFY(blank.has_value());
        QVERIFY(blank->keywords.isEmpty());
    }

    /** <summary>The other five fields are unaffected by the new keys.</summary> */
    void otherFieldsAreUnaffected()
    {
        const QString body = QStringLiteral(
            "[Desktop Entry]\nType=Application\nName=Editor\nName[en]=Text Editor\nExec=editor\nIcon=editor-icon\n"
            "Categories=Utility;TextEditor;\nGenericName=Kind\nKeywords=a;b;\n");
        const auto e = parse(body, QStringLiteral("en_GB"));
        QVERIFY(e.has_value());
        QCOMPARE(e->id, QStringLiteral("editor.desktop"));
        QCOMPARE(e->path, QStringLiteral("/usr/share/applications/editor.desktop"));
        QCOMPARE(e->name, QStringLiteral("Text Editor"));
        QCOMPARE(e->icon, QStringLiteral("editor-icon"));
        QCOMPARE(e->groups, (QStringList{QStringLiteral("Utilities")}));
        QCOMPARE(e->genericName, QStringLiteral("Kind"));
        QCOMPARE(e->keywords, (QStringList{QStringLiteral("a"), QStringLiteral("b")}));
    }

    /** <summary>Equality tells apart two entries that differ only in the generic name.</summary> */
    void equalityNoticesGenericName()
    {
        const AppList::Entry a = make(QStringLiteral("Editor"), QStringLiteral("One"));
        AppList::Entry b = a;
        QVERIFY(a == b);
        b.genericName = QStringLiteral("Two");
        QVERIFY(!(a == b));
    }

    /** <summary>Equality tells apart two entries that differ only in the keywords.</summary> */
    void equalityNoticesKeywords()
    {
        const AppList::Entry a = make(QStringLiteral("Editor"), QString(), QStringList{QStringLiteral("a"), QStringLiteral("b")});
        AppList::Entry b = a;
        QVERIFY(a == b);
        b.keywords = QStringList{QStringLiteral("a"), QStringLiteral("c")};
        QVERIFY(!(a == b));
        b.keywords = QStringList{QStringLiteral("a")};
        QVERIFY(!(a == b));
    }

    // ---- search, point 1 and 2 ----

    /** <summary>Empty text, or text of white space only, gives an empty result.</summary> */
    void emptyAndWhiteSpaceTextGivesNothing()
    {
        const QList<AppList::Entry> list{make(QStringLiteral("Editor"), QStringLiteral("Text"), QStringList{QStringLiteral("k")})};
        QVERIFY(AppList::search(list, QString()).isEmpty());
        QVERIFY(AppList::search(list, QStringLiteral("")).isEmpty());
        QVERIFY(AppList::search(list, QStringLiteral("   ")).isEmpty());
        QVERIFY(AppList::search(list, QStringLiteral(" \t\n ")).isEmpty());
    }

    /** <summary>White space at both ends of the text is cut.</summary> */
    void textIsTrimmedAtTheEnds()
    {
        const QList<AppList::Entry> list{make(QStringLiteral("Editor"))};
        QCOMPARE(AppList::search(list, QStringLiteral("  edit")).size(), 1);
        QCOMPARE(AppList::search(list, QStringLiteral("edit  ")).size(), 1);
        QCOMPARE(AppList::search(list, QStringLiteral("\t edit \n")).size(), 1);
        QCOMPARE(rankOf(list.first(), QStringLiteral("  edit ")), 1);
        // Trimmed text must still not match when it is not there.
        QVERIFY(AppList::search(list, QStringLiteral("  zzz  ")).isEmpty());
    }

    /** <summary>White space inside the text is kept and must match as typed.</summary> */
    void innerWhiteSpaceIsKept()
    {
        const QList<AppList::Entry> list{make(QStringLiteral("Disk Usage Viewer"))};
        QCOMPARE(AppList::search(list, QStringLiteral("disk usage")).size(), 1);
        QVERIFY(AppList::search(list, QStringLiteral("disk  usage")).isEmpty());
        QVERIFY(AppList::search(list, QStringLiteral("diskusage")).isEmpty());
    }

    /** <summary>Case does not matter, in either direction, for rank 1.</summary> */
    void caseBlindRank1()
    {
        QCOMPARE(rankOf(make(QStringLiteral("EDITOR")), QStringLiteral("edit")), 1);
        QCOMPARE(rankOf(make(QStringLiteral("editor")), QStringLiteral("EDIT")), 1);
    }

    /** <summary>Case does not matter, in either direction, for rank 2.</summary> */
    void caseBlindRank2()
    {
        QCOMPARE(rankOf(make(QStringLiteral("Disk USAGE Viewer")), QStringLiteral("usage")), 2);
        QCOMPARE(rankOf(make(QStringLiteral("disk usage viewer")), QStringLiteral("USAGE")), 2);
    }

    /** <summary>Case does not matter, in either direction, for rank 3.</summary> */
    void caseBlindRank3()
    {
        QCOMPARE(rankOf(make(QStringLiteral("XEDITORX")), QStringLiteral("editor")), 3);
        QCOMPARE(rankOf(make(QStringLiteral("xeditorx")), QStringLiteral("EDITOR")), 3);
    }

    /** <summary>Case does not matter, in either direction, for rank 4.</summary> */
    void caseBlindRank4()
    {
        QCOMPARE(rankOf(make(QStringLiteral("Zzz"), QStringLiteral("TEXT Editor")), QStringLiteral("text")), 4);
        QCOMPARE(rankOf(make(QStringLiteral("Zzz"), QStringLiteral("text editor")), QStringLiteral("TEXT")), 4);
    }

    /** <summary>Case does not matter, in either direction, for rank 5.</summary> */
    void caseBlindRank5()
    {
        QCOMPARE(rankOf(make(QStringLiteral("Zzz"), QString(), QStringList{QStringLiteral("NOTES")}), QStringLiteral("notes")), 5);
        QCOMPARE(rankOf(make(QStringLiteral("Zzz"), QString(), QStringList{QStringLiteral("notes")}), QStringLiteral("NOTES")), 5);
    }

    // ---- search, point 3 ----

    /** <summary>A name that starts with the text earns rank 1 alone.</summary> */
    void rank1AloneByNameStart()
    {
        QCOMPARE(rankOf(make(QStringLiteral("Editor")), QStringLiteral("edi")), 1);
        QCOMPARE(rankOf(make(QStringLiteral("Editor")), QStringLiteral("editor")), 1);
    }

    /** <summary>A later word of the name starting with the text earns rank 2 alone.</summary> */
    void rank2AloneByLaterWord()
    {
        QCOMPARE(rankOf(make(QStringLiteral("Disk Usage Viewer")), QStringLiteral("usage")), 2);
        QCOMPARE(rankOf(make(QStringLiteral("Disk Usage Viewer")), QStringLiteral("view")), 2);
    }

    /** <summary>A name that holds the text elsewhere earns rank 3 alone.</summary> */
    void rank3AloneByNameAnywhere()
    {
        QCOMPARE(rankOf(make(QStringLiteral("Disk Usage Viewer")), QStringLiteral("sage")), 3);
        QCOMPARE(rankOf(make(QStringLiteral("Disk Usage Viewer")), QStringLiteral("ewer")), 3);
    }

    /** <summary>A generic name that holds the text anywhere earns rank 4 alone.</summary> */
    void rank4AloneByGenericName()
    {
        QCOMPARE(rankOf(make(QStringLiteral("Zzz"), QStringLiteral("Text Editor")), QStringLiteral("text")), 4);
        QCOMPARE(rankOf(make(QStringLiteral("Zzz"), QStringLiteral("Text Editor")), QStringLiteral("xt ed")), 4);
        QCOMPARE(rankOf(make(QStringLiteral("Zzz"), QStringLiteral("Text Editor")), QStringLiteral("itor")), 4);
    }

    /** <summary>Any one keyword that holds the text anywhere earns rank 5 alone.</summary> */
    void rank5AloneByKeyword()
    {
        const QStringList words{QStringLiteral("notes"), QStringLiteral("writing"), QStringLiteral("prose")};
        QCOMPARE(rankOf(make(QStringLiteral("Zzz"), QString(), words), QStringLiteral("notes")), 5);
        QCOMPARE(rankOf(make(QStringLiteral("Zzz"), QString(), words), QStringLiteral("riti")), 5);
        QCOMPARE(rankOf(make(QStringLiteral("Zzz"), QString(), words), QStringLiteral("rose")), 5);
    }

    /** <summary>A text that spans two keywords does not match them.</summary> */
    void textAcrossKeywordsDoesNotMatch()
    {
        const AppList::Entry e = make(QStringLiteral("Zzz"), QString(), QStringList{QStringLiteral("alpha"), QStringLiteral("beta")});
        QVERIFY(AppList::search(QList<AppList::Entry>{e}, QStringLiteral("alphabeta")).isEmpty());
        QVERIFY(AppList::search(QList<AppList::Entry>{e}, QStringLiteral("alpha;beta")).isEmpty());
    }

    /** <summary>The best rank wins, so an entry earning several ranks appears once, at the best.</summary> */
    void bestRankWins()
    {
        // Name starts with the text AND a keyword and the generic name hold it.
        const AppList::Entry e = make(QStringLiteral("Editor"), QStringLiteral("Text Editor"), QStringList{QStringLiteral("editing")});
        const QList<AppList::Entry> got = AppList::search(QList<AppList::Entry>{e}, QStringLiteral("edit"));
        QCOMPARE(got.size(), 1);
        QCOMPARE(rankOf(e, QStringLiteral("edit")), 1);

        // Rank 2 and 3 together (a later word starts with it, and it appears inside the name too).
        QCOMPARE(rankOf(make(QStringLiteral("My Usage Usager")), QStringLiteral("usage")), 2);
        // Rank 3 and 4 together.
        QCOMPARE(rankOf(make(QStringLiteral("Xusagex"), QStringLiteral("usage")), QStringLiteral("usage")), 3);
        // Rank 4 and 5 together.
        QCOMPARE(rankOf(make(QStringLiteral("Zzz"), QStringLiteral("usage"), QStringList{QStringLiteral("usage")}), QStringLiteral("usage")), 4);
    }

    // ---- word rule ----

    /** <summary>A word starts after a space, a hyphen, a dot, a bracket and an underscore.</summary> */
    void wordsStartAfterNonLettersAndNonDigits()
    {
        QCOMPARE(rankOf(make(QStringLiteral("Disk Usage")), QStringLiteral("usage")), 2);
        QCOMPARE(rankOf(make(QStringLiteral("Disk-Usage")), QStringLiteral("usage")), 2);
        QCOMPARE(rankOf(make(QStringLiteral("Disk.Usage")), QStringLiteral("usage")), 2);
        QCOMPARE(rankOf(make(QStringLiteral("Disk (Usage)")), QStringLiteral("usage")), 2);
        QCOMPARE(rankOf(make(QStringLiteral("Disk[Usage]")), QStringLiteral("usage")), 2);
        QCOMPARE(rankOf(make(QStringLiteral("Disk_Usage")), QStringLiteral("usage")), 2);
    }

    /** <summary>The spec example: in "Disk Usage-Viewer" the words start at D, U and V.</summary> */
    void specExampleWords()
    {
        const AppList::Entry e = make(QStringLiteral("Disk Usage-Viewer"));
        QCOMPARE(rankOf(e, QStringLiteral("disk")), 1);
        QCOMPARE(rankOf(e, QStringLiteral("usage")), 2);
        QCOMPARE(rankOf(e, QStringLiteral("viewer")), 2);
        QCOMPARE(rankOf(e, QStringLiteral("age")), 3);
    }

    /** <summary>A digit does not start a new word.</summary> */
    void digitDoesNotStartAWord()
    {
        QCOMPARE(rankOf(make(QStringLiteral("Editor2go")), QStringLiteral("go")), 3);
        QCOMPARE(rankOf(make(QStringLiteral("Tool7best")), QStringLiteral("best")), 3);
    }

    /** <summary>The first word counts as rank 1, not rank 2.</summary> */
    void firstWordIsRank1NotRank2()
    {
        QCOMPARE(rankOf(make(QStringLiteral("Disk Usage")), QStringLiteral("disk")), 1);
        QCOMPARE(rankOf(make(QStringLiteral("Disk Usage")), QStringLiteral("disk usage")), 1);
    }

    // ---- result shape ----

    /** <summary>The result holds rank 1 first, then 2, 3, 4 and 5, whatever the input order.</summary> */
    void resultIsInRankOrder()
    {
        const QList<AppList::Entry> list{
            make(QStringLiteral("Zzz"), QString(), QStringList{QStringLiteral("zq")}, QStringLiteral("r5")),
            make(QStringLiteral("Zzz"), QStringLiteral("xzqx"), QStringList(), QStringLiteral("r4")),
            make(QStringLiteral("Xzqx"), QString(), QStringList(), QStringLiteral("r3")),
            make(QStringLiteral("A zq"), QString(), QStringList(), QStringLiteral("r2")),
            make(QStringLiteral("Zq"), QString(), QStringList(), QStringLiteral("r1")),
        };
        QCOMPARE(ids(AppList::search(list, QStringLiteral("zq"))),
                 (QStringList{QStringLiteral("r1"), QStringLiteral("r2"), QStringLiteral("r3"), QStringLiteral("r4"), QStringLiteral("r5")}));
    }

    /** <summary>Within one rank the entries keep their input order, which here is not alphabetical.</summary> */
    void inputOrderKeptWithinARank()
    {
        const QList<AppList::Entry> list{
            make(QStringLiteral("Tool Zulu"), QString(), QStringList(), QStringLiteral("b1")),
            make(QStringLiteral("Tool Alpha"), QString(), QStringList(), QStringLiteral("b2")),
            make(QStringLiteral("Tool Mike"), QString(), QStringList(), QStringLiteral("b3")),
            make(QStringLiteral("Toolbox"), QString(), QStringList(), QStringLiteral("a1")),
            make(QStringLiteral("Tools"), QString(), QStringList(), QStringLiteral("a2")),
            make(QStringLiteral("Toolkit"), QString(), QStringList(), QStringLiteral("a3")),
        };
        // Rank 1: Toolbox, Tools, Toolkit, in that input order (not alphabetical). Rank 1 also for the "Tool ..." names.
        QCOMPARE(ids(AppList::search(list, QStringLiteral("tool"))),
                 (QStringList{QStringLiteral("b1"), QStringLiteral("b2"), QStringLiteral("b3"), QStringLiteral("a1"), QStringLiteral("a2"),
                              QStringLiteral("a3")}));
        // Rank 2 only: the order Zulu, Alpha, Mike is kept.
        const QList<AppList::Entry> second{
            make(QStringLiteral("My Zulu"), QString(), QStringList(), QStringLiteral("s1")),
            make(QStringLiteral("My Alpha"), QString(), QStringList(), QStringLiteral("s2")),
            make(QStringLiteral("My Mike"), QString(), QStringList(), QStringLiteral("s3")),
        };
        QCOMPARE(ids(AppList::search(second, QStringLiteral("m"))), (QStringList{QStringLiteral("s1"), QStringLiteral("s2"), QStringLiteral("s3")}));
        // Rank 5 only, with the same idea.
        const QList<AppList::Entry> fifth{
            make(QStringLiteral("Q"), QString(), QStringList{QStringLiteral("note")}, QStringLiteral("k1")),
            make(QStringLiteral("B"), QString(), QStringList{QStringLiteral("note")}, QStringLiteral("k2")),
            make(QStringLiteral("M"), QString(), QStringList{QStringLiteral("note")}, QStringLiteral("k3")),
        };
        QCOMPARE(ids(AppList::search(fifth, QStringLiteral("note"))), (QStringList{QStringLiteral("k1"), QStringLiteral("k2"), QStringLiteral("k3")}));
    }

    /** <summary>An entry matching nothing is left out.</summary> */
    void nonMatchingEntryIsLeftOut()
    {
        const QList<AppList::Entry> list{
            make(QStringLiteral("Editor"), QStringLiteral("Text"), QStringList{QStringLiteral("notes")}, QStringLiteral("e1")),
            make(QStringLiteral("Calculator"), QStringLiteral("Maths"), QStringList{QStringLiteral("sums")}, QStringLiteral("e2")),
        };
        QCOMPARE(ids(AppList::search(list, QStringLiteral("edit"))), (QStringList{QStringLiteral("e1")}));
        QVERIFY(AppList::search(list, QStringLiteral("nothing like it")).isEmpty());
    }

    /** <summary>The id, path, icon and groups are never searched.</summary> */
    void otherFieldsAreNeverSearched()
    {
        AppList::Entry e;
        e.id = QStringLiteral("marker-id.desktop");
        e.path = QStringLiteral("/marker-path/file.desktop");
        e.name = QStringLiteral("Editor");
        e.icon = QStringLiteral("marker-icon");
        e.groups = QStringList{QStringLiteral("Utilities")};
        e.genericName = QStringLiteral("Text");
        e.keywords = QStringList{QStringLiteral("notes")};
        const QList<AppList::Entry> list{e};
        QVERIFY(AppList::search(list, QStringLiteral("marker-id")).isEmpty());
        QVERIFY(AppList::search(list, QStringLiteral("marker-path")).isEmpty());
        QVERIFY(AppList::search(list, QStringLiteral("marker-icon")).isEmpty());
        QVERIFY(AppList::search(list, QStringLiteral("utilities")).isEmpty());
        QVERIFY(AppList::search(list, QStringLiteral("desktop")).isEmpty());
        // Control: a field that is searched still finds it.
        QCOMPARE(AppList::search(list, QStringLiteral("edit")).size(), 1);
    }

    /** <summary>Entries in the result are equal to those given, field for field.</summary> */
    void resultEntriesEqualGivenEntries()
    {
        const AppList::Entry a = make(QStringLiteral("Editor"), QStringLiteral("Text Editor"), QStringList{QStringLiteral("k1"), QStringLiteral("k2")}, QStringLiteral("a"));
        const AppList::Entry b = make(QStringLiteral("Edit Notes"), QStringLiteral("Notes"), QStringList(), QStringLiteral("b"));
        const QList<AppList::Entry> got = AppList::search(QList<AppList::Entry>{a, b}, QStringLiteral("edit"));
        QCOMPARE(got.size(), 2);
        QVERIFY(got.at(0) == a);
        QVERIFY(got.at(1) == b);
    }

    /** <summary>An empty entry list gives an empty result.</summary> */
    void emptyEntryListGivesNothing()
    {
        QVERIFY(AppList::search(QList<AppList::Entry>(), QStringLiteral("edit")).isEmpty());
        QVERIFY(AppList::search(QList<AppList::Entry>(), QString()).isEmpty());
    }

    /** <summary>Text longer than every field matches nothing.</summary> */
    void textLongerThanEveryFieldMatchesNothing()
    {
        const QList<AppList::Entry> list{make(QStringLiteral("Ed"), QStringLiteral("Tx"), QStringList{QStringLiteral("kw")})};
        QVERIFY(AppList::search(list, QStringLiteral("edxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx")).isEmpty());
        QVERIFY(AppList::search(list, QStringLiteral("ed tx kw and a lot more besides")).isEmpty());
    }

    /** <summary>Characters special to pattern matching are plain text.</summary> */
    void specialCharactersArePlainText()
    {
        const QList<AppList::Entry> list{
            make(QStringLiteral("A.B tool"), QString(), QStringList(), QStringLiteral("dot")),
            make(QStringLiteral("AxB tool"), QString(), QStringList(), QStringLiteral("any")),
            make(QStringLiteral("Star*tool"), QString(), QStringList(), QStringLiteral("star")),
            make(QStringLiteral("Starrrtool"), QString(), QStringList(), QStringLiteral("many")),
            make(QStringLiteral("Brackets (open"), QString(), QStringList(), QStringLiteral("paren")),
            make(QStringLiteral("Plus+ tool"), QString(), QStringList(), QStringLiteral("plus")),
            make(QStringLiteral("Pluss tool"), QString(), QStringList(), QStringLiteral("repeat")),
        };
        QCOMPARE(ids(AppList::search(list, QStringLiteral("a.b"))), (QStringList{QStringLiteral("dot")}));
        QCOMPARE(ids(AppList::search(list, QStringLiteral("star*"))), (QStringList{QStringLiteral("star")}));
        QCOMPARE(ids(AppList::search(list, QStringLiteral("(open"))), (QStringList{QStringLiteral("paren")}));
        QCOMPARE(ids(AppList::search(list, QStringLiteral("plus+"))), (QStringList{QStringLiteral("plus")}));
        QVERIFY(AppList::search(list, QStringLiteral(".*")).isEmpty());
        QVERIFY(AppList::search(list, QStringLiteral("(")).size() == 1);
    }

    // The tests from here on were added after the suite was audited by
    // breaking the rule on purpose: each names a breach the tests above let
    // through, or a point the rule is silent on and the code settles.

    /** <summary>Keywords keep the case they were written in.</summary> */
    void auditKeywordsKeepTheirCase()
    {
        QCOMPARE(keywordsOf(QStringLiteral("Keywords=Foo;BAR;baz\n"), QString()),
                 (QStringList{QStringLiteral("Foo"), QStringLiteral("BAR"), QStringLiteral("baz")}));
    }

    /** <summary>Point 4: an entry is in the result exactly once, whichever pair of ranks it earns, the last two included.</summary> */
    void auditOnceEachForEveryPairOfRanks()
    {
        const QString t = QStringLiteral("zq");
        // name anywhere + generic name
        QCOMPARE(AppList::search({make(QStringLiteral("azqb"), QStringLiteral("zq kind"))}, t).size(), 1);
        // name anywhere + keyword
        QCOMPARE(AppList::search({make(QStringLiteral("azqb"), QString(), {QStringLiteral("zq")})}, t).size(), 1);
        // generic name + keyword
        QCOMPARE(AppList::search({make(QStringLiteral("Plain"), QStringLiteral("a zq kind"), {QStringLiteral("zq")})}, t).size(), 1);
        // later word + name anywhere
        QCOMPARE(AppList::search({make(QStringLiteral("a zqb azq"))}, t).size(), 1);
        // every rank at once
        QCOMPARE(AppList::search({make(QStringLiteral("zq zq azq"), QStringLiteral("zq"), {QStringLiteral("zq"), QStringLiteral("zq")})}, t).size(), 1);
    }

    /** <summary>Point 4: an entry with several keywords that all hold the text is still in the result once.</summary> */
    void auditSeveralMatchingKeywordsGiveOneHit()
    {
        const AppList::Entry e = make(QStringLiteral("Plain"), QString(), {QStringLiteral("zqone"), QStringLiteral("twozq"), QStringLiteral("zq")});
        QCOMPARE(AppList::search({e}, QStringLiteral("zq")).size(), 1);
    }

    /** <summary>Points 3 and 5: a generic name that does not match keeps no entry out of the keyword rank, nor out of the three name ranks.</summary> */
    void auditANonMatchingGenericNameChangesNothing()
    {
        const QString kind = QStringLiteral("Some Kind");
        QCOMPARE(AppList::search({make(QStringLiteral("Plain"), kind, {QStringLiteral("zq")})}, QStringLiteral("zq")).size(), 1);
        QCOMPARE(AppList::search({make(QStringLiteral("Zqstart"), kind)}, QStringLiteral("zq")).size(), 1);
        QCOMPARE(AppList::search({make(QStringLiteral("A Zqword"), kind)}, QStringLiteral("zq")).size(), 1);
        QCOMPARE(AppList::search({make(QStringLiteral("Azqmid"), kind)}, QStringLiteral("zq")).size(), 1);
        // And one that matches nothing at all is still left out.
        QVERIFY(AppList::search({make(QStringLiteral("Plain"), kind, {QStringLiteral("other")})}, QStringLiteral("zq")).isEmpty());
    }

    /** <summary>Characters special to pattern matching are plain text in keywords too.</summary> */
    void auditPatternCharactersArePlainInKeywords()
    {
        const AppList::Entry literal = make(QStringLiteral("One"), QString(), {QStringLiteral("a.b"), QStringLiteral("star*")}, QStringLiteral("lit"));
        const AppList::Entry lookalike = make(QStringLiteral("Two"), QString(), {QStringLiteral("axb"), QStringLiteral("starrr")}, QStringLiteral("look"));
        QCOMPARE(ids(AppList::search({lookalike, literal}, QStringLiteral("a.b"))), QStringList{QStringLiteral("lit")});
        QCOMPARE(ids(AppList::search({lookalike, literal}, QStringLiteral("star*"))), QStringList{QStringLiteral("lit")});
    }

    /**
     * <summary>The word rule looks past a hit in the middle of a word to a later word start, and finds hits that overlap.</summary>
     * <remarks>Each name is searched beside one that only holds the text, given first, so a wrong rank shows as a wrong order.</remarks>
     */
    void auditWordRuleLooksAtEveryHit()
    {
        const AppList::Entry midOnly = make(QStringLiteral("Xusage"), QString(), {}, QStringLiteral("mid"));
        // "age" is first met inside "Usage", then starts the word "Age".
        const AppList::Entry later = make(QStringLiteral("Usage Age"), QString(), {}, QStringLiteral("later"));
        QCOMPARE(ids(AppList::search({midOnly, later}, QStringLiteral("age"))), (QStringList{QStringLiteral("later"), QStringLiteral("mid")}));
        // "a-a" is met at the second character, in mid word, and again, overlapping, after the hyphen.
        const AppList::Entry holds = make(QStringLiteral("zza-ax"), QString(), {}, QStringLiteral("holds"));
        const AppList::Entry overlap = make(QStringLiteral("xa-a-a"), QString(), {}, QStringLiteral("overlap"));
        QCOMPARE(ids(AppList::search({holds, overlap}, QStringLiteral("a-a"))), (QStringList{QStringLiteral("overlap"), QStringLiteral("holds")}));
    }

    /** <summary>A word can start at the second character of a name, after a symbol such as a plus sign, and after a tab.</summary> */
    void auditWordBreaksOfEveryKind()
    {
        const AppList::Entry midOnly = make(QStringLiteral("axusage"), QString(), {}, QStringLiteral("mid"));
        for (const QString &name : {QStringLiteral(".usage"), QStringLiteral("a+usage"), QStringLiteral("a\tusage"),
                                    QStringLiteral("a/usage"), QStringLiteral("a&usage")}) {
            const AppList::Entry word = make(name, QString(), {}, QStringLiteral("word"));
            // Rank 2 comes before rank 3, whatever order they were given in.
            QCOMPARE(ids(AppList::search({midOnly, word}, QStringLiteral("usage"))),
                     (QStringList{QStringLiteral("word"), QStringLiteral("mid")}));
        }
    }

    /** <summary>Point 4: within the "name holds it" rank and within the generic name rank, the order given is kept.</summary> */
    void auditInputOrderKeptInTheMiddleRanks()
    {
        const AppList::Entry n1 = make(QStringLiteral("zzazq"), QString(), {}, QStringLiteral("n1"));
        const AppList::Entry n2 = make(QStringLiteral("aaazq"), QString(), {}, QStringLiteral("n2"));
        const AppList::Entry n3 = make(QStringLiteral("mmazq"), QString(), {}, QStringLiteral("n3"));
        QCOMPARE(ids(AppList::search({n1, n2, n3}, QStringLiteral("zq"))),
                 (QStringList{QStringLiteral("n1"), QStringLiteral("n2"), QStringLiteral("n3")}));
        const AppList::Entry g1 = make(QStringLiteral("Zed"), QStringLiteral("a zq"), {}, QStringLiteral("g1"));
        const AppList::Entry g2 = make(QStringLiteral("Alpha"), QStringLiteral("b zq"), {}, QStringLiteral("g2"));
        const AppList::Entry g3 = make(QStringLiteral("Mid"), QStringLiteral("c zq"), {}, QStringLiteral("g3"));
        QCOMPARE(ids(AppList::search({g1, g2, g3}, QStringLiteral("zq"))),
                 (QStringList{QStringLiteral("g1"), QStringLiteral("g2"), QStringLiteral("g3")}));
    }

    /** <summary>As built: spaces in a name or a generic name are matched as they stand, neither collapsed nor cut.</summary> */
    void asBuiltSpacesInFieldsAreMatchedAsTheyStand()
    {
        QVERIFY(AppList::search({make(QStringLiteral("Two  Spaces"))}, QStringLiteral("two spaces")).isEmpty());
        QCOMPARE(AppList::search({make(QStringLiteral("Two  Spaces"))}, QStringLiteral("two  spaces")).size(), 1);
        QCOMPARE(AppList::search({make(QStringLiteral("Plain"), QStringLiteral("kind  of  thing"))}, QStringLiteral("of  thing")).size(), 1);
    }

    /** <summary>As built: two entries that are the same in every field are both returned; nothing merges them.</summary> */
    void asBuiltIdenticalEntriesAreBothReturned()
    {
        const AppList::Entry e = make(QStringLiteral("Zqsame"));
        QCOMPARE(AppList::search({e, e}, QStringLiteral("zq")).size(), 2);
    }

    /** <summary>As built: a translated key for another language is not used, and a translated value of spaces alone falls through.</summary> */
    void asBuiltOtherLanguagesAndBlankValues()
    {
        QCOMPARE(genericOf(QStringLiteral("GenericName[de]=Texteditor\nGenericName=Text Editor\n"), QStringLiteral("en_GB")),
                 QStringLiteral("Text Editor"));
        QCOMPARE(genericOf(QStringLiteral("GenericName[de]=Texteditor\n"), QStringLiteral("en_GB")), QString());
        QCOMPARE(genericOf(QStringLiteral("GenericName[en_GB]=   \nGenericName=Text Editor\n"), QStringLiteral("en_GB")),
                 QStringLiteral("Text Editor"));
        QCOMPARE(keywordsOf(QStringLiteral("Keywords[en_GB]=  \nKeywords=a;b\n"), QStringLiteral("en_GB")),
                 (QStringList{QStringLiteral("a"), QStringLiteral("b")}));
    }

    /** <summary>As built: a translated keywords value that holds only semicolons counts as present, so it wins and gives no keywords.</summary> */
    void asBuiltSemicolonsAloneAreAPresentValue()
    {
        QVERIFY(keywordsOf(QStringLiteral("Keywords[en_GB]=;;\nKeywords=a;b\n"), QStringLiteral("en_GB")).isEmpty());
    }

    /** <summary>As built: a tab round a keyword is cut as a space is, and a tab typed does not match a space in a name.</summary> */
    void asBuiltTabs()
    {
        QCOMPARE(keywordsOf(QStringLiteral("Keywords=\tone\t;two\n"), QString()), (QStringList{QStringLiteral("one"), QStringLiteral("two")}));
        QVERIFY(AppList::search({make(QStringLiteral("Disk Usage"))}, QStringLiteral("disk\tusage")).isEmpty());
    }

    /** <summary>As built: an empty keyword in an entry made by hand matches nothing and spoils nothing.</summary> */
    void asBuiltAnEmptyKeywordIsHarmless()
    {
        const AppList::Entry e = make(QStringLiteral("Plain"), QString(), {QString(), QStringLiteral("zq")});
        QCOMPARE(AppList::search({e}, QStringLiteral("zq")).size(), 1);
        QVERIFY(AppList::search({make(QStringLiteral("Plain"), QString(), {QString()})}, QStringLiteral("x")).isEmpty());
    }

    /** <summary>As built: capitals are matched to small letters for accented letters as well as plain ones.</summary> */
    void asBuiltCaseBlindBeyondPlainLetters()
    {
        QCOMPARE(AppList::search({make(QString::fromUtf8("\xc3\x89" "dition"))}, QString::fromUtf8("\xc3\xa9" "dit")).size(), 1);
        QCOMPARE(AppList::search({make(QString::fromUtf8("caf\xc3\xa9"))}, QString::fromUtf8("CAF\xc3\x89")).size(), 1);
    }
};

QTEST_APPLESS_MAIN(TstAppListSearch)
#include "tst_applistsearch.moc"
