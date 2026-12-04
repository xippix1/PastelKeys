#include "ui/KeyboardWindow.h"

#include "core/Placement.h"
#include "inject/InputController.h"
#include "theme/Palette.h"
#include "ui/KeyButton.h"

#include <LayerShellQt/Window>

#include <QApplication>
#include <QCursor>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QScreen>
#include <QShowEvent>
#include <QStyleHints>
#include <QVBoxLayout>
#include <QWindow>

#include <algorithm>

namespace pastelkeys {
namespace {
constexpr int kShadowMargin = 8;
constexpr int kDragZoneWidth = 44;
constexpr int kDragZoneHeight = 9;
constexpr int kResizeGrip = 20;
} // namespace

KeyboardWindow::KeyboardWindow(Settings* settings, InputController* input,
                               QWidget* parent)
    : QWidget(parent), settings_(settings), input_(input) {
    setWindowFlags(Qt::FramelessWindowHint | Qt::Tool |
                   Qt::WindowDoesNotAcceptFocus);
    setAttribute(Qt::WA_NativeWindow, true);
    setAttribute(Qt::WA_ShowWithoutActivating, true);
    setAttribute(Qt::WA_TranslucentBackground, true);
    setAttribute(Qt::WA_NoSystemBackground, true);
    setFocusPolicy(Qt::NoFocus);
    setMouseTracking(true);

    applyTheme();
    buildUi();

    // Follow live Plasma light/dark switches while in Auto mode.
    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged,
            this, [this](Qt::ColorScheme) {
                if (settings_->theme == Settings::ThemeMode::Auto)
                    applyTheme();
            });
}

void KeyboardWindow::applyTheme() {
    const bool systemDark =
        QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark;
    dark_ = settings_->theme == Settings::ThemeMode::Dark ||
            (settings_->theme == Settings::ThemeMode::Auto && systemDark);
    theme_ = makeTheme(dark_);

    if (!root_)
        return;
    root_->setContentsMargins(kShadowMargin + theme_.padding,
                              kShadowMargin + theme_.padding,
                              kShadowMargin + theme_.padding,
                              kShadowMargin + theme_.padding);
    root_->setSpacing(theme_.keyGap);
    rebuildKeys();
}

void KeyboardWindow::buildUi() {
    root_ = new QVBoxLayout(this);
    root_->setContentsMargins(kShadowMargin + theme_.padding,
                              kShadowMargin + theme_.padding,
                              kShadowMargin + theme_.padding,
                              kShadowMargin + theme_.padding);
    root_->setSpacing(theme_.keyGap);
    rebuildKeys();
}

void KeyboardWindow::rebuildKeys() {
    while (QLayoutItem* item = root_->takeAt(0)) {
        if (QWidget* w = item->widget()) {
            w->hide();
            w->deleteLater();
        }
        delete item;
    }
    buttons_.clear();
    byId_.clear();

    const auto& rows = layout::rows(state_.layer());
    for (const auto& row : rows) {
        auto* rowWidget = new QWidget(this);
        rowWidget->setAttribute(Qt::WA_NoSystemBackground, true);
        rowWidget->setAttribute(Qt::WA_TranslucentBackground, true);
        auto* rowLayout = new QHBoxLayout(rowWidget);
        rowLayout->setContentsMargins(0, 0, 0, 0);
        rowLayout->setSpacing(theme_.keyGap);

        for (const KeyDef& def : row) {
            if (def.type == KeyType::Spacer) {
                rowLayout->addStretch(
                    std::max(1, static_cast<int>(def.units * 1000.0)));
                continue;
            }
            auto* button = new KeyButton(def, theme_, rowWidget);
            connect(button, &QAbstractButton::clicked, this,
                    [this, button]() { onKey(button->def()); });
            const int stretch = std::max(1, static_cast<int>(def.units * 1000.0));
            rowLayout->addWidget(button, stretch);
            buttons_.append(button);
            byId_.insert(def.id, button);
        }
        root_->addWidget(rowWidget, 1);
    }

    refreshVisuals();
}

QString KeyboardWindow::effectiveChar(const KeyDef& def) const {
    if (def.isLetter)
        return state_.lettersUpper() ? def.shifted : def.base;
    if (state_.shiftActive() && !def.shifted.isEmpty())
        return def.shifted;
    return def.base;
}

