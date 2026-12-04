#pragma once

#include <QString>

namespace pastelkeys {

// Thin, testable wrapper around QSettings for persisted user preferences.
//
// Geometry is expressed as a size plus margins from the bottom-right corner of
// the selected screen. Layer-shell positions surfaces with anchors and margins,
// so absolute window coordinates are intentionally not persisted.
class Settings {
public:
    enum class ThemeMode { Auto, Light, Dark };

    // Defaults live here so the tray "reset" action, first-run setup, and tests
    // all use the same values.
    static constexpr int kDefaultWidth = 960;
    static constexpr int kDefaultHeight = 430;
    static constexpr int kDefaultMargin = 24;

    Settings() = default;

    void load();
    void save();

    // Geometry (layer-shell is positioned via margins from the bottom-right).
    QString screenName;
    int marginRight = kDefaultMargin;
    int marginBottom = kDefaultMargin;
    int width = kDefaultWidth;
    int height = kDefaultHeight;

    ThemeMode theme = ThemeMode::Auto;
    QString pasteChord = QStringLiteral("ctrl+v"); // or "ctrl+shift+v"

    static QString toString(ThemeMode m);
    static ThemeMode themeFromString(const QString& s);

    // Normalise a user/config supplied paste chord to a supported value.
    static QString normalizePasteChord(const QString& chord);
};

} // namespace pastelkeys
