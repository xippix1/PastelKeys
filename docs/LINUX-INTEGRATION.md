# PastelKeys — Linux Desktop Integration and Input-Injection Validation

**Status:** research report, 2026-12-03  
**Author:** research-engineer (Linux integration spike)  
**Target:** CachyOS, KDE Plasma 6.8.3 / KWin 6.8.3, Wayland, Qt 6.12.1,
LayerShellQt 6.8.3, KF6 6.32  
**Deliverable companion:** `/tmp/pastelkeys-proto/`

> **Historical research report.** This document records the 2026-12-03 spike
> that selected uinput, LayerShellQt and the KSystemClipboard fallback. The
> shipped implementation lives in `src/`; see `README.md`,
> `docs/ARCHITECTURE.md` and `docs/DESIGN.md` for the current behavior. Some
> “not tested” items here were subsequently implemented and verified by the
> project’s tests and `--self-check`.

> **Safety note.** This investigation was performed on the author's live
> desktop. No `input_event` was written to any uinput device at any point. The
> prototype creates a virtual keyboard, reads its metadata/capabilities, and
> destroys it. No root, `sudo`, `/etc` change, udev rule, permission change, or
> system-wide state change was made. Clipboard access was read-only; the
> clipboard was not modified. See §1.2 for the exact boundary.

---

## 0. Executive summary

### 0.1 What is proven

1. **uinput is available and sufficient for key injection.** As user `ben`,
   `/dev/uinput` can be opened and a keyboard device can be created, inspected,
   and destroyed. The kernel reports uinput protocol version 5. No `input`
   group membership is required on this machine.
2. **KWin 6.8.3 accepts the device as a real keyboard.** Immediately after
   device creation there is a short udev/KWin settle window. Once settled,
   udev sets `ID_INPUT_KEYBOARD=1`, and KWin's input-device D-Bus service lists
   the event node and reports `keyboard=true`, `isVirtual=true`,
   `alphaNumericKeyboard=true`. This is direct evidence that libinput/KWin
   consumed the device.
3. **The kernel cleans up after process exit, including `SIGKILL`.** Closing
   the uinput fd or killing the process removes the device. `UI_DEV_DESTROY`
   gives immediate clean removal on normal exit.
4. **The active xkb keymap is available even to an unfocused client.**
   `xkbcli dump-keymap-wayland` succeeded and returned
   `xkb_symbols "pc_us_inet(evdev)"`. `WAYLAND_DEBUG` shows
   `wl_keyboard.keymap(...)` delivered without a `wl_keyboard.enter`. Therefore
   layout-aware key mapping is technically possible; v1 can still stay US-only.
5. **Shift + Caps Lock semantics are verified.** With the dumped US keymap and
   libxkbcommon, evdev `KEY_A` (30; xkb keycode 38) produces:
   none → `a`, Shift → `A`, Caps → `A`, Shift+Caps → `a`.
6. **`QClipboard` cannot read the clipboard while the keyboard window is
   unfocused.** A windowless Qt app received no `wl_data_device.selection`
   event and reported no formats, while the clipboard was non-empty.
   `KSystemClipboard` (KF6::GuiAddons) **can** read it via
   `ext_data_control_manager_v1` and receives image MIME formats immediately.
   This is a correction to the common assumption that plain Qt `QClipboard`
   handles the unfocused clipboard case.
7. **The Plasma tray watcher is present and functional.** Plasma 6.8.3 has
   `org.kde.StatusNotifierWatcher` with
   `IsStatusNotifierHostRegistered: true`.
8. **The KStatusNotifierItem / LayerShellQt / KDBusAddons CMake integration
   compiles** against the installed development files.

### 0.2 Recommended injection lifecycle

```
start app (single instance)
  -> create uinput keyboard once, early
  -> get sysname + event node
  -> wait until KWin/libinput has consumed it (deviceAdded / ListKeyboards,
     with udev ID_INPUT_KEYBOARD as fallback), timeout 2 s
  -> arm injector
on key:
  -> serialize press/modifier sequence, write EV_KEY + SYN_REPORT
  -> release all synthetic keys; never leave a modifier down
on exit:
  -> release all pressed keys
  -> UI_DEV_DESTROY
  -> close fd
```

Do **not** create the device lazily on the first key and immediately write:
the udev/KWin settle delay can lose the first event. Create early and gate
injection on readiness.

### 0.3 Recommended Unicode fallback

Use the **clipboard-paste** fallback for non-ASCII text:

1. snapshot the user's clipboard through
   **`KSystemClipboard`** (not plain `QClipboard`);
2. put the Unicode string on the clipboard as text;
3. inject `Ctrl+V` (configurable paste chord; terminals often use
   `Ctrl+Shift+V`);
4. wait briefly for the target to consume the data;
5. restore the snapshot only if this process still owns the clipboard and the
   clipboard was not replaced by the user in the meantime.

`QClipboard` is **not** sufficient for step 1 while PastelKeys is unfocused.
`KSystemClipboard` is already available via `KF6::GuiAddons` and uses KWin's
advertised `ext_data_control_manager_v1`. `wl-copy`/`wl-paste` are not
installed, and the widely used `zwlr_data_control_manager_v1` protocol is not
advertised by this KWin; do not add them as a dependency.

### 0.4 Corrections to prior assumptions

| Assumption | Finding |
|---|---|
| "Qt's Wayland clipboard can read/write text and be restored" (A4) | Plain `QClipboard` cannot read the clipboard when unfocused on this KWin. Use `KSystemClipboard` / `ext_data_control_manager_v1`. |
| Non-US layouts are completely unavailable | The compositor keymap **is** available to unfocused clients (`wl_keyboard.keymap`). Layout-aware mapping is feasible; the active group/modifier state still needs care. US-only remains a safe v1 scope, but the door is open. |
| Lazy first-key device creation is sufficient | There is a measurable udev/KWin settle delay (sub-second to ~2 s). Create early and gate on readiness, or the first key may be lost. |
| Caps state can be handled purely internally | xkb's Lock state is compositor-side. Either read the physical Caps LED (`/sys/class/leds/input*::capslock/brightness` is readable) or accept possible desync. Do not mistake `LED_CAPSL` for the compositor's Lock state. |
| "No external clipboard tooling exists" implies plain Qt is the only option | KF6 `KSystemClipboard` is the correct KDE abstraction and is installed. |

---

## 1. Method and evidence

### 1.1 Environment checks actually run

```console
$ uname -r
7.3.6-3-cachyos
$ id
uid=1000(ben) gid=1000(ben) groups=1000(ben),3(sys),90(network),952(local-ai),958(libvirt),962(ollama),981(rfkill),984(users),985(video),987(storage),991(lp),996(audio),998(wheel)
$ ls -l /dev/uinput
crw-rw----+ 1 root root 10, 223 Dec  3 14:28 /dev/uinput
$ getfacl /dev/uinput
# file: dev/uinput
# owner: root
# group: root
user::rw-
user:brltty:rw-
user:ben:rw-
group::---
mask::rw-
other::---
$ echo "$XDG_SESSION_TYPE $XDG_CURRENT_DESKTOP $WAYLAND_DISPLAY"
wayland KDE wayland-1
$ pacman -Q qt6-base kwin layer-shell-qt kstatusnotifieritem kguiaddons libinput
qt6-base 6.12.1-1.1
kwin 6.8.3-3.1
layer-shell-qt 6.8.3-2.1
kstatusnotifieritem 6.32.0-1.1
kguiaddons 6.32.0-1.1
libinput 1.32.0-2.1
```

`ben` is **not** in the `input` group; the uaccess ACL on `/dev/uinput` is
what grants access. The `brltty` ACL is pre-existing and unrelated.

Tool availability:

```console
$ command -v libinput
(no output)
$ pacman -Ql libinput | rg '/usr/bin'
(no output)
$ command -v wayland-info xkbcli
/usr/bin/wayland-info
/usr/bin/xkbcli
$ command -v wl-copy wl-paste wtype ydotool
(no output)
```

`libinput-tools` is not installed, so `libinput list-devices` /
`libinput debug-events` were unavailable. KWin's D-Bus input-device service
was used instead; it is a stronger end-to-end check than a standalone libinput
enumeration because it proves KWin itself accepted the device.

Wayland globals (filtered):

```console
$ wayland-info | rg -i "interface:" | rg -i "data|keyboard|input_method|virtual|seat|idle|text_input"
interface: 'zwp_keyboard_shortcuts_inhibit_manager_v1',  version:  1, name:   4
interface: 'wl_seat',                                    version: 11, name:  11
interface: 'wl_data_device_manager',                     version:  3, name:  15
interface: 'ext_data_control_manager_v1',                version:  1, name:  16
interface: 'zwp_primary_selection_device_manager_v1',    version:  1, name:  18
interface: 'zwp_text_input_manager_v2',                  version:  1, name:  68
interface: 'zwp_text_input_manager_v3',                  version:  2, name:  69
interface: 'zwlr_layer_shell_v1',                        version:  5, name:  62
```

