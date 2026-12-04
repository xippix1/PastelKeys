# PastelKeys — Visual & Interaction Design

Status: accepted design spec (CTO-authored after the UI specialist agent failed twice).
Implementation source of truth for tokens: `src/theme/Palette.h`.

## 1. Feeling

A small, warm, quietly premium desktop utility. Pastel and earthy, never
childish. It should look at home next to a well-designed macOS accessory but
carry its own identity: cream paper, sage, terracotta and dusty rose, soft
shadows, generous but disciplined spacing. Nothing shouts. Nothing blinks.

Hard rules: no black/gamer surfaces, no RGB or neon, no heavy gradients, no
oversized keys, no skeuomorphism, no XP/DOS styling, no clutter, no gratuitous
animation.

## 2. Palette (light, primary)

| Token | Hex | Use |
|---|---|---|
| WindowBg | `#F4ECE2` | window body (warm cream) |
| WindowBgSoft | `#EFE5D8` | header/footer rail, subtle separation |
| WindowBorder | `#E1D4C3` | 1px window hairline |
| KeyFace | `#FBF7F1` | standard key face |
| KeyFaceHover | `#F5EDE3` | hover |
| KeyFacePressed | `#EADFD2` | pressed |
| KeyBorder | `#E4D8C9` | key hairline |
| KeyText | `#453D36` | main glyph (warm charcoal) |
| KeyTextMuted | `#8A7E70` | legends / secondary |
| ModFace | `#CBD8C3` | modifier keys (shift/caps/tab) |
| ModFaceHover | `#C2D1B9` | |
| ModFacePressed | `#B5C6AB` | |
| ModText | `#3D4A39` | glyph on sage |
| Accent | `#C98A6B` | active/toggled (terracotta) |
| AccentHover | `#C07E5E` | |
| AccentPressed | `#B27253` | |
| AccentText | `#FFF8F1` | glyph on terracotta |
| Rose | `#D8A9A2` | Enter key (dusty rose) |
| RoseText | `#4A3532` | glyph on rose |

Warm dark variant tokens are provided in `Palette.h` (`namespace dark`). The
dark theme must remain warm brown-grey, never pure black.

Contrast: `KeyText` on `KeyFace` ≈ 9.5:1; `ModText` on `ModFace` ≈ 7:1;
`AccentText` on `Accent` ≈ 3.2:1 (large glyphs only; acceptable for keycaps).
Never rely on color alone to convey state — toggled modifiers also change the
glyph (e.g. shift filled arrow) and use the terracotta fill.

## 3. Typography

Fallback stack (resolved at runtime, first available): `Inter`, `Noto Sans`,
`Cantarell`, `Liberation Sans`, `DejaVu Sans`, sans-serif.

- Key glyph (1u letters/numbers): 19 px, weight 500.
- Modifier/special glyphs: 15–18 px, weight 600.
- Legends (small secondary label in a key corner): 11–12 px, weight 500.
- Never below 11 px. No decorative fonts. Tight but not cramped tracking.

## 4. Geometry & spacing

- Window: 1 px hairline border, 18 px corner radius, subtle drop shadow
  (blur 26, y-offset 6, warm brown at ~18%).
- Content padding: 14 px around the key grid.
- Key gap: 7 px.
- Key corner radius: 12 px.
- Key height: 52–58 px (responsive to window height).
- Key faces are flat fills with a 1 px hairline border and a very subtle inner
  top highlight (1px, ~8% white) — no bevel, no gradient.
- Unit widths: the grid is expressed in `u` units; the renderer divides the
  available width among units so rows stay aligned and fill the width.

Default footprint: **960 × 430** (≈ 0.119 of a 2560×1440 screen — "about 1/8").
Minimum: **640 × 280** (`pastelkeys::kMinKeyboardWidth/Height`). Resizable up
to the selected screen, preserving the key grid proportions. Window is anchored
bottom-right with a 24 px screen margin. Tray presets: 720×320, 960×430,
1200×560.

