#include <QtTest>

#include <QSettings>
#include <QStandardPaths>

#include "core/Placement.h"
#include "core/Settings.h"

using namespace pastelkeys;

class SettingsTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void init();
    void cleanup();
    void defaults();
    void roundTrip();
    void corruptValuesAreClamped();
    void themeStrings_data();
    void themeStrings();
    void pasteChordNormalisation_data();
    void pasteChordNormalisation();

private:
    static QSettings raw();
};

QSettings SettingsTest::raw() {
    return QSettings(QStringLiteral("PastelKeys"), QStringLiteral("PastelKeys"));
}

void SettingsTest::initTestCase() {
    QStandardPaths::setTestModeEnabled(true);
}

void SettingsTest::init() { raw().clear(); }

void SettingsTest::cleanup() { raw().clear(); }

void SettingsTest::defaults() {
    Settings s;
    s.load();
    QCOMPARE(s.width, Settings::kDefaultWidth);
    QCOMPARE(s.height, Settings::kDefaultHeight);
    QCOMPARE(s.marginRight, Settings::kDefaultMargin);
    QCOMPARE(s.marginBottom, Settings::kDefaultMargin);
    QCOMPARE(s.theme, Settings::ThemeMode::Auto);
    QCOMPARE(s.pasteChord, QStringLiteral("ctrl+v"));
    QVERIFY(s.screenName.isEmpty());
}

void SettingsTest::roundTrip() {
    Settings a;
    a.screenName = QStringLiteral("DP-1");
    a.width = 1200;
    a.height = 560;
    a.marginRight = 12;
    a.marginBottom = 30;
    a.theme = Settings::ThemeMode::Dark;
    a.pasteChord = QStringLiteral("ctrl+shift+v");
    a.save();

    Settings b;
    b.load();
    QCOMPARE(b.screenName, a.screenName);
    QCOMPARE(b.width, a.width);
    QCOMPARE(b.height, a.height);
    QCOMPARE(b.marginRight, a.marginRight);
    QCOMPARE(b.marginBottom, a.marginBottom);
    QCOMPARE(b.theme, a.theme);
    QCOMPARE(b.pasteChord, a.pasteChord);
}

void SettingsTest::corruptValuesAreClamped() {
    QSettings s = raw();
    s.setValue(QStringLiteral("geometry/width"), 10);
    s.setValue(QStringLiteral("geometry/height"), -4);
    s.setValue(QStringLiteral("geometry/marginRight"), -50);
    s.setValue(QStringLiteral("geometry/marginBottom"), QStringLiteral("lots"));
    s.setValue(QStringLiteral("appearance/theme"), QStringLiteral("neon"));
    s.setValue(QStringLiteral("input/pasteChord"), QStringLiteral("hyper+v"));
    s.sync();

    Settings loaded;
    loaded.load();
    QCOMPARE(loaded.width, kMinKeyboardWidth);
    QCOMPARE(loaded.height, Settings::kDefaultHeight);
    QCOMPARE(loaded.marginRight, 0);
    QCOMPARE(loaded.marginBottom, Settings::kDefaultMargin);
    QCOMPARE(loaded.theme, Settings::ThemeMode::Auto);
    QCOMPARE(loaded.pasteChord, QStringLiteral("ctrl+v"));
}

void SettingsTest::themeStrings_data() {
    QTest::addColumn<Settings::ThemeMode>("mode");
    QTest::addColumn<QString>("text");
    QTest::newRow("auto") << Settings::ThemeMode::Auto << "auto";
    QTest::newRow("light") << Settings::ThemeMode::Light << "light";
    QTest::newRow("dark") << Settings::ThemeMode::Dark << "dark";
}

void SettingsTest::themeStrings() {
    QFETCH(Settings::ThemeMode, mode);
    QFETCH(QString, text);
    QCOMPARE(Settings::toString(mode), text);
    QCOMPARE(Settings::themeFromString(text), mode);
    QCOMPARE(Settings::themeFromString(QStringLiteral("unknown")),
             Settings::ThemeMode::Auto);
}

void SettingsTest::pasteChordNormalisation_data() {
    QTest::addColumn<QString>("input");
    QTest::addColumn<QString>("expected");
    QTest::newRow("plain") << "ctrl+v" << "ctrl+v";
    QTest::newRow("shift") << "Ctrl+Shift+V" << "ctrl+shift+v";
    QTest::newRow("empty") << "" << "ctrl+v";
    QTest::newRow("garbage") << "hello" << "ctrl+v";
}

void SettingsTest::pasteChordNormalisation() {
    QFETCH(QString, input);
    QFETCH(QString, expected);
    QCOMPARE(Settings::normalizePasteChord(input), expected);
}

QTEST_GUILESS_MAIN(SettingsTest)
#include "tst_settings.moc"
