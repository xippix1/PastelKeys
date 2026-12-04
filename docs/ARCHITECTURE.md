# PastelKeys Architecture

**Project:** PastelKeys — native on-screen virtual keyboard for CachyOS / KDE Plasma 6 / Wayland  
**Status:** Design (pre-implementation)  
**Date:** 2026-12-03  
**Author:** Technical Architect, Big Pickle Studio

## 1. Purpose and scope

PastelKeys is a compact, pastel-themed, always-accessible virtual keyboard that
appears on demand (tray toggle / second-launch toggle) and injects keystrokes
into the currently focused external application. It is a **Wayland-native Qt 6
application** targeting KDE Plasma 6 / KWin on CachyOS, with graceful degradation
when platform capabilities are missing.

### Goals

- Fast startup (< 200 ms to first paint on warm cache), ~0% idle CPU.
- Small on-screen footprint (~1/8 of screen area), draggable/resizable, position
  persisted across sessions.
- Reliable key injection into external apps without stealing keyboard focus.
- Maintainable modern C++20, RAII, no UB, no dangerous system-wide permission
  changes.
- Unit-testable core logic (mapping, state machine, geometry persistence)
  independent of GUI and real uinput.

### Non-goals (v1)

- Full IME / compose / dead-key engine.
- Perfect arbitrary-Unicode injection for every layout (documented limitation;
  clipboard fallback provided).
- Supporting KWin virtual-keyboard/input-method protocols that are absent in
  KWin 6.8 (verified: `zwp_virtual_keyboard_v1` / `zwp_input_method_v2` not
  implemented).

## 2. Verified environment facts (authoritative inputs)

| Fact | Value |
|---|---|
| OS / DE | CachyOS (Arch), KDE Plasma 6.8.3, Wayland, KWin 6.8.3 |
| Display | Single monitor 2560x1440, scale 1 |
| Qt | 6.12.1 (Core, Gui, Widgets, Svg, DBus, Wayland, Test) |
| LayerShellQt | 6.8.3, CMake package `LayerShellQt`, target `LayerShellQt::Interface` |
| KF6 | 6.32 (KStatusNotifierItem, KWindowSystem, KConfig, KCoreAddons, DBusAddons) |
| Build tools | cmake, ninja, g++, clang++ |
| uinput | `/dev/uinput` writable by user `ben` via udev uaccess ACL; `UI_DEV_SETUP`+`UI_DEV_CREATE` verified; user not in `input` group |
| KWin protocols | `zwp_virtual_keyboard_v1` / `zwp_input_method_v2` **absent** in KWin 6.8; legacy v1 input-method not viable for general injection |
| Other tools | No ydotool/wtype/wl-clipboard; xdotool is X11-only — **not used** |

## 3. Key architectural problem: focus preservation

### Problem

Under Wayland, a normal window activation steals keyboard focus. If clicking a
PastelKeys key gives PastelKeys keyboard focus, uinput events (delivered by the
compositor to the **currently focused** surface) would loop back into PastelKeys
instead of reaching the target application.

### Decision (leading): wlr-layer-shell via LayerShellQt, keyboard interactivity NONE

PastelKeys is presented as a `wlr_layer_shell_v1` layer surface using KDE's
LayerShellQt integration. The surface is configured with:

- `Layer::LayerTop` — above normal windows, below overlays/screensaver.
- `Anchors::AnchorBottom | AnchorRight` (default) with margins — initial
  placement; margins are updated when the user drags.
- `KeyboardInteractivity::KeyboardInteractivityNone` — **the compositor never
  gives the surface keyboard focus**, even on pointer click. Pointer events are
  still delivered, so Qt receives mouse press/release for key buttons.
- `setExclusiveZone(0)` — do not reserve screen space.
- `setScope("pastelkeys")` — stable compositor identifier.

This is the primary mechanism. Because the compositor owns focus policy for layer
surfaces, this is stronger and more reliable than Qt-only hints on Wayland.

### Qt hints (defense in depth / fallback)

Applied regardless of LayerShellQt availability:

- `Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool` (fallback mode).
- `Qt::WA_ShowWithoutActivating` on the widget.
- `setAttribute(Qt::WA_X11DoNotAcceptFocus, true)` for X11 fallback.
- Do **not** call `activateWindow()` / `raise()` in ways that request focus.
- `QWidget::focusPolicy()` remains `Qt::NoFocus` for the window and key widgets.

These hints **do not guarantee** focus preservation on pure Wayland without
layer-shell; that is why LayerShellQt is the primary path and the fallback is
explicitly documented as degraded.

### LayerShellQt 6 API — verified from installed headers

**Package/CMake:** `find_package(LayerShellQt REQUIRED)`; target
`LayerShellQt::Interface` (SHARED IMPORTED). Interface include dir:
`${prefix}/include/` (so headers resolve as `<LayerShellQt/Window>`).
Inter-links `Qt6::Gui`.

**Headers (verified):**
- `/usr/include/LayerShellQt/Window` → `#include "window.h"`
- `/usr/include/LayerShellQt/window.h` — main API
- `/usr/include/LayerShellQt/Shell` / `shell.h` — `Shell::useLayerShell()` is
  **deprecated since 6.6** and not needed since Qt 6.5; do not call it.
- `/usr/include/LayerShellQt/layershellqt_export.h`

