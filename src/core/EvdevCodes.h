#pragma once

#include <QString>
#include <QChar>
#include <optional>

namespace pastelkeys {

// Result of mapping a character to a Linux evdev key event.
struct EvdevKey {
    int code = 0;
    bool shift = false;
};

namespace evdev {

// Map a printable ASCII character to an evdev key code + whether Shift is
// required on a US layout. Returns nullopt for non-ASCII / unmappable chars.
std::optional<EvdevKey> forAscii(QChar c);

// True if every character in `text` can be produced with evdev key codes.
bool canTypeAscii(const QString& text);

// Evdev code for a named control key ("Backspace", "Enter", "Tab", "Space",
// "Escape", "Left", "Right", "Up", "Down", "Home", "End"). Returns -1 if
// unknown.
int controlCode(const QString& name);

} // namespace evdev
} // namespace pastelkeys
