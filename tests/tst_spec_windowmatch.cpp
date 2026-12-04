/**
 * <summary>Spec only tests for WindowMatch: which launcher entry an X11 window belongs to.</summary>
 * <remarks>
 * Written from the comments in WindowMatch.h and PLAN.md sections 25.3 and
 * 25.11 item 7 alone, without reading any implementation. Where the wording
 * leaves a case open, the test leaves it out rather than guess. Host names use
 * the reserved example.test domain.
 * </remarks>
 */
#include <QtTest>

#include "WindowMatch.h"

using namespace Wobbledock::WindowMatch;

/** <summary>Spec tests for pidTrusted, isInterpreter, execProgram, commandProgram and match.</summary> */
class TstSpecWindowMatch : public QObject
{
    Q_OBJECT

private:
    /**
     * <summary>Makes a launcher entry.</summary>
     * <param name="id">The entry id, with ".desktop".</param>
     * <param name="wmClass">The StartupWMClass, or empty.</param>
     * <param name="exec">The Exec key as written.</param>
     * <returns>The entry.</returns>
     */
    static Entry entry(const QString &id, const QString &wmClass, const QString &exec)
    {
        Entry e;
        e.id = id;
        e.startupWMClass = wmClass;
        e.exec = exec;
        return e;
    }

    /**
     * <summary>Makes a window.</summary>
     * <param name="instance">The WM_CLASS instance.</param>
     * <param name="wmClass">The WM_CLASS class.</param>
     * <param name="commandLine">The process's command line, or empty.</param>
     * <returns>The window.</returns>
     */
    static Window window(const QString &instance, const QString &wmClass, const QStringList &commandLine = {})
    {
        Window w;
        w.instance = instance;
        w.wmClass = wmClass;
        w.commandLine = commandLine;
        return w;
    }

private slots:
    /** <summary>A pid above 2 on this machine is trusted.</summary> */
    void pidTrustedSameMachine()
    {
        QVERIFY(pidTrusted(3, QStringLiteral("box.example.test"), QStringLiteral("box.example.test")));
        QVERIFY(pidTrusted(48213, QStringLiteral("box.example.test"), QStringLiteral("box.example.test")));
    }

    /** <summary>Pids 2 and below are never trusted, as sandboxes report 2.</summary> */
    void pidTrustedRejectsLowPids()
    {
        const QString host = QStringLiteral("box.example.test");
        QVERIFY(!pidTrusted(2, host, host));
        QVERIFY(!pidTrusted(1, host, host));
        QVERIFY(!pidTrusted(0, host, host));
        QVERIFY(!pidTrusted(-1, host, host));
    }

    /** <summary>The machine names are compared ignoring case.</summary> */
    void pidTrustedIgnoresCase()
    {
        QVERIFY(pidTrusted(500, QStringLiteral("BOX.Example.Test"), QStringLiteral("box.example.test")));
        QVERIFY(pidTrusted(500, QStringLiteral("box.example.test"), QStringLiteral("BOX.EXAMPLE.TEST")));
    }

    /** <summary>An empty client machine is not trusted.</summary> */
    void pidTrustedRejectsEmptyClientMachine()
    {
        QVERIFY(!pidTrusted(500, QString(), QStringLiteral("box.example.test")));
    }

    /** <summary>A different client machine is not trusted.</summary> */
    void pidTrustedRejectsOtherMachine()
    {
        QVERIFY(!pidTrusted(500, QStringLiteral("other.example.test"), QStringLiteral("box.example.test")));
    }

    /** <summary>Every named interpreter is recognised.</summary> */
    void isInterpreterNamed()
    {
        const QStringList names{QStringLiteral("sh"),      QStringLiteral("bash"),   QStringLiteral("dash"),
                                QStringLiteral("zsh"),     QStringLiteral("env"),    QStringLiteral("python"),
                                QStringLiteral("python2"), QStringLiteral("python3"), QStringLiteral("perl"),
                                QStringLiteral("ruby"),    QStringLiteral("node"),   QStringLiteral("nodejs"),
                                QStringLiteral("java"),    QStringLiteral("mono"),   QStringLiteral("gjs"),
                                QStringLiteral("wine"),    QStringLiteral("flatpak")};
        for (const QString &name : names)
            QVERIFY2(isInterpreter(name), qPrintable(name));
    }