**Class:** `LayerShellQt::Window : public QObject` (in namespace `LayerShellQt`)

**Key enums (verified):**
```cpp
enum Anchor { AnchorNone=0, AnchorTop=1, AnchorBottom=2, AnchorLeft=4, AnchorRight=8 };
Q_DECLARE_FLAGS(Anchors, Anchor)

enum Layer { LayerBackground=0, LayerBottom=1, LayerTop=2, LayerOverlay=3 };

enum KeyboardInteractivity {
    KeyboardInteractivityNone = 0,
    KeyboardInteractivityExclusive = 1,
    KeyboardInteractivityOnDemand = 2,
};
```

**Key methods/signals (verified signatures):**
```cpp
static Window *get(QWindow *window);            // ownership not transferred
static Window *qmlAttachedProperties(QObject *object);

void setAnchors(Anchors anchor);  Anchors anchors() const;
void setExclusiveZone(int32_t zone); int32_t exclusionZone() const;
void setExclusiveEdge(Window::Anchor edge); Window::Anchor exclusiveEdge() const;
void setMargins(const QMargins &margins); QMargins margins() const;
void setDesiredSize(const QSize &size); QSize desiredSize() const; // see note
void setKeyboardInteractivity(KeyboardInteractivity interactivity);
KeyboardInteractivity keyboardInteractivity() const;
void setLayer(Layer layer); Layer layer() const;
void setWantsToBeOnActiveScreen(bool set); bool wantsToBeOnActiveScreen() const;
void setScreen(QScreen *screen); QScreen *screen() const;
void setScope(const QString &scope); QString scope() const;
void setCloseOnDismissed(bool close); bool closeOnDismissed() const;
void setActivateOnShow(bool activateOnShow); bool activateOnShow() const; // no-op when KeyboardInteractivityNone

// Signals: anchorsChanged, exclusionZoneChanged, exclusiveEdgeChanged,
// marginsChanged, desiredSizeChanged, keyboardInteractivityChanged,
// layerChanged, wantsToBeOnActiveScreenChanged, screenChanged.
```

### LayerShellQt usage pattern (required)

```cpp
// 1. Create QWidget as usual. Apply Qt hints (WA_ShowWithoutActivating, NoFocus).
// 2. Ensure native QWindow exists BEFORE attaching LayerShellQt:
//      win->setAttribute(Qt::WA_NativeWindow); // or win->winId()
//      win->show();                            // creates platform window; required
//      QWindow *qwin = win->windowHandle();
//      Q_ASSERT(qwin);
// 3. Attach and configure:
if (auto *ls = LayerShellQt::Window::get(qwin)) {
    ls->setLayer(LayerShellQt::Window::LayerTop);
    ls->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
    ls->setAnchors(LayerShellQt::Window::AnchorBottom | LayerShellQt::Window::AnchorRight);
    ls->setMargins(QMargins(0, 0, marginRight, marginBottom));
    ls->setExclusiveZone(0);
    ls->setScope(QStringLiteral("pastelkeys"));
    ls->setCloseOnDismissed(false); // we remap/re-show on output changes
}
// 4. Reposition by updating margins (or anchors+desiredSize) — do NOT rely on
//    QWidget::move() for layer surfaces; compositor owns positioning.
```

**Important notes:**
- `LayerShellQt::Window::get()` requires a `QWindow`. For `QWidget`, call
  `winId()`/`setAttribute(Qt::WA_NativeWindow)` and `show()` first, then
  `windowHandle()`. Attaching before the native window exists is a no-op/failure.
- Layer surfaces are positioned by anchors+margins/size, not by `QWindow::setPosition`.
  PastelKeys uses bottom/right anchors with margins to express its on-screen
  location; dragging updates margins and persists them.
- `setCloseOnDismissed(false)` lets us handle output removal ourselves.
- `setWantsToBeOnActiveScreen` / `setScreen` are preferred over deprecated
  `ScreenConfiguration` (deprecated since 6.6; do not use).
- `desiredSize` exists but behavior depends on anchors; for a floating panel
  anchored to a corner with fixed size we set widget size and margins. Verify at
  implementation with a small smoke test.

### Fallback when LayerShellQt unavailable / non-layer-shell compositor

Detection: `LayerShellQt::Window::get(windowHandle()) != nullptr` after show, and
`qEnvironmentVariable("XDG_SESSION_TYPE") == "wayland"`. Also check
`QGuiApplication::platformName() == "wayland"`.

Fallback behavior:
1. **X11/xcb:** plain `QWidget` with `Qt::WindowStaysOnTopHint |
   Qt::FramelessWindowHint | Qt::Tool`, `WA_ShowWithoutActivating`,
   `WA_X11DoNotAcceptFocus`. Position via `move()`. Injection still uses uinput.
   This is functional.
2. **Wayland without layer-shell:** same Qt hints; `WindowStaysOnTopHint` and
   focus-prevention are **not reliably honored** by all compositors. The app runs
   but logs a clear warning: "Layer-shell unavailable; focus preservation is
   best-effort. Use on KDE Plasma Wayland for full support." Feature is degraded,
   not silently broken.
3. Never use xdotool. Never require root.

## 4. Component architecture

### Component diagram (ASCII)

