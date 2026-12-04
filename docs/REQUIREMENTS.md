# PastelKeys — Requirements and Acceptance Criteria

Status: **Draft for architecture gate (G1).** Nothing in this document has been
implemented or tested. All acceptance criteria are written to be executed and
evidenced; none may be marked passed without a recorded command or observation.

Requirement priorities use MoSCoW: **M** = must (blocks v1), **S** = should
(target v1, may be waived by CTO), **C** = could (future).

Environment under test is the verified setup in `.opencode/studio/PROJECT.md`
§2. Rows that cannot be hardware-verified there are marked **[HW-DEFERRED]** and
must be covered by design review plus unit/simulated tests, then verified on
real hardware before claiming completion.

---

## 1. Functional requirements

### FR-1 — Floating keyboard presentation (M)

The app shows a decorated-free floating keyboard anchored to the bottom-right of
the chosen output, above normal windows, occupying roughly 1/8 of the screen at
the default size.

- **AC-1.1** *Given* a 2560x1440 scale-1 output, *when* PastelKeys launches with
  default settings, *then* the visible surface is anchored to the bottom-right
  with a 16–32 px margin, has no window decoration, and its area is between
  1/10 and 1/6 of the output area (default target ≈1/8, e.g. 900x520 at
  2560x1440).
- **AC-1.2** *Given* a maximized Kate window covering the bottom-right region,
  *when* PastelKeys is shown, *then* the keyboard is fully visible above the
  Kate surface.
- **AC-1.3** *Given* PastelKeys is running, *when* the user inspects the window,
  *then* it has no titlebar, resize chrome, or compositor-drawn border.
- **AC-1.4** *Given* Brave is focused with a caret in the address bar, *when*
  PastelKeys launches or is shown from the tray, *then* Brave remains the active
  window (see FR-2).

### FR-2 — Type into the focused external app without stealing focus (M, critical)

Clicking PastelKeys must not move keyboard focus away from the external app. Key
events are injected through `/dev/uinput` and delivered by the compositor to the
focused surface.

- **AC-2.1 (primary)** *Given* Brave is focused and its address bar has a caret,
  *when* the user clicks the on-screen `a` key, *then* `a` appears in the Brave
  address bar and the caret remains in that field.
- **AC-2.2** *Given* the same setup, *when* the user clicks a key and then types
  on the physical keyboard, *then* the physical keystrokes also go to Brave
  (the external app never lost keyboard focus).
- **AC-2.3** *Given* Kate is focused, *when* the user clicks empty space between
  keys, *then* Kate remains active and no key is injected.
- **AC-2.4** *Given* the keyboard is hidden, *when* it is shown from the tray,
  *then* the previously focused app remains active.
- **AC-2.5** *Given* no external app is focused (desktop focused), *when* the
  user taps keys, *then* the app does not crash, does not retain stuck modifiers,
  and keys have no visible effect.
- **AC-2.6 (static)** *Given* the source tree, *when* it is searched for
  `activateWindow`, `raise`, `requestActivate`, and keyboard grabs, *then* none
  are used on the keyboard surface (code review evidence).

**Design constraint:** layer-shell surface with keyboard interactivity `None`,
`Qt::WindowDoesNotAcceptFocus`, and `WA_ShowWithoutActivating`. Must be proven by
spike T-01 before implementation (G1).

### FR-3 — Classic keyboard layout (M)

The keyboard provides a classic five-row QWERTY layout: a number row on top,
letters below, a left-hand control column, and Backspace/Enter on the right. A
second five-row layout exposes special characters and is reached from the Sym
key; ABC returns to the classic layout.

- **AC-3.1** *Given* a focused text field, *when* each of `A–Z` is tapped, *then*
  the corresponding lowercase letter is inserted.
- **AC-3.2** *Given* the top row, *when* `0–9`, `-`, `=` are tapped
  (unshifted), *then* those characters are inserted.
- **AC-3.3** *Given* the main layout, *when* each punctuation key
  `[`, `]`, `\`, `;`, `'`, `,`, `.`, `/` is tapped, *then* the corresponding
  character is inserted.