There is **no** `zwp_virtual_keyboard_v1` and **no** `zwp_input_method_v2` in
this list. This confirms the CTO's environment statement: the general Wayland
virtual-keyboard and input-method-v2 paths are not available. `zwp_text_input_*`
is client-side text-input, not a way for an unfocused app to type into another
client.

Layout:

```console
$ localectl status
System Locale: LANG=en_US.UTF-8
    VC Keymap: us
   X11 Layout: us
$ xkbcli dump-keymap-wayland | rg 'xkb_symbols'
xkb_symbols "pc_us_inet(evdev)" {
```

### 1.2 Safety boundary actually observed

Allowed and performed:

- create a keyboard `/dev/uinput` device;
- read `/proc/bus/input/devices`, `/sys/class/input/*`,
  `udevadm info`, KWin D-Bus metadata;
- attempt `EVIOCGBIT` (it was denied by file permissions; see §2.8);
- hold the device for a few seconds and destroy it;
- `SIGKILL` the probe process to test kernel cleanup;
- read (not write) the clipboard through `QClipboard`, `KSystemClipboard`, and
  a read-only `ext_data_control` probe;
- compile, not run, a tray/layer-shell integration probe.

Explicitly **not** performed:

- no `EV_KEY` events, no `SYN_REPORT`, no letter/Enter/Ctrl injection into the
  live session;
- no `xdotool`, `ydotool`, `wtype`, or other injection;
- no clipboard write or restore test on the user's live clipboard;
- no root/sudo, no `/etc` edits, no udev rules, no permission changes.

The uinput prototype contains no `write()` to the uinput fd at all. It only
creates, reads, sleeps, and destroys. This is why focus-preservation and
delivery behavior remain **inferred** rather than behaviorally proven; §4 and
§6 are explicit about that.

---

## 2. uinput virtual keyboard

### 2.1 Headers, ABI, and layout

Use the kernel UAPI headers:

```cpp
#include <linux/input.h>   // struct input_event, struct input_id, EV_*, KEY_*
#include <linux/uinput.h>  // /dev/uinput ioctls, struct uinput_setup
#include <sys/ioctl.h>
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
#include <cstring>
```

Relevant local definitions:

- `/usr/include/linux/uinput.h:46` — `#define UINPUT_VERSION 5`
- `/usr/include/linux/uinput.h:64-65` — `UI_DEV_CREATE`, `UI_DEV_DESTROY`
- `/usr/include/linux/uinput.h:67-71` — `struct uinput_setup`
- `/usr/include/linux/uinput.h:100` — `UI_DEV_SETUP`
- `/usr/include/linux/uinput.h:137-147` — `UI_SET_EVBIT`, `UI_SET_KEYBIT`,
  `UI_SET_LEDBIT`, etc.
- `/usr/include/linux/uinput.h:161` — `UI_GET_SYSNAME`
- `/usr/include/linux/uinput.h:223-231` — legacy `struct uinput_user_dev`
- `/usr/include/linux/input.h:26-45` — `struct input_event`
- `/usr/include/linux/input.h:57-62` — `struct input_id`

`struct uinput_setup` is:

```c
struct input_id id;             // __u16 bustype, vendor, product, version
char name[UINPUT_MAX_NAME_SIZE]; // 80 bytes including NUL
__u32 ff_effects_max;
```

`struct uinput_user_dev` is the older write()-based layout; it contains the
same name/id/ff fields followed by per-axis `absmax/absmin/absfuzz/absflat`
arrays. It is larger and is not needed for a keyboard. `UI_DEV_SETUP` (ABI
revision 0.5, 2015) supersedes it. This kernel reports protocol version 5.

**ABI caution:** the ioctl number encodes `sizeof(struct uinput_setup)`, so
compile against the same UAPI headers as the running kernel (or at least a
compatible header). Do not hand-roll the struct. On the target x86_64 system
the layout is stable. 32-bit `time_t`/`input_event` layout differences do not
apply here, but if PastelKeys ever ships 32-bit builds, compile against the
target libc headers and do not share a serialized `input_event` between
architectures.

### 2.2 Correct ioctl sequence

The order used by the working probe:

1. `fd = open("/dev/uinput", O_WRONLY | O_CLOEXEC);`
2. `ioctl(fd, UI_GET_VERSION, &version);` — diagnostic only; works on modern
   kernels.
3. `ioctl(fd, UI_SET_EVBIT, EV_KEY);`
4. For every key code: `ioctl(fd, UI_SET_KEYBIT, code);`
5. Fill `struct uinput_setup` (zero it first):
   - `id.bustype = BUS_USB` (`0x03`) — the probe used this and KWin accepted it;
   - `id.vendor`, `id.product`, `id.version` stable values;
   - `name` — e.g. `"PastelKeys Virtual Keyboard"` (≤ 79 bytes + NUL);
   - `ff_effects_max = 0`.
6. `ioctl(fd, UI_DEV_SETUP, &setup);`
7. `ioctl(fd, UI_DEV_CREATE);`
8. Optional: `ioctl(fd, UI_GET_SYSNAME(sizeof(buf)), buf);` → `inputN`.
9. Write `struct input_event` values; `SYN_REPORT` after each logical group.
10. `ioctl(fd, UI_DEV_DESTROY);` then `close(fd);` on clean exit.

Notes:

- `EV_SYN` does **not** need an explicit `UI_SET_EVBIT`; the kernel added it
  automatically. The probe's sysfs `capabilities/ev` was `3`, i.e. bits 0
  (`EV_SYN`) and 1 (`EV_KEY`).
- The key bits must be set **before** `UI_DEV_CREATE`; setting bits after
  creation has no effect.
- `UI_DEV_SETUP` can be called more than once before create and overwrites
  previous values, but there is no reason to.
- `UI_DEV_DESTROY` is optional for correctness because closing the last fd
  destroys the device; it is still recommended for deterministic clean exit.
- `O_NONBLOCK` is optional. The probe used blocking `O_WRONLY`; the design
  recommendation is non-blocking writes on the GUI thread (ADR-009) with a
  `poll(POLLOUT)` retry for the rare `EAGAIN`. A single `struct input_event` is
  24 bytes on x86_64; buffer exhaustion is unlikely, but handle it.

Legacy fallback (only for kernels without `UI_DEV_SETUP`):

```cpp
if (ioctl(fd, UI_DEV_SETUP, &setup) < 0 && errno == EINVAL) {
    struct uinput_user_dev legacy{};
    std::snprintf(legacy.name, sizeof(legacy.name), "%s", name);
    legacy.id = setup.id;
    // abs* arrays remain zero; not needed for a keyboard
    if (write(fd, &legacy, sizeof(legacy)) != sizeof(legacy)) { /* error */ }
}
```

Do not use this path on CachyOS/kernel 7.3.6; it is documented only for
portability. `UI_DEV_SETUP` is present and worked.

### 2.3 Reference C++ sequence (conceptual, from the working probe)

```cpp
static bool setBit(int fd, unsigned long req, int bit)
{
    return ::ioctl(fd, req, bit) == 0;
}

int createKeyboard()
{
    const int fd = ::open("/dev/uinput", O_WRONLY | O_CLOEXEC);
    if (fd < 0) return -1; // EACCES: show a clear permission error

    unsigned int version = 0;
    ::ioctl(fd, UI_GET_VERSION, &version); // diagnostic

    if (!setBit(fd, UI_SET_EVBIT, EV_KEY)) { ::close(fd); return -1; }
    for (int code : kAllKeyCodes) {
        if (!setBit(fd, UI_SET_KEYBIT, code)) { ::close(fd); return -1; }
    }

    struct uinput_setup us {};
    us.id.bustype = BUS_USB;
    us.id.vendor  = 0x1209;  // stable example; see note below
    us.id.product = 0x0001;
    us.id.version = 1;
    std::snprintf(us.name, sizeof(us.name), "%s", "PastelKeys Virtual Keyboard");
    // us.ff_effects_max = 0;

    if (::ioctl(fd, UI_DEV_SETUP, &us) < 0) { ::close(fd); return -1; }
    if (::ioctl(fd, UI_DEV_CREATE) < 0) { ::close(fd); return -1; }
    return fd;
}
```

The vendor/product values are for identification only; Linux does not require
globally allocated USB IDs for uinput. If PastelKeys is distributed, use a
stable, documented pair (and do not impersonate a real vendor/product). The
probe used `0x1209/0x0001` and KWin reported vendor 4617 (0x1209), product 1.

### 2.4 Event encoding and ordering

`struct input_event` on this system:

```c
struct input_event {
    struct timeval time; // x86_64 glibc userspace: two long values
    __u16 type;
    __u16 code;
    __s32 value;
};
```

For a key press/release:

