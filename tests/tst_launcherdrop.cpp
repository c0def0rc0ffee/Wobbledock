/**
 * <summary>Unit tests for the launcher drop rule in src/LauncherList.h.</summary>
 * <remarks>
 * Written from the rewritten rule (plan section 16.9) alone. Step 1 is
 * LauncherList::dropCandidates, pure. Step 2 is LauncherList::resolveDrop,
 * which reads the disk, so its tests build real folders, files and symbolic
 * links inside a temporary folder. Step 3 is LauncherList::isApplicationEntry,
 * pure. The result of a drop is always "applications:" plus a file name, or
 * an empty string.
 * </remarks>
 */
#include <QtTest>

#include <QDir>
#include <QFile>
#include <QTemporaryDir>

#include "LauncherList.h"

namespace
{
/** <summary>The smallest text that passes the application entry check.</summary> */
const QString kValidEntry = QStringLiteral("[Desktop Entry]\nType=Application\nExec=editor\n");

/** <summary>The largest file size, in bytes, that the caller still reads.</summary> */
constexpr qint64 kLimit = 1024 * 1024;
} // namespace

/** <summary>Tests for the launcher drop rule.</summary> */
class TstLauncherDrop : public QObject
{
    Q_OBJECT

private:
    /** <summary>The application folders used by the pure step 1 tests, in order of precedence.</summary> */
    static QStringList apps()
    {
        return {QStringLiteral("/usr/share/applications"), QStringLiteral("/usr/local/share/applications")};
    }

    /** <summary>The Desktop folder used by the pure step 1 tests.</summary> */
    static QString desktop() { return QStringLiteral("/srv/example/Desktop"); }

    /**
     * <summary>Runs step 1 on one address with the standard folders.</summary>
     * <param name="address">The address text as a drag would carry it.</param>
     * <returns>The candidates that passed.</returns>
     */
    static QList<LauncherList::DropCandidate> one(const QString &address)
    {
        return LauncherList::dropCandidates({address}, apps(), desktop());
    }

    /**
     * <summary>Checks that one address gives exactly one candidate with the given fields.</summary>
     * <param name="address">The address text.</param>
     * <param name="fileName">The expected file name.</param>
     * <param name="localPath">The expected local path.</param>
     * <param name="fromDesktop">The expected Desktop flag.</param>
     */
    static void expectOne(const QString &address, const QString &fileName, const QString &localPath, bool fromDesktop)
    {
        const QList<LauncherList::DropCandidate> out = one(address);
        QCOMPARE(out.size(), 1);
        QCOMPARE(out.at(0).fileName, fileName);
        QCOMPARE(out.at(0).localPath, localPath);
        QCOMPARE(out.at(0).fromDesktop, fromDesktop);
    }

    /**
     * <summary>Checks that one address is refused by step 1.</summary>
     * <param name="address">The address text.</param>
     */
    static void expectRefused(const QString &address)
    {
        QVERIFY2(one(address).isEmpty(), qPrintable(QStringLiteral("should be refused: ") + address));
    }

    /**
     * <summary>Writes a text file, making its folder first.</summary>
     * <param name="path">The absolute path of the file.</param>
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
     * <summary>Builds a candidate by hand for the step 2 tests.</summary>
     * <param name="fileName">The candidate file name.</param>
     * <param name="localPath">The local path, empty for an applications address.</param>
     * <param name="fromDesktop">Whether the path is in the Desktop folder.</param>
     * <returns>The candidate.</returns>
     */
    static LauncherList::DropCandidate cand(const QString &fileName, const QString &localPath = QString(),
                                            bool fromDesktop = false)
    {
        return LauncherList::DropCandidate{fileName, localPath, fromDesktop};
    }

    /**
     * <summary>Makes a valid entry padded with a comment line to an exact size.</summary>
     * <param name="size">The wanted size in bytes.</param>
     * <returns>The file contents.</returns>
     */
    static QByteArray paddedEntry(qint64 size)
    {
        QByteArray data = kValidEntry.toUtf8();
        data += "#";
        data += QByteArray(static_cast<qsizetype>(size - data.size() - 1), 'x');
        data += "\n";
        return data;
    }

private Q_SLOTS:
    // ---------------------------------------------------------------- step 1

    /** <summary>Point 1: leading and trailing white space is cut before the address is read.</summary> */
    void candidates_trimWhiteSpace()
    {
        expectOne(QStringLiteral("  \tapplications:editor.desktop \n"), QStringLiteral("editor.desktop"), QString(), false);
        expectOne(QStringLiteral("  file:///usr/share/applications/editor.desktop\t"), QStringLiteral("editor.desktop"),
                  QStringLiteral("/usr/share/applications/editor.desktop"), false);
        expectOne(QStringLiteral(" /usr/share/applications/editor.desktop "), QStringLiteral("editor.desktop"),
                  QStringLiteral("/usr/share/applications/editor.desktop"), false);
    }

    /** <summary>Point 1: empty and white space only text is refused, and so is an empty input list.</summary> */
    void candidates_refuseEmptyText()
    {
        expectRefused(QString());
        expectRefused(QStringLiteral(""));
        expectRefused(QStringLiteral("   \t\n"));
        QVERIFY(LauncherList::dropCandidates({}, apps(), desktop()).isEmpty());
    }

    /** <summary>Point 2: schemes are compared without regard to case.</summary> */
    void candidates_schemeCaseBlind()
    {
        expectOne(QStringLiteral("APPLICATIONS:editor.desktop"), QStringLiteral("editor.desktop"), QString(), false);
        expectOne(QStringLiteral("Applications:editor.desktop"), QStringLiteral("editor.desktop"), QString(), false);
        expectOne(QStringLiteral("FILE:///usr/share/applications/editor.desktop"), QStringLiteral("editor.desktop"),
                  QStringLiteral("/usr/share/applications/editor.desktop"), false);
        expectOne(QStringLiteral("File:///usr/share/applications/editor.desktop"), QStringLiteral("editor.desktop"),
                  QStringLiteral("/usr/share/applications/editor.desktop"), false);
    }

    /** <summary>Point 2: other schemes and relative paths are refused.</summary> */
    void candidates_refuseOtherSchemesAndRelativePaths()
    {
        expectRefused(QStringLiteral("http://example.invalid/editor.desktop"));
        expectRefused(QStringLiteral("https://example.invalid/editor.desktop"));
        expectRefused(QStringLiteral("ftp://example.invalid/editor.desktop"));
        expectRefused(QStringLiteral("preferred://browser"));
        expectRefused(QStringLiteral("mailto:someone@example.invalid"));
        expectRefused(QStringLiteral("editor.desktop"));
        expectRefused(QStringLiteral("./editor.desktop"));
        expectRefused(QStringLiteral("applications/editor.desktop"));
        expectRefused(QStringLiteral("usr/share/applications/editor.desktop"));
        expectRefused(QStringLiteral("applications"));
    }

