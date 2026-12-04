/**
 * <summary>Specification tests for the start menu and item picture settings, written from the specification alone.</summary>
 * <remarks>
 * Covers the width and height of the menu of applications, its background
 * picture, the per item icon and background lists, the start button key,
 * Defaults, reload, and a second dock's own part of the file. Every test works
 * in its own temporary folder and reads the INI file back with a plain
 * settings object, so what is written is checked as well as what is held.
 * </remarks>
 */
#include <QtTest>

#include "DockSettings.h"
#include "ItemImages.h"

#include <QFile>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QUrl>
#include <cmath>
#include <limits>

/** <summary>Specification tests for the start menu and item picture settings.</summary> */
class TstSpecStartMenuSettings : public QObject
{
    Q_OBJECT

    /**
     * <summary>Writes a settings file, replacing any there.</summary>
     * <param name="path">The settings file.</param>
     * <param name="text">The whole text, group headings included.</param>
     */
    static void writeText(const QString &path, const QByteArray &text)
    {
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
        f.write(text);
    }

    /**
     * <summary>The text of a file.</summary>
     * <param name="path">The settings file.</param>
     * <returns>All of it, or nothing when it cannot be read.</returns>
     */
    static QByteArray readText(const QString &path)
    {
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly))
            return QByteArray();
        return f.readAll();
    }

    /**
     * <summary>Reads one value from a group of the file with a plain settings object.</summary>
     * <param name="path">The settings file.</param>
     * <param name="group">The group, such as "Dock".</param>
     * <param name="key">The key inside it.</param>
     * <returns>The stored value, invalid when absent.</returns>
     */
    static QVariant raw(const QString &path, const QString &group, const QString &key)
    {
        QSettings s(path, QSettings::IniFormat);
        return s.value(group + QLatin1Char('/') + key);
    }

    /**
     * <summary>Starts the table that the width and the height share.</summary>
     * <remarks>Columns: the property name, its default, its minimum and its maximum.</remarks>
     */
    static void sizeKeys()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<double>("fallback");
        QTest::addColumn<double>("minimum");
        QTest::addColumn<double>("maximum");
        QTest::newRow("width") << "startMenuWidth" << 640.0 << 440.0 << 2000.0;
        QTest::newRow("height") << "startMenuHeight" << 480.0 << 300.0 << 1400.0;
    }

    /**
     * <summary>Reads a size property as a number.</summary>
     * <param name="s">The settings.</param>
     * <param name="name">The property name.</param>
     * <returns>Its value.</returns>
     */
    static double sizeOf(const DockSettings &s, const QString &name)
    {
        return s.property(name.toLatin1().constData()).toDouble();
    }