QString KeyboardWindow::labelFor(const KeyDef& def) const {
    switch (def.type) {
    case KeyType::Char: {
        const QString c = effectiveChar(def);
        return c.isEmpty() ? def.label : c;
    }
    case KeyType::Shift:     return QStringLiteral("\u21E7");
    case KeyType::Ctrl:      return QStringLiteral("Ctrl");
    case KeyType::Alt:       return QStringLiteral("Alt");
    case KeyType::Super:     return QStringLiteral("Super");
    case KeyType::Escape:    return QStringLiteral("Esc");
    case KeyType::Caps:      return QStringLiteral("\u21EA");
    case KeyType::Backspace: return QStringLiteral("\u232B");
    case KeyType::Enter:     return QStringLiteral("\u21B5");
    case KeyType::Tab:       return QStringLiteral("\u21E5");
    case KeyType::Hide:      return QStringLiteral("\u2304");
    case KeyType::Space:     return QString();
    case KeyType::LayerNext:
        switch (state_.layer()) {
        case Layer::Letters: return QStringLiteral("123");
        case Layer::Numbers: return QStringLiteral("#+=");
        case Layer::Symbols: return QStringLiteral("ABC");
        }
        return QStringLiteral("123");
    case KeyType::Spacer:
        break;
    }
    return def.label;
}

void KeyboardWindow::refreshVisuals() {
    for (KeyButton* b : buttons_) {
        const KeyDef& d = b->def();
        b->setDisplayLabel(labelFor(d));
        bool active = false;
        bool latched = false;
        switch (d.type) {
        case KeyType::Shift:
            active = state_.shiftActive();
            latched = state_.shift() == ModifierState::Latched;
            break;
        case KeyType::Ctrl:
            active = state_.ctrlActive();
            latched = state_.ctrl() == ModifierState::Latched;
            break;
        case KeyType::Alt:
            active = state_.altActive();
            latched = state_.alt() == ModifierState::Latched;
            break;
        case KeyType::Super:
            active = state_.superActive();
            latched = state_.super() == ModifierState::Latched;
            break;
        case KeyType::Caps:      active = state_.caps(); break;
        case KeyType::LayerNext: active = state_.layer() != Layer::Letters; break;
        default: break;
        }
        b->setActive(active, latched);
    }
    update();
}

Modifiers KeyboardWindow::stickyModifiers() const {
    Modifiers m;
    m.ctrl = state_.ctrlActive();
    m.alt = state_.altActive();
    m.super = state_.superActive();
    return m;
}

Modifiers KeyboardWindow::controlModifiers() const {
    Modifiers m = stickyModifiers();
    // Shift is sent explicitly for control keys (e.g. Shift+Tab). Character
    // keys encode Shift in effectiveChar() instead, so it is not duplicated.
    m.shift = state_.shiftActive();
    return m;
}

void KeyboardWindow::onKey(const KeyDef& def) {
    switch (def.type) {
    case KeyType::Char:
        input_->sendText(effectiveChar(def), stickyModifiers());
        state_.consumeOneShot();
        refreshVisuals();
        break;
    case KeyType::Space:
        input_->sendControl(QStringLiteral("Space"), controlModifiers());
        state_.consumeOneShot();
        refreshVisuals();
        break;
    case KeyType::Backspace:
        input_->sendControl(QStringLiteral("Backspace"), controlModifiers());
        state_.consumeOneShot();
        refreshVisuals();
        break;
    case KeyType::Enter:
        input_->sendControl(QStringLiteral("Enter"), controlModifiers());
        state_.consumeOneShot();
        refreshVisuals();
        break;
    case KeyType::Tab:
        input_->sendControl(QStringLiteral("Tab"), controlModifiers());
        state_.consumeOneShot();
        refreshVisuals();
        break;
    case KeyType::Escape:
        input_->sendControl(QStringLiteral("Escape"), controlModifiers());
        state_.consumeOneShot();
        refreshVisuals();
        break;
    case KeyType::Shift:
        state_.tapShift();
        refreshVisuals();
        break;
    case KeyType::Ctrl:
        state_.tapCtrl();
        refreshVisuals();
        break;
    case KeyType::Alt:
        state_.tapAlt();
        refreshVisuals();
        break;
    case KeyType::Super:
        state_.tapSuper();
        refreshVisuals();
        break;
    case KeyType::Caps:
        state_.tapCaps();
        refreshVisuals();
        break;
    case KeyType::LayerNext:
        state_.nextLayer();
        rebuildKeys();
        break;
    case KeyType::Hide:
        hideKeyboard();
        break;
    case KeyType::Spacer:
        break;
    }
}

QScreen* KeyboardWindow::selectedScreen() const {
    // Prefer the explicitly saved screen (tray "Move to screen" / last drag),
    // then the screen under the cursor, then the primary screen.
    if (!settings_->screenName.isEmpty()) {
        for (QScreen* candidate : QGuiApplication::screens()) {
            if (candidate->name() == settings_->screenName)
                return candidate;
        }
    }
    if (QScreen* underCursor = QGuiApplication::screenAt(QCursor::pos()))
        return underCursor;
    return QGuiApplication::primaryScreen();
}