## 5. Key states (exact)

| State | Standard key | Modifier key | Sticky modifier active (Shift/Ctrl/Alt/Super) | Caps Lock active |
|---|---|---|---|---|
| Normal | face `KeyFace`, border `KeyBorder`, text `KeyText` | `ModFace`/`ModBorder`/`ModText` | `Accent`/`AccentPressed`/`AccentText` | `CapsFace`/`CapsBorder`/`CapsText` |
| Hover | `KeyFaceHover` | `ModFaceHover` | `AccentHover` | `CapsFaceHover` |
| Pressed | `KeyFacePressed`, text unchanged | `ModFacePressed` | `AccentPressed` | `CapsFacePressed` |
| Disabled | 45% opacity of normal | 45% opacity | n/a | n/a |
| Focus ring | 2 px `FocusRing` inset ring (keyboard nav only) | same | same | same |

Enter uses the rose palette (`Rose`/`RoseText`) to give one warm focal point.
Space uses `KeyFace` with a centered rounded "pill" legend, not the word SPACE.

## 6. Layouts

Three layers: **LETTERS** (default), **NUMBERS**, **SYMBOLS**. The left key on
the bottom row cycles `123` → `#+=` → `ABC`. Layer change resets every sticky
modifier (Shift/Ctrl/Alt/Super) but preserves Caps Lock.

Each row is a list of `(id, label, units, kind)`; the renderer distributes the
remaining width after fixed gaps. Rows are horizontally centred.

### LETTERS (lower / upper)

Every row totals **12.5 u**, so the grid stays aligned at every window size.

```
Row 1:  q  w  e  r  t  y  u  i  o  p              ⌫(1.5)
Row 2:    a  s  d  f  g  h  j  k  l  ;  '          (centred)
Row 3:  ⇧(1.75)  z  x  c  v  b  n  m  ,  .  ⇧(1.75)
Row 4:  123(1.25) ⇥(1.25) ⇪(1.25) Ctrl(1.0) Alt(1.0) Super(1.0)
        [ space 3.0 ]  ↵(1.75)  ⌄(1.0)
```

- Letters: `qwertyuiop` / `asdfghjkl` / `zxcvbnm`.
- `⇧` Shift (sage modifier; toggled/one-shot shown in terracotta).
- `⇪` Caps Lock (separate dusty-blue cap; active state uses a filled lock
  badge, so it cannot be mistaken for Shift's terracotta one-shot underline or
  latched dot).
- `Ctrl`, `Alt`, `Super` are sticky modifiers with the same
  Off → OneShot → Latched → Off cycle as Shift.
- `⌫` Backspace (sage), `↵` Enter (rose), `⇥` Tab (sage), `⌄` Hide.
- Uppercase letters show `QWERTY...` and the Shift key is highlighted.

### NUMBERS

```
Row 1:  1 2 3 4 5 6 7 8 9 0                    ⌫(1.5)
Row 2:    - / : ; ( ) $ & @ "                   (centred)
Row 3:  ⇧(1.75)  .  ,  ?  !  '  [ ] { }  ⇧(1.75)
Row 4:  #+=(1.25) ⇥(1.25) ⇪(1.25) Ctrl(1.0) Alt(1.0) Super(1.0)
        [ space 3.0 ]  ↵(1.75)  ⌄(1.0)
```

### SYMBOLS

```
Row 1:  ~ ` | • √ π ÷ × € £                    ⌫(1.5)
Row 2:    Esc  ^ ° = + % © ® ✓ ¢                (centred)
Row 3:  ⇧(1.75)  { } \  < > ≤ ≥ ≠ ≈         ⇧(1.75)
Row 4:  ABC(1.25) ⇥(1.25) ⇪(1.25) Ctrl(1.0) Alt(1.0) Super(1.0)
        [ space 3.0 ]  ↵(1.75)  ⌄(1.0)
