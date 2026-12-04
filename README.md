# PastelKeys

A floating, pastel on-screen keyboard for **KDE Plasma 6 on Wayland**.

PastelKeys stays above your windows as a LayerShell surface, never steals keyboard focus, and types into the active application using a virtual keyboard created through `/dev/uinput`. Non-ASCII characters fall back to clipboard paste.

## What it does

- Shows a floating keyboard anchored near the bottom-right of your screen
- Types into any focused Wayland/XWayland app without taking focus
- Supports letters, numbers, symbols, and common control keys
- Includes sticky **Shift**, **Ctrl**, **Alt**, and **Super** keys (like Shift)
- Supports **Caps Lock**, with a separate dusty-blue active style and lock badge so it is clearly different from Shift
- Uses a Unicode clipboard fallback when a character is not representable by evdev
- Lives in the system tray with quick controls for theme, size, screen, and autostart

## Sticky modifiers

The modifier keys work the same way as Shift:

- **Tap once**: one-shot for the next key only  
  Example: tap **Ctrl**, then tap **P** sends `Ctrl+P`
- **Tap twice**: latched until tapped again
- **Tap three times**: off

This applies to:

- **Shift**
- **Ctrl**
- **Alt**
- **Super**

Sticky modifiers are cleared when the keyboard is hidden, when you switch layouts, or when you use **Reset modifiers** from the tray menu.

## Keyboard layout

PastelKeys has two five-row layouts. The **Sym** key on the bottom row opens the
special-character layout, and **ABC** returns to the classic layout.

Classic QWERTY:

```text
Esc  1 2 3 4 5 6 7 8 9 0 - =        Backspace
Tab   q w e r t y u i o p [ ] \
Caps   a s d f g h j k l ; '         Enter
Shift   z x c v b n m , . /          Shift
Ctrl Super Alt    Space    Alt Super Ctrl Sym Hide
```

Special characters:

```text
Esc  ~ ` | • √ π ÷ × € £ ^ °        Backspace
Tab  = + % © ® ✓ ¢ § µ ¶ ¥ \ /
Caps  { } < > ≤ ≥ ≠ ≈ [ ] ?          Enter
Shift  ; : ' " , . ! @ # $           Shift
Ctrl Super Alt    Space    Alt Super Ctrl ABC Hide
```

Numbers are always on the classic top row. Shifted symbols such as `!`, `@`, `#`,
`{`, `}`, `|`, `:`, `"`, `<`, `>`, and `?` are produced with Shift.

**Super** is the Windows/Logo/Command key. On KDE it is commonly used for
launcher and compositor shortcuts such as `Super+Space`.

## Tray controls

From the tray menu you can:

- Show or hide the keyboard
- Switch theme: Follow system, Light, or Dark
- Choose a size preset
- Move the keyboard to another screen
- Enable or disable Start at login
- Choose Unicode paste chord: `Ctrl+V` or `Ctrl+Shift+V`
- Reset modifiers
- Reset position
- Quit

## Requirements

- KDE Plasma 6 on **Wayland**
- Qt 6
- LayerShellQt
- KF6 StatusNotifierItem / DBusAddons / GuiAddons
- Access to `/dev/uinput`

## Build

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

Run:

```bash
./build/pastelkeys
```

Check the runtime environment:

```bash
./build/pastelkeys --self-check
```

## Install

```bash
sudo cmake --install build
```

Install the uinput permission rule:

```bash
sudo install -Dm644 packaging/99-pastelkeys.rules /usr/lib/udev/rules.d/99-pastelkeys.rules
sudo install -Dm644 packaging/modules-load.d/uinput.conf /usr/lib/modules-load.d/uinput.conf
sudo udevadm control --reload-rules
sudo udevadm trigger --subsystem-match=misc --sysname-match=uinput
```

Then log out and back in if your session does not pick up the new ACL immediately.

## Usage notes

- **Hide**: use the bottom-right `⌄` key or the tray menu
- **Move**: drag the handle near the top of the keyboard
- **Resize**: drag the bottom-right grip
- **Unicode text**: characters not directly supported by evdev are sent through clipboard paste
- **Ctrl/Alt/Super combos**: tap the modifier once, then tap the key you want

Example:

- Tap **Ctrl**, tap **P** → sends `Ctrl+P`
- Tap **Alt**, tap **Tab** → sends `Alt+Tab`

## License

This project is licensed under the **MIT License**. See [LICENSE](LICENSE).