```
+-----------------------------------------------------------------------------------+
|                                   PastelKeys                                      |
|                                                                                   |
|  +--------------------+      +---------------------+      +--------------------+  |
|  |      ui/           |      |     app/            |      |    system/         |  |
|  | KeyboardWindow     |<---->| Application         |<---->| TrayController     |  |
|  |  - KeyButton(s)    |      |  - wiring/lifecycle |      |  (KStatusNotifier) |  |
|  |  - layout/state    |      |  - single instance  |      +--------------------+  |
|  +---------+----------+      +----------+----------+      +--------------------+  |
|            |                            |                 | SingleInstance      |  |
|            | KeyAction                  |                 | AutostartManager    |  |
|            v                            v                 +--------------------+  |
|  +--------------------+      +---------------------+                               |
|  |    keyboard/       |      |     inject/         |                               |
|  | KeyboardState      |----->| IInputBackend       |<---------+                    |
|  | LayoutModel        |      |  + UinputBackend    |          |                    |
|  | KeyAction/KeyDef   |      |  + ClipboardInjector|          |                    |
|  +--------------------+      |  + EvdevCodes       |     +----+--------------+     |
|                              +----------+----------+     |   config/         |     |
|                                         |                | Settings          |     |
|                                         | write()        | (QSettings/KConfig)     |
|                                         v                +-------------------+     |
|                              +---------------------+      +-------------------+     |
|                              |   Linux kernel      |      |   window/         |     |
|                              | /dev/uinput -> evdev|      | PlacementManager  |     |
|                              | -> libinput/xkb     |      | LayerShellHelper  |     |
|                              | -> focused surface  |      +-------------------+     |
|                              +---------------------+                                |
+-----------------------------------------------------------------------------------+
```

### Data flow: "click key -> char appears in focused external app"

```
[User clicks KeyButton]
        |
        v
KeyboardWindow::keyActivated(KeyAction)   (Qt signal, mouse release inside button)
        |
        v
KeyboardController / KeyboardState::handleAction(KeyAction)
        |  - updates shift/caps/symbol state
        |  - resolves action -> InjectRequest (evdev key + modifiers, or text)
        |  - emits stateChanged() for UI repaint
        v
InputDispatcher::dispatch(InjectRequest)
        |
        +-- if representable by evdev keycodes:
        |       UinputBackend::sendKey(keycode, modifiers, pressRelease)
        |           write(INPUT_EVENT key) x N + SYN_REPORT to /dev/uinput fd
        |           (compositor/libinput/xkb translates to keysym/UTF-8 for focused app)
        |
        +-- if not representable / explicit text request:
                ClipboardInjector::injectText(QString)
                    1. snapshot clipboard (text/image/mime if possible)
                    2. set clipboard text
                    3. UinputBackend::sendShortcut(Ctrl+V)
                    4. delayed restore of previous clipboard (QTimer, ~150-250ms)
        |
        v
Kernel uinput -> evdev device -> libinput -> KWin/Wayland seat xkb state
        |
        v
Focused external application receives keyboard event
```

**Critical invariant:** PastelKeys window never has keyboard focus (KeyboardInteractivityNone).
The "focused external app" remains focused throughout the click.

## 5. Module / file layout

```
Pastelkeys/
  CMakeLists.txt
  cmake/
    FindOrWarn.cmake                    # optional dep helpers / feature summary
  docs/
    ARCHITECTURE.md                     # this document
  .opencode/
    studio/
      ARCHITECTURE.md                   # ADR log
  src/
    main.cpp                            # minimal: QApplication, app metadata, Application::run
    app/
      Application.h/.cpp                # composition root, lifecycle, wiring
    ui/
      KeyboardWindow.h/.cpp             # top-level frameless QWidget, owns layout/widgets
      KeyButton.h/.cpp                  # custom-painted key widget (QWidget/QAbstractButton)
      KeyboardView.h/.cpp               # arranges keys, handles resize/paint background
      StyleTokens.h                     # pastel palette, sizes, radii, fonts - constexpr/design tokens
    keyboard/
      KeyAction.h                       # value types: KeyAction, KeyType, Modifiers, LayerId
      KeyDefinition.h                   # static key descriptions / layout data structures
      KeyboardLayout.h/.cpp             # layout model (rows/keys per layer), pure data + lookup
      KeyboardState.h/.cpp              # shift/caps/symbol state machine; emits stateChanged
      KeyboardController.h/.cpp         # translates KeyAction + state -> InjectRequest
    inject/
      IInputBackend.h                   # abstract injection interface
      InjectRequest.h                   # value type: key event / text / shortcut
      UinputBackend.h/.cpp              # /dev/uinput implementation (Linux)
      EvdevCodes.h/.cpp                 # Qt::Key/modifier -> evdev code mapping tables
      ClipboardInjector.h/.cpp          # clipboard save/set/paste/restore fallback
      NullBackend.h/.cpp                # safe no-op backend when uinput unavailable
    window/
      LayerShellHelper.h/.cpp           # attach/configure LayerShellQt; availability probe
      PlacementManager.h/.cpp           # geometry calc, clamp, multi-monitor, drag persistence
    config/
      Settings.h/.cpp                   # QSettings wrapper, schema keys, defaults
    system/
      TrayController.h/.cpp             # KStatusNotifierItem, show/hide/quit actions
      SingleInstanceGuard.h/.cpp        # QLockFile/QLocalServer or KDBusService activation
      AutostartManager.h/.cpp           # XDG autostart .desktop management
  resources/
    icons/
      pastelkeys.svg
    pastelkeys.qrc                      # optional; prefer theme icon install for tray
  packaging/
    pastelkeys.desktop
    pastelkeys-autostart.desktop.in     # or generated
  tests/
    CMakeLists.txt
    keyboard/
      KeyboardStateTests.cpp
      KeyboardLayoutTests.cpp
    inject/
      EvdevCodesTests.cpp
      InjectRequestTests.cpp
    window/
      PlacementManagerTests.cpp
    config/
      SettingsTests.cpp
```