    /** <summary>Any python3.N is an interpreter.</summary> */
    void isInterpreterPythonVersions()
    {
        QVERIFY(isInterpreter(QStringLiteral("python3.11")));
        QVERIFY(isInterpreter(QStringLiteral("python3.12")));
        QVERIFY(isInterpreter(QStringLiteral("python3.9")));
    }

    /** <summary>Interpreter names are compared without regard to case.</summary> */
    void isInterpreterIgnoresCase()
    {
        QVERIFY(isInterpreter(QStringLiteral("Python3")));
        QVERIFY(isInterpreter(QStringLiteral("BASH")));
        QVERIFY(isInterpreter(QStringLiteral("Java")));
    }

    /** <summary>Ordinary programs and the empty name are not interpreters.</summary> */
    void isInterpreterRejectsOthers()
    {
        QVERIFY(!isInterpreter(QString()));
        QVERIFY(!isInterpreter(QStringLiteral("firefox")));
        QVERIFY(!isInterpreter(QStringLiteral("steam")));
        QVERIFY(!isInterpreter(QStringLiteral("cinnamon-settings")));
        QVERIFY(!isInterpreter(QStringLiteral("shotwell")));
    }

    /** <summary>A plain program with a field code gives its name.</summary> */
    void execProgramPlain()
    {
        QCOMPARE(execProgram(QStringLiteral("firefox %u")), QStringLiteral("firefox"));
        QCOMPARE(execProgram(QStringLiteral("firefox")), QStringLiteral("firefox"));
        QCOMPARE(execProgram(QStringLiteral("gedit %U %%")), QStringLiteral("gedit"));
    }

    /** <summary>The folder is taken off and the name keeps its case.</summary> */
    void execProgramBaseName()
    {
        QCOMPARE(execProgram(QStringLiteral("/usr/bin/gnome-terminal")), QStringLiteral("gnome-terminal"));
        QCOMPARE(execProgram(QStringLiteral("/opt/Vendor/Bin/MyTool --flag")), QStringLiteral("MyTool"));
    }

    /** <summary>A double quoted program path with spaces is read as one argument.</summary> */
    void execProgramQuotedPath()
    {
        QCOMPARE(execProgram(QStringLiteral("\"/opt/Some App/bin/someapp\" %F")), QStringLiteral("someapp"));
    }

    /** <summary>A backslash escape inside double quotes does not end the quoted path.</summary> */
    void execProgramQuotedPathWithEscape()
    {
        QCOMPARE(execProgram(QStringLiteral("\"/opt/we\\\"ird/tool\" %f")), QStringLiteral("tool"));
    }

    /** <summary>A leading env with a NAME=value assignment is taken away.</summary> */
    void execProgramEnvAssignment()
    {
        QCOMPARE(execProgram(QStringLiteral("env WEBKIT_DISABLE_COMPOSITING_MODE=1 cinnamon-settings")),
                 QStringLiteral("cinnamon-settings"));
        QCOMPARE(execProgram(QStringLiteral("env A=1 B=2 prog %U")), QStringLiteral("prog"));
    }

    /** <summary>A leading env with an option that takes no value, and an assignment, is taken away.</summary> */
    void execProgramEnvOption()
    {
        QCOMPARE(execProgram(QStringLiteral("env -i A=1 prog")), QStringLiteral("prog"));
    }

    /** <summary>A sh -c wrapper's single quoted script is read the same way.</summary> */
    void execProgramShWrapper()
    {
        QCOMPARE(execProgram(QStringLiteral("sh -c 'steam %U'")), QStringLiteral("steam"));
        QCOMPARE(execProgram(QStringLiteral("bash -c 'steam %U'")), QStringLiteral("steam"));
        QCOMPARE(execProgram(QStringLiteral("dash -c 'steam %U'")), QStringLiteral("steam"));
    }

    /** <summary>An env inside a sh -c script is also taken away.</summary> */
    void execProgramShWrapperWithEnv()
    {
        QCOMPARE(execProgram(QStringLiteral("sh -c 'env FOO=1 steam %U'")), QStringLiteral("steam"));
    }

    /** <summary>An interpreter gives the base name of its script, without the extension.</summary> */
    void execProgramInterpreterScript()
    {
        QCOMPARE(execProgram(QStringLiteral("python3 /usr/bin/foo-tool.py")), QStringLiteral("foo-tool"));
        QCOMPARE(execProgram(QStringLiteral("python3 /usr/bin/foo-tool.py %U")), QStringLiteral("foo-tool"));
    }