void KeyboardWindow::attachLayer() {
    layer_ = nullptr;
    layerShell_ = false;

    // Native handle must exist before attaching; it must be attached BEFORE
    // show() or a transient normal window steals keyboard focus.
    setAttribute(Qt::WA_NativeWindow, true);
    winId();
    QWindow* wh = windowHandle();
    if (!wh)
        return;

    layer_ = LayerShellQt::Window::get(wh);
    if (!layer_)
        return;

    layerShell_ = true;
    layer_->setLayer(LayerShellQt::Window::LayerTop);
    layer_->setKeyboardInteractivity(
        LayerShellQt::Window::KeyboardInteractivityNone);
    LayerShellQt::Window::Anchors anchors(LayerShellQt::Window::AnchorBottom);
    anchors |= LayerShellQt::Window::AnchorRight;
    layer_->setAnchors(anchors);
    layer_->setExclusiveZone(0);
    layer_->setScope(QStringLiteral("pastelkeys"));
    layer_->setActivateOnShow(false);
    if (screen_)
        layer_->setScreen(screen_);
}

void KeyboardWindow::applyGeometry() {
    if (!screen_)
        screen_ = QGuiApplication::primaryScreen();
    if (!screen_)
        return;

    const QRect avail = screen_->availableGeometry();
    const Placement p = clampPlacement(avail, settings_->width, settings_->height,
                                       settings_->marginRight,
                                       settings_->marginBottom);
    settings_->width = p.width;
    settings_->height = p.height;
    settings_->marginRight = p.marginRight;
    settings_->marginBottom = p.marginBottom;

    resize(p.width, p.height);

    if (layer_ && layerShell_) {
        layer_->setScreen(screen_);
        layer_->setMargins(
            QMargins(0, 0, p.marginRight, p.marginBottom));
    } else {
        move(placementRect(avail, p).topLeft());
    }
}

void KeyboardWindow::prepare() {
    screen_ = selectedScreen();
    if (screen_)
        settings_->screenName = screen_->name();
    attachLayer();
    applyGeometry();
    if (!layerShell_) {
        setWindowFlag(Qt::WindowStaysOnTopHint, true);
    }
}

void KeyboardWindow::showKeyboard() {
    screen_ = selectedScreen();
    if (screen_)
        settings_->screenName = screen_->name();
    applyGeometry();
    show();
    emit visibilityChanged(true);
}

void KeyboardWindow::hideKeyboard() {
    input_->releaseAll();
    // Never keep a sticky Ctrl/Alt/Super/Shift active while the keyboard is
    // hidden; the next show must start from a clean state.
    state_.resetModifiers();
    refreshVisuals();
    hide();
    emit visibilityChanged(false);
}

void KeyboardWindow::toggleVisible() {
    if (isVisible())
        hideKeyboard();
    else
        showKeyboard();
}

void KeyboardWindow::resetGeometry() {
    settings_->width = Settings::kDefaultWidth;
    settings_->height = Settings::kDefaultHeight;
    settings_->marginRight = Settings::kDefaultMargin;
    settings_->marginBottom = Settings::kDefaultMargin;
    settings_->save();
    applyGeometry();
}

void KeyboardWindow::setThemeMode(Settings::ThemeMode mode) {
    if (settings_->theme == mode)
        return;
    settings_->theme = mode;
    settings_->save();
    applyTheme();
}

void KeyboardWindow::setKeyboardSize(int width, int height) {
    settings_->width = width;
    settings_->height = height;
    settings_->save();
    applyGeometry();
}

void KeyboardWindow::moveToScreen(QScreen* screen) {
    if (!screen)
        return;
    screen_ = screen;
    settings_->screenName = screen->name();
    settings_->save();
    applyGeometry();
}

void KeyboardWindow::resetModifiers() {
    state_.resetModifiers();
    refreshVisuals();
}

QRect KeyboardWindow::panelRect() const {
    return rect().adjusted(kShadowMargin, kShadowMargin, -kShadowMargin,
                           -kShadowMargin);
}

QRect KeyboardWindow::dragHandleRect() const {
    const QRect panel = panelRect();
    return QRect(panel.center().x() - kDragZoneWidth / 2, panel.top() + 2,
                 kDragZoneWidth, kDragZoneHeight);
}

QRect KeyboardWindow::resizeGripRect() const {
    const QRect panel = panelRect();
    return QRect(panel.right() - kResizeGrip - 2, panel.bottom() - kResizeGrip - 2,
                 kResizeGrip + 2, kResizeGrip + 2);
}