    /** <summary>Point 2: a text starting with a slash is a local path, which keeps its file name and path.</summary> */
    void candidates_plainPathIsLocalPath()
    {
        expectOne(QStringLiteral("/usr/share/applications/editor.desktop"), QStringLiteral("editor.desktop"),
                  QStringLiteral("/usr/share/applications/editor.desktop"), false);
        expectOne(QStringLiteral("/usr/local/share/applications/editor.desktop"), QStringLiteral("editor.desktop"),
                  QStringLiteral("/usr/local/share/applications/editor.desktop"), false);
    }

    /** <summary>Point 3: an applications address gives the name, an empty path and no Desktop flag.</summary> */
    void candidates_applicationsAddressFields()
    {
        expectOne(QStringLiteral("applications:editor.desktop"), QStringLiteral("editor.desktop"), QString(), false);
    }

    /** <summary>Point 3: the name is percent decoded.</summary> */
    void candidates_applicationsNamePercentDecoded()
    {
        expectOne(QStringLiteral("applications:my%20editor.desktop"), QStringLiteral("my editor.desktop"), QString(), false);
    }

    /** <summary>Point 3: the suffix is compared without regard to case and the name keeps its own case.</summary> */
    void candidates_applicationsSuffixCaseBlindNameCaseKept()
    {
        expectOne(QStringLiteral("applications:Editor.DESKTOP"), QStringLiteral("Editor.DESKTOP"), QString(), false);
        expectOne(QStringLiteral("applications:Editor.Desktop"), QStringLiteral("Editor.Desktop"), QString(), false);
    }

    /** <summary>Point 3: a name without the suffix, or with an empty stem, is refused.</summary> */
    void candidates_applicationsRefuseBadSuffixOrEmptyStem()
    {
        expectRefused(QStringLiteral("applications:editor"));
        expectRefused(QStringLiteral("applications:editor.desktop.bak"));
        expectRefused(QStringLiteral("applications:editor.txt"));
        expectRefused(QStringLiteral("applications:.desktop"));
        expectRefused(QStringLiteral("applications:.DESKTOP"));
        expectRefused(QStringLiteral("applications:"));
    }

    /** <summary>Point 3: a name holding a slash, NUL, question mark or hash is refused, decoded or not.</summary> */
    void candidates_applicationsRefuseForbiddenCharacters()
    {
        expectRefused(QStringLiteral("applications:sub/editor.desktop"));
        expectRefused(QStringLiteral("applications:sub%2Feditor.desktop"));
        expectRefused(QStringLiteral("applications:sub%2feditor.desktop"));
        expectRefused(QStringLiteral("applications:ed%00itor.desktop"));
        expectRefused(QStringLiteral("applications:ed?itor.desktop"));
        expectRefused(QStringLiteral("applications:ed%3Fitor.desktop"));
        expectRefused(QStringLiteral("applications:ed#itor.desktop"));
        expectRefused(QStringLiteral("applications:ed%23itor.desktop"));
    }

    /** <summary>Point 4: three slashes, one slash and the host localhost all pass.</summary> */
    void candidates_fileFormsThatPass()
    {
        const QString path = QStringLiteral("/usr/share/applications/editor.desktop");
        expectOne(QStringLiteral("file://") + path, QStringLiteral("editor.desktop"), path, false);
        expectOne(QStringLiteral("file:") + path, QStringLiteral("editor.desktop"), path, false);
        expectOne(QStringLiteral("file://localhost") + path, QStringLiteral("editor.desktop"), path, false);
    }

    /** <summary>Point 4: any other host, no slash, and a trailing slash are refused.</summary> */
    void candidates_fileFormsThatAreRefused()
    {
        expectRefused(QStringLiteral("file://otherhost/usr/share/applications/editor.desktop"));
        expectRefused(QStringLiteral("file://example.invalid/usr/share/applications/editor.desktop"));
        expectRefused(QStringLiteral("file:usr/share/applications/editor.desktop"));
        expectRefused(QStringLiteral("file:editor.desktop"));
        expectRefused(QStringLiteral("file:///usr/share/applications/editor.desktop/"));
        expectRefused(QStringLiteral("file:/usr/share/applications/editor.desktop/"));
    }

    /** <summary>Point 5: a path from a file address is percent decoded, a plain path is not.</summary> */
    void candidates_percentDecodingOnlyForFileAddresses()
    {
        expectOne(QStringLiteral("file:///usr/share/applications/my%20editor.desktop"), QStringLiteral("my editor.desktop"),
                  QStringLiteral("/usr/share/applications/my editor.desktop"), false);
        expectOne(QStringLiteral("/usr/share/applications/my%20editor.desktop"), QStringLiteral("my%20editor.desktop"),
                  QStringLiteral("/usr/share/applications/my%20editor.desktop"), false);
    }

    /** <summary>Point 5: a path whose decoding produces a NUL is refused.</summary> */
    void candidates_refuseDecodedNul()
    {
        expectRefused(QStringLiteral("file:///usr/share/applications/ed%00itor.desktop"));
        expectRefused(QStringLiteral("file:///usr/share/applications%00/editor.desktop"));
    }

    /** <summary>Point 5: doubled slashes and dot segments are cleaned out of the path.</summary> */
    void candidates_pathIsCleaned()
    {
        const QString clean = QStringLiteral("/usr/share/applications/editor.desktop");
        expectOne(QStringLiteral("/usr//share///applications//editor.desktop"), QStringLiteral("editor.desktop"), clean, false);
        expectOne(QStringLiteral("/usr/share/./applications/./editor.desktop"), QStringLiteral("editor.desktop"), clean, false);
        expectOne(QStringLiteral("/usr/share/applications/../applications/editor.desktop"), QStringLiteral("editor.desktop"),
                  clean, false);
        expectOne(QStringLiteral("/usr/share/applications/sub/../editor.desktop"), QStringLiteral("editor.desktop"), clean,
                  false);
        expectOne(QStringLiteral("file:///usr//share/./applications/editor.desktop"), QStringLiteral("editor.desktop"), clean,
                  false);
        expectOne(QStringLiteral("file:///usr/share/%2e%2e/share/applications/editor.desktop"),
                  QStringLiteral("editor.desktop"), clean, false);
    }

    /** <summary>Point 5: a dot segment cannot be used to reach a folder that is not allowed.</summary> */
    void candidates_cleaningCannotEscapeIntoRefusedFolder()
    {
        expectRefused(QStringLiteral("/usr/share/applications/../editor.desktop"));
        expectRefused(QStringLiteral("/usr/share/applications/sub/./editor.desktop"));
    }