- **AC-3.4** *Given* the layout with Shift active (OneShot or Latched), *when*
  number and punctuation keys are tapped, *then* the shifted forms are inserted:
  `! @ # $ % ^ & * ( ) _ + { } | : " < > ?`.
- **AC-3.5** The left column is, from top to bottom: `Esc`, `Tab`, `Caps`,
  `Shift`, `Ctrl`.
- **AC-3.6** The top row ends with `Backspace`, and the home row ends with
  `Enter`.
- **AC-3.7** *Given* the keyboard, *when* Backspace, Space, Enter, Tab, and Esc
  are tapped, *then* each performs exactly one corresponding action in the
  focused app.
- **AC-3.8** *Given* the classic layout, *when* `Sym` is tapped, *then* the
  special-character layout opens; *when* `ABC` is tapped, *then* the classic
  layout returns.
- **AC-3.9** The special-character layout includes at minimum:
  ``~ ` | • √ π ÷ × € £ ^ ° © ® ✓ ¢ § µ ¶ ¥ ≤ ≥ ≠ ≈``. The number row
  remains visible on the classic layout.
- **AC-3.10** *Given* any Shift/Ctrl/Alt/Super state, *when* the layout is
  switched, *then* sticky modifiers reset to Off and Caps is preserved.

### FR-4 — Modifiers and sticky behavior (M)

Shift follows ADR-010's cycle `Off → OneShot → Latched → Off`. Ctrl, Alt, and
Super are one-shot modifiers. Caps Lock is a separate persistent toggle
(session-only). Modifiers are visually obvious, and OneShot vs Latched Shift are
distinguishable.

- **AC-4.1** *Given* Shift is off, *when* Shift is tapped once then `a` is
  tapped, *then* `A` is inserted and Shift returns to Off immediately after
  (one-shot consumed).
- **AC-4.2** *Given* Shift is OneShot, *when* Shift is tapped again within the
  configured double-tap window (default 400 ms), *then* Shift becomes Latched,
  shows a lock indicator distinct from the OneShot highlight, and stays active
  across letters until Shift is tapped again (→ Off).
- **AC-4.3** *Given* Ctrl is one-shot, *when* `a` is tapped in Kate, *then*
  Select-All occurs and Ctrl clears afterward.
- **AC-4.4** *Given* Alt or Super is latched, *when* a key is tapped, *then* the
  modifier is released after injection and is not stuck.
- **AC-4.5** *Given* any latched modifier (Shift/Ctrl/Alt/Super), *when* the
  keyboard is hidden or the app quits, *then* all of them are released before
  the device is closed. Caps Lock is a persistent lock, not a latched modifier,
  and follows FR-5.6.
- **AC-4.6** *Given* the UI, *when* a modifier is active, *then* its keycap has a
  distinct latched style (per T-07 state table), not merely a color change that
  is indistinguishable from hover.
- **AC-4.7** *Given* a Ctrl/Alt/Super chord that KWin reserves as a compositor
  shortcut, *when* injected, *then* the compositor may consume it instead of the
  target app; this limitation is documented and must not be reported as a bug in
  key injection.

### FR-5 — Shift + Caps Lock interaction (M)

Letter case follows the physical-keyboard rule: a letter is uppercase iff
exactly one of Shift or Caps Lock is active, i.e. `shift XOR caps`. "Shift
active" means either OneShot or Latched (ADR-010).

- **AC-5.1** Caps off, Shift off → `a`.
- **AC-5.2** Caps on, Shift off → `A`.
- **AC-5.3** Caps off, Shift OneShot → `A`; OneShot clears after the key.
- **AC-5.4** Caps on, Shift OneShot → `a`; OneShot clears, Caps stays on. Caps
  on + Shift Latched → `a` for every letter until Shift is toggled off.
- **AC-5.5** Caps Lock does not change number or punctuation output (Caps on +
  `1` → `1`, not `!`; shifted symbols still require Shift).
- **AC-5.6** The Caps indicator remains visibly on across multiple letters and
  across hide/show, until toggled off or the app quits. Caps is session-only and
  is not restored from config after a restart (ADR-010).
- **AC-5.7 (known limitation)** If the compositor/physical Caps state changes
  while PastelKeys is open and T-02 does not prove LED synchronization, output
  may differ from the visual indicator. This must be documented in the README;
  a tray "Reset modifiers" action plus hide/show clearing Shift/Ctrl/Alt is the
  minimum mitigation. Caps is never silently cleared on hide.

### FR-6 — Hide / show / quit / tray (M)

- **AC-6.1** *Given* the app is visible, *when* the hide control or tray toggle
  is used, *then* the surface is hidden, all latched modifiers are released, and
  no stuck key remains.
- **AC-6.2** *Given* hidden, *when* show is invoked from the tray, *then* the
  surface reappears with the same size, screen, and anchor, and focus stays with
  the external app.
- **AC-6.3** *Given* the app is running, *when* the tray icon is opened, *then*
  a menu offers Show/Hide, Settings (size/monitor/paste chord), Autostart
  toggle, and Quit.
- **AC-6.4** *Given* Quit is chosen, *when* the process exits, *then* the uinput
  device is destroyed (no longer listed in `/proc/bus/input/devices`) and the
  process exits within 2 s.
- **AC-6.5** "Minimize" is implemented as hide-to-tray and must be labeled as
  such; no compositor iconify is expected.

### FR-7 — Resize and persistence (M for presets; S for drag-resize)

- **AC-7.1** *Given* the keyboard, *when* the user chooses Small/Medium/Large,
  *then* the geometry changes within 200 ms and stays bottom-right anchored.
- **AC-7.2** *Given* a non-default size, *when* the app restarts, *then* the
  same size and anchor margin are restored.
- **AC-7.3** *Given* a size larger than the output, *when* applied, *then* it is
  clamped to fit with margins; the app never renders off-screen.
- **AC-7.4 (S)** If drag-resize is implemented, dragging the handle resizes
  smoothly, persists the result, and never steals keyboard focus.

### FR-8 — Multi-monitor and display scaling (M, [HW-DEFERRED] where noted)

- **AC-8.1** *Given* two outputs `[HW-DEFERRED]`, *when* output B is selected in
  Settings, *then* the keyboard anchors bottom-right of B and the choice
  survives restart (persisted by connector name).
- **AC-8.2** *Given* a saved connector that is currently absent, *when* the app
  starts, *then* it falls back to the primary output without crashing and logs a
  non-fatal warning.
- **AC-8.3** *Given* the output scale changes 1→2 *[HW-DEFERRED]*, *when* the
  surface is shown, *then* the keyboard remains correctly sized relative to the
  screen and SVG/text render crisply (no bitmap upscale blur).
- **AC-8.4** *Given* a resolution change smaller than the current geometry,
  *when* it occurs, *then* the geometry is clamped and remains usable.
- **AC-8.5** The default scale-1 run on DP-2 renders crisply with correct
  physical size (hardware-verifiable here).

### FR-9 — Launcher, autostart, single instance (M)

- **AC-9.1** *Given* the installed package, *when* the user launches PastelKeys
  from the application menu, *then* it starts and shows the tray icon.
- **AC-9.2** *Given* autostart is disabled (default), *when* the user toggles it
  on, *then* `~/.config/autostart/pastelkeys.desktop` is created and valid;
  toggling off removes it. No root is required and nothing is enabled silently.
- **AC-9.3** *Given* the app is already running, *when* it is launched again,
  *then* the existing instance is shown, the second process exits, and no second
  uinput device is created.
- **AC-9.4** *Given* autostart is enabled and the app is already running at
  login, *when* the autostart entry fires, *then* no duplicate instance appears.
- **AC-9.5** *Given* the D-Bus session is unavailable, *when* a second instance
  launches, *then* the `QLockFile` fallback prevents a duplicate uinput device
  and reports that rich activation is unavailable (ADR-006).

### FR-10 — Unicode insertion (M for arbitrary codepoint via fallback; C for emoji panel)

The keyboard provides a Unicode entry control (hex codepoint, accessible from
Settings or a dedicated key) so arbitrary characters are reachable without a
physical keyboard.

- **AC-10.1** *Given* a Unicode entry field accepting a hex codepoint, *when* the
  user enters `00E9` and confirms, *then* `é` is inserted into the focused app
  via clipboard fallback.
- **AC-10.2** *Given* invalid or non-printable input, *when* confirmed, *then*
  the app shows an error, injects nothing, and does not modify the clipboard.
- **AC-10.3** *Given* a terminal whose paste chord is configured to
  Ctrl+Shift+V, *when* Unicode fallback runs, *then* the character is inserted;
  with the default Ctrl+V, failure must be graceful and documented (no clipboard
  corruption, no stuck Ctrl/Shift/V keys).
- **AC-10.4 (C)** An emoji/intl panel, if implemented, inserts via the same
  fallback path and obeys FR-11.
- **AC-10.5** All ASCII (FR-3) uses direct uinput keycodes and never touches the
  clipboard.
- **AC-10.6** The paste chord used by fallback is a persisted setting (default
  Ctrl+V, e.g. Ctrl+Shift+V for terminals) if Q7/ADR-004 resolves in favour of
  terminal support; otherwise the terminal-Unicode limitation is explicitly
  documented and tested as out of scope.

### FR-11 — Clipboard preservation (M)

The clipboard fallback saves the user's clipboard, injects the paste, and
restores the saved content only when it is safe to do so.

- **AC-11.1** *Given* the text clipboard is `hello`, *when* a Unicode character
  is inserted via fallback, *then* after completion the text clipboard is
  `hello` again.
- **AC-11.2** *Given* the user copies `new` while the fallback paste is in
  flight, *when* restore runs, *then* `new` is not overwritten (compare-before-
  restore; restore only if the clipboard still equals the injected text).
- **AC-11.3** *Given* the clipboard holds a non-text format (e.g. an image),
  *when* fallback runs, *then* the app does not crash and either preserves it or
  records a documented best-effort limitation. Text preservation has priority.
- **AC-11.4** Clipboard contents are never written to disk, config, logs, or
  network.
- **AC-11.5** A configurable paste chord is persisted and used by fallback.

### FR-12 — Performance (M, validated by T-22)

- **AC-12.1** Launch-to-interactive ≤ 300 ms, median of 5 runs on the verified
  machine, with ≤ 200 ms as the stretch target (ADR-001). A worse measured result
  requires an explicit CTO decision, not a silent metric change.
- **AC-12.2** Idle CPU < 0.5% over 60 s while visible and untouched.
- **AC-12.3** RSS < 120 MB while visible at default size.
- **AC-12.4** Key-to-character latency < 30 ms typical, measured by
  instrumented timestamps.
- **AC-12.5** 30-minute soak shows no monotonic RSS growth beyond a documented
  tolerance and no leaked uinput devices.

### FR-13 — Visual design and contrast (M)

- **AC-13.1** Palette is pastel/earthy per T-07 tokens; no default-Qt grey theme
  ships.
- **AC-13.2** Normal, hover, pressed, latched, disabled, and error states are
  visually distinct; latched is distinguishable from hover without color alone
  (shape/border/indicator).
- **AC-13.3** Text contrast ≥ 4.5:1 for body text and ≥ 3:1 for large text,
  computed from the shipped tokens.
- **AC-13.4** SVG keycaps remain crisp at devicePixelRatio 1 and 2.

### FR-14 — Hit targets and legibility (M/S)

- **AC-14.1** At the Medium (default) preset, every keycap is ≥ 32x32 CSS px and
  labels are legible at the default screen distance.
- **AC-14.2 (S)** At the Large preset, primary keys are ≥ 44x44 CSS px to support
  touch/pen use.

### FR-15 — Error handling and recovery (M)

- **AC-15.1** *Given* `/dev/uinput` is missing or permission is denied, *when*
  the app starts or tries to type, *then* it shows an actionable tray
  notification, keeps the UI usable, attempts no injection, and does not crash.
- **AC-15.2** *Given* a corrupt or out-of-range config value, *when* the app
  starts, *then* it falls back to defaults, preserves the bad file for
  inspection, and does not crash.
- **AC-15.3** *Given* the app receives `SIGTERM` or quits normally, *then* it
  releases all keys, destroys the device, and exits cleanly.
- **AC-15.4** *Given* the session locks, *when* the lock engages, *then* the
  keyboard hides and never appears over the lock screen; it returns on unlock
  only if it was visible before.

### FR-16 — Privacy (M)

- **AC-16.1** No typed characters, clipboard contents, or window titles are
  logged or persisted.
- **AC-16.2** The application opens no network sockets.
- **AC-16.3** Logs contain only lifecycle/diagnostic events and are bounded in
  size.

---

## 2. Non-functional requirements

### NFR-1 — Platform compatibility (M)

- **AC-N1.1** Builds against Qt 6.12.1, KF6 6.32, LayerShellQt 6.8.3 on the
  verified Arch-based system with CMake and Ninja.
- **AC-N1.2** On an X11 session, the app exits with a clear message that only
  Wayland is supported (no partial/broken startup). ADR-002 mentions X11-only
  focus hints; those are defense-in-depth, not an accepted X11 product scope.
  Non-layer-shell Wayland may run degraded with a warning, but is not a
  supported target (Q8).
- **AC-N1.3** No runtime dependency on ydotool, wtype, wl-clipboard, xdotool, or
  the unavailable virtual-keyboard protocols.

### NFR-2 — Reliability (M)

- **AC-N2.1** 1,000 randomized key/modifier operations produce exactly the
  expected character stream and leave zero stuck modifiers (automated test).
- **AC-N2.2** Process kill (`SIGKILL`) leaves no usable stuck virtual device;
  next launch creates a fresh device.
- **AC-N2.3** All uinput writes handle short writes/EINTR and surface errors.

### NFR-3 — Security and least privilege (M)

- **AC-N3.1** No setuid/setgid binaries, no root daemon, no capability
  escalation; only file access to `/dev/uinput`.
- **AC-N3.2** Config parsing is bounded and validates types/ranges before use.
- **AC-N3.3** Autostart and settings changes are user-scoped only.
- **AC-N3.4** Security review (T-21) finds no open critical/high issue.

### NFR-4 — Maintainability (M)

- **AC-N4.1** Module boundaries per PROJECT.md §7 are respected; no circular
  dependencies introduced without an ADR.
- **AC-N4.2** Unit tests cover key mapping, Shift/Caps XOR, modifier lifecycle,
  config validation, and clipboard restore policy.
- **AC-N4.3** Build has no new compiler warnings in project sources; warnings are
  not globally disabled to hide defects.

### NFR-5 — Packaging and install (M)

- **AC-N5.1** `makepkg -si` succeeds on CachyOS and installs binary, desktop
  file, icon, and udev rule in standard paths.
- **AC-N5.2** After install and the documented udev/relogin step, `/dev/uinput`
  is accessible without `sudo` for the desktop user.
- **AC-N5.3** Uninstall removes packaged files and leaves user config untouched
  unless the user opts to remove it.

### NFR-6 — Build and test reproducibility (M)

- **AC-N6.1** Clean out-of-source build works from a fresh clone with documented
  commands.
- **AC-N6.2** `ctest` (or the documented test command) runs the full suite and
  reports results without requiring a display for unit tests (integration tests
  may require the Wayland session and say so).

### NFR-7 — Startup ordering and idempotency (M)

- **AC-N7.1** Autostart, manual launch, and tray "Show" are idempotent; no
  duplicated devices, windows, or tray icons.

### NFR-8 — Documentation (M)

- **AC-N8.1** A new user can install, grant uinput access, launch, and type into
  an external app using only `README.md`.
- **AC-N8.2** Known limitations (Unicode/clipboard, terminal paste chords,
  non-US layouts, X11, scale/multi-monitor verification status) are documented
  exactly as tested, with no overclaiming.

---

## 3. Edge cases and required behavior

| ID | Situation | Required behavior | Test |
|---|---|---|---|
| E-1 | Caps on + Shift on + letter | Lowercase (XOR); Shift clears, Caps stays | AC-5.4 |
| E-2 | Caps on + digit/punctuation | Unchanged output | AC-5.5 |
| E-3 | Classic layout + Shift | Shifted symbol variant from FR-3 set | AC-3.4 |
| E-4 | Latched modifier then hide | Release all; no stuck key | AC-4.5/6.1 |
| E-5 | Quit while modifier latched | Release all, destroy device | AC-6.4/15.3 |
| E-6 | Physical Caps changes while open | Documented desync unless T-02 proves sync; no crash | FR-5.7, T-02 |
| E-7 | No focused app | No-op, no crash, no stuck modifiers | AC-2.5 |
| E-8 | Focus changes between press and release | Both events still emitted; no stuck key; character may land in new app (documented) | stress test |
| E-9 | Rapid repeated taps | Events ordered, none lost or duplicated | AC-N2.1 |
| E-10 | Unicode fallback in terminal | Configurable paste chord; default failure is graceful and documented | AC-10.3 |
| E-11 | Clipboard holds non-text | Best effort, no crash, text priority | AC-11.3 |
| E-12 | Clipboard changed during fallback | Do not clobber newer content | AC-11.2 |
| E-13 | Saved monitor unplugged | Fall back to primary, warn, no crash | AC-8.2 |
| E-14 | Scale changes while visible | Re-layout crisp | AC-8.3 [HW-DEFERRED] |
| E-15 | Missing/denied `/dev/uinput` | Actionable notification, UI usable, no injection, retry on show | AC-15.1 |
| E-16 | Corrupt config | Defaults, preserve bad file, no crash | AC-15.2 |
| E-17 | Second instance | Show existing, exit second, one device | AC-9.3 |
| E-18 | Session lock | Hide; never over lock screen; restore on unlock if previously visible | AC-15.4 |
| E-19 | Resolution shrinks below geometry | Clamp, remain usable | AC-8.4 |
| E-20 | Degenerate scale/geometry (0, huge) | Clamp to safe minimums; no divide-by-zero | unit test |
| E-21 | Autostart + already running | No duplicate | AC-9.4 |
| E-22 | Non-US compositor layout | Characters may differ from keycaps; documented as unsupported v1 | docs review |
| E-23 | Long-press on a key | No unintended repeat or stuck key; repeat is optional and off by default | stress test |
| E-24 | Unicode invalid/non-printable | Error, no injection, clipboard untouched | AC-10.2 |
| E-25 | Very fast hide/show during injection | Injection completes or aborts atomically; release-all guaranteed | stress test |

---

## 4. Keymap reference (US QWERTY assumption)

Direct uinput keycodes: `A–Z`, `0–9`, and
`` ` - = [ ] \ ; ' , . / `` plus `SPACE`, `ENTER`, `TAB`, `BACKSPACE`, `ESC`,
`LEFTSHIFT`, `CAPSLOCK`, `LEFTCTRL`, `LEFTALT`, `LEFTMETA`.