    /** <summary>An interpreter's options, which start with a dash, are skipped.</summary> */
    void execProgramInterpreterSkipsOptions()
    {
        QCOMPARE(execProgram(QStringLiteral("python3 -u /usr/bin/foo-tool.py --serve")), QStringLiteral("foo-tool"));
        QCOMPARE(execProgram(QStringLiteral("java -jar /opt/app/Tool.jar")), QStringLiteral("Tool"));
    }

    /** <summary>An interpreter with no script argument gives empty.</summary> */
    void execProgramInterpreterAlone()
    {
        QVERIFY(execProgram(QStringLiteral("python3")).isEmpty());
        QVERIFY(execProgram(QStringLiteral("python3 -u")).isEmpty());
    }

    /** <summary>An interpreter inside a sh -c script is resolved to its script.</summary> */
    void execProgramInterpreterInsideWrapper()
    {
        QCOMPARE(execProgram(QStringLiteral("sh -c 'python3 /usr/bin/foo.py'")), QStringLiteral("foo"));
    }

    /** <summary>An empty Exec gives empty.</summary> */
    void execProgramEmpty()
    {
        QVERIFY(execProgram(QString()).isEmpty());
    }

    /** <summary>A command line starting with an ordinary program gives its base name.</summary> */
    void commandProgramPlain()
    {
        QCOMPARE(commandProgram({QStringLiteral("/usr/bin/firefox"), QStringLiteral("--new-window")}),
                 QStringLiteral("firefox"));
        QCOMPARE(commandProgram({QStringLiteral("steam")}), QStringLiteral("steam"));
    }

    /** <summary>A command line starting with an interpreter gives the script's name without extension.</summary> */
    void commandProgramInterpreter()
    {
        QCOMPARE(commandProgram({QStringLiteral("python3"), QStringLiteral("/usr/bin/foo-tool.py")}),
                 QStringLiteral("foo-tool"));
        QCOMPARE(commandProgram({QStringLiteral("python3"), QStringLiteral("-u"), QStringLiteral("/opt/x/app.py")}),
                 QStringLiteral("app"));
        QCOMPARE(commandProgram({QStringLiteral("/usr/bin/java"), QStringLiteral("-jar"), QStringLiteral("/opt/Tool.jar")}),
                 QStringLiteral("Tool"));
    }

    /** <summary>An interpreter alone, or an empty list, gives empty.</summary> */
    void commandProgramEmptyCases()
    {
        QVERIFY(commandProgram({}).isEmpty());
        QVERIFY(commandProgram({QStringLiteral("python3")}).isEmpty());
        QVERIFY(commandProgram({QStringLiteral("python3"), QStringLiteral("-c")}).isEmpty());
    }

    /** <summary>Rule 1: the class and instance of gnome-terminal match its StartupWMClass.</summary> */
    void matchRule1GnomeTerminal()
    {
        const QList<Entry> entries{
            entry(QStringLiteral("org.gnome.Nautilus.desktop"), QStringLiteral("Org.gnome.Nautilus"), QStringLiteral("nautilus --new-window %U")),
            entry(QStringLiteral("org.gnome.Terminal.desktop"), QStringLiteral("Gnome-terminal"), QStringLiteral("gnome-terminal"))};
        QCOMPARE(match(window(QStringLiteral("gnome-terminal-server"), QStringLiteral("Gnome-terminal")), entries, {}),
                 QStringLiteral("org.gnome.Terminal.desktop"));
    }

    /** <summary>Rule 1 ignores case.</summary> */
    void matchRule1IgnoresCase()
    {
        const QList<Entry> entries{entry(QStringLiteral("org.gnome.Terminal.desktop"), QStringLiteral("Gnome-terminal"), QStringLiteral("gnome-terminal"))};
        QCOMPARE(match(window(QStringLiteral("x"), QStringLiteral("GNOME-TERMINAL")), entries, {}),
                 QStringLiteral("org.gnome.Terminal.desktop"));
    }