    /** <summary>Point 5: the file name of a local path must pass the name test, suffix case blind.</summary> */
    void candidates_localPathNameTest()
    {
        expectOne(QStringLiteral("/usr/share/applications/Editor.DESKTOP"), QStringLiteral("Editor.DESKTOP"),
                  QStringLiteral("/usr/share/applications/Editor.DESKTOP"), false);
        expectRefused(QStringLiteral("/usr/share/applications/editor"));
        expectRefused(QStringLiteral("/usr/share/applications/editor.txt"));
        expectRefused(QStringLiteral("/usr/share/applications/.desktop"));
        expectRefused(QStringLiteral("/usr/share/applications/ed?itor.desktop"));
        expectRefused(QStringLiteral("/usr/share/applications/ed#itor.desktop"));
        expectRefused(QStringLiteral("/usr/share/applications/.."));
        expectRefused(QStringLiteral("/usr/share/applications/"));
        expectRefused(QStringLiteral("/usr/share/applications"));
        expectRefused(QStringLiteral("file:///usr/share/applications/ed%3Fitor.desktop"));
        expectRefused(QStringLiteral("file:///usr/share/applications/ed%23itor.desktop"));
        expectRefused(QStringLiteral("file:///usr/share/applications/.desktop"));
    }

    /** <summary>Point 6: a file exactly in any application folder passes, with the Desktop flag unset.</summary> */
    void candidates_exactApplicationFolderPasses()
    {
        expectOne(QStringLiteral("/usr/share/applications/editor.desktop"), QStringLiteral("editor.desktop"),
                  QStringLiteral("/usr/share/applications/editor.desktop"), false);
        expectOne(QStringLiteral("file:///usr/local/share/applications/editor.desktop"), QStringLiteral("editor.desktop"),
                  QStringLiteral("/usr/local/share/applications/editor.desktop"), false);
    }

    /** <summary>Point 6: a file exactly in the Desktop folder passes with the Desktop flag set.</summary> */
    void candidates_desktopFolderPassesWithFlag()
    {
        expectOne(QStringLiteral("/srv/example/Desktop/editor.desktop"), QStringLiteral("editor.desktop"),
                  QStringLiteral("/srv/example/Desktop/editor.desktop"), true);
        expectOne(QStringLiteral("file:///srv/example/Desktop/my%20editor.desktop"), QStringLiteral("my editor.desktop"),
                  QStringLiteral("/srv/example/Desktop/my editor.desktop"), true);
    }

    /** <summary>Point 6: subfolders of an application folder or of the Desktop folder are refused.</summary> */
    void candidates_subfoldersRefused()
    {
        expectRefused(QStringLiteral("/usr/share/applications/sub/editor.desktop"));
        expectRefused(QStringLiteral("/usr/local/share/applications/sub/deeper/editor.desktop"));
        expectRefused(QStringLiteral("/srv/example/Desktop/sub/editor.desktop"));
        expectRefused(QStringLiteral("file:///usr/share/applications/sub/editor.desktop"));
    }

    /** <summary>Point 6: a file anywhere else, or in a parent or a sibling of an allowed folder, is refused.</summary> */
    void candidates_otherFoldersRefused()
    {
        expectRefused(QStringLiteral("/tmp/editor.desktop"));
        expectRefused(QStringLiteral("/editor.desktop"));
        expectRefused(QStringLiteral("/usr/share/editor.desktop"));
        expectRefused(QStringLiteral("/usr/share/applications2/editor.desktop"));
        expectRefused(QStringLiteral("/srv/example/editor.desktop"));
        expectRefused(QStringLiteral("/srv/example/Desktop2/editor.desktop"));
    }

    /** <summary>Point 6 and the signature note: a trailing slash on a folder argument is ignored.</summary> */
    void candidates_trailingSlashOnFoldersIgnored()
    {
        const QStringList folders{QStringLiteral("/usr/share/applications/"), QStringLiteral("/usr/local/share/applications/")};
        const QString desk = QStringLiteral("/srv/example/Desktop/");
        const QList<LauncherList::DropCandidate> out = LauncherList::dropCandidates(
            {QStringLiteral("/usr/share/applications/a.desktop"), QStringLiteral("/usr/local/share/applications/b.desktop"),
             QStringLiteral("/srv/example/Desktop/c.desktop")},
            folders, desk);
        QCOMPARE(out.size(), 3);
        QCOMPARE(out.at(0).fileName, QStringLiteral("a.desktop"));
        QCOMPARE(out.at(0).localPath, QStringLiteral("/usr/share/applications/a.desktop"));
        QVERIFY(!out.at(0).fromDesktop);
        QCOMPARE(out.at(1).fileName, QStringLiteral("b.desktop"));
        QVERIFY(!out.at(1).fromDesktop);
        QCOMPARE(out.at(2).fileName, QStringLiteral("c.desktop"));
        QCOMPARE(out.at(2).localPath, QStringLiteral("/srv/example/Desktop/c.desktop"));
        QVERIFY(out.at(2).fromDesktop);
    }

    /** <summary>An empty Desktop folder means there is none, so nothing is taken from it.</summary> */
    void candidates_emptyDesktopFolderMeansNone()
    {
        const QList<LauncherList::DropCandidate> out = LauncherList::dropCandidates(
            {QStringLiteral("/srv/example/Desktop/editor.desktop"), QStringLiteral("/editor.desktop"),
             QStringLiteral("/usr/share/applications/editor.desktop")},
            apps(), QString());
        QCOMPARE(out.size(), 1);
        QCOMPARE(out.at(0).localPath, QStringLiteral("/usr/share/applications/editor.desktop"));
        QVERIFY(!out.at(0).fromDesktop);
    }

    /** <summary>Point 7: every address that passes gives one candidate, in order, refused ones leaving gaps.</summary> */
    void candidates_orderKept()
    {
        const QList<LauncherList::DropCandidate> out = LauncherList::dropCandidates(
            {QStringLiteral("applications:c.desktop"), QStringLiteral("http://example.invalid/x.desktop"),
             QStringLiteral("/srv/example/Desktop/a.desktop"), QStringLiteral(""),
             QStringLiteral("file:///usr/share/applications/b.desktop")},
            apps(), desktop());
        QCOMPARE(out.size(), 3);
        QCOMPARE(out.at(0).fileName, QStringLiteral("c.desktop"));
        QCOMPARE(out.at(1).fileName, QStringLiteral("a.desktop"));
        QVERIFY(out.at(1).fromDesktop);
        QCOMPARE(out.at(2).fileName, QStringLiteral("b.desktop"));
    }