```cpp
static bool emit(int fd, uint16_t type, uint16_t code, int32_t value)
{
    struct input_event ev {};
    ev.type = type;
    ev.code = code;
    ev.value = value;
    // ev.time remains {0,0}; see timestamp note below.
    const ssize_t n = ::write(fd, &ev, sizeof(ev));
    return n == static_cast<ssize_t>(sizeof(ev));
}

static bool syncReport(int fd) { return emit(fd, EV_SYN, SYN_REPORT, 0); }

static bool tap(int fd, int key, int modifier = -1)
{
    if (modifier >= 0) {
        if (!emit(fd, EV_KEY, modifier, 1) || !syncReport(fd)) return false;
    }
    if (!emit(fd, EV_KEY, key, 1) || !syncReport(fd)) return false;
    if (!emit(fd, EV_KEY, key, 0) || !syncReport(fd)) return false;
    if (modifier >= 0) {
        if (!emit(fd, EV_KEY, modifier, 0) || !syncReport(fd)) return false;
    }
    return true;
}
```

- **Value:** `1` = press, `0` = release, `2` = autorepeat. PastelKeys should
  emit discrete press/release taps. If a key is held, implement repeat in the
  UI with a timer (and key-up on hide/quit) rather than relying on kernel
  repeat; the device did not advertise `EV_REP`.
- **SYN:** send `SYN_REPORT` after each press group, each key press, each
  release, and each modifier change. This gives the compositor/xkb a clean
  state transition and avoids pairing a key with a stale modifier state.
- **Shift combos:** for `A` (US, caps off): press `KEY_LEFTSHIFT`, SYN, press
  `KEY_A`, SYN, release `KEY_A`, SYN, release `KEY_LEFTSHIFT`, SYN. For `!`:
  same pattern with `KEY_1`. For `Ctrl+V`: `KEY_LEFTCTRL` + `KEY_V`.
- **Do not use `KEY_CAPSLOCK` as a momentary modifier.** It is a toggle key in
  xkb. Use `KEY_LEFTSHIFT`/`KEY_RIGHTSHIFT` for momentary case.
- **Timestamps:** the probe leaves `ev.time` zero. Linux's uinput path
  (`drivers/input/misc/uinput.c`, `uinput_inject_events()`) validates a supplied
  timestamp; zero is rejected as "not valid" and the kernel's current time is
  used. Sorting/ordering is by write order and `SYN_REPORT`, not by a user
  timestamp. Do not try to backdate events.
- **Ordering/latency:** writes are delivered in order. A tap costs 4–6 small
  `write()` calls (plus SYN). No live latency benchmark was run because that
  would require injecting into a focused application; the injection overhead is
  a few syscalls and is not expected to dominate compositor/frame latency.
  Do not quote a fabricated microsecond figure.

### 2.5 Key map (authoritative evdev codes)

Source: `/usr/include/linux/input-event-codes.h` (`KEY_*` definitions). The
full generated table is also at `/tmp/pastelkeys-proto/evdev-map.md` and
`/tmp/pastelkeys-proto/evdev-map.csv`.

**Important distinction:** these are **evdev hardware key codes**, not
characters and not xkb keycodes. The compositor's xkb keycode is normally
`evdev_code + 8`; for example `KEY_A` = 30 → xkb keycode 38. The character
produced depends on the active xkb layout, group, and Shift/Lock state. The
"US unshifted / US shifted" columns below are valid for the verified `us`
layout (`localectl`: `X11 Layout: us`) and must not be treated as universal.

| Group | Key/char | evdev macro | code (dec) | code (hex) | US unshifted | US shifted |
|---|---|---|---:|---:|---|---|
| letter | a | `KEY_A` | 30 | 0x1e | a | A |
| letter | b | `KEY_B` | 48 | 0x30 | b | B |
| letter | c | `KEY_C` | 46 | 0x2e | c | C |
| letter | d | `KEY_D` | 32 | 0x20 | d | D |
| letter | e | `KEY_E` | 18 | 0x12 | e | E |
| letter | f | `KEY_F` | 33 | 0x21 | f | F |
| letter | g | `KEY_G` | 34 | 0x22 | g | G |
| letter | h | `KEY_H` | 35 | 0x23 | h | H |
| letter | i | `KEY_I` | 23 | 0x17 | i | I |
| letter | j | `KEY_J` | 36 | 0x24 | j | J |
| letter | k | `KEY_K` | 37 | 0x25 | k | K |
| letter | l | `KEY_L` | 38 | 0x26 | l | L |
| letter | m | `KEY_M` | 50 | 0x32 | m | M |
| letter | n | `KEY_N` | 49 | 0x31 | n | N |
| letter | o | `KEY_O` | 24 | 0x18 | o | O |
| letter | p | `KEY_P` | 25 | 0x19 | p | P |
| letter | q | `KEY_Q` | 16 | 0x10 | q | Q |
| letter | r | `KEY_R` | 19 | 0x13 | r | R |
| letter | s | `KEY_S` | 31 | 0x1f | s | S |
| letter | t | `KEY_T` | 20 | 0x14 | t | T |
| letter | u | `KEY_U` | 22 | 0x16 | u | U |
| letter | v | `KEY_V` | 47 | 0x2f | v | V |
| letter | w | `KEY_W` | 17 | 0x11 | w | W |
| letter | x | `KEY_X` | 45 | 0x2d | x | X |
| letter | y | `KEY_Y` | 21 | 0x15 | y | Y |
| letter | z | `KEY_Z` | 44 | 0x2c | z | Z |
| digit | 1 | `KEY_1` | 2 | 0x02 | 1 | ! |
| digit | 2 | `KEY_2` | 3 | 0x03 | 2 | @ |
| digit | 3 | `KEY_3` | 4 | 0x04 | 3 | # |
| digit | 4 | `KEY_4` | 5 | 0x05 | 4 | $ |
| digit | 5 | `KEY_5` | 6 | 0x06 | 5 | % |
| digit | 6 | `KEY_6` | 7 | 0x07 | 6 | ^ |
| digit | 7 | `KEY_7` | 8 | 0x08 | 7 | & |
| digit | 8 | `KEY_8` | 9 | 0x09 | 8 | * |
| digit | 9 | `KEY_9` | 10 | 0x0a | 9 | ( |
| digit | 0 | `KEY_0` | 11 | 0x0b | 0 | ) |
| punct | - | `KEY_MINUS` | 12 | 0x0c | - | _ |
| punct | = | `KEY_EQUAL` | 13 | 0x0d | = | + |
| punct | [ | `KEY_LEFTBRACE` | 26 | 0x1a | [ | { |
| punct | ] | `KEY_RIGHTBRACE` | 27 | 0x1b | ] | } |
| punct | ; | `KEY_SEMICOLON` | 39 | 0x27 | ; | : |
| punct | ' | `KEY_APOSTROPHE` | 40 | 0x28 | ' | " |
| punct | ` | `KEY_GRAVE` | 41 | 0x29 | ` | ~ |
| punct | &#92; | `KEY_BACKSLASH` | 43 | 0x2b | &#92; | &#124; |
| punct | , | `KEY_COMMA` | 51 | 0x33 | , | < |
| punct | . | `KEY_DOT` | 52 | 0x34 | . | > |
| punct | / | `KEY_SLASH` | 53 | 0x35 | / | ? |
| control | space | `KEY_SPACE` | 57 | 0x39 | space | — |
| control | Enter | `KEY_ENTER` | 28 | 0x1c | Enter | — |
| control | Backspace | `KEY_BACKSPACE` | 14 | 0x0e | Backspace | — |
| control | Tab | `KEY_TAB` | 15 | 0x0f | Tab | — |
| control | Esc | `KEY_ESC` | 1 | 0x01 | Esc | — |
| modifier | Shift | `KEY_LEFTSHIFT` | 42 | 0x2a | Shift | — |
| modifier | Shift | `KEY_RIGHTSHIFT` | 54 | 0x36 | Shift | — |
| modifier | CapsLock | `KEY_CAPSLOCK` | 58 | 0x3a | CapsLock | — |
| modifier | Ctrl | `KEY_LEFTCTRL` | 29 | 0x1d | Ctrl | — |
| modifier | Alt | `KEY_LEFTALT` | 56 | 0x38 | Alt | — |
| modifier | Super | `KEY_LEFTMETA` | 125 | 0x7d | Super | — |
| nav | Up | `KEY_UP` | 103 | 0x67 | Up | — |
| nav | Down | `KEY_DOWN` | 108 | 0x6c | Down | — |
| nav | Left | `KEY_LEFT` | 105 | 0x69 | Left | — |
| nav | Right | `KEY_RIGHT` | 106 | 0x6a | Right | — |
| nav | Home | `KEY_HOME` | 102 | 0x66 | Home | — |
| nav | End | `KEY_END` | 107 | 0x6b | End | — |
| nav | PgUp | `KEY_PAGEUP` | 104 | 0x68 | PgUp | — |
| nav | PgDn | `KEY_PAGEDOWN` | 109 | 0x6d | PgDn | — |
| nav | Insert | `KEY_INSERT` | 110 | 0x6e | Insert | — |
| nav | Delete | `KEY_DELETE` | 111 | 0x6f | Delete | — |
| function | F1 | `KEY_F1` | 59 | 0x3b | F1 | — |
| function | F2 | `KEY_F2` | 60 | 0x3c | F2 | — |
| function | F3 | `KEY_F3` | 61 | 0x3d | F3 | — |
| function | F4 | `KEY_F4` | 62 | 0x3e | F4 | — |
| function | F5 | `KEY_F5` | 63 | 0x3f | F5 | — |
| function | F6 | `KEY_F6` | 64 | 0x40 | F6 | — |
| function | F7 | `KEY_F7` | 65 | 0x41 | F7 | — |
| function | F8 | `KEY_F8` | 66 | 0x42 | F8 | — |
| function | F9 | `KEY_F9` | 67 | 0x43 | F9 | — |
| function | F10 | `KEY_F10` | 68 | 0x44 | F10 | — |
| function | F11 | `KEY_F11` | 87 | 0x57 | F11 | — |
| function | F12 | `KEY_F12` | 88 | 0x58 | F12 | — |
| modifier | Ctrl | `KEY_RIGHTCTRL` | 97 | 0x61 | Ctrl | — |
| modifier | Alt | `KEY_RIGHTALT` | 100 | 0x64 | Alt | — |
| modifier | Super | `KEY_RIGHTMETA` | 126 | 0x7e | Super | — |

