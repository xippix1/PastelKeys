#pragma once

#include <QChar>
#include <QString>

namespace pastelkeys {

// Modifier set applied around a single injected key. Kept backend-agnostic so
// tests and future backends do not need to know evdev details.
struct Modifiers {
    bool ctrl = false;
    bool alt = false;
    bool shift = false;
    bool super = false;

    bool any() const { return ctrl || alt || shift || super; }
};

// Replaceable input-injection backend. The primary implementation is
// UinputBackend (works for native Wayland, XWayland and X11). Other backends
// can be added later without touching the UI.
class IInputBackend {
public:
    virtual ~IInputBackend() = default;

    virtual bool start() = 0;
    virtual bool isAvailable() const = 0;
    virtual QString unavailableReason() const = 0;
    virtual bool isReady() const = 0;

    // Type a single character using key codes. Returns false if the character
    // is not representable (caller should fall back to the clipboard).
    virtual bool tapChar(QChar c) = 0;

    // Emit a key with optional modifiers (used for control keys, chords and the
    // clipboard paste shortcut). All pressed keys are released before returning.
    virtual bool tapCombo(const Modifiers& modifiers, int evdevCode) = 0;

    // Release every key currently held (safety on hide/exit).
    virtual void releaseAll() = 0;
};

} // namespace pastelkeys