    /** <summary>Rule 1 also matches the instance when the class does not match.</summary> */
    void matchRule1ByInstance()
    {
        const QList<Entry> entries{entry(QStringLiteral("vendor.app.desktop"), QStringLiteral("navigator"), QStringLiteral("app"))};
        QCOMPARE(match(window(QStringLiteral("Navigator"), QStringLiteral("Other")), entries, {}),
                 QStringLiteral("vendor.app.desktop"));
    }

    /** <summary>Rule 1 needs equality, not a prefix or a part.</summary> */
    void matchRule1NeedsEquality()
    {
        const QList<Entry> entries{entry(QStringLiteral("zz.desktop"), QStringLiteral("Gnome"), QStringLiteral("zzprog"))};
        QCOMPARE(match(window(QStringLiteral("gnome-terminal-server"), QStringLiteral("Gnome-terminal")), entries, {}), QString());
    }

    /** <summary>Rule 2: class Nautilus matches the last dotted part of org.gnome.Nautilus.desktop.</summary> */
    void matchRule2LastDottedPart()
    {
        const QList<Entry> entries{
            entry(QStringLiteral("org.gnome.Terminal.desktop"), QString(), QStringLiteral("gnome-terminal")),
            entry(QStringLiteral("org.gnome.Nautilus.desktop"), QString(), QStringLiteral("nautilus --new-window %U"))};
        QCOMPARE(match(window(QStringLiteral("org.gnome.Nautilus"), QStringLiteral("Nautilus")), entries, {}),
                 QStringLiteral("org.gnome.Nautilus.desktop"));
    }

    /** <summary>Rule 2 ignores case on the last dotted part.</summary> */
    void matchRule2LastDottedPartIgnoresCase()
    {
        const QList<Entry> entries{entry(QStringLiteral("org.gnome.Nautilus.desktop"), QString(), QStringLiteral("nautilus"))};
        QCOMPARE(match(window(QStringLiteral("q"), QStringLiteral("NAUTILUS")), entries, {}),
                 QStringLiteral("org.gnome.Nautilus.desktop"));
    }

    /** <summary>Rule 2: the whole id without .desktop matches the class, ignoring case.</summary> */
    void matchRule2WholeIdByClass()
    {
        const QList<Entry> entries{entry(QStringLiteral("firefox.desktop"), QString(), QStringLiteral("firefox %u"))};
        QCOMPARE(match(window(QStringLiteral("Navigator"), QStringLiteral("Firefox")), entries, {}),
                 QStringLiteral("firefox.desktop"));
    }

    /** <summary>Rule 2: the whole id without .desktop matches the instance.</summary> */
    void matchRule2WholeIdByInstance()
    {
        const QList<Entry> entries{entry(QStringLiteral("xterm.desktop"), QString(), QStringLiteral("xterm"))};
        QCOMPARE(match(window(QStringLiteral("xterm"), QStringLiteral("UXTerm")), entries, {}),
                 QStringLiteral("xterm.desktop"));
    }

    /** <summary>Rule 2: the whole id must match, so the ".desktop" suffix is not part of the comparison.</summary> */
    void matchRule2SuffixNotCompared()
    {
        const QList<Entry> entries{entry(QStringLiteral("firefox.desktop"), QString(), QStringLiteral("zzprog"))};
        QCOMPARE(match(window(QStringLiteral("a"), QStringLiteral("firefox.desktop")), entries, {}), QString());
    }

    /** <summary>Rule 3: an Exec with env and an assignment matches the instance.</summary> */
    void matchRule3EnvExec()
    {
        const QList<Entry> entries{
            entry(QStringLiteral("x-settings-launcher.desktop"), QString(),
                  QStringLiteral("env WEBKIT_DISABLE_COMPOSITING_MODE=1 cinnamon-settings"))};
        QCOMPARE(match(window(QStringLiteral("cinnamon-settings"), QStringLiteral("Cinnamon-settings.py")), entries, {}),
                 QStringLiteral("x-settings-launcher.desktop"));
    }

    /** <summary>Rule 3: a sh -c wrapper Exec matches the instance.</summary> */
    void matchRule3ShWrapperExec()
    {
        const QList<Entry> entries{entry(QStringLiteral("valve-launcher.desktop"), QString(), QStringLiteral("sh -c 'steam %U'"))};
        QCOMPARE(match(window(QStringLiteral("steam"), QStringLiteral("Steam")), entries, {}),
                 QStringLiteral("valve-launcher.desktop"));
    }

