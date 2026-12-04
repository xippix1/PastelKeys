# Contributing

## Build and test

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
./build/pastelkeys --self-check
```

The self-check must report `platform=wayland`, `layer_shell=yes` and
`uinput_ready=yes` for an end-to-end-capable session. Unit tests do not require
a Wayland session or `/dev/uinput`.

## Code style

- C++20, Qt 6 and KF6.
- Follow the existing file layout: pure logic in `src/core`, injection in
  `src/inject`, widgets in `src/ui`, desktop integration in `src/system`.
- Keep user-visible strings in `QStringLiteral`.
- Prefer explicit error handling; do not silently ignore failed injection or
  file operations.
- Add comments only where the reason is not obvious from the code.
- Run the build with `-Wall -Wextra -Wpedantic` (enabled by CMake) and keep it
  warning-clean.

## Tests

- Layout and state changes: extend `tests/tst_layout.cpp` / `tst_state.cpp`.
- Evdev mapping: extend `tests/tst_mapping.cpp`.
- Placement/geometry: extend `tests/tst_placement.cpp`.
- Persistence: extend `tests/tst_settings.cpp`.

Tests use `QStandardPaths::setTestModeEnabled(true)` and must not touch the
real user configuration or clipboard.

## Commits and pull requests

- Keep commits focused and describe the why, not only the what.
- Do not commit build outputs, local studio notes or generated packages.
- For UI changes, include a screenshot and mention the tested Plasma/Wayland
  versions.
- By contributing you agree that your changes are licensed under the MIT
  license in `LICENSE`.