    /** <summary>Point 7: duplicates are kept, and equality compares all three fields.</summary> */
    void candidates_duplicatesKeptAndEquality()
    {
        const QList<LauncherList::DropCandidate> out = LauncherList::dropCandidates(
            {QStringLiteral("applications:a.desktop"), QStringLiteral("applications:a.desktop"),
             QStringLiteral("/usr/share/applications/a.desktop")},
            apps(), desktop());
        QCOMPARE(out.size(), 3);
        QVERIFY(out.at(0) == out.at(1));
        QVERIFY(!(out.at(0) == out.at(2)));

        const LauncherList::DropCandidate base{QStringLiteral("a.desktop"), QStringLiteral("/x/a.desktop"), false};
        QVERIFY(base == (LauncherList::DropCandidate{QStringLiteral("a.desktop"), QStringLiteral("/x/a.desktop"), false}));
        QVERIFY(!(base == (LauncherList::DropCandidate{QStringLiteral("b.desktop"), QStringLiteral("/x/a.desktop"), false})));
        QVERIFY(!(base == (LauncherList::DropCandidate{QStringLiteral("a.desktop"), QStringLiteral("/y/a.desktop"), false})));
        QVERIFY(!(base == (LauncherList::DropCandidate{QStringLiteral("a.desktop"), QStringLiteral("/x/a.desktop"), true})));
    }

    /** <summary>An applications address passes whatever the folders are, since step 1 opens nothing.</summary> */
    void candidates_applicationsAddressNeedsNoFolders()
    {
        const QList<LauncherList::DropCandidate> out =
            LauncherList::dropCandidates({QStringLiteral("applications:editor.desktop")}, {}, QString());
        QCOMPARE(out.size(), 1);
        QCOMPARE(out.at(0).fileName, QStringLiteral("editor.desktop"));
        QVERIFY(out.at(0).localPath.isEmpty());
        QVERIFY(!out.at(0).fromDesktop);
    }

    // ---------------------------------------------------------------- step 2