Shifted pairs for direct keys:

| Base | Shifted | Base | Shifted |
|---|---|---|---|
| `` ` `` | `~` | `-` | `_` |
| `1` | `!` | `=` | `+` |
| `2` | `@` | `[` | `{` |
| `3` | `#` | `]` | `}` |
| `4` | `$` | `\` | `\|` |
| `5` | `%` | `;` | `:` |
| `6` | `^` | `'` | `"` |
| `7` | `&` | `,` | `<` |
| `8` | `*` | `.` | `>` |
| `9` | `(` | `/` | `?` |
| `0` | `)` | | |

Note: on a US layout, `Shift+2` produces `@`; on other layouts or with certain
XKB options this may differ. This is the A1 assumption and a documented v1
limitation.

---

## 5. Verification plan (how each class is checked)

| Class | Method | Evidence |
|---|---|---|
| Unit logic (keymap, XOR, modifiers, config, clipboard policy) | `ctest` / Qt Test | Test log + command |
| Focus preservation | Manual protocol against Brave, Kate, Konsole on the verified session; observe caret and subsequent physical typing | Screen recording + written steps |
| Injection correctness | Focused test window in integration harness; assert received text | Test output |
| Tray / hide / single instance / autostart | Manual on Plasma 6.8.3 + file existence checks | Commands + screenshots |
| Persistence | Modify settings, restart, compare QSettings values and geometry | Config dump + screenshot |
| Performance | Instrumented timestamps; `pidstat`, `/proc/<pid>/status`, 60 s idle sample, 5-run startup median | Raw numbers + commands |
| Packaging | `makepkg -si`, installed-layout smoke test, uninstall | Build log + install manifest |
| Security | Static review + socket/log inspection | Review report |
| Multi-monitor / scale ≠ 1 / non-US layout | [HW-DEFERRED] design review + unit/simulated tests; real-hardware verification before claiming done | Explicit "unverified on hardware" note |

**Rules:** do not report a test as passed without the command/observation; do not
mark `[HW-DEFERRED]` items as hardware-verified; record failures verbatim.

---

## 6. Traceability (requirement → task)

| Requirement | Primary tasks |
|---|---|
| FR-1 | T-12, T-14 |
| FR-2 | T-01, T-12, T-20, T-24 |
| FR-3 | T-08, T-13, T-19 |
| FR-4 | T-08, T-11, T-13, T-19 |
| FR-5 | T-02, T-11, T-19 |
| FR-6 | T-17, T-24 |
| FR-7 | T-15, T-16 |
| FR-8 | T-16, T-25 |
| FR-9 | T-17, T-27 |
| FR-10 | T-03, T-04, T-18 |
| FR-11 | T-03, T-18 |
| FR-12 | T-22 |
| FR-13 | T-07, T-14 |
| FR-14 | T-07, T-08 |
| FR-15 | T-15, T-17, T-27 |
| FR-16 | T-21 |
| NFR-1 | T-06, T-10 |
| NFR-2 | T-11, T-19, T-25 |
| NFR-3 | T-21 |
| NFR-4 | T-20, T-19 |
| NFR-5 | T-27, T-27b |
| NFR-6 | T-10, T-19 |
| NFR-7 | T-17 |
| NFR-8 | T-28 |

---

## 7. Architecture alignment and unresolved decisions

These requirements are written against the technical-architect's ADRs in
`docs/ARCHITECTURE.md` / `.opencode/studio/ARCHITECTURE.md`:

| ADR | Decision reflected here |
|---|---|
| ADR-001 | Qt Widgets, custom painting, no QML |
| ADR-002 | LayerShellQt `LayerTop`, `KeyboardInteractivityNone`, bottom-right anchors; **behavior still pending T-01** |
| ADR-003 | `IInputBackend`, uinput primary, null backend for graceful degradation |
| ADR-004 | Evdev for representable keys; clipboard fallback otherwise |
| ADR-005 | QSettings behind a `Settings` wrapper (not KConfig) |
| ADR-006 | KDBusService unique instance + QLockFile fallback |
| ADR-007 | KStatusNotifierItem tray, XDG autostart, user-scoped install |
| ADR-008 | `pastelkeys_core` static lib + thin GUI executable |
| ADR-009 | GUI-thread, non-blocking uinput writes; timer-based restore |
| ADR-010 | Shift `Off → OneShot → Latched → Off`; Caps session-only |

Unresolved at draft time and mandatory at G1:

1. **Q7 paste chord.** ADR-004 sends Ctrl+V; terminals commonly need
   Ctrl+Shift+V. Decide configurable chord vs explicitly out-of-scope terminal
   Unicode (FR-10.6).
2. **Q8 X11 scope.** ADR-002 includes X11 hints; this document keeps X11 out of
   v1 scope (NFR-1). Decide whether the fallback ships at all.
3. **Q9 Caps placement.** Left home-row column within the 1/8-screen
   budget; design decides but Caps must be reachable (FR-5).
4. **Startup metric.** ADR-001 cites <200 ms; this document requires ≤300 ms
   median with 200 ms as stretch. CTO confirms the binding number.

## 8. Explicitly out of scope (v1)

X11; IME/dead-key composition; guaranteed non-US layouts; direct Unicode
keycodes; lock-screen/greeter keyboard; network/telemetry/accounts; macro
recording; game hotkeys; key repeat as a required feature; full-screen-game
overlay behavior; root-level system changes performed silently.