### Module responsibilities

| Module | Responsibility | Must NOT do |
|---|---|---|
| `app/Application` | Composition root; parse args; create services; wire signals; own lifetime | Business logic, direct uinput writes |
| `ui/KeyboardWindow` | Top-level window, show/hide animation (optional), drag handle, contains view | Key mapping, injection, persistence format details |
| `ui/KeyButton` | Paint key, hover/pressed/latched visuals, emit `activated(KeyAction)` on release | Know evdev codes or clipboard |
| `ui/KeyboardView` | Layout keys from `KeyboardLayout`, update visuals from `KeyboardState` | Injection |
| `keyboard/KeyboardState` | Pure state machine: shift/caps/symbol/layer transitions; query current layer/modifiers | IO, Qt widgets |
| `keyboard/KeyboardController` | Resolve `KeyAction`+state into `InjectRequest`; invoke backend/clipboard | Direct /dev/uinput access |
| `keyboard/KeyboardLayout` | Static/constructed layout definitions, key metadata, labels per state | Painting |
| `inject/IInputBackend` | Abstract capability + send interface; no Linux headers in public API | GUI |
| `inject/UinputBackend` | Open `/dev/uinput`, create virtual device, write evdev events, RAII cleanup | Clipboard, layout decisions |
| `inject/EvdevCodes` | Bidirectional-ish mapping data: Qt::Key/modifier -> Linux keycode; representability query | File IO, uinput |
| `inject/ClipboardInjector` | Save/restore clipboard, set text, trigger paste shortcut via backend | Key mapping |
| `window/LayerShellHelper` | Probe and configure LayerShellQt on a QWindow; report capability | Position persistence policy |
| `window/PlacementManager` | Compute default size/position (~1/8 screen), clamp to available geometry, per-screen persistence, drag updates | Direct layer-shell calls except through helper/callback |
| `config/Settings` | Typed accessors, defaults, schema version/migration hook | UI |
| `system/TrayController` | KStatusNotifierItem icon/menu; toggle visibility; quit | Window positioning |
| `system/SingleInstanceGuard` | Ensure one instance; pass activate/toggle message to primary | Application logic |
| `system/AutostartManager` | Create/remove XDG autostart desktop entry in user dir | System-wide changes |

## 6. Key interfaces (signatures)

> These are design signatures; implementation may add `noexcept`, `[[nodiscard]]`,
> or minor naming adjustments, but responsibilities and boundaries must remain.

### 6.1 Injection

```cpp
// inject/InjectRequest.h
namespace pastelkeys::inject {
enum class RequestType { KeyPressRelease, KeyDown, KeyUp, Text, Shortcut };
struct Modifiers { bool shift=false, ctrl=false, alt=false, meta=false; bool altGr=false; };
struct InjectRequest {
    RequestType type = RequestType::KeyPressRelease;
    quint32 evdevCode = 0;          // KEY_* for key requests
    Modifiers modifiers;            // applied around key/shortcut
    QString text;                   // for Text requests
};
}
```

```cpp
// inject/IInputBackend.h
namespace pastelkeys::inject {
class IInputBackend {
public:
    virtual ~IInputBackend() = default;
    virtual bool isAvailable() const = 0;          // can inject now
    virtual QString backendName() const = 0;        // "uinput", "null"
    virtual bool sendKey(quint32 evdevCode, Modifiers mods) = 0; // press+release
    virtual bool sendShortcut(quint32 evdevCode, Modifiers mods) = 0; // alias; explicit
    virtual bool sendText(const QString &text) = 0; // best-effort; may delegate
    virtual void sync() = 0;                       // SYN_REPORT if buffered
    virtual QString unavailableReason() const = 0;
};
}
```

```cpp
// inject/UinputBackend.h
class UinputBackend final : public IInputBackend {
public:
    explicit UinputBackend(QObject *parent = nullptr); // lazy device creation
    ~UinputBackend() override;                         // RAII: destroy device, close fd
    bool ensureDevice();                                // creates /dev/uinput device once
    bool isAvailable() const override;
    bool sendKey(quint32 evdevCode, Modifiers mods) override;
    bool sendText(const QString &text) override;        // uses EvdevCodes; falls back false for non-representable
    void sync() override;
private:
    int m_fd = -1;
    bool m_deviceCreated = false;
    bool writeEvent(quint16 type, quint16 code, qint32 value);
    bool writeSyn();
};
```

```cpp
// inject/EvdevCodes.h
namespace pastelkeys::inject {
struct KeyMapping { quint32 code = 0; bool needsShift = false; bool representable = false; };
class EvdevCodes {
public:
    static KeyMapping fromQtKey(int qtKey, Qt::KeyboardModifiers mods, const QString &text = {});
    static std::optional<quint32> modifierToEvdev(Qt::KeyboardModifier mod);
    static bool isRepresentableAsEvdev(const QString &text); // ASCII/layout-basic heuristic; honest
};
}
```