Rows above are the keys PastelKeys v1 needs to type US ASCII plus navigation
and F-keys. `KEY_LEFTMETA`/`KEY_RIGHTMETA` (Super) are included for shortcuts
such as Super+Space; they are not needed for plain text.

Mapping implementation recommendation:

- Keep this table in a single source of truth in the app (`KeyMap`), keyed by
  the character/semantic action.
- For each entry store: `evdev` code, whether Shift is required for the
  unshifted/shifted pair, and the modifier macro for non-text actions.
- Do not derive the evdev code from the ASCII code (they are unrelated:
  `KEY_A`=30, `KEY_1`=2, `KEY_SPACE`=57).
- The table's "US unshifted/shifted" columns are evidence for the verified
  layout only. Re-verify if the project ever claims layout independence.

### 2.6 Shift and Caps Lock: verified XOR behavior

The compositor, not the uinput event, decides the character. For a US layout,
Caps Lock is xkb's `Lock` modifier and **inverts** the Shift level for letters.
The probe used the actual dumped KWin keymap with libxkbcommon:

```console
$ ./xkb_caps_probe
shift_index=0 caps_index=1
none -> 'a'
Shift -> 'A'
Caps -> 'A'
Shift+Caps -> 'a'
```

`xkbcli how-to-type` independently confirmed the mapping:

```console
$ xkbcli dump-keymap-wayland > keymap.txt
$ xkbcli how-to-type --keymap=keymap.txt a
KEYCODE 38 (AC01) -> a
$ xkbcli how-to-type --keymap=keymap.txt A
KEYCODE 38 (AC01) -> A (with Shift)
KEYCODE 38 (AC01) -> A (with Lock)
$ xkbcli how-to-type --keymap=keymap.txt '!'
KEYCODE 10 (AE01) -> ! (with Shift)
```

Consequences for the UI:

- For a letter `c` where `uppercase = false`: choose Shift iff Caps is ON.
- For a letter `c` where `uppercase = true`: choose Shift iff Caps is OFF.
  In other words `needShift = uppercase XOR caps`.
- For punctuation/digits whose shifted form is not a letter (e.g. `!`, `@`),
  Caps Lock normally does **not** invert the level; use the table's
  `shifted` flag directly. This was verified only for the US layout; do not
  generalize without a keymap check.
- For non-letter keys (Enter, Backspace, arrows), never add Shift unless the
  shortcut requires it.
- If PastelKeys exposes a Caps Lock button, it should send `KEY_CAPSLOCK`
  press/release and then refresh its notion of compositor Caps state. It must
  not keep a private boolean and assume the compositor followed it.

How to know Caps state without focus:

- Physical keyboard LEDs are readable as the user:
  `/sys/class/leds/input3::capslock/brightness` and
  `input7::capslock/brightness` existed and read `0` (Caps off) in this
  session. `QFileSystemWatcher`/polling can track changes.
- `xset q` (via XWayland) also showed `Caps Lock: off`; that is an X11 view,
  not the Wayland compositor's authoritative state, so prefer the LED/sysfs
  path on KDE.
- If no LED is available, a safe fallback is to treat Caps as OFF and show an
  explicit "Caps state unknown" warning, or provide a "reset Caps" action.
  There is no standard Wayland request for an unfocused client to query the
  compositor's locked modifiers. Do not guess silently.
- uinput's `LED_CAPSL` output is an **indicator request**, not the compositor's
  lock state. Advertising `EV_LED`/`LED_CAPSL` was not tested and is not
  required for typing. The virtual device's LED write-back behavior is an open
  question (§6).

### 2.7 Lifecycle, readiness, duplicates, and crash safety

**Create once, early.** The probe's real sequence showed a settle delay:

- Immediately after `UI_DEV_CREATE`, `udevadm info` did not yet have
  `ID_INPUT*` properties, and KWin `ListKeyboards` did not list the node.
- After ~1.5 s, udev had `ID_INPUT=1`, `ID_INPUT_KEY=1`,
  `ID_INPUT_KEYBOARD=1`, and KWin listed the event node.
- With a 250 ms delay and a 2 s cap, a readiness loop is safe. Do not assume
  the device is usable in the same event-loop turn as creation.

Readiness gate implemented as:

1. `ioctl(fd, UI_GET_SYSNAME, ...)` → `inputN`; derive `/dev/input/eventX`
   from `/sys/class/input/inputN/event*` (or read the `dev` file).
2. Prefer KWin's `org.kde.KWin.InputDeviceManager.deviceAdded(QString)` signal
   on the session bus; match the sysname/event node.
3. Also poll
   `qdbus6 org.kde.KWin /org/kde/KWin/InputDevice org.kde.KWin.InputDeviceManager.ListKeyboards`
   (or the equivalent `QDBusInterface`) every 100 ms for up to 2 s.
4. Fallback if KWin D-Bus is unavailable: wait for
   `/run/udev/data/c13:<minor>` to contain `ID_INPUT_KEYBOARD=1`, or simply
   wait 250–500 ms after creation and verify the event node exists.
5. Only arm the injector after the gate passes. If it times out, show a clear
   "virtual keyboard not ready" error and keep the UI usable (copy-to-clipboard
   fallback), rather than silently dropping keys.

**Duplicates.** uinput has no stable "open existing by name" API. Do not try to
find and reuse a previous device by name; a stale device may be from a dead
process and cannot be adopted safely. Rely on:

- one process instance (KDBusService `Unique`), and
- kernel cleanup on process exit, including crash/`SIGKILL` (verified).

On startup, create a fresh device. A name such as
`"PastelKeys Virtual Keyboard"` plus stable vendor/product is for diagnostics
and user trust, not for reopening.

**Clean exit / stuck modifiers.** Track every synthetic key that is down. On
hide/disable/quit, send release events for all of them (Shift, Ctrl, Alt,
Super, letters) before `UI_DEV_DESTROY`. This is the ADR's release-all safety
requirement. A `SIGKILL` cannot run cleanup, but the kernel removes the device
and therefore its key state; the compositor should not retain a stuck modifier
from a destroyed device.

**Cleanup evidence:** the probe was killed with `SIGKILL` while holding the
device; `exists_after_sigkill=no`, and KWin no longer listed the node. A normal
`UI_DEV_DESTROY` also removed it immediately. This is verified kernel behavior,
not an inference from documentation.

### 2.8 Live verification outputs (real, from this machine)

Create/hold/destroy probe (representative output; the sysname/event number
changes per run):

```console
$ ./uinput_probe --hold 8
uinput protocol version: 5
created sysfs node: /sys/class/input/input29
created event node: /dev/input/event21
device name: PastelKeys Virtual Keyboard (probe)
device id: bustype=0x0003 vendor=0x1209 product=0x0001 version=0x0001
sysfs capabilities/ev: 3
sysfs capabilities/key: 2000ffd20180001f ff7ffffffffffffe
EVIOCGBIT: cannot open /dev/input/event21: Permission denied
/proc/bus/input/devices:
I: Bus=0003 Vendor=1209 Product=0001 Version=0001
N: Name="PastelKeys Virtual Keyboard (probe)"
P: Phys=pastelkeys/input29
S: Sysfs=/devices/virtual/input/input29
U: Uniq=
H: Handlers=sysrq kbd event21
B: PROP=0
B: EV=3
B: KEY=2000ffd20180001f ff7ffffffffffffe
holding for 8 s (no events written)
UI_DEV_DESTROY ok
exists_after_destroy=no
```

