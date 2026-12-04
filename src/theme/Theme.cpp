#include "theme/Theme.h"

#include "theme/Palette.h"

#include <QFontDatabase>
#include <QStringList>

namespace pastelkeys {
namespace {

QString preferredFamily() {
    const QStringList families = QFontDatabase::families();
    for (int i = 0; i < theme::FontFamilyCount; ++i) {
        const QString f = QString::fromLatin1(theme::FontFamilies[i]);
        if (families.contains(f))
            return f;
    }
    return QStringLiteral("Sans Serif");
}

QColor c(std::uint32_t argb) { return theme::color(argb); }

} // namespace

Theme makeTheme(bool dark) {
    Theme t;
    t.dark = dark;
    const QString family = preferredFamily();

    if (!dark) {
        using namespace theme::light;
        t.windowBg        = c(WindowBg);
        t.windowBorder    = c(WindowBorder);
        t.shadow          = c(Shadow);
        t.keyFace         = c(KeyFace);
        t.keyFaceHover    = c(KeyFaceHover);
        t.keyFacePressed  = c(KeyFacePressed);
        t.keyBorder       = c(KeyBorder);
        t.keyText         = c(KeyText);
        t.keyTextMuted    = c(KeyTextMuted);
        t.modFace         = c(ModFace);
        t.modFaceHover    = c(ModFaceHover);
        t.modFacePressed  = c(ModFacePressed);
        t.modText         = c(ModText);
        t.modBorder       = c(ModBorder);
        t.accent          = c(Accent);
        t.accentHover     = c(AccentHover);
        t.accentPressed   = c(AccentPressed);
        t.accentText      = c(AccentText);
        t.rose            = c(Rose);
        t.roseHover       = c(RoseHover);
        t.rosePressed     = c(RosePressed);
        t.roseText       = c(RoseText);
        t.capsFace        = c(CapsFace);
        t.capsFaceHover   = c(CapsFaceHover);
        t.capsFacePressed = c(CapsFacePressed);
        t.capsText        = c(CapsText);
        t.capsBorder      = c(CapsBorder);
        t.focusRing       = c(FocusRing);
    } else {
        using namespace theme::dark;
        t.windowBg        = c(WindowBg);
        t.windowBorder    = c(WindowBorder);
        t.shadow          = c(Shadow);
        t.keyFace         = c(KeyFace);
        t.keyFaceHover    = c(KeyFaceHover);
        t.keyFacePressed  = c(KeyFacePressed);
        t.keyBorder       = c(KeyBorder);
        t.keyText         = c(KeyText);
        t.keyTextMuted    = c(KeyTextMuted);
        t.modFace         = c(ModFace);
        t.modFaceHover    = c(ModFaceHover);
        t.modFacePressed  = c(ModFacePressed);
        t.modText         = c(ModText);
        t.modBorder       = c(ModBorder);
        t.accent          = c(Accent);
        t.accentHover     = c(AccentHover);
        t.accentPressed   = c(AccentPressed);
        t.accentText      = c(AccentText);
        t.rose            = c(Rose);
        t.roseHover       = c(RoseHover);
        t.rosePressed     = c(RosePressed);
        t.roseText       = c(RoseText);
        t.capsFace        = c(CapsFace);
        t.capsFaceHover   = c(CapsFaceHover);
        t.capsFacePressed = c(CapsFacePressed);
        t.capsText        = c(CapsText);
        t.capsBorder      = c(CapsBorder);
        t.focusRing       = c(FocusRing);
    }

    t.windowRadius = theme::metrics::WindowRadius;
    t.keyRadius    = theme::metrics::KeyRadius;
    t.keyGap       = theme::metrics::KeyGap;
    t.padding      = theme::metrics::WindowPadding;

    t.keyFont.setFamily(family);
    t.keyFont.setPixelSize(theme::metrics::LabelSize);
    t.keyFont.setWeight(QFont::Medium);

    t.smallFont.setFamily(family);
    t.smallFont.setPixelSize(theme::metrics::LabelSizeSmall);
    t.smallFont.setWeight(QFont::DemiBold);

    return t;
}

} // namespace pastelkeys
