/**
 * <summary>Unit tests for reading the desktop's "animations off" setting, src/DesktopMotion.h.</summary>
 * <remarks>
 * Each test writes its own small kdeglobals file in a temporary folder; the
 * user's real one is never read. The rule under test is deliberately one
 * sided: only a key that is present and equal to zero means off, and
 * everything doubtful means on. Written by the author of the code under test, so a weaker
 * check than the tests written from the plan.
 * </remarks>
 */
#include <QtTest>

#include "DesktopMotion.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>

/** <summary>Tests for DesktopMotion.</summary> */
class TstDesktopMotion : public QObject
{
    Q_OBJECT

    /**
     * <summary>Writes a file's whole contents.</summary>
     * <param name="path">File to write.</param>
     * <param name="body">Its contents.</param>
     */
    static void write(const QString &path, const QByteArray &body)
    {
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
        f.write(body);
    }

private Q_SLOTS:
    /** <summary>No file at all means animations are on.</summary> */
    void missingFile_isOn()
    {
        QTemporaryDir dir;
        QCOMPARE(DesktopMotion::animationsOffIn(dir.filePath(QStringLiteral("kdeglobals"))), false);
    }

    void contents_data()
    {
        QTest::addColumn<QByteArray>("body");
        QTest::addColumn<bool>("off");
        QTest::newRow("empty file") << QByteArray() << false;
        QTest::newRow("group without the key") << QByteArray("[KDE]\nSingleClick=false\n") << false;
        QTest::newRow("key in another group") << QByteArray("[General]\nAnimationDurationFactor=0\n") << false;
        QTest::newRow("zero") << QByteArray("[KDE]\nAnimationDurationFactor=0\n") << true;
        QTest::newRow("zero point zero") << QByteArray("[KDE]\nAnimationDurationFactor=0.0\n") << true;
        QTest::newRow("zero with spaces") << QByteArray("[KDE]\nAnimationDurationFactor = 0 \n") << true;
        QTest::newRow("one") << QByteArray("[KDE]\nAnimationDurationFactor=1\n") << false;
        QTest::newRow("half") << QByteArray("[KDE]\nAnimationDurationFactor=0.5\n") << false;
        QTest::newRow("very small but not zero") << QByteArray("[KDE]\nAnimationDurationFactor=0.001\n") << false;
        QTest::newRow("empty value") << QByteArray("[KDE]\nAnimationDurationFactor=\n") << false;
        QTest::newRow("not a number") << QByteArray("[KDE]\nAnimationDurationFactor=off\n") << false;
        QTest::newRow("among other groups") << QByteArray("[General]\nx=1\n\n[KDE]\nLookAndFeelPackage=a\nAnimationDurationFactor=0\n\n[WM]\ny=2\n") << true;
    }

    /** <summary>Only a present key equal to zero means off; everything doubtful means on.</summary> */
    void contents()
    {
        QFETCH(QByteArray, body);
        QFETCH(bool, off);
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("kdeglobals"));
        write(path, body);
        QCOMPARE(DesktopMotion::animationsOffIn(path), off);
    }

    /** <summary>Cinnamon's switch reads as off only for gsettings' plain "false"; anything doubtful leaves the swing on (PLAN.md section 25.3).</summary> */
    void gsettingsAnswer()
    {
        QVERIFY(DesktopMotion::animationsOffInGsettings(QStringLiteral("false\n")));
        QVERIFY(DesktopMotion::animationsOffInGsettings(QStringLiteral("  false ")));
        QVERIFY(!DesktopMotion::animationsOffInGsettings(QStringLiteral("true\n")));
        QVERIFY(!DesktopMotion::animationsOffInGsettings(QString()));
        QVERIFY(!DesktopMotion::animationsOffInGsettings(QStringLiteral("No such schema \"org.cinnamon.desktop.interface\"\n")));
        QVERIFY(!DesktopMotion::animationsOffInGsettings(QStringLiteral("False")));
    }

    /** <summary>Text that only holds the word, such as an error naming it, is not an answer of false.</summary> */
    void gsettingsAnswerMustBeExact()
    {
        QVERIFY(!DesktopMotion::animationsOffInGsettings(QStringLiteral("No such key \"false\"\n")));
        QVERIFY(!DesktopMotion::animationsOffInGsettings(QStringLiteral("falsehood")));
    }

    /** <summary>Reading never changes the file.</summary> */
    void reading_doesNotWrite()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("kdeglobals"));
        const QByteArray body("[KDE]\nAnimationDurationFactor = 0\n# a comment a rewrite would lose\n");
        write(path, body);
        {
            DesktopMotion motion(path);
            QVERIFY(motion.animationsOff());
            motion.refresh();
        }
        QFile f(path);
        QVERIFY(f.open(QIODevice::ReadOnly));
        QCOMPARE(f.readAll(), body);
    }

    /** <summary>Refresh picks up a change made since the last read and announces it exactly once; no change announces nothing.</summary> */
    void refresh_announcesOnlyAChange()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("kdeglobals"));
        write(path, "[KDE]\nAnimationDurationFactor=1\n");
        DesktopMotion motion(path);
        QCOMPARE(motion.animationsOff(), false);
        QSignalSpy spy(&motion, &DesktopMotion::animationsOffChanged);
        motion.refresh();
        QCOMPARE(spy.count(), 0);
        // A different length, so the changed file cannot be mistaken for the old one.
        write(path, "[KDE]\nAnimationDurationFactor=0.0\n");
        motion.refresh();
        QCOMPARE(motion.animationsOff(), true);
        QCOMPARE(spy.count(), 1);
        motion.refresh();
        QCOMPARE(spy.count(), 1);
        QFile::remove(path);
        motion.refresh();
        QCOMPARE(motion.animationsOff(), false);
        QCOMPARE(spy.count(), 2);
    }

    /** <summary>The usual place is the kdeglobals file in the configuration folder.</summary> */
    void defaultPath_isKdeglobals()
    {
        QVERIFY(DesktopMotion::defaultFilePath().endsWith(QStringLiteral("/kdeglobals")));
    }
};

QTEST_APPLESS_MAIN(TstDesktopMotion)
#include "tst_desktopmotion.moc"