The `EVIOCGBIT` failure is a **file-permission** limitation, not a uinput
failure: `/dev/input/event21` is `root:input 0660` and has no ACL for `ben`;
opening it requires the `input` group. PastelKeys does not need to open its own
event node to inject; it already knows the capabilities it set. For diagnostics,
read `/sys/class/input/input29/capabilities/key` (world-readable), which showed
the same key bitmap. Do not add the user to `input` just for this.

udev and KWin after settling:

```console
$ udevadm info -q property -n /dev/input/event21 | rg '^(ID_INPUT|ID_INPUT_KEY|ID_INPUT_KEYBOARD|ID_VENDOR|ID_MODEL|DEVPATH|DEVNAME)'
DEVPATH=/devices/virtual/input/input29/event21
DEVNAME=/dev/input/event21
ID_INPUT=1
ID_INPUT_KEY=1
ID_INPUT_KEYBOARD=1
ID_VENDOR=PastelKeys_Virtual_Keyboard_probe_
ID_MODEL=PastelKeys_Virtual_Keyboard_probe_

$ qdbus6 org.kde.KWin /org/kde/KWin/InputDevice org.kde.KWin.InputDeviceManager.ListKeyboards
event3
event4
event7
event21

$ qdbus6 org.kde.KWin /org/kde/KWin/InputDevice/event21 org.freedesktop.DBus.Properties.GetAll org.kde.KWin.InputDevice
...
keyboard: true
isVirtual: true
alphaNumericKeyboard: true
name: PastelKeys Virtual Keyboard (probe)
product: 1
vendor: 4617
sysName: event21
...
```

`vendor: 4617` is decimal for `0x1209`, matching the `uinput_setup` id. KWin's
`isVirtual=true` is important: the device is recognized as synthetic, and KWin
still classifies it as a keyboard. This supports the uinput backend without a
kernel patch or compositor-specific virtual-keyboard protocol.

The immediate-after-create state was also observed: `ListKeyboards` did **not**
yet contain `event21`, and udev had no `ID_INPUT_KEYBOARD`. About 1.5 s later it
did. That is why §2.7 insists on a readiness gate.

Cleanup after `SIGKILL`:

```console
$ ./uinput_probe --hold 30 & pid=$!
created sysfs node: /sys/class/input/input31
created event node: /dev/input/event23
exists_before=yes
$ kill -9 $pid
$ test -e /sys/class/input/input31 && echo yes || echo no
no
```

KWin's D-Bus object for `event23` also disappeared after the kill. Kernel cleanup
is reliable; a normal `UI_DEV_DESTROY` is still preferred for deterministic
timing and for releasing modifiers before the device vanishes.

### 2.9 Device name, vendor/product, and user-facing identity

- `uinput_setup.name` is free-form but limited to 79 bytes + NUL. Use
  `"PastelKeys Virtual Keyboard"` (28 bytes) and keep it stable.
- `id.bustype=BUS_USB`, `id.vendor=0x1209`, `id.product=0x0001` worked. These
  values are not a claim of USB-IF assignment; they are a local identity. If the
  app is packaged broadly, choose a documented pair and keep it consistent so
  users/administrators can recognize the device in `libinput list-devices`,
  KWin, or udev logs.
- Do not use a name that impersonates a physical keyboard vendor. KWin exposes
  the name and `isVirtual=true`, and users can see it.
- `UI_SET_PHYS` is optional. The kernel already set `Phys=pastelkeys/inputN`
  for the probe. If a custom physical path is desired, call `UI_SET_PHYS`
  before `UI_DEV_CREATE`; it is not required for typing.

### 2.10 Security and permission notes for uinput

- `/dev/uinput` is a privileged input-injection interface. The ACL grants the
  logged-in user access on this system, but that is a distribution/desktop
  policy, not a portable guarantee. If open fails with `EACCES`, show a precise
  message and do not fall back to `sudo` or a setuid helper.
- Do not add a udev rule or change `/dev/uinput` permissions as part of the app.
  Packaging documentation can explain the distribution expectation, but the
  app must fail closed.
- A process that can open `/dev/uinput` can synthesize any key, including
  Ctrl+Alt+Delete or terminal commands. PastelKeys should expose only the
  on-screen keys it renders, validate lengths, and never accept arbitrary
  keycode sequences from untrusted input. This is a security review item.
- `O_CLOEXEC` prevents leaked fds into child processes. A single-instance
  KDBusService avoids two virtual keyboards and duplicate typing.

---

## 3. Unicode and non-ASCII text

### 3.1 Why raw uinput cannot type arbitrary Unicode

uinput injects **key codes**, not characters. The compositor translates a key
code through the active xkb keymap, group, and modifier/lock state. There is no
`type this Unicode string` ioctl. To type a character directly, the active keymap
must have a key/level that produces it, and the app must know the keycode and
modifiers.

The verified US keymap has only US ASCII plus some extra symbols. `xkbcli
how-to-type` found no direct key for `é`:

```console
$ xkbcli how-to-type --keymap=keymap.txt 'é'
No direct key found
```

The keymap does expose some non-ASCII symbols on specific levels (for example
`€` on a keycode in this keymap), but relying on that is layout- and
keymap-specific. A general Unicode keyboard needs a fallback.

### 3.2 Recommended fallback: clipboard + paste

This is the standard practical solution when no input-method/virtual-keyboard
protocol is available. It has three parts: snapshot, paste, restore.

**Snapshot:** read the current clipboard through `KSystemClipboard` while
PastelKeys is unfocused. Verified working on KWin 6.8.3:

```console
$ ./ksysclip_probe
changed mode=0
formats(38): application/x-kde-suggestedfilename,image/png,application/x-qt-image,...
text length: 0
```

That run's clipboard contained an image, so text length was 0; the 38 formats
and `image/png` prove content was visible. A second probe read the **primary
selection** and got 5 text formats and 11610 bytes:

```console
mode=0 formats=38 textlen=0 formats_list=...,image/png,...
mode=1 formats=5 textlen=11610 formats_list=text/plain;charset=utf-8,text/plain,UTF8_STRING,TEXT,STRING
```

This proves the text MIME read path works through `KSystemClipboard`; it did not
print or modify the clipboard contents.

`KSystemClipboard` uses KWin's `ext_data_control_manager_v1`. `WAYLAND_DEBUG`
shows the bind and data-device setup:

```console
-> wl_registry#2.bind(16, "ext_data_control_manager_v1", 1, ...)
-> ext_data_control_manager_v1#41.get_data_device(...)
ext_data_control_device_v1#42.data_offer(...)
ext_data_control_device_v1#42.selection(...)
```

For contrast, plain `QClipboard` in a windowless Qt app bound `wl_data_device`
but never received `wl_data_device.selection`, and reported no formats:

```console
$ QT_QPA_PLATFORM=wayland ./qclip_probe
platform: wayland
initial ownsClipboard: 0
formats:
text length: 0
```

`WAYLAND_DEBUG` for that run showed `wl_data_device_manager.get_data_device`
and `ext_data_control_manager_v1` as a global, but no selection event. This is
the concrete reason to use `KSystemClipboard`, not plain `QClipboard`, for the
unfocused snapshot.

Implementation sketch:

```cpp
#include <KSystemClipboard>
#include <QMimeData>
#include <QClipboard>
#include <memory>

static std::unique_ptr<QMimeData> cloneMime(const QMimeData *src, qsizetype cap)
{
    auto out = std::make_unique<QMimeData>();
    if (!src) return out;
    qsizetype total = 0;
    for (const QString &fmt : src->formats()) {
        const QByteArray data = src->data(fmt);
        total += data.size();
        if (total > cap) return nullptr; // refuse absurdly large snapshots
        out->setData(fmt, data);
    }
    return out;
}

// Snapshot before modifying. KSystemClipboard::setMimeData takes ownership.
auto *cb = KSystemClipboard::instance();
std::unique_ptr<QMimeData> saved = cloneMime(cb->mimeData(QClipboard::Clipboard), 64 * 1024 * 1024);
if (!saved) { /* skip restore or warn */ }
```

Then set the text:

```cpp
auto *payload = new QMimeData;
payload->setText(text);
cb->setMimeData(payload, QClipboard::Clipboard);
```

Paste and restore:

```cpp
// inject Ctrl+V (or Ctrl+Shift+V for terminals) through the uinput backend
injectCombo(KEY_LEFTCTRL, KEY_V);

// Wait for the target to request the data. A fixed 150–300 ms is typical;
// better: wait for KSystemClipboard::changed / ownsClipboard transitions.
QTimer::singleShot(250, cb, [cb, saved = std::move(saved)]() mutable {
    // Only restore if we still own the clipboard; do not clobber a user copy.
    if (cb->ownsClipboard() && saved) {
        cb->setMimeData(saved.release(), QClipboard::Clipboard);
    }
});
```

Critical cautions:

- **Race:** the user or another app can replace the clipboard during the
  paste. Restore only if `ownsClipboard()` is still true, and keep the window
  short. Never overwrite a newer external clipboard.
