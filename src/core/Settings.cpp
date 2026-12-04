#include "core/Settings.h"

#include "core/Placement.h"

#include <QSettings>

#include <algorithm>

namespace pastelkeys {

namespace {

// Treat obviously corrupt or missing integers as absent and use the default.
int readPositiveInt(QSettings& s, const QString& key, int fallback) {
    bool ok = false;
    const int value = s.value(key, fallback).toInt(&ok);
    return ok && value > 0 ? value : fallback;
}

int readMargin(QSettings& s, const QString& key, int fallback) {
    bool ok = false;
    const int value = s.value(key, fallback).toInt(&ok);
    return ok ? std::max(0, value) : fallback;
}

} // namespace

void Settings::load() {
    QSettings s(QStringLiteral("PastelKeys"), QStringLiteral("PastelKeys"));

    screenName = s.value(QStringLiteral("geometry/screen")).toString();
    marginRight = readMargin(s, QStringLiteral("geometry/marginRight"),
                             kDefaultMargin);
    marginBottom = readMargin(s, QStringLiteral("geometry/marginBottom"),
                              kDefaultMargin);

    // Persisted sizes are clamped to the canonical minimum here and to the
    // actual screen by clampPlacement() when the window is shown.
    width = std::clamp(readPositiveInt(s, QStringLiteral("geometry/width"),
                                       kDefaultWidth),
                       kMinKeyboardWidth, 10000);
    height = std::clamp(readPositiveInt(s, QStringLiteral("geometry/height"),
                                        kDefaultHeight),
                        kMinKeyboardHeight, 10000);

    theme = themeFromString(
        s.value(QStringLiteral("appearance/theme"), QStringLiteral("auto"))
            .toString());
    pasteChord = normalizePasteChord(
        s.value(QStringLiteral("input/pasteChord"), QStringLiteral("ctrl+v"))
            .toString());
}

void Settings::save() {
    QSettings s(QStringLiteral("PastelKeys"), QStringLiteral("PastelKeys"));
    s.setValue(QStringLiteral("geometry/screen"), screenName);
    s.setValue(QStringLiteral("geometry/marginRight"), marginRight);
    s.setValue(QStringLiteral("geometry/marginBottom"), marginBottom);
    s.setValue(QStringLiteral("geometry/width"), width);
    s.setValue(QStringLiteral("geometry/height"), height);
    s.setValue(QStringLiteral("appearance/theme"), toString(theme));
    s.setValue(QStringLiteral("input/pasteChord"), pasteChord);
    s.sync();
}

QString Settings::toString(ThemeMode m) {
    switch (m) {
    case ThemeMode::Light: return QStringLiteral("light");
    case ThemeMode::Dark:  return QStringLiteral("dark");
    case ThemeMode::Auto:  break;
    }
    return QStringLiteral("auto");
}

Settings::ThemeMode Settings::themeFromString(const QString& s) {
    if (s == QLatin1String("light")) return ThemeMode::Light;
    if (s == QLatin1String("dark"))  return ThemeMode::Dark;
    return ThemeMode::Auto;
}

QString Settings::normalizePasteChord(const QString& chord) {
    const QString lower = chord.toLower();
    // Only Ctrl+V and Ctrl+Shift+V are supported: they cover graphical apps and
    // most terminals without turning the setting into an arbitrary shortcut
    // editor.
    if (lower.contains(QLatin1String("ctrl")) &&
        lower.contains(QLatin1String("shift")))
        return QStringLiteral("ctrl+shift+v");
    return QStringLiteral("ctrl+v");
}

} // namespace pastelkeys
