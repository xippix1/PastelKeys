#pragma once

#include <QString>
#include <QVector>

#include "core/KeyboardState.h"

namespace pastelkeys {

enum class KeyType {
    Char,      // produces base/shifted text
    Backspace,
    Enter,
    Tab,
    Space,
    Escape,
    Shift,
    Ctrl,
    Alt,
    Super,
    Caps,
    LayerNext, // toggle Classic <-> Symbols
    Hide,
    Spacer     // invisible layout filler
};

struct KeyDef {
    QString id;
    QString label;       // static label for non-char keys (ignored if empty)
    double units = 1.0;
    KeyType type = KeyType::Char;
    QString base;        // unshifted character (Char type)
    QString shifted;     // shifted character (may be empty)
    bool isLetter = false;
    bool isModifier = false; // sage styling
    bool isEnter = false;    // rose styling
};

namespace layout {

// Rows of key definitions for the requested layout.
const QVector<QVector<KeyDef>>& rows(Layer layer);

// Total unit width of a layer's first row (for sizing math / tests).
double rowUnits(const QVector<KeyDef>& row);

} // namespace layout
} // namespace pastelkeys
