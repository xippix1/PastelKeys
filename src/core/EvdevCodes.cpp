#include "core/EvdevCodes.h"

#include <linux/input-event-codes.h>

namespace pastelkeys::evdev {
namespace {

// Letters are NOT sequential in evdev; an explicit table is mandatory.
// Index 0 == 'a'.
constexpr int kLetters[26] = {
    KEY_A, KEY_B, KEY_C, KEY_D, KEY_E, KEY_F, KEY_G, KEY_H, KEY_I,
    KEY_J, KEY_K, KEY_L, KEY_M, KEY_N, KEY_O, KEY_P, KEY_Q, KEY_R,
    KEY_S, KEY_T, KEY_U, KEY_V, KEY_W, KEY_X, KEY_Y, KEY_Z};

// Index by digit value ('0' .. '9').
constexpr int kDigits[10] = {KEY_0, KEY_1, KEY_2, KEY_3, KEY_4,
                             KEY_5, KEY_6, KEY_7, KEY_8, KEY_9};

} // namespace

std::optional<EvdevKey> forAscii(QChar c) {
    const ushort u = c.unicode();
    if (u > 0x7F)
        return std::nullopt;

    if (u >= 'a' && u <= 'z')
        return EvdevKey{kLetters[u - 'a'], false};
    if (u >= 'A' && u <= 'Z')
        return EvdevKey{kLetters[u - 'A'], true};
    if (u >= '0' && u <= '9')
        return EvdevKey{kDigits[u - '0'], false};

    switch (u) {
    case ' ':  return EvdevKey{KEY_SPACE, false};
    case '\n': return EvdevKey{KEY_ENTER, false};
    case '\t': return EvdevKey{KEY_TAB, false};

    case '-': return EvdevKey{KEY_MINUS, false};
    case '_': return EvdevKey{KEY_MINUS, true};
    case '=': return EvdevKey{KEY_EQUAL, false};
    case '+': return EvdevKey{KEY_EQUAL, true};
    case '[': return EvdevKey{KEY_LEFTBRACE, false};
    case '{': return EvdevKey{KEY_LEFTBRACE, true};
    case ']': return EvdevKey{KEY_RIGHTBRACE, false};
    case '}': return EvdevKey{KEY_RIGHTBRACE, true};
    case ';': return EvdevKey{KEY_SEMICOLON, false};
    case ':': return EvdevKey{KEY_SEMICOLON, true};
    case '\'': return EvdevKey{KEY_APOSTROPHE, false};
    case '"': return EvdevKey{KEY_APOSTROPHE, true};
    case '`': return EvdevKey{KEY_GRAVE, false};
    case '~': return EvdevKey{KEY_GRAVE, true};
    case '\\': return EvdevKey{KEY_BACKSLASH, false};
    case '|': return EvdevKey{KEY_BACKSLASH, true};
    case ',': return EvdevKey{KEY_COMMA, false};
    case '<': return EvdevKey{KEY_COMMA, true};
    case '.': return EvdevKey{KEY_DOT, false};
    case '>': return EvdevKey{KEY_DOT, true};
    case '/': return EvdevKey{KEY_SLASH, false};
    case '?': return EvdevKey{KEY_SLASH, true};
    case '!': return EvdevKey{KEY_1, true};
    case '@': return EvdevKey{KEY_2, true};
    case '#': return EvdevKey{KEY_3, true};
    case '$': return EvdevKey{KEY_4, true};
    case '%': return EvdevKey{KEY_5, true};
    case '^': return EvdevKey{KEY_6, true};
    case '&': return EvdevKey{KEY_7, true};
    case '*': return EvdevKey{KEY_8, true};
    case '(': return EvdevKey{KEY_9, true};
    case ')': return EvdevKey{KEY_0, true};
    default: break;
    }
    return std::nullopt;
}

bool canTypeAscii(const QString& text) {
    for (const QChar c : text) {
        if (!forAscii(c))
            return false;
    }
    return !text.isEmpty();
}

int controlCode(const QString& name) {
    if (name == QLatin1String("Backspace")) return KEY_BACKSPACE;
    if (name == QLatin1String("Enter"))     return KEY_ENTER;
    if (name == QLatin1String("Tab"))       return KEY_TAB;
    if (name == QLatin1String("Space"))     return KEY_SPACE;
    if (name == QLatin1String("Escape"))    return KEY_ESC;
    if (name == QLatin1String("Left"))      return KEY_LEFT;
    if (name == QLatin1String("Right"))     return KEY_RIGHT;
    if (name == QLatin1String("Up"))        return KEY_UP;
    if (name == QLatin1String("Down"))      return KEY_DOWN;
    if (name == QLatin1String("Home"))      return KEY_HOME;
    if (name == QLatin1String("End"))       return KEY_END;
    return -1;
}

} // namespace pastelkeys::evdev