- **Terminal paste:** many terminals use `Ctrl+Shift+V`, not `Ctrl+V`. Make the
  paste chord configurable; do not assume plain Ctrl+V. PastelKeys v1 can
  expose a "paste chord" setting.
- **Clipboard managers/history:** Klipper et al. may record the Unicode text.
  This is the same exposure as any copy. If the text is sensitive, the
  clipboard fallback is not appropriate; a real input method would be, and this
  environment does not provide one.
- **Password fields:** do not attempt to detect or bypass password-field paste
  restrictions. If the target blocks paste, report failure rather than trying
  to type the secret through another path.
- **Large data:** cap the snapshot size; an image/office selection can be huge.
  The clone helper above refuses above 64 MiB and the app should then skip
  restore (with a user-visible warning) rather than hang.
- **`KSystemClipboard` write path not live-tested.** This report verified the
  read path only. Writing/restoring would mutate the live clipboard, which was
  outside the safety boundary. The API is the documented KDE abstraction, but
  the round-trip needs a supervised test before shipping. Mark it as inferred.

### 3.3 Raw `ext_data_control` probe (supporting evidence)

An independent, read-only probe bound `ext_data_control_manager_v1` directly
and printed only counts, not content:

```console
$ ./extdc_probe
selection_event=1 format_count=44
```

This confirms the protocol path is present and usable at the Wayland level,
independently of KF6. It is not the recommended API; use `KSystemClipboard`.
Do not ship a custom protocol implementation unless KF6 is unavailable.

### 3.4 Layout-aware mapping is feasible (but not required for v1)

The active keymap is delivered to an unfocused client. `WAYLAND_DEBUG` from the
windowless Qt app shows:

```console
-> wl_seat#10.get_keyboard(new id wl_keyboard#30)
wl_keyboard#30.repeat_info(0, 600)
wl_keyboard#30.keymap(1, fd 13, 35758)
```

No `wl_keyboard.enter` was sent; the client was not focused, but it still got
the keymap. `xkbcli dump-keymap-wayland` uses the same mechanism and produced
the `pc_us_inet(evdev)` keymap. Therefore an app can:

1. bind `wl_seat`, call `get_keyboard`, and receive `keymap`;
2. `mmap` the fd, parse with `xkb_keymap_new_from_string()`;
3. enumerate keycodes/levels and build a character → (keycode, modifiers) map
   for the active layout/group;
4. use that instead of the hard-coded US table.

This would improve non-US support substantially. It does **not** solve arbitrary
Unicode (characters absent from the keymap), and the active layout **group**
for multi-layout setups still needs handling. For v1, a US-only table is
acceptable; document the limitation and leave the keymap reader as a follow-up.
Do not claim non-US support until a real non-US layout is tested end-to-end.

---

## 4. Focus preservation with LayerShellQt

### 4.1 Protocol basis

This KWin advertises `zwlr_layer_shell_v1` version 5. LayerShellQt exposes the
keyboard-interactivity enum in
`/usr/include/LayerShellQt/window.h:64-87`:

- `KeyboardInteractivityNone = 0`
- `KeyboardInteractivityExclusive = 1`
- `KeyboardInteractivityOnDemand = 2`

The intended behavior of `None` is that the surface does not receive keyboard
focus; pointer/touch input can still be delivered. That is exactly what an
on-screen keyboard wants: the user taps keys, but the focused text field keeps
the keyboard focus and receives the injected keys.

The compile-verified LayerShellQt snippet is:

```cpp
#include <LayerShellQt/Window>
#include <QWindow>

auto *layer = LayerShellQt::Window::get(window);
layer->setLayer(LayerShellQt::Window::LayerTop);
layer->setKeyboardInteractivity(
    LayerShellQt::Window::KeyboardInteractivityNone);
LayerShellQt::Window::Anchors anchors(
    LayerShellQt::Window::AnchorBottom | LayerShellQt::Window::AnchorLeft |
    LayerShellQt::Window::AnchorRight);
anchors |= LayerShellQt::Window::AnchorBottom;
layer->setAnchors(anchors);
layer->setExclusiveZone(0); // do not reserve screen space unless desired
layer->setScope(QStringLiteral("pastelkeys"));
```

The initial compile attempt failed because `setAnchors()` does not accept a
raw `int` bitwise expression. Build an `Anchors` value explicitly, as above.
This is a real API detail from the installed header, not a guess.

### 4.2 What is verified vs inferred

**Verified:** LayerShellQt 6.8.3 headers and CMake target are installed;
`LayerShellQt::Window::KeyboardInteractivityNone` exists; the snippet compiles
and links.

**Not verified live:** that clicking a `KeyboardInteractivityNone` surface
preserves the previously focused window's keyboard focus on this exact KWin
build. That behavioral test requires a real layer surface and a focused target,
and was deliberately not run under the safety boundary. The protocol semantics
and KWin's implementation strongly support it, but the acceptance test must be
done in a supervised scratch session.

**Recommended T-01 test (human-supervised):**

1. Open a scratch text editor with a visible caret.
2. Show the PastelKeys layer surface with `KeyboardInteractivityNone`.
3. Click the editor (confirm caret/focus).
4. Click a PastelKeys key; verify the character appears in the editor, not in a
   PastelKeys widget and not in a terminal/other window.
5. Click a second key; verify focus did not move to the layer surface.
6. Hide the keyboard; verify all synthetic modifiers were released.
7. Repeat with a terminal to exercise paste-chord differences.

Do this in a disposable VM or a dedicated user session, not on the live
desktop, until the behavior is trusted.

### 4.3 Focus edge cases to design for

- **Pointer click focus policy:** KWin's click-to-focus may focus a layer
  surface if it is interactive. `KeyboardInteractivityNone` is the main lever;
  also avoid `Qt::WindowActive`/`activateWindow()` on show. Do not call
  `requestActivate()`.
- **On-demand mode:** useful for a settings dialog or a keyboard that
  occasionally needs text input. Do not use it for the main typing surface; it
  can steal focus.
- **Exclusive mode:** only for a modal text-entry UI that intentionally takes
  focus (e.g. a search field inside the keyboard). It must not be the default.
- **Close/hide:** release all synthetic keys before hiding/unmapping; a hidden
  surface must not leave Shift/Ctrl down.
- **Virtual desktop/activity changes:** the layer surface may be hidden or
  moved; keep the uinput device alive but release held keys on hide.
- **Multi-monitor:** anchor to the active output; ensure the layer surface is
  not on a different output than the user expects. Test after the basic T-01.
- **XWayland:** native Wayland targets are the primary case; XWayland clients
  still receive uinput events through the compositor. No separate backend is
  planned (ADR-002/004). Do not add an X11 `XTEST` path.

---

## 5. Desktop integration

### 5.1 Tray icon: KStatusNotifierItem

KStatusNotifierItem is the KDE-native SNI implementation and uses
`org.kde.StatusNotifierWatcher`. Plasma 6.8.3 has the watcher and a host:

```console
$ qdbus6 org.kde.StatusNotifierWatcher /StatusNotifierWatcher \
    org.freedesktop.DBus.Properties.GetAll org.kde.StatusNotifierWatcher
IsStatusNotifierHostRegistered: true
ProtocolVersion: 0
RegisteredStatusNotifierItems: ...
```

This is the support check. If `IsStatusNotifierHostRegistered` is false, a tray
icon will not appear. Fall back to a normal window / settings entry rather than
assuming success.

Compile-verified snippet (the installed headers expose `KStatusNotifierItem`
and the CMake target `KF6::StatusNotifierItem`):

```cpp
#include <KStatusNotifierItem>
#include <QMenu>

auto *tray = new KStatusNotifierItem(parent);
tray->setCategory(KStatusNotifierItem::ApplicationStatus);
tray->setStatus(KStatusNotifierItem::Active);
tray->setTitle(QStringLiteral("PastelKeys"));
tray->setToolTipTitle(QStringLiteral("PastelKeys"));
tray->setToolTipSubTitle(QStringLiteral("On-screen keyboard"));
tray->setIconByName(QStringLiteral("input-keyboard"));

auto *menu = new QMenu;
QAction *showAction = menu->addAction(QStringLiteral("Show keyboard"));
QAction *settingsAction = menu->addAction(QStringLiteral("Settings"));
QAction *quitAction = menu->addAction(QStringLiteral("Quit"));
tray->setContextMenu(menu);

QObject::connect(tray, &KStatusNotifierItem::activateRequested,
                 [showAction](bool /*active*/, const QPoint & /*pos*/) {
                     showAction->trigger();
                 });
QObject::connect(showAction, &QAction::triggered, /* show window */ ...);
QObject::connect(settingsAction, &QAction::triggered, /* open settings */ ...);
QObject::connect(quitAction, &QAction::triggered, qApp, &QCoreApplication::quit);
```

API details verified in the installed headers:

- `/usr/include/KF6/KStatusNotifierItem/kstatusnotifieritem.h:407` —
  `activateRequested(bool active, const QPoint &pos)`.
