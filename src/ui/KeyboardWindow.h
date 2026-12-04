#pragma once

#include <QHash>
#include <QMargins>
#include <QPoint>
#include <QSize>
#include <QString>
#include <QVector>
#include <QWidget>

#include "core/KeyboardState.h"
#include "core/Layout.h"
#include "core/Settings.h"
#include "inject/IInputBackend.h"
#include "theme/Theme.h"

class QMouseEvent;
class QPaintEvent;
class QResizeEvent;
class QScreen;
class QShowEvent;
class QVBoxLayout;

namespace LayerShellQt {
class Window;
}

namespace pastelkeys {

class InputController;
class KeyButton;

// The floating keyboard window. On KDE Wayland it becomes a layer-shell surface
// with KeyboardInteractivityNone so it never steals focus from the target app.
class KeyboardWindow : public QWidget {
    Q_OBJECT
public:
    KeyboardWindow(Settings* settings, InputController* input,
                   QWidget* parent = nullptr);

    // Force the native window, attach the layer-shell role and size/position.
    // Must be called before showKeyboard().
    void prepare();

    void showKeyboard();
    void hideKeyboard();
    void toggleVisible();
    void resetGeometry();

    // Tray-facing controls.
    void setThemeMode(Settings::ThemeMode mode);
    Settings::ThemeMode themeMode() const { return settings_->theme; }
    void setKeyboardSize(int width, int height);
    void moveToScreen(QScreen* screen);
    QString screenName() const { return settings_->screenName; }
    void resetModifiers();

    bool isLayerShell() const { return layerShell_; }

signals:
    void visibilityChanged(bool visible);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void showEvent(QShowEvent* event) override;

private:
    void buildUi();
    void rebuildKeys();
    void refreshVisuals();
    void applyTheme();
    void onKey(const KeyDef& def);

    QString effectiveChar(const KeyDef& def) const;
    QString labelFor(const KeyDef& def) const;
    Modifiers stickyModifiers() const;
    Modifiers controlModifiers() const;

    void attachLayer();
    void applyGeometry();
    void persistGeometry();
    QScreen* selectedScreen() const;

    QRect panelRect() const;
    QRect dragHandleRect() const;
    QRect resizeGripRect() const;

    Settings* settings_ = nullptr;
    InputController* input_ = nullptr;

    KeyboardState state_;
    Theme theme_;
    bool dark_ = false;

    QVBoxLayout* root_ = nullptr;
    QVector<KeyButton*> buttons_;
    QHash<QString, KeyButton*> byId_;

    LayerShellQt::Window* layer_ = nullptr;
    bool layerShell_ = false;
    QScreen* screen_ = nullptr;

    bool dragging_ = false;
    bool resizing_ = false;
    QPoint pressGlobal_;
    QMargins baseMargins_;
    QSize baseSize_;
};

} // namespace pastelkeys