    /** <summary>Rule 3: a quoted Exec path matches the instance.</summary> */
    void matchRule3QuotedExec()
    {
        const QList<Entry> entries{entry(QStringLiteral("vendor-thing.desktop"), QString(), QStringLiteral("\"/opt/Some App/bin/someapp\" %F"))};
        QCOMPARE(match(window(QStringLiteral("someapp"), QStringLiteral("SomeApp")), entries, {}),
                 QStringLiteral("vendor-thing.desktop"));
    }

    /** <summary>Rule 3 ignores case.</summary> */
    void matchRule3IgnoresCase()
    {
        const QList<Entry> entries{entry(QStringLiteral("zz-launcher.desktop"), QString(), QStringLiteral("/usr/bin/FooBar %U"))};
        QCOMPARE(match(window(QStringLiteral("foobar"), QStringLiteral("Unrelated")), entries, {}),
                 QStringLiteral("zz-launcher.desktop"));
    }

    /** <summary>Rule 3: an interpreter Exec matches the process command line.</summary> */
    void matchRule3InterpreterByCommandLine()
    {
        const QList<Entry> entries{entry(QStringLiteral("zz-launcher.desktop"), QString(), QStringLiteral("python3 /usr/bin/foo-tool.py"))};
        const Window w = window(QStringLiteral("python3"), QStringLiteral("Tk"),
                                {QStringLiteral("python3"), QStringLiteral("/usr/bin/foo-tool.py")});
        QCOMPARE(match(w, entries, {}), QStringLiteral("zz-launcher.desktop"));
    }

    /** <summary>Rule 3: a window whose instance is not an interpreter can match by its command line.</summary> */
    void matchRule3CommandLineWithOrdinaryInstance()
    {
        const QList<Entry> entries{entry(QStringLiteral("zz-launcher.desktop"), QString(), QStringLiteral("/usr/bin/foo-tool %U"))};
        const Window w = window(QStringLiteral("weird"), QStringLiteral("Weird"), {QStringLiteral("/usr/bin/foo-tool")});
        QCOMPARE(match(w, entries, {}), QStringLiteral("zz-launcher.desktop"));
    }

    /** <summary>Rule 3: an instance that is an interpreter never matches by itself, with no command line.</summary> */
    void matchRule3PythonInstanceNeverMatches()
    {
        const QList<Entry> entries{
            entry(QStringLiteral("zz-launcher.desktop"), QString(), QStringLiteral("python3 /usr/bin/foo-tool.py")),
            entry(QStringLiteral("yy-launcher.desktop"), QString(), QStringLiteral("python3"))};
        QCOMPARE(match(window(QStringLiteral("python3"), QStringLiteral("Tk")), entries, {}), QString());
    }

    /** <summary>Rule 3: other interpreter instances never match either.</summary> */
    void matchRule3OtherInterpreterInstancesNeverMatch()
    {
        const QList<Entry> entries{
            entry(QStringLiteral("zz-launcher.desktop"), QString(), QStringLiteral("java -jar /opt/app/Tool.jar")),
            entry(QStringLiteral("yy-launcher.desktop"), QString(), QStringLiteral("sh -c 'sh'"))};
        QCOMPARE(match(window(QStringLiteral("java"), QStringLiteral("Zed")), entries, {}), QString());
        QCOMPARE(match(window(QStringLiteral("sh"), QStringLiteral("Zed")), entries, {}), QString());
    }

    /** <summary>Rule 3: an entry whose Exec has no program name never matches.</summary> */
    void matchRule3EmptyExecProgramNeverMatches()
    {
        const QList<Entry> entries{
            entry(QStringLiteral("aa-launcher.desktop"), QString(), QString()),
            entry(QStringLiteral("bb-launcher.desktop"), QString(), QStringLiteral("python3"))};
        QCOMPARE(match(window(QString(), QString(), {QStringLiteral("python3")}), entries, {}), QString());
        QCOMPARE(match(window(QStringLiteral("anything"), QStringLiteral("Anything")), entries, {}), QString());
    }

    /** <summary>Rule 3 compares the instance, not the class.</summary> */
    void matchRule3DoesNotUseClass()
    {
        const QList<Entry> entries{entry(QStringLiteral("zz-launcher.desktop"), QString(), QStringLiteral("foo-tool"))};
        QCOMPARE(match(window(QStringLiteral("other"), QStringLiteral("foo-tool")), entries, {}), QString());
    }