- `/usr/include/KF6/KStatusNotifierItem/kstatusnotifieritem.h:561-584` —
  constructor/status/title/icon API.
- `/usr/lib/cmake/KF6StatusNotifierItem/KF6StatusNotifierItemTargets.cmake` —
  target `KF6::StatusNotifierItem`.

Runtime tray behavior was **not** tested because the probe was compile-only.
The watcher check above proves the host side. A supervised run should confirm
the icon appears, the menu opens, and "Quit" exits cleanly (releasing modifiers
and destroying the uinput device).

### 5.2 Single instance: KDBusService

Use `KDBusService` with `KDBusService::Unique` so a second launch raises the
existing instance instead of creating a second virtual keyboard:

```cpp
#include <KDBusService>

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    KDBusService service(KDBusService::Unique);
    QObject::connect(&service, &KDBusService::activateRequested,
                     [](const QStringList &, const QString &) {
                         // show/focus the keyboard window
                     });
    // ...
    return app.exec();
}
```

Header reference: `/usr/include/KF6/KDBusAddons/kdbusservice.h:60-210`
(`Unique`, `activateRequested`). CMake target: `KF6::DBusAddons` (the probe
linked it successfully). This also reduces the chance of duplicate uinput
devices and duplicate injected keys, which would otherwise be a serious bug.

### 5.3 `.desktop` file, icon, and application menu

A sample `.desktop` file at
`/tmp/pastelkeys-proto/desktop/pastelkeys.desktop` passed
`desktop-file-validate` with rc 0:

```ini
[Desktop Entry]
Type=Application
Name=PastelKeys
GenericName=On-Screen Keyboard
Comment=Accessible on-screen keyboard for KDE Plasma
Exec=pastelkeys
Icon=pastelkeys
Terminal=false
Categories=Utility;Accessibility;
Keywords=keyboard;on-screen;accessibility;input;
StartupNotify=true
StartupWMClass=pastelkeys
```

Validation and icon cache commands that actually ran:

```console
$ desktop-file-validate /tmp/pastelkeys-proto/desktop/pastelkeys.desktop
$ echo $?
0
$ gtk-update-icon-cache -f -t /tmp/pastelkeys-proto/desktop/hicolor
gtk-update-icon-cache: Cache file created successfully.
$ update-desktop-database /tmp/pastelkeys-proto/desktop
$ echo $?
0
```

`kbuildsycoca6` exists on this system. After installing the desktop file,
`kbuildsycoca6` may be needed for Plasma to pick it up; packaging post-install
scripts typically run it. Do not edit the user's menu database manually.

### 5.4 Taskbar pinning: no supported programmatic API

This is a real limitation, not a missing flag. The user's Plasma taskbar
launchers are stored as a `launchers=` value inside
`~/.config/plasma-org.kde.plasma.desktop-appletsrc` under a
`[Containers]...[Configuration][General]` section. The value was observed at
line 50 of that file. It is a serialized `;`-separated list of
`applications:...` entries managed by plasmashell.

- There is no supported public API to ask Plasma "pin this application to the
  taskbar".
- Editing the config file directly is fragile: plasmashell caches the model,
  may overwrite the file, and the exact section/order is implementation detail.
  A restart of plasmashell is usually required, which is disruptive.
- KDE bug 446739 tracks the lack of a supported pinning API/CLI. Do not build a
  feature that promises automatic pinning.

Recommendation: do **not** auto-pin. On first run, show a one-time tip:
"Right-click the PastelKeys icon in the taskbar and choose Pin." That is the
supported user flow. If a future KDE version exposes an API, revisit then.

### 5.5 Autostart and session integration

- A user-level autostart entry (`~/.config/autostart/pastelkeys.desktop`) is the
  normal way to start the tray service at login. It is a user file, not a
  system-wide change.
- Do not start the keyboard visible by default; start in the tray and show on
  demand. This avoids stealing attention and makes the `KeyboardInteractivity`
  behavior explicit.
- On session logout, the app should get a normal quit path; `KDBusService`
  and Qt's `aboutToQuit` are the places to release modifiers and destroy the
  uinput device. If the session kills the process, kernel cleanup still applies.
- Wayland session only. Do not add an X11 backend for v1; there is no X11
  session on the target, and `xdotool` is X11-only.

---

## 6. Verified, inferred, and open questions

### 6.1 Verified on this machine

| Item | Evidence |
|---|---|
| uinput protocol 5; open as `ben` works | probe output, `UI_GET_VERSION=5` |
| Device appears as keyboard in udev and KWin | `ID_INPUT_KEYBOARD=1`; KWin `keyboard=true`, `isVirtual=true` |
| Device removal on close, `UI_DEV_DESTROY`, and `SIGKILL` | probe cleanup outputs; sysfs node gone |
| Readiness delay after create | immediate state lacked `ID_INPUT*`/KWin listing; ~1.5 s later present |
| US keymap and evdev code mapping | `xkbcli dump-keymap-wayland`; `how-to-type` |
| Caps/Shift XOR | `xkb_caps_probe` output |
| No Wayland virtual-keyboard/input-method globals | `wayland-info` filtered output |
| Layer shell and ext_data_control present | `wayland-info` |
| QClipboard unfocused limitation | `qclip_probe` + `WAYLAND_DEBUG` |
| KSystemClipboard unfocused read works | `ksysclip_probe` (38 formats, image; primary text 11610 bytes) |
| Tray watcher/host present | `IsStatusNotifierHostRegistered: true` |
| Desktop file validates; icon cache works | `desktop-file-validate` rc 0; `gtk-update-icon-cache` success |
| KStatusNotifierItem/LayerShellQt/KDBusAddons compile | `pk_integration_probe` built rc 0 |

### 6.2 Inferred (strong but not behaviorally tested live)

- uinput events are delivered to the focused window on KWin/Wayland. This is
  the normal kernel/libinput/compositor input path; the device is accepted as a
  keyboard, but no event was injected under the safety rule.
- `KeyboardInteractivityNone` preserves the target's keyboard focus when the
  layer surface is clicked. Protocol semantics support it; T-01 must confirm.
- KSystemClipboard write/restore works analogously to read. Only read was
  verified; the write path is documented API but not exercised.
- Caps LED sysfs updates track the compositor's Lock state live. The LED was
  readable and matched the current off state, but no toggle was performed.
- Klipper/history behavior for the pasted text; not exercised.

### 6.3 Known limitations / open questions

1. **No live injection test (T-01).** This is the largest open item. It requires
   a human-supervised scratch app/VM. Until then, do not claim end-to-end
   typing is verified.
2. **Caps state without LED.** If no physical Caps LED is available, the app
   cannot query the compositor's Lock state while unfocused. Options: assume
   off with a warning, or provide a reset. Do not silently desync.
3. **Non-US layouts.** The keymap is available, but active group/modifier
   handling is not implemented/tested. v1 is US-only; document it.
4. **Clipboard races and terminal paste.** Snapshot/restore is best-effort.
   Restore only if still owned; make the paste chord configurable; Klipper may
   retain text. Sensitive text should not use the clipboard fallback.
5. **Password fields / paste blocking.** The fallback may not work. Report
   failure; do not bypass restrictions.
6. **ext_data_control exposure.** KWin exposes clipboard data to unprivileged
   same-session clients. The probe read text and image formats without focus.
   Treat clipboard content as sensitive: do not log it, do not persist it, cap
   it. This is a security-review item, not a reason to avoid the API.
7. **KWin-specific integration.** The readiness D-Bus service and
   `ext_data_control` behavior are KDE/KWin-specific. The uinput backend is
   generic Linux, but the readiness gate and clipboard fallback need per-desktop
   fallbacks. The target is KDE Plasma 6; do not claim GNOME support.
8. **No X11 backend.** Out of scope for v1; target is Wayland.
9. **uinput permission varies.** The ACL here grants the user; other systems
   may require setup. Fail closed with a clear message; do not bundle setuid.
10. **No taskbar pin API.** Manual right-click pin is the supported flow.
11. **EVIOCGBIT of the virtual event node denied.** Not needed for injection;
    sysfs capabilities are readable. Do not add the user to `input`.
12. **No `libinput` CLI.** KWin D-Bus/udev/sysfs were used instead. If a future
    test needs `libinput list-devices`, install `libinput-tools` (a test tool,
    not a runtime dependency).

---

## 7. Prototype artifacts and how to reproduce

All prototypes are under `/tmp/pastelkeys-proto/` and are throwaway, not part
of the app source tree.

| Path | Purpose | Status |
|---|---|---|
| `uinput_probe.cpp` / `uinput_probe` | create/hold/inspect/destroy uinput keyboard; no event writes | built and run |
| `evdev-map.md` / `evdev-map.csv` | generated key table | complete |
| `keymap.txt` | dumped KWin/US xkb keymap | complete |
| `xkb_caps_probe.c` | libxkbcommon Shift/Caps probe | built and run |
| `qclip/qclip_probe` | plain QClipboard unfocused probe | built and run |
| `qclip/ksysclip_probe`, `qclip/ksysclip2` | KSystemClipboard read probe | built and run |
| `extdc/extdc_probe` | raw ext_data_control read probe | built and run |
| `qt-integration/` | KStatusNotifierItem + KDBusService + LayerShellQt compile probe | built, not run |
| `desktop/pastelkeys.desktop` | sample desktop entry | validates |
| `desktop/hicolor/` | sample icon theme | cache command works |

