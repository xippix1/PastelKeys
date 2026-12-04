#pragma once

#include <QString>

#include "inject/IInputBackend.h"

namespace pastelkeys {

// Best-effort Unicode path: place text on the clipboard, synthesize the paste
// chord through the key backend, then restore the user's previous clipboard.
// The clipboard is never logged and is only restored if it still holds our
// text (so a user copy in the meantime is never clobbered).
class ClipboardInjector {
public:
    explicit ClipboardInjector(IInputBackend* keys);

    bool available() const;
    void setPasteChord(bool ctrl, bool shift);

    bool pasteText(const QString& text);

private:
    IInputBackend* keys_ = nullptr;
    bool chordCtrl_ = true;
    bool chordShift_ = false;
};

} // namespace pastelkeys