```cpp
// inject/ClipboardInjector.h
class ClipboardInjector : public QObject {
public:
    ClipboardInjector(IInputBackend *backend, QClipboard *clipboard, QObject *parent=nullptr);
    bool canInjectText() const;
    void injectText(const QString &text); // async-safe; restores clipboard after delay
private:
    void restoreClipboard();
    IInputBackend *m_backend;
    QClipboard *m_clipboard;
    QMimeData *m_saved = nullptr; // owned snapshot
    QTimer m_restoreTimer;
};
```

### 6.2 Keyboard state

```cpp
// core/Layout.h
enum class KeyType { Char, Backspace, Enter, Tab, Space, Escape,
                     Shift, Ctrl, Alt, Super, Caps, Hide, Spacer };
struct KeyDef {
    QString id;
    QString label;
    double units;
    KeyType type;
    QString base;
    QString shifted;
    bool isLetter;
    bool isModifier;
    bool isEnter;
};
```

```cpp
// core/KeyboardState.h — implemented as a pure, GUI-free state machine
class KeyboardState {
public:
    enum class ModifierState { Off, OneShot, Latched };
    enum class Modifier { Shift, Ctrl, Alt, Super };

    ModifierState shift() const;
    ModifierState ctrl() const;
    ModifierState alt() const;
    ModifierState super() const;
    bool caps() const;
    bool shiftActive() const;
    bool ctrlActive() const;
    bool altActive() const;
    bool superActive() const;
    bool anyModifierActive() const;
    bool lettersUpper() const;       // shiftActive() XOR caps()

    void tapModifier(Modifier);
    void tapShift(); void tapCtrl(); void tapAlt(); void tapSuper();
    void tapCaps();
    void consumeOneShot();           // called after a key press
    void resetModifiers();
    void setModifier(Modifier, ModifierState);
    void setCaps(bool);
};
```

### 6.3 Window/placement

```cpp
// window/LayerShellHelper.h
struct LayerShellResult { bool attached=false; QString reason; };
class LayerShellHelper {
public:
    static bool isLayerShellAvailable();
    static LayerShellResult attachAndConfigure(QWindow *window, const QRect &targetScreenGeom,
                                               const QMargins &margins);
    static void updateMargins(QWindow *window, const QMargins &margins);
};
```

```cpp
// window/PlacementManager.h
class PlacementManager : public QObject {
public:
    explicit PlacementManager(Settings *settings, QObject *parent=nullptr);
    QSize defaultSizeForScreen(const QScreen *screen) const; // ~1/8 area, aspect tuned
    QPoint defaultPositionForScreen(const QScreen *screen, const QSize &size) const;
    QRect clampedGeometry(const QRect &desired, const QScreen *screen) const;
    void saveGeometry(const QString &screenName, const QRect &geom);
    std::optional<QRect> restoreGeometry(const QString &screenName) const;
};
```

## 7. Keyboard state machine semantics

### Sticky modifiers (Shift, Ctrl, Alt, Super)

All four modifiers share one state machine:

- **Off**: no modifier is emitted.
- **One-shot (one tap)**: the modifier applies to the next key, then returns to
  Off. For character keys the modifier is applied to that character (so
  `Ctrl` + `c` is Ctrl+C); for control keys it wraps the key press.
- **Latched (second tap)**: the modifier stays active until tapped again.
- **Off (third tap)**: completes the `Off -> OneShot -> Latched -> Off` cycle.
- Visual: Off = normal; One-shot = terracotta fill + underline; Latched =
  terracotta fill + filled dot.
- Hiding the keyboard, switching layers and the tray "Reset modifiers" action
  clear every sticky modifier.

### Caps Lock

- Dedicated toggle key. Caps Lock affects letter keys only.
- Caps + Shift active = lowercase (standard keyboard behavior); the
  implementation uses `lettersUpper() = shiftActive() XOR caps()`.
- Caps Lock is session state, not persisted, and is preserved across layer
  changes and modifier resets.
- Caps Lock has its own visual language: a dusty-blue cap in both themes and a
  filled lock badge when active. Sticky Shift/Ctrl/Alt/Super use the terracotta
  accent with an underline (one-shot) or dot (latched). The distinct color and
  badge keep the two states readable even in monochrome or with color-vision
  deficiencies.

### Classic and special-character layouts

- Two five-row layouts share the same 15-unit row width and control columns.
- Classic: numbers on top, QWERTY below. Left column is `Esc`, `Tab`, `Caps`,
  `Shift`, `Ctrl`; the top row ends in `Backspace` and the home row ends in
  `Enter`.
- Symbols: reached with the `Sym` key and returned from with `ABC`. It exposes
  `~`, backtick, `|`, `• √ π ÷ × € £ ^ ° © ® ✓ ¢ § µ ¶ ¥` and comparison
  symbols `≤ ≥ ≠ ≈`, keeping Backspace, Enter, Tab, Esc, Caps and modifiers
  available.
- Shifted classic forms cover `! @ # $ % ^ & * ( ) _ + { } | : " < > ?`.
- The two control clusters mirror a physical keyboard: Ctrl/Super/Alt on the
  left, Alt/Super/Ctrl on the right, with Space between, then layout switch and
  Hide at the far right.