    /** <summary>Step 2 point 3 and 5: an installed file is found by name and gives an applications result.</summary> */
    void resolve_installedFileByName()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString appA = tmp.filePath(QStringLiteral("appA"));
        QVERIFY(writeFile(appA + QStringLiteral("/editor.desktop"), kValidEntry.toUtf8()));
        QCOMPARE(LauncherList::resolveDrop({cand(QStringLiteral("editor.desktop"))}, {appA}),
                 QStringLiteral("applications:editor.desktop"));
    }

    /** <summary>Step 2 point 3: a name that no application folder holds is refused.</summary> */
    void resolve_notInstalledRefused()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString appA = tmp.filePath(QStringLiteral("appA"));
        QVERIFY(writeFile(appA + QStringLiteral("/other.desktop"), kValidEntry.toUtf8()));
        QVERIFY(LauncherList::resolveDrop({cand(QStringLiteral("editor.desktop"))}, {appA}).isEmpty());
    }

    /** <summary>Step 2 point 3: an installed file in a later folder is found when earlier ones lack it.</summary> */
    void resolve_foundInLaterFolder()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString appA = tmp.filePath(QStringLiteral("appA"));
        const QString appB = tmp.filePath(QStringLiteral("appB"));
        QVERIFY(QDir().mkpath(appA));
        QVERIFY(writeFile(appB + QStringLiteral("/editor.desktop"), kValidEntry.toUtf8()));
        QCOMPARE(LauncherList::resolveDrop({cand(QStringLiteral("editor.desktop"))}, {appA, appB}),
                 QStringLiteral("applications:editor.desktop"));
    }

    /** <summary>Step 2 point 3: the first folder that holds the name gives the file to check, so it takes precedence.</summary> */
    void resolve_earlierFolderTakesPrecedence()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString appA = tmp.filePath(QStringLiteral("appA"));
        const QString appB = tmp.filePath(QStringLiteral("appB"));
        const QByteArray hidden = "[Desktop Entry]\nType=Application\nExec=editor\nHidden=true\n";
        QVERIFY(writeFile(appA + QStringLiteral("/editor.desktop"), hidden));
        QVERIFY(writeFile(appB + QStringLiteral("/editor.desktop"), kValidEntry.toUtf8()));
        // The earlier folder holds an unusable copy, so the later good one is not consulted.
        QVERIFY(LauncherList::resolveDrop({cand(QStringLiteral("editor.desktop"))}, {appA, appB}).isEmpty());
        // Swapping the order of precedence makes the good copy the one that is checked.
        QCOMPARE(LauncherList::resolveDrop({cand(QStringLiteral("editor.desktop"))}, {appB, appA}),
                 QStringLiteral("applications:editor.desktop"));
    }

    /** <summary>Step 2 point 1: a Desktop link is followed to a file directly in an application folder.</summary> */
    void resolve_desktopLinkFollowedToApplicationFolder()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString appA = tmp.filePath(QStringLiteral("appA"));
        const QString desk = tmp.filePath(QStringLiteral("Desktop"));
        QVERIFY(writeFile(appA + QStringLiteral("/editor.desktop"), kValidEntry.toUtf8()));
        QVERIFY(QDir().mkpath(desk));
        const QString link = desk + QStringLiteral("/editor.desktop");
        QVERIFY(QFile::link(appA + QStringLiteral("/editor.desktop"), link));
        QCOMPARE(LauncherList::resolveDrop({cand(QStringLiteral("editor.desktop"), link, true)}, {appA}),
                 QStringLiteral("applications:editor.desktop"));
    }

    /** <summary>Step 2 point 1: the real file's name replaces the name of a link that is called something else.</summary> */
    void resolve_desktopLinkWithDifferentNameUsesTargetName()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString appA = tmp.filePath(QStringLiteral("appA"));
        const QString desk = tmp.filePath(QStringLiteral("Desktop"));
        QVERIFY(writeFile(appA + QStringLiteral("/realname.desktop"), kValidEntry.toUtf8()));
        QVERIFY(QDir().mkpath(desk));
        const QString link = desk + QStringLiteral("/shortcut.desktop");
        QVERIFY(QFile::link(appA + QStringLiteral("/realname.desktop"), link));
        QCOMPARE(LauncherList::resolveDrop({cand(QStringLiteral("shortcut.desktop"), link, true)}, {appA}),
                 QStringLiteral("applications:realname.desktop"));
    }

    /** <summary>Step 2 point 1: the real folder is compared with the real paths of the application folders.</summary> */
    void resolve_applicationFolderGivenAsLinkStillMatches()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString appA = tmp.filePath(QStringLiteral("appA"));
        const QString appLink = tmp.filePath(QStringLiteral("appLink"));
        const QString desk = tmp.filePath(QStringLiteral("Desktop"));
        QVERIFY(writeFile(appA + QStringLiteral("/editor.desktop"), kValidEntry.toUtf8()));
        QVERIFY(QFile::link(appA, appLink));
        QVERIFY(QDir().mkpath(desk));
        const QString link = desk + QStringLiteral("/editor.desktop");
        QVERIFY(QFile::link(appA + QStringLiteral("/editor.desktop"), link));
        QCOMPARE(LauncherList::resolveDrop({cand(QStringLiteral("editor.desktop"), link, true)}, {appLink}),
                 QStringLiteral("applications:editor.desktop"));
    }

    /** <summary>Step 2 point 1: a Desktop link to a file outside the application folders is dropped.</summary> */
    void resolve_desktopLinkOutsideApplicationFoldersRefused()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString appA = tmp.filePath(QStringLiteral("appA"));
        const QString desk = tmp.filePath(QStringLiteral("Desktop"));
        const QString outside = tmp.filePath(QStringLiteral("outside"));
        // The same name is installed, so a wrong fall back to the link's own name would succeed.
        QVERIFY(writeFile(appA + QStringLiteral("/editor.desktop"), kValidEntry.toUtf8()));
        QVERIFY(writeFile(outside + QStringLiteral("/editor.desktop"), kValidEntry.toUtf8()));
        QVERIFY(QDir().mkpath(desk));
        const QString link = desk + QStringLiteral("/editor.desktop");
        QVERIFY(QFile::link(outside + QStringLiteral("/editor.desktop"), link));
        QVERIFY(LauncherList::resolveDrop({cand(QStringLiteral("editor.desktop"), link, true)}, {appA}).isEmpty());
    }

    /** <summary>Step 2 point 1: a Desktop link to a file in a subfolder of an application folder is dropped.</summary> */
    void resolve_desktopLinkToSubfolderRefused()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString appA = tmp.filePath(QStringLiteral("appA"));
        const QString desk = tmp.filePath(QStringLiteral("Desktop"));
        QVERIFY(writeFile(appA + QStringLiteral("/sub/editor.desktop"), kValidEntry.toUtf8()));
        QVERIFY(writeFile(appA + QStringLiteral("/editor.desktop"), kValidEntry.toUtf8()));
        QVERIFY(QDir().mkpath(desk));
        const QString link = desk + QStringLiteral("/editor.desktop");
        QVERIFY(QFile::link(appA + QStringLiteral("/sub/editor.desktop"), link));
        QVERIFY(LauncherList::resolveDrop({cand(QStringLiteral("editor.desktop"), link, true)}, {appA}).isEmpty());
    }

    /** <summary>Step 2 point 2: a Desktop copy pins the installed file of the same name.</summary> */
    void resolve_desktopCopyPinsInstalledFile()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString appA = tmp.filePath(QStringLiteral("appA"));
        const QString desk = tmp.filePath(QStringLiteral("Desktop"));
        QVERIFY(writeFile(appA + QStringLiteral("/editor.desktop"), kValidEntry.toUtf8()));
        const QString copy = desk + QStringLiteral("/editor.desktop");
        QVERIFY(writeFile(copy, kValidEntry.toUtf8()));
        QCOMPARE(LauncherList::resolveDrop({cand(QStringLiteral("editor.desktop"), copy, true)}, {appA}),
                 QStringLiteral("applications:editor.desktop"));
    }

    /** <summary>Step 2 point 3: a Desktop copy whose name is not installed is refused, whatever it holds.</summary> */
    void resolve_desktopCopyNotInstalledRefused()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString appA = tmp.filePath(QStringLiteral("appA"));
        const QString desk = tmp.filePath(QStringLiteral("Desktop"));
        QVERIFY(writeFile(appA + QStringLiteral("/other.desktop"), kValidEntry.toUtf8()));
        const QString copy = desk + QStringLiteral("/editor.desktop");
        QVERIFY(writeFile(copy, kValidEntry.toUtf8()));
        QVERIFY(LauncherList::resolveDrop({cand(QStringLiteral("editor.desktop"), copy, true)}, {appA}).isEmpty());
    }

    /** <summary>Step 2 point 2: the contents of a Desktop copy never matter, only the installed file is checked.</summary> */
    void resolve_desktopCopyContentsDoNotMatter()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString appA = tmp.filePath(QStringLiteral("appA"));
        const QString appB = tmp.filePath(QStringLiteral("appB"));
        const QString desk = tmp.filePath(QStringLiteral("Desktop"));
        const QString copy = desk + QStringLiteral("/editor.desktop");

        // A junk copy with a good installed file passes.
        QVERIFY(writeFile(appA + QStringLiteral("/editor.desktop"), kValidEntry.toUtf8()));
        QVERIFY(writeFile(copy, "not a launcher at all\n"));
        QCOMPARE(LauncherList::resolveDrop({cand(QStringLiteral("editor.desktop"), copy, true)}, {appA}),
                 QStringLiteral("applications:editor.desktop"));

        // A good copy with a bad installed file is refused.
        QVERIFY(writeFile(appB + QStringLiteral("/editor.desktop"), "[Desktop Entry]\nType=Link\nExec=editor\n"));
        QVERIFY(writeFile(copy, kValidEntry.toUtf8()));
        QVERIFY(LauncherList::resolveDrop({cand(QStringLiteral("editor.desktop"), copy, true)}, {appB}).isEmpty());
    }

    /** <summary>Step 2 point 4: an installed file that fails the application entry check is refused.</summary> */
    void resolve_fileCheckFailureRefused()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString appA = tmp.filePath(QStringLiteral("appA"));
        QVERIFY(writeFile(appA + QStringLiteral("/hidden.desktop"), "[Desktop Entry]\nType=Application\nExec=editor\nHidden=true\n"));
        QVERIFY(writeFile(appA + QStringLiteral("/noexec.desktop"), "[Desktop Entry]\nType=Application\n"));
        QVERIFY(writeFile(appA + QStringLiteral("/link.desktop"), "[Desktop Entry]\nType=Link\nExec=editor\n"));
        QVERIFY(LauncherList::resolveDrop({cand(QStringLiteral("hidden.desktop"))}, {appA}).isEmpty());
        QVERIFY(LauncherList::resolveDrop({cand(QStringLiteral("noexec.desktop"))}, {appA}).isEmpty());
        QVERIFY(LauncherList::resolveDrop({cand(QStringLiteral("link.desktop"))}, {appA}).isEmpty());
    }

    /** <summary>Step 2: the first candidate that survives wins, and later ones are not consulted.</summary> */
    void resolve_firstSurvivingCandidateWins()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString appA = tmp.filePath(QStringLiteral("appA"));
        QVERIFY(writeFile(appA + QStringLiteral("/bad.desktop"), "[Desktop Entry]\nType=Link\nExec=x\n"));
        QVERIFY(writeFile(appA + QStringLiteral("/first.desktop"), kValidEntry.toUtf8()));
        QVERIFY(writeFile(appA + QStringLiteral("/second.desktop"), kValidEntry.toUtf8()));
        const QList<LauncherList::DropCandidate> list{cand(QStringLiteral("missing.desktop")), cand(QStringLiteral("bad.desktop")),
                                                      cand(QStringLiteral("first.desktop")), cand(QStringLiteral("second.desktop"))};
        QCOMPARE(LauncherList::resolveDrop(list, {appA}), QStringLiteral("applications:first.desktop"));
    }

    /** <summary>Step 2: a file of exactly 1 MiB is still read, and one byte more is refused.</summary> */
    void resolve_sizeLimitOneMebibyte()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString appA = tmp.filePath(QStringLiteral("appA"));
        QVERIFY(writeFile(appA + QStringLiteral("/edge.desktop"), paddedEntry(kLimit)));
        QVERIFY(writeFile(appA + QStringLiteral("/big.desktop"), paddedEntry(kLimit + 1)));
        QCOMPARE(QFileInfo(appA + QStringLiteral("/edge.desktop")).size(), kLimit);
        QCOMPARE(QFileInfo(appA + QStringLiteral("/big.desktop")).size(), kLimit + 1);
        QCOMPARE(LauncherList::resolveDrop({cand(QStringLiteral("edge.desktop"))}, {appA}),
                 QStringLiteral("applications:edge.desktop"));
        QVERIFY(LauncherList::resolveDrop({cand(QStringLiteral("big.desktop"))}, {appA}).isEmpty());
    }

    /** <summary>Step 2: a folder where the file should be is refused.</summary> */
    void resolve_folderInPlaceOfFileRefused()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString appA = tmp.filePath(QStringLiteral("appA"));
        QVERIFY(QDir().mkpath(appA + QStringLiteral("/editor.desktop")));
        QVERIFY(LauncherList::resolveDrop({cand(QStringLiteral("editor.desktop"))}, {appA}).isEmpty());
    }

    /** <summary>Step 2: an empty candidate list, or no application folders, gives an empty result.</summary> */
    void resolve_emptyInputsGiveEmptyResult()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString appA = tmp.filePath(QStringLiteral("appA"));
        QVERIFY(writeFile(appA + QStringLiteral("/editor.desktop"), kValidEntry.toUtf8()));
        QVERIFY(LauncherList::resolveDrop({}, {appA}).isEmpty());
        QVERIFY(LauncherList::resolveDrop({cand(QStringLiteral("editor.desktop"))}, {}).isEmpty());
    }

    // ---------------------------------------------------------------- step 3

    /** <summary>Step 3: the smallest valid entry passes.</summary> */
    void entry_validPasses()
    {
        QVERIFY(LauncherList::isApplicationEntry(kValidEntry));
        QVERIFY(LauncherList::isApplicationEntry(
            QStringLiteral("[Desktop Entry]\nName=Editor\nType=Application\nExec=editor %U\nIcon=editor\n")));
    }

    /** <summary>Step 3: empty text, and text with no Desktop Entry group, are refused.</summary> */
    void entry_emptyOrNoGroupRefused()
    {
        QVERIFY(!LauncherList::isApplicationEntry(QString()));
        QVERIFY(!LauncherList::isApplicationEntry(QStringLiteral("   \n")));
        QVERIFY(!LauncherList::isApplicationEntry(QStringLiteral("Type=Application\nExec=editor\n")));
        QVERIFY(!LauncherList::isApplicationEntry(QStringLiteral("[Other Group]\nType=Application\nExec=editor\n")));
    }

    /** <summary>Step 3: the type must be Application.</summary> */
    void entry_typeMustBeApplication()
    {
        QVERIFY(!LauncherList::isApplicationEntry(QStringLiteral("[Desktop Entry]\nExec=editor\n")));
        QVERIFY(!LauncherList::isApplicationEntry(QStringLiteral("[Desktop Entry]\nType=Link\nExec=editor\n")));
        QVERIFY(!LauncherList::isApplicationEntry(QStringLiteral("[Desktop Entry]\nType=Directory\nExec=editor\n")));
        QVERIFY(!LauncherList::isApplicationEntry(QStringLiteral("[Desktop Entry]\nType=\nExec=editor\n")));
    }

    /** <summary>Step 3: the Exec key must be present and not blank.</summary> */
    void entry_execMustBePresentAndNotBlank()
    {
        QVERIFY(!LauncherList::isApplicationEntry(QStringLiteral("[Desktop Entry]\nType=Application\n")));
        QVERIFY(!LauncherList::isApplicationEntry(QStringLiteral("[Desktop Entry]\nType=Application\nExec=\n")));
        QVERIFY(!LauncherList::isApplicationEntry(QStringLiteral("[Desktop Entry]\nType=Application\nExec=   \n")));
        QVERIFY(!LauncherList::isApplicationEntry(QStringLiteral("[Desktop Entry]\nType=Application\nExec = \t\n")));
    }

    /** <summary>Step 3: Hidden=true is refused, while Hidden=false and no Hidden key pass.</summary> */
    void entry_hiddenTrueRefused()
    {
        QVERIFY(!LauncherList::isApplicationEntry(QStringLiteral("[Desktop Entry]\nType=Application\nExec=editor\nHidden=true\n")));
        QVERIFY(!LauncherList::isApplicationEntry(QStringLiteral("[Desktop Entry]\nHidden=true\nType=Application\nExec=editor\n")));
        QVERIFY(!LauncherList::isApplicationEntry(QStringLiteral("[Desktop Entry]\nType=Application\nExec=editor\nHidden = true\n")));
        QVERIFY(LauncherList::isApplicationEntry(QStringLiteral("[Desktop Entry]\nType=Application\nExec=editor\nHidden=false\n")));
    }

    /** <summary>Step 3: spaces round the equals sign are ignored.</summary> */
    void entry_spacesAroundEqualsIgnored()
    {
        QVERIFY(LauncherList::isApplicationEntry(QStringLiteral("[Desktop Entry]\nType = Application\nExec = editor\n")));
        QVERIFY(LauncherList::isApplicationEntry(QStringLiteral("[Desktop Entry]\nType  =  Application\nExec\t=\teditor\n")));
    }

    /** <summary>Step 3: keys are matched exactly, so other case or a language tagged key does not count.</summary> */
    void entry_keysMatchedExactly()
    {
        QVERIFY(!LauncherList::isApplicationEntry(QStringLiteral("[Desktop Entry]\ntype=Application\nExec=editor\n")));
        QVERIFY(!LauncherList::isApplicationEntry(QStringLiteral("[Desktop Entry]\nType=Application\nexec=editor\n")));
        QVERIFY(!LauncherList::isApplicationEntry(QStringLiteral("[Desktop Entry]\nType=Application\nExec[en]=editor\n")));
        QVERIFY(!LauncherList::isApplicationEntry(QStringLiteral("[Desktop Entry]\nType=Application\nTryExec=editor\n")));
    }

    /** <summary>Step 3: later groups are ignored, both for supplying keys and for refusing.</summary> */
    void entry_laterGroupsIgnored()
    {
        QVERIFY(LauncherList::isApplicationEntry(
            QStringLiteral("[Desktop Entry]\nType=Application\nExec=editor\n\n[Desktop Action new]\nHidden=true\nType=Link\nExec=\n")));
        QVERIFY(!LauncherList::isApplicationEntry(
            QStringLiteral("[Desktop Entry]\nType=Application\n\n[Desktop Action new]\nExec=editor\n")));
        QVERIFY(!LauncherList::isApplicationEntry(
            QStringLiteral("[Desktop Entry]\nExec=editor\n\n[Desktop Action new]\nType=Application\n")));
    }

    /** <summary>Step 3: only the first Desktop Entry group counts, wherever it sits in the text.</summary> */
    void entry_firstDesktopEntryGroupOnly()
    {
        QVERIFY(LauncherList::isApplicationEntry(
            QStringLiteral("[Other Group]\nType=Link\n\n[Desktop Entry]\nType=Application\nExec=editor\n")));
        QVERIFY(!LauncherList::isApplicationEntry(
            QStringLiteral("Type=Application\nExec=editor\n[Desktop Entry]\nName=Editor\n")));
        QVERIFY(!LauncherList::isApplicationEntry(
            QStringLiteral("[Desktop Entry]\nType=Application\n\n[Desktop Entry]\nExec=editor\n")));
    }

    /** <summary>Step 3: NoDisplay, TryExec and field codes are not checked.</summary> */
    void entry_noDisplayTryExecAndFieldCodesNotChecked()
    {
        QVERIFY(LauncherList::isApplicationEntry(
            QStringLiteral("[Desktop Entry]\nType=Application\nExec=editor %f %U %%\nNoDisplay=true\nTryExec=/nonexistent/editor\n")));
    }

    // The tests from here on were added after the suite was audited by
    // breaking the rule on purpose: each one names a breach that the tests
    // above let through.

    /** <summary>Step 1 point 2: a scheme other than "applications" and "file" is refused even when a good absolute path follows it.</summary> */
    void candidates_otherSchemeWithGoodPathRefused()
    {
        expectRefused(QStringLiteral("foo:///usr/share/applications/editor.desktop"));
        expectRefused(QStringLiteral("https:/usr/share/applications/editor.desktop"));
        expectRefused(QStringLiteral("x:/usr/share/applications/editor.desktop"));
        expectRefused(QStringLiteral("files:///usr/share/applications/editor.desktop"));
    }

    /** <summary>Step 1 point 4: the host must be exactly "localhost", in any case, and be followed by a slash.</summary> */
    void candidates_localhostMatchedWholeAndCaseBlind()
    {
        const QString path = QStringLiteral("/usr/share/applications/editor.desktop");
        expectOne(QStringLiteral("file://LOCALHOST") + path, QStringLiteral("editor.desktop"), path, false);
        expectOne(QStringLiteral("file://LocalHost") + path, QStringLiteral("editor.desktop"), path, false);
        expectRefused(QStringLiteral("file://localhostx") + path);
        expectRefused(QStringLiteral("file://localhost"));
    }

    /** <summary>A folder given both as an application folder and as the Desktop folder counts as an application folder.</summary> */
    void candidates_folderGivenAsBothIsApplicationFolder()
    {
        const QString folder = QStringLiteral("/usr/share/applications");
        const QList<LauncherList::DropCandidate> out =
            LauncherList::dropCandidates({folder + QStringLiteral("/editor.desktop")}, {folder}, folder);
        QCOMPARE(out.size(), 1);
        QCOMPARE(out.at(0).fromDesktop, false);
    }

    /** <summary>Step 1 point 7: a local path given twice gives two candidates, from an application folder and from the Desktop.</summary> */
    void candidates_duplicateLocalPathsKept()
    {
        const QString installed = QStringLiteral("/usr/share/applications/editor.desktop");
        QCOMPARE(LauncherList::dropCandidates({installed, installed}, apps(), desktop()).size(), 2);
        const QString onDesktop = desktop() + QStringLiteral("/editor.desktop");
        QCOMPARE(LauncherList::dropCandidates({onDesktop, onDesktop}, apps(), desktop()).size(), 2);
    }

    /** <summary>Step 2 point 3: when the first folder holding the name holds a folder or an oversize file, later folders are not tried.</summary> */
    void resolve_laterFolderNotTriedAfterUnusableFirst()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString appA = tmp.filePath(QStringLiteral("appA"));
        const QString appB = tmp.filePath(QStringLiteral("appB"));
        QVERIFY(QDir().mkpath(appA + QStringLiteral("/editor.desktop")));
        QVERIFY(writeFile(appA + QStringLiteral("/viewer.desktop"), paddedEntry(kLimit + 1)));
        QVERIFY(writeFile(appB + QStringLiteral("/editor.desktop"), kValidEntry.toUtf8()));
        QVERIFY(writeFile(appB + QStringLiteral("/viewer.desktop"), kValidEntry.toUtf8()));
        QVERIFY(LauncherList::resolveDrop({cand(QStringLiteral("editor.desktop"))}, {appA, appB}).isEmpty());
        QVERIFY(LauncherList::resolveDrop({cand(QStringLiteral("viewer.desktop"))}, {appA, appB}).isEmpty());
        // The other way round both are found, which shows the files themselves are good.
        QCOMPARE(LauncherList::resolveDrop({cand(QStringLiteral("editor.desktop"))}, {appB, appA}),
                 QStringLiteral("applications:editor.desktop"));
    }

    /** <summary>Step 2: a refused Desktop link drops only its own candidate; the next candidate is still tried.</summary> */
    void resolve_refusedLinkDoesNotStopLaterCandidates()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString appA = tmp.filePath(QStringLiteral("appA"));
        const QString desk = tmp.filePath(QStringLiteral("Desktop"));
        const QString outside = tmp.filePath(QStringLiteral("outside"));
        QVERIFY(writeFile(appA + QStringLiteral("/viewer.desktop"), kValidEntry.toUtf8()));
        QVERIFY(writeFile(outside + QStringLiteral("/editor.desktop"), kValidEntry.toUtf8()));
        QVERIFY(QDir().mkpath(desk));
        const QString link = desk + QStringLiteral("/editor.desktop");
        QVERIFY(QFile::link(outside + QStringLiteral("/editor.desktop"), link));
        QCOMPARE(LauncherList::resolveDrop({cand(QStringLiteral("editor.desktop"), link, true), cand(QStringLiteral("viewer.desktop"))},
                                           {appA}),
                 QStringLiteral("applications:viewer.desktop"));
    }

    /** <summary>Step 2 point 1: a Desktop link to a file in an application folder whose name is not a launcher name is dropped.</summary> */
    void resolve_desktopLinkToNonLauncherNameRefused()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString appA = tmp.filePath(QStringLiteral("appA"));
        const QString desk = tmp.filePath(QStringLiteral("Desktop"));
        QVERIFY(writeFile(appA + QStringLiteral("/readme.txt"), kValidEntry.toUtf8()));
        QVERIFY(QDir().mkpath(desk));
        const QString link = desk + QStringLiteral("/editor.desktop");
        QVERIFY(QFile::link(appA + QStringLiteral("/readme.txt"), link));
        QVERIFY(LauncherList::resolveDrop({cand(QStringLiteral("editor.desktop"), link, true)}, {appA}).isEmpty());
    }

    /** <summary>Step 2 points 1 and 3: only a Desktop candidate has its link followed; an installed launcher that is a link keeps its own name.</summary> */
    void resolve_onlyDesktopCandidatesAreFollowed()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString appA = tmp.filePath(QStringLiteral("appA"));
        QVERIFY(writeFile(appA + QStringLiteral("/other.desktop"), kValidEntry.toUtf8()));
        const QString link = appA + QStringLiteral("/editor.desktop");
        QVERIFY(QFile::link(appA + QStringLiteral("/other.desktop"), link));
        QCOMPARE(LauncherList::resolveDrop({cand(QStringLiteral("editor.desktop"), link, false)}, {appA}),
                 QStringLiteral("applications:editor.desktop"));
    }

    /** <summary>A chain of Desktop links is followed to its end.</summary> */
    void resolve_desktopLinkChainFollowedToEnd()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString appA = tmp.filePath(QStringLiteral("appA"));
        const QString desk = tmp.filePath(QStringLiteral("Desktop"));
        QVERIFY(writeFile(appA + QStringLiteral("/editor.desktop"), kValidEntry.toUtf8()));
        QVERIFY(QDir().mkpath(desk));
        const QString second = desk + QStringLiteral("/second.desktop");
        const QString first = desk + QStringLiteral("/first.desktop");
        QVERIFY(QFile::link(appA + QStringLiteral("/editor.desktop"), second));
        QVERIFY(QFile::link(second, first));
        QCOMPARE(LauncherList::resolveDrop({cand(QStringLiteral("first.desktop"), first, true)}, {appA}),
                 QStringLiteral("applications:editor.desktop"));
    }

    /** <summary>A Desktop link that points nowhere is refused, even when its own name is installed.</summary> */
    void resolve_danglingDesktopLinkRefused()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString appA = tmp.filePath(QStringLiteral("appA"));
        const QString desk = tmp.filePath(QStringLiteral("Desktop"));
        QVERIFY(writeFile(appA + QStringLiteral("/editor.desktop"), kValidEntry.toUtf8()));
        QVERIFY(QDir().mkpath(desk));
        const QString link = desk + QStringLiteral("/editor.desktop");
        QVERIFY(QFile::link(tmp.filePath(QStringLiteral("gone/editor.desktop")), link));
        QVERIFY(LauncherList::resolveDrop({cand(QStringLiteral("editor.desktop"), link, true)}, {appA}).isEmpty());
    }

    /** <summary>Step 3: when a key is repeated, the first one counts.</summary> */
    void entry_repeatedKeyFirstOneCounts()
    {
        QVERIFY(!LauncherList::isApplicationEntry(QStringLiteral("[Desktop Entry]\nType=Link\nType=Application\nExec=editor\n")));
        QVERIFY(!LauncherList::isApplicationEntry(QStringLiteral("[Desktop Entry]\nType=Application\nExec=\nExec=editor\n")));
        QVERIFY(!LauncherList::isApplicationEntry(
            QStringLiteral("[Desktop Entry]\nType=Application\nExec=editor\nHidden=true\nHidden=false\n")));
        QVERIFY(LauncherList::isApplicationEntry(
            QStringLiteral("[Desktop Entry]\nType=Application\nType=Link\nExec=editor\nExec=\nHidden=false\nHidden=true\n")));
    }

    /** <summary>Step 3: values are matched in their exact case.</summary> */
    void entry_valuesMatchedInExactCase()
    {
        QVERIFY(!LauncherList::isApplicationEntry(QStringLiteral("[Desktop Entry]\nType=application\nExec=editor\n")));
        QVERIFY(LauncherList::isApplicationEntry(QStringLiteral("[Desktop Entry]\nType=Application\nExec=editor\nHidden=True\n")));
        QVERIFY(LauncherList::isApplicationEntry(QStringLiteral("[Desktop Entry]\nType=Application\nExec=editor\nHidden=TRUE\n")));
    }

    /** <summary>Step 3: a carriage return at a line's end is ignored, so a file saved with such line ends still passes.</summary> */
    void entry_carriageReturnsIgnored()
    {
        QVERIFY(LauncherList::isApplicationEntry(QStringLiteral("[Desktop Entry]\r\nType=Application\r\nExec=editor\r\n")));
        QVERIFY(!LauncherList::isApplicationEntry(
            QStringLiteral("[Desktop Entry]\r\nType=Application\r\nExec=editor\r\nHidden=true\r\n")));
    }

    /** <summary>A control character in a name, such as a line break, refuses it in both address forms.</summary> */
    void candidates_controlCharactersInNameRefused()
    {
        expectRefused(QStringLiteral("applications:edit%0Aor.desktop"));
        expectRefused(QStringLiteral("applications:edit%09or.desktop"));
        expectRefused(QStringLiteral("applications:edit%7For.desktop"));
        expectRefused(QStringLiteral("file:///usr/share/applications/edit%0Aor.desktop"));
        expectRefused(QStringLiteral("file:///usr/share/applications/edit%0Dor.desktop"));
    }
};

QTEST_APPLESS_MAIN(TstLauncherDrop)
#include "tst_launcherdrop.moc"
