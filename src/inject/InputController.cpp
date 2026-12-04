#include "inject/InputController.h"

#include "core/EvdevCodes.h"

namespace pastelkeys {

InputController::InputController(QObject* parent)
    : QObject(parent), clipboard_(&uinput_) {}

void InputController::start() {
    uinput_.start();
    emit statusChanged();
}

void InputController::setPasteChord(const QString& chord) {
    const QString c = chord.toLower();
    const bool ctrl = c.contains(QLatin1String("ctrl"));
    const bool shift = c.contains(QLatin1String("shift"));
    clipboard_.setPasteChord(ctrl, shift);
}

void InputController::sendText(const QString& text,
                              const Modifiers& modifiers) {
    if (text.isEmpty())
        return;
    if (!uinput_.isAvailable()) {
        emit statusChanged();
        return;
    }

    // Fast path: everything representable with US evdev key codes. Sticky
    // Ctrl/Alt/Super are applied per character so shortcuts work naturally.
    if (evdev::canTypeAscii(text)) {
        if (!modifiers.any()) {
            for (const QChar c : text)
                uinput_.tapChar(c);
            return;
        }
        for (const QChar c : text) {
            const auto mapped = evdev::forAscii(c);
            if (!mapped)
                break;
            Modifiers m = modifiers;
            m.shift = m.shift || mapped->shift;
            uinput_.tapCombo(m, mapped->code);
        }
        return;
    }

    // Unicode / non-US characters: clipboard paste fallback. Clipboard paste
    // cannot carry arbitrary sticky modifiers, so only use it for plain text.
    if (!modifiers.any())
        clipboard_.pasteText(text);
}

void InputController::sendControl(const QString& name,
                                  const Modifiers& modifiers) {
    if (!uinput_.isAvailable())
        return;
    const int code = evdev::controlCode(name);
    if (code >= 0)
        uinput_.tapCombo(modifiers, code);
}

void InputController::releaseAll() {
    uinput_.releaseAll();
}

} // namespace pastelkeys