private Q_SLOTS:
    /** <summary>The static constants and the offered limits match the stated numbers.</summary> */
    void constantsAndOfferedLimits()
    {
        QCOMPARE(DockSettings::defaultStartMenuWidth, 640.0);
        QCOMPARE(DockSettings::minimumStartMenuWidth, 440.0);
        QCOMPARE(DockSettings::maximumStartMenuWidth, 2000.0);
        QCOMPARE(DockSettings::defaultStartMenuHeight, 480.0);
        QCOMPARE(DockSettings::minimumStartMenuHeight, 300.0);
        QCOMPARE(DockSettings::maximumStartMenuHeight, 1400.0);
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        QCOMPARE(s.startMenuWidthMinimum(), qreal(440));
        QCOMPARE(s.startMenuWidthMaximum(), qreal(2000));
        QCOMPARE(s.startMenuHeightMinimum(), qreal(300));
        QCOMPARE(s.startMenuHeightMaximum(), qreal(1400));
        QCOMPARE(s.property("startMenuWidthMinimum").toDouble(), 440.0);
        QCOMPARE(s.property("startMenuWidthMaximum").toDouble(), 2000.0);
        QCOMPARE(s.property("startMenuHeightMinimum").toDouble(), 300.0);
        QCOMPARE(s.property("startMenuHeightMaximum").toDouble(), 1400.0);
    }

    /** <summary>On a fresh file the menu is 640 by 480, with no background and no pictures.</summary> */
    void defaultsOnAFreshFile()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        QCOMPARE(s.startMenuWidth(), qreal(640));
        QCOMPARE(s.startMenuHeight(), qreal(480));
        QCOMPARE(s.startMenuBackground(), QString());
        QVERIFY(s.startMenuBackgroundUrl().isEmpty());
        QVERIFY(s.itemIcons().isEmpty());
        QVERIFY(s.itemBackgrounds().isEmpty());
    }

    /** <summary>The data for sizeSetterPullsIntoRange.</summary> */
    void sizeSetterPullsIntoRange_data() { sizeKeys(); }
    /** <summary>The setter keeps a value at a limit, pulls one beyond it to the limit and keeps one just inside.</summary> */
    void sizeSetterPullsIntoRange()
    {
        QFETCH(QString, name);
        QFETCH(double, fallback);
        QFETCH(double, minimum);
        QFETCH(double, maximum);
        Q_UNUSED(fallback);
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        const QByteArray prop = name.toLatin1();
        struct Step
        {
            double given;
            double expected;
        };
        for (const Step step : {Step{minimum, minimum}, Step{minimum - 1, minimum}, Step{minimum + 1, minimum + 1},
                                Step{maximum, maximum}, Step{maximum + 1, maximum}, Step{maximum - 1, maximum - 1},
                                Step{0, minimum}, Step{-50, minimum}, Step{100000, maximum}}) {
            QVERIFY(s.setProperty(prop.constData(), step.given));
            QVERIFY2(qFuzzyCompare(sizeOf(s, name), step.expected), qPrintable(QString::number(step.given)));
        }
    }

    /** <summary>The data for sizeSetterRoundsToAWholeNumber.</summary> */
    void sizeSetterRoundsToAWholeNumber_data() { sizeKeys(); }
    /** <summary>The setter rounds to a whole number, with a half going up.</summary> */
    void sizeSetterRoundsToAWholeNumber()
    {
        QFETCH(QString, name);
        QFETCH(double, minimum);
        QFETCH(double, maximum);
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        const QByteArray prop = name.toLatin1();
        struct Step
        {
            double given;
            double expected;
        };
        for (const Step step : {Step{minimum + 100.5, minimum + 101}, Step{minimum + 100.4, minimum + 100},
                                Step{minimum + 100.6, minimum + 101}, Step{minimum + 200.49, minimum + 200},
                                Step{minimum + 0.5, minimum + 1}, Step{minimum + 0.4, minimum},
                                Step{maximum - 0.4, maximum}, Step{maximum + 0.5, maximum},
                                Step{minimum - 0.5, minimum}}) {
            QVERIFY(s.setProperty(prop.constData(), step.given));
            QVERIFY2(qFuzzyCompare(sizeOf(s, name), step.expected), qPrintable(QString::number(step.given)));
        }
    }

    /** <summary>The data for sizeSetterTakesTheDefaultForNonFinite.</summary> */
    void sizeSetterTakesTheDefaultForNonFinite_data() { sizeKeys(); }
    /** <summary>A value that is not finite means the default.</summary> */
    void sizeSetterTakesTheDefaultForNonFinite()
    {
        QFETCH(QString, name);
        QFETCH(double, fallback);
        QFETCH(double, minimum);
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        const QByteArray prop = name.toLatin1();
        for (const double bad : {std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity(),
                                 -std::numeric_limits<double>::infinity()}) {
            QVERIFY(s.setProperty(prop.constData(), minimum + 10));
            QVERIFY(s.setProperty(prop.constData(), bad));
            QCOMPARE(sizeOf(s, name), fallback);
        }
    }

    /** <summary>The data for sizeSignalRules.</summary> */
    void sizeSignalRules_data() { sizeKeys(); }
    /** <summary>A setter emits exactly once for a real change and not at all when the stored value stays the same, rounding included.</summary> */
    void sizeSignalRules()
    {
        QFETCH(QString, name);
        QFETCH(double, fallback);
        QFETCH(double, minimum);
        QFETCH(double, maximum);
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        const QByteArray prop = name.toLatin1();
        QSignalSpy spy(&s, QByteArray("2") + prop + "Changed()");
        QVERIFY(spy.isValid());

        s.setProperty(prop.constData(), fallback);
        QCOMPARE(spy.count(), 0);
        s.setProperty(prop.constData(), fallback + 0.3);
        QCOMPARE(spy.count(), 0);
        s.setProperty(prop.constData(), fallback + 50);
        QCOMPARE(spy.count(), 1);
        s.setProperty(prop.constData(), fallback + 50);
        QCOMPARE(spy.count(), 1);
        s.setProperty(prop.constData(), fallback + 50.4);
        QCOMPARE(spy.count(), 1);
        s.setProperty(prop.constData(), fallback + 51);
        QCOMPARE(spy.count(), 2);

        s.setProperty(prop.constData(), maximum);
        QCOMPARE(spy.count(), 3);
        s.setProperty(prop.constData(), maximum + 500);
        QCOMPARE(spy.count(), 3);
        s.setProperty(prop.constData(), minimum - 500);
        QCOMPARE(spy.count(), 4);
        s.setProperty(prop.constData(), minimum - 1);
        QCOMPARE(spy.count(), 4);

        s.setProperty(prop.constData(), std::numeric_limits<double>::quiet_NaN());
        QCOMPARE(spy.count(), 5);
        s.setProperty(prop.constData(), std::numeric_limits<double>::infinity());
        QCOMPARE(spy.count(), 5);
    }

    /** <summary>The data for sizeIsSavedAtOnce.</summary> */
    void sizeIsSavedAtOnce_data() { sizeKeys(); }
    /** <summary>A setter saves at once to the INI key of the same name, and a fresh object reads it back.</summary> */
    void sizeIsSavedAtOnce()
    {
        QFETCH(QString, name);
        QFETCH(double, minimum);
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        DockSettings s(path);
        s.setProperty(name.toLatin1().constData(), minimum + 123);
        QCOMPARE(raw(path, QStringLiteral("Dock"), name).toDouble(), minimum + 123);
        DockSettings again(path);
        QCOMPARE(sizeOf(again, name), minimum + 123);
    }

    /** <summary>The data for sizeFromTheFile.</summary> */
    void sizeFromTheFile_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<QString>("text");
        QTest::addColumn<double>("expected");
        QTest::newRow("width at the minimum") << "startMenuWidth" << "440" << 440.0;
        QTest::newRow("width one below the minimum") << "startMenuWidth" << "439" << 440.0;
        QTest::newRow("width far below") << "startMenuWidth" << "0" << 440.0;
        QTest::newRow("width negative") << "startMenuWidth" << "-5" << 440.0;
        QTest::newRow("width one above the minimum") << "startMenuWidth" << "441" << 441.0;
        QTest::newRow("width at the maximum") << "startMenuWidth" << "2000" << 2000.0;
        QTest::newRow("width one above the maximum") << "startMenuWidth" << "2001" << 2000.0;
        QTest::newRow("width far above") << "startMenuWidth" << "99999" << 2000.0;
        QTest::newRow("width one below the maximum") << "startMenuWidth" << "1999" << 1999.0;
        QTest::newRow("width in range") << "startMenuWidth" << "900" << 900.0;
        QTest::newRow("width not a number") << "startMenuWidth" << "wide" << 640.0;
        QTest::newRow("width empty") << "startMenuWidth" << "" << 640.0;
        QTest::newRow("width number then letters") << "startMenuWidth" << "700px" << 640.0;
        QTest::newRow("height at the minimum") << "startMenuHeight" << "300" << 300.0;
        QTest::newRow("height one below the minimum") << "startMenuHeight" << "299" << 300.0;
        QTest::newRow("height far below") << "startMenuHeight" << "0" << 300.0;
        QTest::newRow("height negative") << "startMenuHeight" << "-5" << 300.0;
        QTest::newRow("height one above the minimum") << "startMenuHeight" << "301" << 301.0;
        QTest::newRow("height at the maximum") << "startMenuHeight" << "1400" << 1400.0;
        QTest::newRow("height one above the maximum") << "startMenuHeight" << "1401" << 1400.0;
        QTest::newRow("height far above") << "startMenuHeight" << "99999" << 1400.0;
        QTest::newRow("height one below the maximum") << "startMenuHeight" << "1399" << 1399.0;
        QTest::newRow("height in range") << "startMenuHeight" << "700" << 700.0;
        QTest::newRow("height not a number") << "startMenuHeight" << "tall" << 480.0;
        QTest::newRow("height empty") << "startMenuHeight" << "" << 480.0;
    }
    /** <summary>A value read from the file is the default when not a number, is pulled into range when outside it, and the corrected value is written back at construction.</summary> */
    void sizeFromTheFile()
    {
        QFETCH(QString, name);
        QFETCH(QString, text);
        QFETCH(double, expected);
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        writeText(path, "[Dock]\n" + name.toUtf8() + "=" + text.toUtf8() + "\n");
        {
            DockSettings s(path);
            QCOMPARE(sizeOf(s, name), expected);
        }
        QCOMPARE(raw(path, QStringLiteral("Dock"), name).toDouble(), expected);
        DockSettings again(path);
        QCOMPARE(sizeOf(again, name), expected);
    }

    /** <summary>The data for sizeMissingFromTheFileIsTheDefault.</summary> */
    void sizeMissingFromTheFileIsTheDefault_data() { sizeKeys(); }
    /** <summary>A missing key gives the default even when the file has other keys.</summary> */
    void sizeMissingFromTheFileIsTheDefault()
    {
        QFETCH(QString, name);
        QFETCH(double, fallback);
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        writeText(path, "[Dock]\nbaseSize=48\n");
        DockSettings s(path);
        QCOMPARE(sizeOf(s, name), fallback);
    }

    /** <summary>Width and height are independent: changing one leaves the other as it was.</summary> */
    void widthAndHeightAreIndependent()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        QSignalSpy heightSpy(&s, &DockSettings::startMenuHeightChanged);
        s.setStartMenuWidth(900);
        QCOMPARE(s.startMenuHeight(), qreal(480));
        QCOMPARE(heightSpy.count(), 0);
        s.setStartMenuHeight(700);
        QCOMPARE(s.startMenuWidth(), qreal(900));
    }

    /** <summary>The background setter stores the cleaned path, turning a file address into a plain path.</summary> */
    void backgroundStoresTheCleanedPath()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        s.setStartMenuBackground(QStringLiteral("file:///pics//a/../b.png"));
        QCOMPARE(s.startMenuBackground(), QStringLiteral("/pics/b.png"));
        s.setStartMenuBackground(QStringLiteral("  /pics/c d.png  "));
        QCOMPARE(s.startMenuBackground(), QStringLiteral("/pics/c d.png"));
    }

    /** <summary>The data for backgroundRefusedBecomesEmpty.</summary> */
    void backgroundRefusedBecomesEmpty_data()
    {
        QTest::addColumn<QString>("given");
        QTest::newRow("relative") << "pics/a.png";
        QTest::newRow("http") << "http://example.invalid/a.png";
        QTest::newRow("another machine") << "file://otherhost/a.png";
        QTest::newRow("control character") << "/pics/a\nb.png";
        QTest::newRow("empty") << "";
        QTest::newRow("white space") << "   ";
    }
    /** <summary>Anything cleanPath refuses becomes an empty background, with the URL empty too.</summary> */
    void backgroundRefusedBecomesEmpty()
    {
        QFETCH(QString, given);
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        s.setStartMenuBackground(QStringLiteral("/pics/before.png"));
        s.setStartMenuBackground(given);
        QCOMPARE(s.startMenuBackground(), QString());
        QVERIFY(s.startMenuBackgroundUrl().isEmpty());
    }

    /** <summary>The background URL is the local file address of the path, and empty when there is none.</summary> */
    void backgroundUrlIsTheLocalFileAddress()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        s.setStartMenuBackground(QStringLiteral("/pics/my picture.png"));
        QCOMPARE(s.startMenuBackgroundUrl(), QUrl::fromLocalFile(QStringLiteral("/pics/my picture.png")));
        QCOMPARE(s.property("startMenuBackgroundUrl").toUrl(), QUrl::fromLocalFile(QStringLiteral("/pics/my picture.png")));
        s.setStartMenuBackground(QString());
        QVERIFY(s.startMenuBackgroundUrl().isEmpty());
    }

    /** <summary>The background signal fires once per real change, and the URL shares it.</summary> */
    void backgroundSignalRules()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        QSignalSpy spy(&s, &DockSettings::startMenuBackgroundChanged);
        s.setStartMenuBackground(QString());
        s.setStartMenuBackground(QStringLiteral("relative.png"));
        QCOMPARE(spy.count(), 0);
        s.setStartMenuBackground(QStringLiteral("/p/a.png"));
        QCOMPARE(spy.count(), 1);
        s.setStartMenuBackground(QStringLiteral("/p/a.png"));
        s.setStartMenuBackground(QStringLiteral("file:///p/a.png"));
        s.setStartMenuBackground(QStringLiteral("/p//a.png"));
        QCOMPARE(spy.count(), 1);
        s.setStartMenuBackground(QStringLiteral("/p/b.png"));
        QCOMPARE(spy.count(), 2);
        s.setStartMenuBackground(QString());
        QCOMPARE(spy.count(), 3);
    }

    /** <summary>The background is saved under the INI key startMenuBackground and survives a fresh object.</summary> */
    void backgroundPersists()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        {
            DockSettings s(path);
            s.setStartMenuBackground(QStringLiteral("file:///pics/a b,c.png"));
            QCOMPARE(raw(path, QStringLiteral("Dock"), QStringLiteral("startMenuBackground")).toString(), QStringLiteral("/pics/a b,c.png"));
        }
        DockSettings again(path);
        QCOMPARE(again.startMenuBackground(), QStringLiteral("/pics/a b,c.png"));
        QCOMPARE(again.startMenuBackgroundUrl(), QUrl::fromLocalFile(QStringLiteral("/pics/a b,c.png")));
    }

    /** <summary>The setters for the two lists store the sanitised list, and their signals fire once each.</summary> */
    void listSettersSanitise()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        QSignalSpy icons(&s, &DockSettings::itemIconsChanged);
        QSignalSpy backs(&s, &DockSettings::itemBackgroundsChanged);
        s.setItemIcons(QStringList{QStringLiteral("  a=/x//y  "), QStringLiteral("junk"), QStringLiteral("a=/dup"), QStringLiteral("b=/z")});
        QCOMPARE(s.itemIcons(), (QStringList{QStringLiteral("a=/x/y"), QStringLiteral("b=/z")}));
        QCOMPARE(icons.count(), 1);
        QCOMPARE(backs.count(), 0);
        s.setItemBackgrounds(QStringList{QStringLiteral("c=/q//r")});
        QCOMPARE(s.itemBackgrounds(), QStringList{QStringLiteral("c=/q/r")});
        QCOMPARE(backs.count(), 1);
        QCOMPARE(icons.count(), 1);
    }

    /** <summary>A list setter is quiet when the sanitised list equals the stored one, even if the text given differs.</summary> */
    void listSettersAreQuietWhenNothingChanged()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        QSignalSpy icons(&s, &DockSettings::itemIconsChanged);
        QSignalSpy backs(&s, &DockSettings::itemBackgroundsChanged);
        s.setItemIcons(QStringList());
        s.setItemBackgrounds(QStringList{QStringLiteral("junk")});
        QCOMPARE(icons.count(), 0);
        QCOMPARE(backs.count(), 0);
        s.setItemIcons(QStringList{QStringLiteral("a=/x")});
        s.setItemIcons(QStringList{QStringLiteral("a=/x")});
        s.setItemIcons(QStringList{QStringLiteral(" a=/x//"), QStringLiteral("junk")});
        QCOMPARE(icons.count(), 1);
    }

    /** <summary>The icon list and the background list are independent of each other.</summary> */
    void iconsAndBackgroundsAreIndependent()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        s.setItemIcons(QStringList{QStringLiteral("a=/icon")});
        QVERIFY(s.itemBackgrounds().isEmpty());
        s.setItemBackgrounds(QStringList{QStringLiteral("a=/back"), QStringLiteral("b=/other")});
        QCOMPARE(s.itemIcons(), QStringList{QStringLiteral("a=/icon")});
        s.setItemIcons(QStringList());
        QCOMPARE(s.itemBackgrounds(), (QStringList{QStringLiteral("a=/back"), QStringLiteral("b=/other")}));
        QCOMPARE(s.itemIcon(QStringLiteral("a")), QUrl());
        QCOMPARE(s.itemBackground(QStringLiteral("a")), QUrl::fromLocalFile(QStringLiteral("/back")));
    }

    /** <summary>Paths holding a comma and spaces survive a save and a fresh load from the same file, in both lists.</summary> */
    void listsSurviveCommasAndSpaces()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        const QStringList icons{QStringLiteral("a=/with,comma/x.png"), QStringLiteral("b=/with spaces/y z.png"),
                                QStringLiteral("c=/both, of them/p q,r.png"), QStringLiteral("d=/equals=sign/e.png")};
        const QStringList backs{QStringLiteral("a=/back,ground/x.png"), QStringLiteral("b=/back ground/y.png")};
        {
            DockSettings s(path);
            s.setItemIcons(icons);
            s.setItemBackgrounds(backs);
            QCOMPARE(s.itemIcons(), icons);
            QCOMPARE(s.itemBackgrounds(), backs);
        }
        DockSettings again(path);
        QCOMPARE(again.itemIcons(), icons);
        QCOMPARE(again.itemBackgrounds(), backs);
        QCOMPARE(again.itemIcon(QStringLiteral("a")), QUrl::fromLocalFile(QStringLiteral("/with,comma/x.png")));
        QCOMPARE(again.itemBackground(QStringLiteral("b")), QUrl::fromLocalFile(QStringLiteral("/back ground/y.png")));
    }

    /** <summary>A single entry list also survives a fresh load, which a list writer can easily turn into a plain string.</summary> */
    void singleEntryListSurvives()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        {
            DockSettings s(path);
            s.setItemIcons(QStringList{QStringLiteral("only=/just one.png")});
        }
        DockSettings again(path);
        QCOMPARE(again.itemIcons(), QStringList{QStringLiteral("only=/just one.png")});
    }

    /** <summary>An empty list survives a save and a fresh load as empty, and the raw file does not hold "@Invalid".</summary> */
    void emptyListSurvivesAndWritesNoInvalid()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        {
            DockSettings s(path);
            s.setItemIcons(QStringList{QStringLiteral("a=/x")});
            s.setItemBackgrounds(QStringList{QStringLiteral("a=/y")});
            s.setItemIcons(QStringList());
            s.setItemBackgrounds(QStringList());
            QVERIFY(s.itemIcons().isEmpty());
            QVERIFY(s.itemBackgrounds().isEmpty());
        }
        QVERIFY2(!readText(path).contains("@Invalid"), readText(path).constData());
        DockSettings again(path);
        QVERIFY(again.itemIcons().isEmpty());
        QVERIFY(again.itemBackgrounds().isEmpty());
    }

    /** <summary>A file that never had a picture list reads back empty and a fresh object stays empty after the start write.</summary> */
    void neverSetListsStayEmpty()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        {
            DockSettings s(path);
            s.setStartMenuWidth(700);
        }
        QVERIFY(!readText(path).contains("@Invalid"));
        DockSettings again(path);
        QVERIFY(again.itemIcons().isEmpty());
        QVERIFY(again.itemBackgrounds().isEmpty());
    }

    /** <summary>The 500 entry cap holds for a list given to a setter and survives a reload from the file.</summary> */
    void listCapAtFiveHundred()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        QStringList many;
        for (int i = 0; i < 501; ++i)
            many << QStringLiteral("k%1=/p/%1").arg(i);
        {
            DockSettings s(path);
            s.setItemIcons(many);
            QCOMPARE(s.itemIcons().size(), 500);
            QCOMPARE(s.itemIcons().last(), QStringLiteral("k499=/p/499"));
            s.setItemIcon(QStringLiteral("extra"), QStringLiteral("/e"));
            QCOMPARE(s.itemIcons().size(), 500);
            QVERIFY(s.itemIcon(QStringLiteral("extra")).isEmpty());
        }
        DockSettings again(path);
        QCOMPARE(again.itemIcons().size(), 500);
    }

    /** <summary>itemIcon and itemBackground give the local file address of a key's path, or an empty address.</summary> */
    void itemLookupsGiveUrls()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        s.setItemIcons(QStringList{QStringLiteral("a=/icons/a b.png")});
        s.setItemBackgrounds(QStringList{QStringLiteral("a=/backs/a.png")});
        QCOMPARE(s.itemIcon(QStringLiteral("a")), QUrl::fromLocalFile(QStringLiteral("/icons/a b.png")));
        QCOMPARE(s.itemBackground(QStringLiteral("a")), QUrl::fromLocalFile(QStringLiteral("/backs/a.png")));
        QVERIFY(s.itemIcon(QStringLiteral("missing")).isEmpty());
        QVERIFY(s.itemBackground(QStringLiteral("missing")).isEmpty());
        QVERIFY(s.itemIcon(QString()).isEmpty());
        QVERIFY(s.itemIcon(QStringLiteral("a=/x")).isEmpty());
    }

    /** <summary>The prefix key trap holds through the settings: a key that starts another key does not find its picture.</summary> */
    void itemLookupPrefixKeyTrap()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        s.setItemIcon(QStringLiteral("app2"), QStringLiteral("/two"));
        QVERIFY(s.itemIcon(QStringLiteral("app")).isEmpty());
        s.setItemIcon(QStringLiteral("app"), QStringLiteral("/one"));
        QCOMPARE(s.itemIcon(QStringLiteral("app")), QUrl::fromLocalFile(QStringLiteral("/one")));
        QCOMPARE(s.itemIcon(QStringLiteral("app2")), QUrl::fromLocalFile(QStringLiteral("/two")));
    }

    /** <summary>The data for setItemSetsReplacesAndClears.</summary> */
    void setItemSetsReplacesAndClears_data()
    {
        QTest::addColumn<bool>("icons");
        QTest::newRow("icons") << true;
        QTest::newRow("backgrounds") << false;
    }
    /** <summary>setItemIcon and setItemBackground set a new key at the end, replace one in place and clear one with an empty path.</summary> */
    void setItemSetsReplacesAndClears()
    {
        QFETCH(bool, icons);
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        DockSettings s(path);
        auto set = [&](const QString &key, const QString &value) {
            if (icons)
                s.setItemIcon(key, value);
            else
                s.setItemBackground(key, value);
        };
        auto list = [&]() { return icons ? s.itemIcons() : s.itemBackgrounds(); };
        auto lookup = [&](const QString &key) { return icons ? s.itemIcon(key) : s.itemBackground(key); };
        const QStringList other = icons ? s.itemBackgrounds() : s.itemIcons();

        set(QStringLiteral("a"), QStringLiteral("/1"));
        set(QStringLiteral("b"), QStringLiteral("/2"));
        set(QStringLiteral("c"), QStringLiteral("/3"));
        QCOMPARE(list(), (QStringList{QStringLiteral("a=/1"), QStringLiteral("b=/2"), QStringLiteral("c=/3")}));

        set(QStringLiteral("b"), QStringLiteral("file:///new//two.png"));
        QCOMPARE(list(), (QStringList{QStringLiteral("a=/1"), QStringLiteral("b=/new/two.png"), QStringLiteral("c=/3")}));
        QCOMPARE(lookup(QStringLiteral("b")), QUrl::fromLocalFile(QStringLiteral("/new/two.png")));

        set(QStringLiteral("a"), QString());
        QCOMPARE(list(), (QStringList{QStringLiteral("b=/new/two.png"), QStringLiteral("c=/3")}));
        QVERIFY(lookup(QStringLiteral("a")).isEmpty());

        set(QStringLiteral("c"), QStringLiteral("not absolute"));
        QCOMPARE(list(), QStringList{QStringLiteral("b=/new/two.png")});

        QCOMPARE(icons ? s.itemBackgrounds() : s.itemIcons(), other);

        DockSettings again(path);
        QCOMPARE(icons ? again.itemIcons() : again.itemBackgrounds(), QStringList{QStringLiteral("b=/new/two.png")});
    }

    /** <summary>The data for setItemSignalRules.</summary> */
    void setItemSignalRules_data() { setItemSetsReplacesAndClears_data(); }
    /** <summary>A change announces the list once, and nothing is announced for a refused key, an unchanged path or clearing a key with no entry.</summary> */
    void setItemSignalRules()
    {
        QFETCH(bool, icons);
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        QSignalSpy own(&s, icons ? SIGNAL(itemIconsChanged()) : SIGNAL(itemBackgroundsChanged()));
        QSignalSpy foreign(&s, icons ? SIGNAL(itemBackgroundsChanged()) : SIGNAL(itemIconsChanged()));
        auto set = [&](const QString &key, const QString &value) {
            if (icons)
                s.setItemIcon(key, value);
            else
                s.setItemBackground(key, value);
        };
        auto list = [&]() { return icons ? s.itemIcons() : s.itemBackgrounds(); };

        set(QStringLiteral("a"), QStringLiteral("/1"));
        QCOMPARE(own.count(), 1);
        set(QStringLiteral("a"), QStringLiteral("/1"));
        set(QStringLiteral("a"), QStringLiteral("file:///1"));
        set(QStringLiteral("a"), QStringLiteral("//1"));
        QCOMPARE(own.count(), 1);
        const QStringList before = list();
        set(QStringLiteral("bad=/key"), QStringLiteral("/2"));
        set(QString(), QStringLiteral("/2"));
        QCOMPARE(own.count(), 1);
        QCOMPARE(list(), before);
        set(QStringLiteral("nothere"), QString());
        set(QStringLiteral("nothere"), QStringLiteral("relative"));
        QCOMPARE(own.count(), 1);
        set(QStringLiteral("a"), QStringLiteral("/other"));
        QCOMPARE(own.count(), 2);
        set(QStringLiteral("a"), QString());
        QCOMPARE(own.count(), 3);
        QCOMPARE(foreign.count(), 0);
    }

    /** <summary>The startButtonKey property equals the ItemImages key, and works as a key for a picture.</summary> */
    void startButtonKeyProperty()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        DockSettings s(tmp.filePath(QStringLiteral("rc")));
        QCOMPARE(s.property("startButtonKey").toString(), ItemImages::startButtonKey());
        QCOMPARE(s.startButtonKey(), ItemImages::startButtonKey());
        s.setItemIcon(s.startButtonKey(), QStringLiteral("/start/icon.png"));
        QCOMPARE(s.itemIcon(ItemImages::startButtonKey()), QUrl::fromLocalFile(QStringLiteral("/start/icon.png")));
    }

    /** <summary>Defaults puts the width and height back, announces each once, and leaves the background and both lists exactly as they were.</summary> */
    void resetSizesAndPlacementRules()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        const QStringList icons{QStringLiteral("a=/i,1 x.png"), QStringLiteral("b=/i2")};
        const QStringList backs{QStringLiteral("a=/b1"), QStringLiteral("c=/b 3,.png")};
        {
            DockSettings s(path);
            s.setStartMenuWidth(1000);
            s.setStartMenuHeight(900);
            s.setStartMenuBackground(QStringLiteral("/pics/menu.png"));
            s.setItemIcons(icons);
            s.setItemBackgrounds(backs);
            QSignalSpy w(&s, &DockSettings::startMenuWidthChanged);
            QSignalSpy h(&s, &DockSettings::startMenuHeightChanged);
            QSignalSpy bg(&s, &DockSettings::startMenuBackgroundChanged);
            QSignalSpy ic(&s, &DockSettings::itemIconsChanged);
            QSignalSpy ib(&s, &DockSettings::itemBackgroundsChanged);
            s.resetSizesAndPlacement();
            QCOMPARE(s.startMenuWidth(), qreal(640));
            QCOMPARE(s.startMenuHeight(), qreal(480));
            QCOMPARE(s.startMenuBackground(), QStringLiteral("/pics/menu.png"));
            QCOMPARE(s.itemIcons(), icons);
            QCOMPARE(s.itemBackgrounds(), backs);
            QCOMPARE(w.count(), 1);
            QCOMPARE(h.count(), 1);
            QCOMPARE(bg.count(), 0);
            QCOMPARE(ic.count(), 0);
            QCOMPARE(ib.count(), 0);
            s.resetSizesAndPlacement();
            QCOMPARE(w.count(), 1);
            QCOMPARE(h.count(), 1);
        }
        DockSettings again(path);
        QCOMPARE(again.startMenuWidth(), qreal(640));
        QCOMPARE(again.startMenuHeight(), qreal(480));
        QCOMPARE(again.startMenuBackground(), QStringLiteral("/pics/menu.png"));
        QCOMPARE(again.itemIcons(), icons);
        QCOMPARE(again.itemBackgrounds(), backs);
    }

    /** <summary>reload picks up new values for all five keys, announcing each changed one once and each unchanged one not at all.</summary> */
    void reloadPicksUpAllFiveKeys()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString donorPath = tmp.filePath(QStringLiteral("donor"));
        {
            DockSettings donor(donorPath);
            donor.setStartMenuWidth(900);
            donor.setStartMenuBackground(QStringLiteral("/pics/new menu.png"));
            donor.setItemIcons(QStringList{QStringLiteral("a=/i,1 x.png")});
            donor.setItemBackgrounds(QStringList{QStringLiteral("b=/back 2.png")});
        }
        const QString path = tmp.filePath(QStringLiteral("rc"));
        DockSettings s(path);
        QSignalSpy w(&s, &DockSettings::startMenuWidthChanged);
        QSignalSpy h(&s, &DockSettings::startMenuHeightChanged);
        QSignalSpy bg(&s, &DockSettings::startMenuBackgroundChanged);
        QSignalSpy ic(&s, &DockSettings::itemIconsChanged);
        QSignalSpy ib(&s, &DockSettings::itemBackgroundsChanged);
        writeText(path, readText(donorPath) + "\n# padding so the size differs from what the dock wrote\n" + QByteArray(700, '#') + "\n");
        s.reload();
        QCOMPARE(s.startMenuWidth(), qreal(900));
        QCOMPARE(s.startMenuHeight(), qreal(480));
        QCOMPARE(s.startMenuBackground(), QStringLiteral("/pics/new menu.png"));
        QCOMPARE(s.itemIcons(), QStringList{QStringLiteral("a=/i,1 x.png")});
        QCOMPARE(s.itemBackgrounds(), QStringList{QStringLiteral("b=/back 2.png")});
        QCOMPARE(w.count(), 1);
        QCOMPARE(h.count(), 0);
        QCOMPARE(bg.count(), 1);
        QCOMPARE(ic.count(), 1);
        QCOMPARE(ib.count(), 1);
    }

    /** <summary>reload cleans what it reads: an out of range size is pulled into range and a bad list entry is dropped.</summary> */
    void reloadCleansWhatItReads()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        DockSettings s(path);
        writeText(path, "[Dock]\nstartMenuWidth=5\nstartMenuHeight=99999\nstartMenuBackground=relative.png\n# padding\n" + QByteArray(700, '#') + "\n");
        s.reload();
        QCOMPARE(s.startMenuWidth(), qreal(440));
        QCOMPARE(s.startMenuHeight(), qreal(1400));
        QCOMPARE(s.startMenuBackground(), QString());
    }

    /** <summary>Two docks in one file: values set on the second are written under its own group and leave the first dock's values alone.</summary> */
    void secondDockKeepsItsOwnValues()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        const QStringList icons{QStringLiteral("a=/second,icon.png")};
        {
            DockSettings first(path, QStringLiteral("Dock"), true, nullptr);
            DockSettings second(path, QStringLiteral("Dock2"), true, nullptr);
            first.setStartMenuWidth(1200);
            second.setStartMenuWidth(800);
            second.setStartMenuHeight(600);
            second.setStartMenuBackground(QStringLiteral("/pics/second.png"));
            second.setItemIcons(icons);
            second.setItemBackgrounds(QStringList{QStringLiteral("a=/second back.png")});
            QCOMPARE(first.startMenuWidth(), qreal(1200));
            QCOMPARE(first.startMenuHeight(), qreal(480));
            QCOMPARE(first.startMenuBackground(), QString());
            QVERIFY(first.itemIcons().isEmpty());
            QVERIFY(first.itemBackgrounds().isEmpty());
        }
        QCOMPARE(raw(path, QStringLiteral("Dock2"), QStringLiteral("startMenuWidth")).toDouble(), 800.0);
        QCOMPARE(raw(path, QStringLiteral("Dock2"), QStringLiteral("startMenuHeight")).toDouble(), 600.0);
        QCOMPARE(raw(path, QStringLiteral("Dock2"), QStringLiteral("startMenuBackground")).toString(), QStringLiteral("/pics/second.png"));
        QCOMPARE(raw(path, QStringLiteral("Dock"), QStringLiteral("startMenuWidth")).toDouble(), 1200.0);

        DockSettings first(path, QStringLiteral("Dock"), true, nullptr);
        DockSettings second(path, QStringLiteral("Dock2"), true, nullptr);
        QCOMPARE(first.startMenuWidth(), qreal(1200));
        QCOMPARE(first.startMenuHeight(), qreal(480));
        QCOMPARE(first.startMenuBackground(), QString());
        QVERIFY(first.itemIcons().isEmpty());
        QVERIFY(first.itemBackgrounds().isEmpty());
        QCOMPARE(second.startMenuWidth(), qreal(800));
        QCOMPARE(second.startMenuHeight(), qreal(600));
        QCOMPARE(second.startMenuBackground(), QStringLiteral("/pics/second.png"));
        QCOMPARE(second.itemIcons(), icons);
        QCOMPARE(second.itemBackgrounds(), QStringList{QStringLiteral("a=/second back.png")});
    }

    /** <summary>A second dock with no part of its own takes the defaults and does not read the first dock's menu values.</summary> */
    void secondDockWithNoPartTakesDefaults()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("rc"));
        writeText(path, "[Dock]\nstartMenuWidth=1500\nstartMenuHeight=1000\nstartMenuBackground=/pics/first.png\n");
        DockSettings second(path, QStringLiteral("Dock2"), true, nullptr);
        QCOMPARE(second.startMenuWidth(), qreal(640));
        QCOMPARE(second.startMenuHeight(), qreal(480));
        QCOMPARE(second.startMenuBackground(), QString());
    }
};

QTEST_APPLESS_MAIN(TstSpecStartMenuSettings)
#include "tst_spec_startmenu_settings.moc"