- Switching layouts resets sticky modifiers and preserves Caps.

### Interaction rules

| Event | Shift Off | Shift One-shot | Shift Latched | Caps |
|---|---|---:|---:|---|
| Letter key | lowercase | UPPER, consume shift->Off | UPPER | toggles case |
| Digit/punct key | normal | shifted symbol | shifted symbol | no effect |
| Shift tap | One-shot | Latched | Off | unchanged |
| Ctrl/Alt/Super tap | own cycle | own cycle | own cycle | unchanged |
| Caps tap | unchanged | unchanged | unchanged | toggle |
| Backspace/Enter/Space/Tab/Esc | action, consume one-shots | action, consume | action, keep latched | unchanged |
| Layout switch | switches, reset modifiers | switches, reset modifiers | switches, reset modifiers | preserved |
| Hide keyboard | reset modifiers | reset modifiers | reset modifiers | preserved |

## 8. Input injection details

### 8.1 UinputBackend

- Opens `/dev/uinput` `O_WRONLY | O_NONBLOCK`. If open fails, backend is
  unavailable; `unavailableReason()` includes errno string. No root escalation.
- Creates the virtual keyboard **eagerly during startup** (before the UI is
  shown), because KWin/udev need a short settle window before accepting the
  device:
  - `ioctl(UI_SET_EVBIT, EV_KEY)`, `UI_SET_EVBIT(EV_SYN)`.
  - Enable all KEY_* codes we may emit (0..255; the UI only emits a documented
    subset plus modifiers). Enabling a superset is cheap.
  - `uinput_setup` with name "PastelKeys Virtual Keyboard", bustype BUS_USB,
    vendor/product/version fixed constants.
  - `ioctl(UI_DEV_CREATE)`. Device destroyed in destructor with `UI_DEV_DESTROY`.
- Emits events via `write()` of `input_event` structs: key down/up + `SYN_REPORT`.
  Writing is non-blocking; on `EAGAIN`, briefly `poll(POLLOUT)` and retry rather
  than dropping an event and leaving a modifier unbalanced.
- Tracks every pressed key in `down_`; `releaseAll()` releases them, plus the
  four left modifiers as a safety net, before hide/reset/exit.
- **Threading:** all calls on GUI thread in v1. Writes are small and non-blocking.
  If profiling shows stalls, move to a dedicated `QThread` with queued requests;
  the `IInputBackend` interface allows this without changing callers.
- **Key press/release:** default sends press, SYN, release, SYN. A small delay is
  not normally needed; if specific apps drop events, add configurable micro-delay
  only behind evidence.

### 8.2 Evdev mapping strategy

`EvdevCodes` is a separate module (`inject/EvdevCodes.h/.cpp`) containing:

- A static `constexpr`/flat table mapping `Qt::Key` / ASCII char / named keys to
  Linux `KEY_*` codes and a `needsShift` flag where applicable.
- Modifier mapping: Shift->KEY_LEFTSHIFT, Ctrl->KEY_LEFTCTRL, Alt->KEY_LEFTALT,
  Meta->KEY_LEFTMETA, AltGr->KEY_RIGHTALT.
- `fromQtKey`/`fromText` lookup: O(1) for ASCII table, small switch/map for
  special keys. No giant inline table in headers; data lives in .cpp.
- **Representability rule:** a character is representable if it maps to a keycode
  in the US/base evdev table we target, or if it is in the explicit mapping table.
  This is intentionally conservative and honest. We do not claim full Unicode.

### 8.3 Unicode / clipboard fallback

**Problem:** uinput emits evdev keycodes; compositor maps them through the active
xkb keymap. Arbitrary Unicode cannot be reliably injected as keycodes.

**Strategy:**
1. **Primary (evdev):** use for keys with known evdev codes: letters A-Z, digits,
   punctuation present in mapping, Backspace/Enter/Tab/Space/arrows/modifiers.
   Case handled by Shift modifier / Caps state.
2. **Clipboard fallback (secondary):** for `sendText(QString)` where text is not
   representable as evdev sequence, or for explicit Unicode paste:
   - Snapshot clipboard: preserve text, HTML, image, and available MIME formats
     by copying `QMimeData` contents.
   - Set clipboard to target text.
   - Send Ctrl+V via UinputBackend.
   - Restore previous clipboard after delay (default 200 ms, configurable) via
     `QTimer::singleShot`. Restoration is best-effort; if user copies during the
     window, do not clobber newer clipboard content (compare ownership/timestamp
     heuristic; if uncertain, skip restore and log).
3. **Limitations (documented honestly):** clipboard fallback momentarily alters
   clipboard; some apps do not accept Ctrl+V; secure fields may block paste;
   rich clipboard restore is best-effort. The UI should not promise "any Unicode"
   without qualification.

`ClipboardInjector` lives in `inject/`; it depends on `IInputBackend` and
`QClipboard`, not on UI widgets.

## 9. Window, geometry, multi-monitor, DPI

- **Default size:** ~1/8 of target screen available area. Compute from
  `QScreen::availableGeometry()`; pick width/height with keyboard aspect ratio
  (e.g. width = available.width * 0.35 clamped, height derived from key rows).
  Minimum size enforced; maximum <= available geometry.
- **Default position:** bottom-right with margin (e.g. 24 px logical) inside
  available geometry.
