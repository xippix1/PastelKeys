# Changelog

All notable changes to PastelKeys are documented here.
The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/)
and the project uses [Semantic Versioning](https://semver.org/).

## [1.0.0] - 2026-12-04

### Added

- Floating LayerShellQt keyboard that does not steal keyboard focus.
- Virtual-keyboard injection through `/dev/uinput`.
- Classic five-row QWERTY layout with an always-visible number row and aligned 15-unit rows.
- Secondary special-character layout with `~`, backtick, `|`, currency, math and comparison symbols, reached with `Sym`/`ABC`.
- Sticky Shift, Ctrl, Alt and Super modifiers with one-shot/latched states.
- Caps Lock with Shift/Caps XOR letter behaviour and a distinct dusty-blue active style.
- `Esc` on the top-left of the classic layout.
- Unicode clipboard-paste fallback with clipboard restore.
- Tray menu: theme, size presets, move to screen, autostart, paste chord,
  reset modifiers, reset position and about.
- Persistent geometry, screen, theme and paste-chord settings.
- Drag-to-move, resize grip and multi-monitor support.
- Desktop file, vector icon, generated hicolor PNGs, udev rule,
  modules-load configuration and Arch `PKGBUILD`.
- Unit tests for layout, evdev mapping, placement, state and settings.
- `--version` and `--self-check` command-line options.

### Fixed

- Resource paths now match the qrc prefix and load the 256 px icon correctly.
- Default size and minimum size are defined in one place and no longer drift
  between settings, placement and the palette.
- `UinputBackend` now tracks held keys and releases all synthetic modifiers on
  hide, reset and exit.
- Sticky modifiers are cleared when the keyboard is hidden or the layer changes.

[1.0.0]: https://github.com/xippix1/PastelKeys/releases/tag/v1.0.0
