/**
 * <summary>Spec only tests for UpdateRules::BuildKind and the three kind aware name functions.</summary>
 * <remarks>
 * Written from the comments in UpdateRules.h and PLAN.md section 25.11 item 3
 * alone, without reading any implementation. Where the wording leaves a case
 * open, the test leaves it out rather than guess.
 * </remarks>
 */
#include <QtTest>

#include "UpdateRules.h"

using namespace Wobbledock::UpdateRules;

/** <summary>Spec tests for zipName, debName and sumsName with a BuildKind.</summary> */
class TstSpecBuildKind : public QObject
{
    Q_OBJECT

private:
    /**
     * <summary>Makes a Version from three numbers.</summary>
     * <param name="a">Major.</param>
     * <param name="b">Minor.</param>
     * <param name="c">Build.</param>
     * <returns>The version.</returns>
     */
    static Version ver(int a, int b, int c)
    {
        Version v;
        v.major = a;
        v.minor = b;
        v.build = c;
        return v;
    }

private slots:
    /** <summary>The plasma zip keeps the name every release before 3.5.0 used.</summary> */
    void zipNamePlasma()
    {
        QCOMPARE(zipName(ver(3, 5, 0), BuildKind::Plasma), QStringLiteral("wobbledock-v3.5.0.zip"));
    }

    /** <summary>The plasma zip name is the same as the kindless zipName.</summary> */
    void zipNamePlasmaEqualsKindless()
    {
        QCOMPARE(zipName(ver(3, 5, 0), BuildKind::Plasma), zipName(ver(3, 5, 0)));
        QCOMPARE(zipName(ver(10, 0, 21), BuildKind::Plasma), zipName(ver(10, 0, 21)));
    }

    /** <summary>The x11 zip carries "x11" before the version.</summary> */
    void zipNameX11()
    {
        QCOMPARE(zipName(ver(3, 5, 0), BuildKind::X11), QStringLiteral("wobbledock-x11-v3.5.0.zip"));
        QCOMPARE(zipName(ver(3, 12, 7), BuildKind::X11), QStringLiteral("wobbledock-x11-v3.12.7.zip"));
    }

    /** <summary>An invalid version gives an empty zip name for either kind.</summary> */
    void zipNameInvalidVersionIsEmpty()
    {
        QVERIFY(zipName(Version(), BuildKind::Plasma).isEmpty());
        QVERIFY(zipName(Version(), BuildKind::X11).isEmpty());
    }

    /** <summary>The plasma .deb keeps the name every release before 3.5.0 used.</summary> */
    void debNamePlasma()
    {
        QCOMPARE(debName(ver(3, 5, 0), QStringLiteral("amd64"), BuildKind::Plasma),
                 QStringLiteral("wobbledock_3.5.0_amd64.deb"));
    }

    /** <summary>The plasma .deb name is the same as the kindless debName.</summary> */
    void debNamePlasmaEqualsKindless()
    {
        QCOMPARE(debName(ver(3, 5, 0), QStringLiteral("arm64"), BuildKind::Plasma),
                 debName(ver(3, 5, 0), QStringLiteral("arm64")));
    }

    /** <summary>The x11 .deb package name is "wobbledock-x11".</summary> */
    void debNameX11()
    {
        QCOMPARE(debName(ver(3, 5, 0), QStringLiteral("amd64"), BuildKind::X11),
                 QStringLiteral("wobbledock-x11_3.5.0_amd64.deb"));
        QCOMPARE(debName(ver(3, 5, 0), QStringLiteral("arm64"), BuildKind::X11),
                 QStringLiteral("wobbledock-x11_3.5.0_arm64.deb"));
    }

    /** <summary>An empty architecture gives an empty .deb name for either kind.</summary> */
    void debNameEmptyArchIsEmpty()
    {
        QVERIFY(debName(ver(3, 5, 0), QString(), BuildKind::Plasma).isEmpty());
        QVERIFY(debName(ver(3, 5, 0), QString(), BuildKind::X11).isEmpty());
    }

    /** <summary>An invalid version gives an empty .deb name for either kind.</summary> */
    void debNameInvalidVersionIsEmpty()
    {
        QVERIFY(debName(Version(), QStringLiteral("amd64"), BuildKind::Plasma).isEmpty());
        QVERIFY(debName(Version(), QStringLiteral("amd64"), BuildKind::X11).isEmpty());
    }

    /** <summary>The plasma checksum file is SHA256SUMS, which is kSumsName.</summary> */
    void sumsNamePlasma()
    {
        QCOMPARE(sumsName(BuildKind::Plasma), QStringLiteral("SHA256SUMS"));
        QCOMPARE(sumsName(BuildKind::Plasma), QString::fromLatin1(kSumsName));
    }

    /** <summary>The x11 checksum file is SHA256SUMS-x11.</summary> */
    void sumsNameX11()
    {
        QCOMPARE(sumsName(BuildKind::X11), QStringLiteral("SHA256SUMS-x11"));
    }

    /**
     * <summary>Each install downloads its own kind's file, and only that (PLAN.md section 25.11 item 3).</summary>
     * <remarks>Added after the test audit of 2nd December 2026, which found the updater's choice untested.</remarks>
     */
    void installFileFollowsTheKind()
    {
        const Version v = ver(3, 5, 0);
        const QString x86 = QStringLiteral("x86_64");
        QCOMPARE(installFile(InstallKind::UserZip, v, x86, BuildKind::Plasma), QStringLiteral("wobbledock-v3.5.0.zip"));
        QCOMPARE(installFile(InstallKind::UserZip, v, x86, BuildKind::X11), QStringLiteral("wobbledock-x11-v3.5.0.zip"));
        QCOMPARE(installFile(InstallKind::Package, v, x86, BuildKind::Plasma), QStringLiteral("wobbledock_3.5.0_amd64.deb"));
        QCOMPARE(installFile(InstallKind::Package, v, x86, BuildKind::X11), QStringLiteral("wobbledock-x11_3.5.0_amd64.deb"));
        QVERIFY(installFile(InstallKind::Other, v, x86, BuildKind::X11).isEmpty());
        QVERIFY(installFile(InstallKind::Package, v, QStringLiteral("riscv64"), BuildKind::X11).isEmpty());
    }

    /** <summary>The two kinds never share a file name, since they are built on different machines.</summary> */
    void kindsNeverShareNames()
    {
        const Version v = ver(3, 5, 0);
        QVERIFY(zipName(v, BuildKind::Plasma) != zipName(v, BuildKind::X11));
        QVERIFY(debName(v, QStringLiteral("amd64"), BuildKind::Plasma)
                != debName(v, QStringLiteral("amd64"), BuildKind::X11));
        QVERIFY(sumsName(BuildKind::Plasma) != sumsName(BuildKind::X11));
    }
};

QTEST_GUILESS_MAIN(TstSpecBuildKind)
#include "tst_spec_buildkind.moc"