- **Position persistence:** save per-screen identifier (screen name + geometry hash
  fallback) in Settings. On startup/show, restore if screen exists and geometry is
  valid; otherwise recompute default. Clamp to visible available geometry on every
  screen change.
- **Multi-monitor:** listen to `QGuiApplication::screenAdded/Removed` and
  `QScreen::availableGeometryChanged`. If current screen disappears, move to primary
  or active screen. `PlacementManager` owns policy; `LayerShellHelper` applies
  screen/margins.
- **DPI/scaling:** use Qt 6 high-DPI defaults (`Qt::AA_EnableHighDpiScaling` is
  default in Qt6; do not set obsolete attrs). All sizes in logical pixels / dp
  derived from font metrics and screen size; no hardcoded physical pixels except
  hairline borders where appropriate.
- **Resizing:** v1 supports drag-move by a small handle/grip area; resize optional
  (corner grip) — can be deferred if it complicates layer-shell sizing. Size
  persisted.
- **Dragging under layer-shell:** since normal window move is compositor-controlled,
  implement drag by tracking pointer delta in `mouseMoveEvent` and updating layer
  margins / widget size through `LayerShellHelper`. On fallback mode, use normal
  `QWidget::move()`.

## 10. Configuration & persistence

**Choice:** `QSettings` with INI format in
`$XDG_CONFIG_HOME/PastelKeys/PastelKeys.conf` (or Qt default app config location).
Rationale: simple, no KConfig runtime behavior surprises, adequate for small schema.
KConfig can be adopted later if KDE integration requires it; Settings wrapper
isolates the backend.

**Schema (keys):**

| Key | Type | Default | Notes |
|---|---|---:|---|
| `version` | int | 1 | schema migration |
| `window/screen` | string | "" | last screen name |
| `window/x`, `window/y`, `window/w`, `window/h` | int | -1 | logical geometry; -1 = compute default |
| `window/visibleOnStart` | bool | false | restore visibility |
| `behavior/doubleTapShiftMs` | int | 400 | |
| `behavior/clipboardRestoreMs` | int | 200 | |
| `behavior/autostart` | bool | false | mirrored with XDG file presence |
| `inject/backend` | string | "auto" | auto/uinput/null |
| `ui/scale` | double | 1.0 | user scale multiplier, clamped |

All reads go through `Settings` typed accessors with defaults and validation/clamping.

## 11. Single instance

**Choice:** `KDBusService` (KF6::DBusAddons) in `Unique` mode is preferred on KDE,
with `QLockFile` as a lightweight fallback if DBus service unavailable.

**Behavior:**
- Primary instance registers service `org.bigpickle.PastelKeys` (or app-appropriate
  reverse-DNS name) and listens for activation.
- Second launch: KDBusService emits `activateRequested`; primary toggles show/hide
  (or shows) and exits secondary with 0. Command-line `--toggle`, `--show`,
  `--hide` supported.
- Tray toggle and DBus activation use the same `Application::toggleVisibility()` path.

## 12. System integration

- **Tray:** `KStatusNotifierItem` (KF6::StatusNotifierItem). Icon from theme name
  `pastelkeys` with bundled SVG fallback. Menu: Show/Hide, Settings (future), Quit.
  Left click toggles visibility.
- **.desktop file:** `packaging/pastelkeys.desktop` with `Name`, `Exec`, `Icon`,
  `Categories=Utility;Accessibility;`, `Keywords`, `StartupNotify=false`.
- **Autostart:** XDG autostart entry in `~/.config/autostart/pastelkeys.desktop`.
  Managed by `AutostartManager`; never write system-wide files without explicit
  install step.
- **Icon install:** `cmake --install` installs SVG to
  `${KDE_INSTALL_FULL_ICONDIR}/hicolor/scalable/apps/pastelkeys.svg` when KDE
  install dirs available; fallback to
  `~/.local/share/icons/hicolor/scalable/apps/pastelkeys.svg` for user install.

## 13. Threading model and performance

- **GUI thread owns:** Qt widgets, state machine, settings, clipboard, DBus/tray.
- **uinput writes:** on GUI thread in v1, non-blocking fd, tiny payloads (few
  `input_event` structs per click). No polling loops, no busy waits.
- **Clipboard restore:** `QTimer::singleShot` on GUI thread.
- **Future:** if injection latency becomes measurable, introduce a small
  `InjectionWorker` QObject moved to QThread with a queued `dispatch(InjectRequest)`
  slot; interface remains the same.
- **Startup (<200ms goal):** lazy-create uinput device on first key press (or after
  window shown, off critical paint path); avoid heavy icon/theme scanning; keep
  layout model static/constexpr where possible; no QML engine.
- **Idle CPU (~0%):** no timers when idle; no polling; repaint only on state
  change/hover/press; layer-shell surface is passive.

## 14. Build system plan

### CMake

- CMake >= 3.20, C++20, `CMAKE_CXX_STANDARD_REQUIRED ON`, `CMAKE_EXPORT_COMPILE_COMMANDS ON`.
- Qt6 components: `Core Gui Widgets Svg DBus Test` (Test only for tests).
- KF6 components: `StatusNotifierItem DBusAddons` (required for full integration);
  `Config CoreAddons WindowSystem` optional/future. Prefer KF6::StatusNotifierItem,
  KF6::DBusAddons.