Build examples:

```console
# uinput probe
g++ -O2 -std=c++20 -o /tmp/pastelkeys-proto/uinput_probe \
    /tmp/pastelkeys-proto/uinput_probe.cpp

# xkb caps probe
gcc -O2 -o /tmp/pastelkeys-proto/xkb_caps_probe \
    /tmp/pastelkeys-proto/xkb_caps_probe.c $(pkg-config --cflags --libs xkbcommon)

# Qt/KF6 integration compile probe
cmake -S /tmp/pastelkeys-proto/qt-integration -B /tmp/pastelkeys-proto/qt-integration/build
cmake --build /tmp/pastelkeys-proto/qt-integration/build
```

The integration probe's CMake target is `pk_integration_probe`; it links
`Qt6::Widgets`, `KF6::StatusNotifierItem`, `KF6::DBusAddons`, and
`LayerShellQt::Interface`.

---

## 8. Recommendations to the architect / CTO

1. **Keep uinput as the v1 injection backend** (ADR-004). It is the only
   general path available on this KWin; there is no virtual-keyboard or
   input-method-v2 protocol. The device is accepted as a virtual keyboard.
2. **Create the device at startup, not lazily**, and gate injection on a
   readiness signal (KWin `deviceAdded`/`ListKeyboards`, udev fallback, 2 s
   timeout). This avoids the observed settle race and lost first key.
3. **Use `KSystemClipboard` for Unicode snapshot/paste/restore.** Correct the
   ADR-002/A4 assumption that plain `QClipboard` suffices. `QClipboard` is
   verified unable to read the unfocused clipboard on this KWin.
4. **Set `KeyboardInteractivityNone`** on the main layer surface and never call
   `activateWindow()`/`requestActivate()`. Run the supervised T-01 focus test
   before claiming the central UX behavior.
5. **US-only v1 is acceptable**, but record the keymap finding: the compositor
   keymap is available to unfocused clients, so non-US support is a feasible
   later enhancement, not a dead end. Do not claim it until tested.
6. **Do not promise automatic taskbar pinning.** Show a one-time manual pin
   tip. There is no supported Plasma API; editing appletsrc is fragile.
7. **Treat clipboard content as sensitive.** ext_data_control is readable by
   same-session clients; do not log or persist clipboard data; cap snapshots.
8. **Add a security review** for the uinput capability (arbitrary key
   synthesis), single-instance enforcement, release-all safety, and clipboard
   handling.
9. **Add the supervised acceptance tests** in §4.2 and a clipboard round-trip
   test in a scratch session before release. The current report is explicit
   that these were not run under the safety boundary.

### Confidence

- **High:** uinput create/destroy/cleanup, keyboard recognition by udev/KWin,
  keymap/US mapping, Caps/Shift XOR, QClipboard limitation,
  KSystemClipboard read, tray watcher presence, desktop file/icon tooling,
  CMake integration.
- **Medium:** focus preservation with `KeyboardInteractivityNone`, uinput
  delivery to the focused window, KSystemClipboard write/restore. These are
  supported by protocol/API semantics and indirect evidence but were not
  behaviorally exercised live.
- **Low / unresolved:** Caps LED write-back to the uinput device, multi-layout
  group handling, Klipper/password-field interactions, long-run clipboard race
  behavior.

---

## Appendix A — raw evidence excerpts

These are excerpts from the actual commands run on 2026-12-03. Long outputs are
trimmed to the relevant lines; no values were invented. The full probe sources
and generated tables remain in `/tmp/pastelkeys-proto/`.

### A.1 `wayland-info` globals (full filtered set)

```console
interface: 'wl_compositor',                              version:  6, name:   1
interface: 'wl_shm',                                     version:  2, name:   2
interface: 'zwp_linux_dmabuf_v1',                        version:  5, name:   3
interface: 'zwp_keyboard_shortcuts_inhibit_manager_v1',  version:  1, name:   4
interface: 'wl_seat',                                    version: 11, name:  11
interface: 'wl_data_device_manager',                     version:  3, name:  15
interface: 'ext_data_control_manager_v1',                version:  1, name:  16
interface: 'zwp_primary_selection_device_manager_v1',    version:  1, name:  18
interface: 'zwlr_layer_shell_v1',                        version:  5, name:  62
interface: 'zwp_text_input_manager_v2',                  version:  1, name:  68
interface: 'zwp_text_input_manager_v3',                  version:  2, name:  69
```

No `zwp_virtual_keyboard_v1`, no `zwp_input_method_v2`, no
`zwlr_data_control_manager_v1`.

### A.2 KWin virtual keyboard object (present but unused)

The KWin `/VirtualKeyboard` D-Bus properties were readable:

```console
available: true
active: true
mode: 0
visible: false
```

This is KWin's own virtual-keyboard toggle state, not a Wayland protocol that
exposes text injection to the app. The project did not use it; uinput remains
the backend. Do not build on this property without investigating its semantics
and stability.

### A.3 Klipper cross-check

Klipper's D-Bus reported a non-empty clipboard while plain `QClipboard`
reported nothing:

```console
$ qdbus6 org.kde.klipper /klipper org.kde.klipper.klipper.getClipboardContents
▨ 2156x89
```

This is an image placeholder/dimensions, not text. It proves the clipboard was
not empty and that the QClipboard result was a visibility limitation, not an
empty clipboard.

### A.4 `desktop-file-validate` and icon cache

```console
$ desktop-file-validate /tmp/pastelkeys-proto/desktop/pastelkeys.desktop
$ echo $?
0
$ gtk-update-icon-cache -f -t /tmp/pastelkeys-proto/desktop/hicolor
gtk-update-icon-cache: Cache file created successfully.
$ update-desktop-database /tmp/pastelkeys-proto/desktop
$ echo $?
0
```

### A.5 Integration probe build

```console
$ cmake --build /tmp/pastelkeys-proto/qt-integration/build
[ 50%] Building CXX object CMakeFiles/pk_integration_probe.dir/main.cpp.o
[100%] Linking CXX executable pk_integration_probe
[100%] Built target pk_integration_probe
```

This proves the headers, CMake targets, and API calls compile/link. It does not
prove tray/layer behavior at runtime.

---

## Appendix B — exact references checked

Kernel/UAPI:

- `/usr/include/linux/uinput.h:46` — `UINPUT_VERSION 5`
- `/usr/include/linux/uinput.h:64-65` — `UI_DEV_CREATE`, `UI_DEV_DESTROY`
- `/usr/include/linux/uinput.h:67-71` — `struct uinput_setup`
- `/usr/include/linux/uinput.h:100` — `UI_DEV_SETUP`
- `/usr/include/linux/uinput.h:137-147` — `UI_SET_EVBIT`, `UI_SET_KEYBIT`
- `/usr/include/linux/uinput.h:161` — `UI_GET_SYSNAME`
- `/usr/include/linux/uinput.h:223-231` — legacy `struct uinput_user_dev`
- `/usr/include/linux/input.h:26-45` — `struct input_event`
- `/usr/include/linux/input.h:57-62` — `struct input_id`
- `/usr/include/linux/input-event-codes.h:39-41` — `KEY_ESC`, `KEY_1`..`KEY_0`
- `/usr/include/linux/input-event-codes.h:86-134` — letters and punctuation
- `/usr/include/linux/input-event-codes.h:837-838` — `KEY_LEFTMETA`/`KEY_RIGHTMETA`

Qt/KDE:

- `/usr/include/LayerShellQt/window.h:64-87` — keyboard interactivity enum
- `/usr/include/KF6/KStatusNotifierItem/kstatusnotifieritem.h:407` —
  `activateRequested`
- `/usr/include/KF6/KStatusNotifierItem/kstatusnotifieritem.h:561-584` — SNI
  constructor/status/title/icon API
- `/usr/include/KF6/KGuiAddons/ksystemclipboard.h:18-29` — KSystemClipboard
  documentation and `ext_data_control` note
- `/usr/include/KF6/KDBusAddons/kdbusservice.h:60-210` — `Unique`,
  `activateRequested`
- `/usr/lib/cmake/KF6StatusNotifierItem/KF6StatusNotifierItemTargets.cmake` —
  `KF6::StatusNotifierItem`
- `/usr/lib/cmake/LayerShellQt/LayerShellQtTargets.cmake` —
  `LayerShellQt::Interface`

Local config evidence:

- `~/.config/plasma-org.kde.plasma.desktop-appletsrc:50` — `launchers=`
  (taskbar pinning is stored in Plasma's serialized config; no supported API).