```

Symbols that are not representable as ASCII evdev keys (`• √ π ÷ × € £ © ® ✓ ¢
≤ ≥ ≠ ≈`) are routed through the Unicode clipboard fallback. The visible label
is the exact character to be produced. `Esc` is available on the Symbols layer.

## 7. Modifier semantics (must match exactly)

- **Sticky modifiers** — Shift, Ctrl, Alt and Super share one state machine:
  cycle `Off → OneShot → Latched → Off` on repeated taps.
  - `OneShot` applies to the next key, then returns to `Off`.
  - `Latched` stays until tapped again.
  - Visual: active modifier = terracotta fill. OneShot adds a short underline;
    Latched adds a filled dot in the top-right corner. Shape and color both
    convey state.
- **Caps Lock**: independent boolean toggle, letters only. Toggled = cool
  dusty-blue fill (`CapsFacePressed` / `CapsBorder` / `CapsText`) plus a small
  filled lock badge. This is deliberately different in both color and shape
  from the terracotta sticky-modifier states.
- **Shift + Caps (letters)**: XOR. Caps alone → uppercase; Shift+Caps →
  lowercase; Shift alone → uppercase for the next char.
- **Shortcuts**: sticky Ctrl/Alt/Super apply to the next character, so
  `Ctrl` + `c` sends Ctrl+C; `Ctrl` + `Shift` + `t` sends Ctrl+Shift+T. They
  also apply to Space, Enter, Tab, Backspace and Esc.
- Layer change resets every sticky modifier but preserves Caps. Hiding the
  keyboard and the tray "Reset modifiers" action also clear all sticky state.
- Control keys (Space, Enter, Tab, Backspace, Esc) consume a `OneShot`
  modifier without producing shifted text.

## 8. Controls & window behaviour

- **Hide**: a soft `⌄` key at the bottom-right collapses/hides the keyboard.
  Re-show via tray icon, second launch, or global-style launcher entry.
- **Resize**: optional subtle grip at the outer bottom-right corner (three short
  warm-grey strokes) that adjusts the layer-shell margins/size; geometry is
  persisted. Dragging the header/blank rail repositions by adjusting the
  anchored margins, clamped to the screen.
- **Move / multi-monitor**: the window remembers its screen; dragging across
  monitors re-anchors it to the screen under the pointer. The tray also offers
  an explicit "Move to screen" submenu. Geometry is clamped so the keyboard
  never leaves the screen.
- **Tray menu**: show/hide, theme (Follow system / Light / Dark), size presets,
  move to screen, start at login, Unicode paste chord (Ctrl+V / Ctrl+Shift+V),
  reset modifiers, reset position, about, quit.
- **No permanent close button** — quitting is via the tray menu.
- **Always on top**: layer Top; never grabs keyboard focus.

## 9. Motion

Performance-first. No entrance animation. Press feedback is an instant color
change (no scale, no bounce). If any transition is used it must be ≤ 120 ms and
not on the typing hot path. Never animate on every keystroke.

## 10. Accessibility

- Minimum hit target 44×44 px (keys are ≥ 52 px tall).
- Visible focus ring for keyboard navigation.
- Contrast targets met for body text; large-glyph accent text permitted.
- Toggle state conveyed by color + glyph/indicator, not color alone.
- Respect the system color scheme: use the warm dark palette when the app runs
  under a dark Plasma theme if auto-theming is enabled.

## 11. App icon

A soft rounded-square (256×256) in warm cream, containing a tidy mini keyboard
of rounded keys in sage, terracotta, dusty rose and warm grey, with a subtle
warm drop shadow. No text. Must read cleanly at 16–22 px in the tray.

Source SVG: `resources/icons/pastelkeys.svg`. The hicolor PNGs are generated
from it with `rsvg-convert`:

```bash
for s in 16 22 24 32 48 64 128 256; do
  rsvg-convert -w "$s" -h "$s" resources/icons/pastelkeys.svg \
    -o "resources/icons/hicolor/${s}x${s}/apps/pastelkeys.png"
done
```
