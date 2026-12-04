#pragma once

#include <QColor>
#include <QFont>

namespace pastelkeys {

// Resolved theme: concrete colors + fonts derived from theme/Palette.h.
struct Theme {
    bool dark = false;

    QColor windowBg;
    QColor windowBorder;
    QColor shadow;

    QColor keyFace;
    QColor keyFaceHover;
    QColor keyFacePressed;
    QColor keyBorder;
    QColor keyText;
    QColor keyTextMuted;

    QColor modFace;
    QColor modFaceHover;
    QColor modFacePressed;
    QColor modText;
    QColor modBorder;

    QColor accent;
    QColor accentHover;
    QColor accentPressed;
    QColor accentText;

    QColor rose;
    QColor roseHover;
    QColor rosePressed;
    QColor roseText;

    QColor capsFace;
    QColor capsFaceHover;
    QColor capsFacePressed;
    QColor capsText;
    QColor capsBorder;

    QColor focusRing;

    int windowRadius = 18;
    int keyRadius = 12;
    int keyGap = 7;
    int padding = 14;

    QFont keyFont;
    QFont smallFont;
};

Theme makeTheme(bool dark);

} // namespace pastelkeys