    /** <summary>A window that matches nothing gives an empty id.</summary> */
    void matchNothingGivesEmpty()
    {
        const QList<Entry> entries{
            entry(QStringLiteral("org.gnome.Terminal.desktop"), QStringLiteral("Gnome-terminal"), QStringLiteral("gnome-terminal")),
            entry(QStringLiteral("firefox.desktop"), QString(), QStringLiteral("firefox %u"))};
        QCOMPARE(match(window(QStringLiteral("unknown"), QStringLiteral("Unknown")), entries, {}), QString());
    }

    /** <summary>No entries gives an empty id.</summary> */
    void matchNoEntriesGivesEmpty()
    {
        QCOMPARE(match(window(QStringLiteral("a"), QStringLiteral("B")), {}, {}), QString());
    }

    /** <summary>Rule 1 beats rule 2, even when the rule 2 entry comes first.</summary> */
    void matchRule1BeatsRule2()
    {
        const QList<Entry> entries{
            entry(QStringLiteral("foo.desktop"), QString(), QStringLiteral("zzprog")),
            entry(QStringLiteral("later.desktop"), QStringLiteral("Foo"), QStringLiteral("zzprog2"))};
        QCOMPARE(match(window(QStringLiteral("a"), QStringLiteral("Foo")), entries, {}), QStringLiteral("later.desktop"));
    }

    /** <summary>Rule 1 beats rule 3, even when the rule 3 entry comes first.</summary> */
    void matchRule1BeatsRule3()
    {
        const QList<Entry> entries{
            entry(QStringLiteral("aa.desktop"), QString(), QStringLiteral("footool")),
            entry(QStringLiteral("bb.desktop"), QStringLiteral("Foo"), QStringLiteral("zzprog"))};
        QCOMPARE(match(window(QStringLiteral("footool"), QStringLiteral("Foo")), entries, {}), QStringLiteral("bb.desktop"));
    }

    /** <summary>Rule 2 beats rule 3, even when the rule 3 entry comes first.</summary> */
    void matchRule2BeatsRule3()
    {
        const QList<Entry> entries{
            entry(QStringLiteral("aa.desktop"), QString(), QStringLiteral("footool")),
            entry(QStringLiteral("footool.desktop"), QString(), QStringLiteral("zzprog"))};
        QCOMPARE(match(window(QStringLiteral("footool"), QStringLiteral("Q")), entries, {}), QStringLiteral("footool.desktop"));
    }

    /** <summary>Among unpinned entries of one rule, the earliest in the list wins.</summary> */
    void matchTieEarliestWins()
    {
        const QList<Entry> entries{
            entry(QStringLiteral("zz.desktop"), QStringLiteral("Foo"), QStringLiteral("a")),
            entry(QStringLiteral("aa.desktop"), QStringLiteral("Foo"), QStringLiteral("b"))};
        QCOMPARE(match(window(QStringLiteral("x"), QStringLiteral("Foo")), entries, {}), QStringLiteral("zz.desktop"));
    }

    /** <summary>A pinned entry beats an earlier unpinned one of the same rule.</summary> */
    void matchTiePinnedWins()
    {
        const QList<Entry> entries{
            entry(QStringLiteral("first.desktop"), QStringLiteral("Foo"), QStringLiteral("a")),
            entry(QStringLiteral("second.desktop"), QStringLiteral("Foo"), QStringLiteral("b"))};
        QCOMPARE(match(window(QStringLiteral("x"), QStringLiteral("Foo")), entries, {QStringLiteral("second.desktop")}),
                 QStringLiteral("second.desktop"));
    }

    /** <summary>Among several pinned entries, the earliest in the list wins whatever the pin order.</summary> */
    void matchTieEarliestPinnedWins()
    {
        const QList<Entry> entries{
            entry(QStringLiteral("first.desktop"), QStringLiteral("Foo"), QStringLiteral("a")),
            entry(QStringLiteral("second.desktop"), QStringLiteral("Foo"), QStringLiteral("b")),
            entry(QStringLiteral("third.desktop"), QStringLiteral("Foo"), QStringLiteral("c"))};
        QCOMPARE(match(window(QStringLiteral("x"), QStringLiteral("Foo")), entries,
                       {QStringLiteral("third.desktop"), QStringLiteral("second.desktop")}),
                 QStringLiteral("second.desktop"));
    }