- LayerShellQt: `find_package(LayerShellQt QUIET)`; if found, link
  `LayerShellQt::Interface` and compile with `HAVE_LAYERSHELLQT`.
- Linux uinput headers: `<linux/uinput.h>` / `<linux/input.h>`; no external lib.

### Targets

```cmake
add_library(pastelkeys_core STATIC ...)   # keyboard, inject, config, window logic; no GUI widgets
add_executable(pastelkeys src/main.cpp src/app/... src/ui/... src/system/...)
target_link_libraries(pastelkeys PRIVATE pastelkeys_core Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Svg Qt6::DBus
    KF6::StatusNotifierItem KF6::DBusAddons)
if(TARGET LayerShellQt::Interface)
  target_link_libraries(pastelkeys PRIVATE LayerShellQt::Interface)
  target_compile_definitions(pastelkeys PRIVATE HAVE_LAYERSHELLQT=1)
endif()

enable_testing()
add_subdirectory(tests)
```

`pastelkeys_core` contains pure/testable logic: `KeyboardState`, `KeyboardLayout`,
`EvdevCodes`, `PlacementManager`, `Settings` schema/validation, `InjectRequest`.
It may link Qt6::Core/Gui (for QString/QRect/QSettings) but not Widgets.

### Install rules

- `install(TARGETS pastelkeys RUNTIME DESTINATION bin)`
- `install(FILES packaging/pastelkeys.desktop DESTINATION share/applications)`
- `install(FILES resources/icons/pastelkeys.svg DESTINATION share/icons/hicolor/scalable/apps)`
- Optional: autostart template not installed system-wide by default.

## 15. Testing hooks

| Area | Test type | Mechanism |
|---|---|---|
| Evdev mapping | Unit (QtTest/CTest) | `EvdevCodesTests` — known Qt::Key/text -> expected keycode/shift/representable |
| Keyboard state | Unit | `KeyboardStateTests` — shift/caps/layer transitions, one-shot consumption |
| Layout model | Unit | `KeyboardLayoutTests` — required keys present, layer switch actions valid |
| Placement clamp | Unit | `PlacementManagerTests` — default size ~1/8, clamping, screen change |
| Settings | Unit | `SettingsTests` — defaults, clamping, round-trip via temp QSettings path |
| Injection backend | Integration/manual | Mock `IInputBackend` for controller tests; real uinput smoke test behind opt-in env var |
| Focus behavior | Manual/smoke | Launch, focus editor, click keys, confirm focus remains in editor; verify with `qdbus`/KWin debug |
| Layer-shell attach | Manual/smoke | Run under Wayland; confirm `layer-shell` surface via compositor debug; fallback warning when unset |

Design rule: no test requires real `/dev/uinput` by default. Real injection tests are
opt-in (`PASTELKEYS_TEST_UINPUT=1`) and skipped otherwise.

## 16. Risks and mitigations

| Risk | Impact | Mitigation |
|---|---|---|
| Layer-shell attach timing (QWindow not native yet) | Keyboard not focus-preserving | Enforce `WA_NativeWindow` + `show()` + `windowHandle()` before attach; assert/log; retry once on expose |
| Compositor ignores Qt fallback hints without layer-shell | Focus stolen on non-KDE Wayland | Detect and warn loudly; document KDE Wayland as supported target; keep fallback best-effort |
| uinput unavailable / permission denied | No injection | `NullBackend` + clear UI/tray warning; document udev uaccess; never escalate privileges |
| Evdev mapping mismatch with active xkb layout | Wrong chars typed | Document US/base assumption; v1 targets standard layout; future: xkb-aware mapping or input-method path if available |
| Clipboard fallback races / data loss | User clipboard clobbered | Snapshot MIME data; delayed restore; skip restore if clipboard changed; document limitation |
| KWin/LayerShell behavior changes across versions | Placement/focus regressions | Isolate in `LayerShellHelper`; smoke-test on target version; feature-detect, not version-hardcode where possible |
| Startup latency from KF6/Qt plugin loading | Miss <200ms goal | Measure; lazy init uinput; avoid unnecessary KF6 modules; keep static layout |
| Multi-monitor/screen removal | Window lost/offscreen | `screenRemoved` handler; clamp geometry; `closeOnDismissed(false)` |

## 17. Security / safety notes

- No root, no setuid, no system-wide udev rule installation by the app. The app
  detects capabilities and degrades with actionable messages.
- Opens `/dev/uinput` only when needed; closes on destruction (RAII).
- No network access. No secrets. No command execution from untrusted input.
- Clipboard restore handles only data already in user's clipboard; does not log
  clipboard contents.
- `.desktop`/autostart writes limited to user XDG dirs.

## 18. Implementation order (recommended)

1. `pastelkeys_core` skeleton: Settings, EvdevCodes, KeyboardState, LayoutModel — unit tested.
2. UinputBackend + NullBackend + manual smoke.
3. Minimal KeyboardWindow + KeyButton + LayerShellHelper — verify focus preservation.
4. Controller wiring: click -> state -> inject.
5. PlacementManager + persistence + multi-monitor.
6. Tray, single-instance, autostart, desktop file.
7. ClipboardInjector + Unicode fallback.
8. Polish, tests, docs, packaging.

This order de-risks the two hardest constraints first: focus preservation and uinput injection.