void KeyboardWindow::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QRect panel = panelRect();
    const qreal radius = theme_.windowRadius;

    // Soft faux-blur shadow in the outer margin.
    QColor shadow = theme_.shadow;
    for (int i = kShadowMargin; i >= 1; --i) {
        QColor layer = shadow;
        layer.setAlphaF(shadow.alphaF() * (0.10 + 0.06 * (kShadowMargin - i)));
        p.setPen(Qt::NoPen);
        p.setBrush(layer);
        p.drawRoundedRect(panel.adjusted(-i, -i + 2, i, i + 3), radius + i,
                          radius + i);
    }

    p.setPen(QPen(theme_.windowBorder, 1.0));
    p.setBrush(theme_.windowBg);
    p.drawRoundedRect(QRectF(panel).adjusted(0.5, 0.5, -0.5, -0.5), radius, radius);

    // Drag handle pill (subtle).
    const QRect drag = dragHandleRect();
    QColor gripColor = theme_.keyTextMuted;
    gripColor.setAlpha(70);
    p.setPen(Qt::NoPen);
    p.setBrush(gripColor);
    p.drawRoundedRect(drag, 4.5, 4.5);

    // Resize grip: three short diagonal strokes bottom-right.
    QColor resizeColor = theme_.keyTextMuted;
    resizeColor.setAlpha(95);
    p.setPen(QPen(resizeColor, 1.6, Qt::SolidLine, Qt::RoundCap));
    const QRect grip = resizeGripRect();
    for (int i = 0; i < 3; ++i) {
        const int off = i * 5;
        p.drawLine(QPointF(grip.right() - 2 - off, grip.bottom() - 2),
                   QPointF(grip.right() - 2, grip.bottom() - 2 - off));
    }
}

void KeyboardWindow::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        const QPoint pos = event->position().toPoint();
        if (dragHandleRect().contains(pos)) {
            dragging_ = true;
            pressGlobal_ = event->globalPosition().toPoint();
            baseMargins_ = QMargins(0, 0, settings_->marginRight,
                                    settings_->marginBottom);
            setCursor(Qt::ClosedHandCursor);
            return;
        }
        if (resizeGripRect().contains(pos)) {
            resizing_ = true;
            pressGlobal_ = event->globalPosition().toPoint();
            baseSize_ = size();
            setCursor(Qt::SizeFDiagCursor);
            return;
        }
    }
    QWidget::mousePressEvent(event);
}

void KeyboardWindow::mouseMoveEvent(QMouseEvent* event) {
    if (!dragging_ && !resizing_) {
        QWidget::mouseMoveEvent(event);
        return;
    }
    if (!screen_)
        screen_ = QGuiApplication::primaryScreen();
    if (!screen_)
        return;

    const QPoint g = event->globalPosition().toPoint();
    const QPoint d = g - pressGlobal_;

    // Allow dragging the keyboard across monitors; re-anchor to whichever
    // screen now contains the cursor.
    if (QScreen* under = QGuiApplication::screenAt(g); under && under != screen_) {
        screen_ = under;
        settings_->screenName = under->name();
        if (layer_)
            layer_->setScreen(under);
    }

    const QRect avail = screen_->availableGeometry();

    if (dragging_) {
        const int mr = baseMargins_.right() - d.x();
        const int mb = baseMargins_.bottom() - d.y();
        const Placement p = clampPlacement(avail, settings_->width,
                                           settings_->height, mr, mb);
        settings_->marginRight = p.marginRight;
        settings_->marginBottom = p.marginBottom;
        applyGeometry();
    } else if (resizing_) {
        const int nw =
            std::clamp(baseSize_.width() + d.x(), kMinKeyboardWidth,
                       std::max(kMinKeyboardWidth, avail.width()));
        const int nh =
            std::clamp(baseSize_.height() + d.y(), kMinKeyboardHeight,
                       std::max(kMinKeyboardHeight, avail.height()));
        settings_->width = nw;
        settings_->height = nh;
        applyGeometry();
    }
}

void KeyboardWindow::mouseReleaseEvent(QMouseEvent* event) {
    if (dragging_ || resizing_) {
        dragging_ = false;
        resizing_ = false;
        unsetCursor();
        persistGeometry();
        return;
    }
    QWidget::mouseReleaseEvent(event);
}

void KeyboardWindow::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    update();
}

void KeyboardWindow::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    applyGeometry();
    refreshVisuals();
}

void KeyboardWindow::persistGeometry() {
    if (settings_)
        settings_->save();
}

} // namespace pastelkeys