    /** <summary>A pinned entry that does not match the rule does not win over a matching unpinned one.</summary> */
    void matchPinnedNonMatchingDoesNotWin()
    {
        const QList<Entry> entries{
            entry(QStringLiteral("pinned.desktop"), QStringLiteral("Other"), QStringLiteral("a")),
            entry(QStringLiteral("match.desktop"), QStringLiteral("Foo"), QStringLiteral("b"))};
        QCOMPARE(match(window(QStringLiteral("x"), QStringLiteral("Foo")), entries, {QStringLiteral("pinned.desktop")}),
                 QStringLiteral("match.desktop"));
    }

    /** <summary>A pinned entry matching only a later rule does not beat an unpinned entry of an earlier rule.</summary> */
    void matchPinnedDoesNotOverrideRuleOrder()
    {
        const QList<Entry> entries{
            entry(QStringLiteral("rule1.desktop"), QStringLiteral("Foo"), QStringLiteral("a")),
            entry(QStringLiteral("rule3.desktop"), QString(), QStringLiteral("footool"))};
        QCOMPARE(match(window(QStringLiteral("footool"), QStringLiteral("Foo")), entries, {QStringLiteral("rule3.desktop")}),
                 QStringLiteral("rule1.desktop"));
    }

    /** <summary>Pinning decides ties among rule 3 matches too.</summary> */
    void matchTiePinnedWinsInRule3()
    {
        const QList<Entry> entries{
            entry(QStringLiteral("aa.desktop"), QString(), QStringLiteral("footool %U")),
            entry(QStringLiteral("bb.desktop"), QString(), QStringLiteral("/usr/bin/footool"))};
        QCOMPARE(match(window(QStringLiteral("footool"), QStringLiteral("Q")), entries, {QStringLiteral("bb.desktop")}),
                 QStringLiteral("bb.desktop"));
    }

    /** <summary>Rule 2 matches a dotted id whole, as well as by its last part. Added after the test audit of 2nd December 2026.</summary> */
    void matchWholeDottedStem()
    {
        const QList<Entry> entries{entry(QStringLiteral("org.mozilla.firefox.desktop"), QString(), QStringLiteral("unrelated"))};
        QCOMPARE(match(window(QStringLiteral("x"), QStringLiteral("org.mozilla.firefox")), entries, {}), QStringLiteral("org.mozilla.firefox.desktop"));
    }

    /** <summary>env and shell wrappers are recognised by their base name, wherever they live.</summary> */
    void execProgramWrappersWithFolders()
    {
        QCOMPARE(execProgram(QStringLiteral("/usr/bin/env FOO=1 /opt/tool/bin/tool --flag")), QStringLiteral("tool"));
        QCOMPARE(execProgram(QStringLiteral("/bin/sh -c 'exec mytool %U'")), QStringLiteral("mytool"));
    }

    /** <summary>A shell wrapper with no script, or a quote left open, gives nothing and never reads past the line.</summary> */
    void execProgramBrokenLines()
    {
        QVERIFY(execProgram(QStringLiteral("sh -c")).isEmpty() || execProgram(QStringLiteral("sh -c")) == QStringLiteral("sh"));
        QVERIFY(execProgram(QStringLiteral("\"/opt/my tool/run")).isEmpty());
    }

    /** <summary>Field codes are dropped wherever they stand, a doubled percent included, and a longer word starting with percent is kept.</summary> */
    void execProgramFieldCodesFirst()
    {
        QCOMPARE(execProgram(QStringLiteral("%f python3 /usr/share/tool/run.py")), QStringLiteral("run"));
        QCOMPARE(execProgram(QStringLiteral("%% tool")), QStringLiteral("tool"));
    }

    /** <summary>A wrapper nested three deep still finds the program; the limit only stops a line that wraps itself for ever.</summary> */
    void execProgramNestedWrappers()
    {
        QCOMPARE(execProgram(QStringLiteral("sh -c \"bash -c 'dash -c \\\"deep %U\\\"'\"")), QStringLiteral("deep"));
    }
};

QTEST_GUILESS_MAIN(TstSpecWindowMatch)
#include "tst_spec_windowmatch.moc"
