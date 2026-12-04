// PastelKeys — design tokens
// Single source of truth for the pastel, earthy visual language.
// Values are 0xAARRGGBB (opaque unless noted). Use pastelkeys::theme::color().
#pragma once

#include <QColor>
#include <cstdint>

namespace pastelkeys::theme {

// Wrap a 0xAARRGGBB token into a QColor.
inline QColor color(std::uint32_t argb) { return QColor::fromRgba(argb); }

// ---------------------------------------------------------------------------
// Light palette (primary). Warm cream, muted sage, soft terracotta, dusty rose.
// ---------------------------------------------------------------------------
namespace light {
// Window / surfaces
inline constexpr std::uint32_t WindowBg        = 0xFFF4ECE2; // warm cream
inline constexpr std::uint32_t WindowBgSoft    = 0xFFEFE5D8; // header/footer strip
inline constexpr std::uint32_t WindowBorder    = 0xFFE1D4C3; // warm hairline
inline constexpr std::uint32_t Shadow          = 0x2E463A2C; // 18% warm brown-black

// Standard key
inline constexpr std::uint32_t KeyFace         = 0xFFFBF7F1; // near-white cream
inline constexpr std::uint32_t KeyFaceHover     = 0xFFF5EDE3;
inline constexpr std::uint32_t KeyFacePressed   = 0xFFEADFD2;
inline constexpr std::uint32_t KeyBorder        = 0xFFE4D8C9;
inline constexpr std::uint32_t KeyText          = 0xFF453D36; // warm charcoal
inline constexpr std::uint32_t KeyTextMuted     = 0xFF8A7E70;

// Modifier key (muted sage)
inline constexpr std::uint32_t ModFace          = 0xFFCBD8C3;
inline constexpr std::uint32_t ModFaceHover      = 0xFFC2D1B9;
inline constexpr std::uint32_t ModFacePressed    = 0xFFB5C6AB;
inline constexpr std::uint32_t ModText           = 0xFF3D4A39;
inline constexpr std::uint32_t ModBorder         = 0xFFB9C8AE;

// Accent / active toggle (soft terracotta)
inline constexpr std::uint32_t Accent           = 0xFFC98A6B;
inline constexpr std::uint32_t AccentHover       = 0xFFC07E5E;
inline constexpr std::uint32_t AccentPressed     = 0xFFB27253;
inline constexpr std::uint32_t AccentText        = 0xFFFFF8F1;

// Secondary accent (dusty rose) — enter / emphasis
inline constexpr std::uint32_t Rose             = 0xFFD8A9A2;
inline constexpr std::uint32_t RoseHover         = 0xFFD09C94;
inline constexpr std::uint32_t RosePressed       = 0xFFC68F86;
inline constexpr std::uint32_t RoseText          = 0xFF4A3532;

// Caps Lock lock state — cool dusty blue, deliberately distinct from the
// terracotta used for Shift/Ctrl/Alt/Super one-shot/latched state.
inline constexpr std::uint32_t CapsFace         = 0xFFA9B7C9;
inline constexpr std::uint32_t CapsFaceHover    = 0xFF9EAFC2;
inline constexpr std::uint32_t CapsFacePressed  = 0xFF92A5BA;
inline constexpr std::uint32_t CapsText         = 0xFF2F3A45;
inline constexpr std::uint32_t CapsBorder       = 0xFF93A4B8;

// Focus ring
inline constexpr std::uint32_t FocusRing        = 0xFFC98A6B;
} // namespace light

// ---------------------------------------------------------------------------
// Warm dark variant (optional, tasteful — not black).
// ---------------------------------------------------------------------------
namespace dark {
inline constexpr std::uint32_t WindowBg        = 0xFF2B2723;
inline constexpr std::uint32_t WindowBgSoft    = 0xFF332E29;
inline constexpr std::uint32_t WindowBorder    = 0xFF463F38;
inline constexpr std::uint32_t Shadow          = 0x66000000;

inline constexpr std::uint32_t KeyFace         = 0xFF38322D;
inline constexpr std::uint32_t KeyFaceHover     = 0xFF413A34;
inline constexpr std::uint32_t KeyFacePressed   = 0xFF4B433C;
inline constexpr std::uint32_t KeyBorder        = 0xFF4D453D;
inline constexpr std::uint32_t KeyText          = 0xFFEDE4D8;
inline constexpr std::uint32_t KeyTextMuted     = 0xFFA99C8C;

inline constexpr std::uint32_t ModFace          = 0xFF46513F;
inline constexpr std::uint32_t ModFaceHover      = 0xFF4F5C48;
inline constexpr std::uint32_t ModFacePressed    = 0xFF586852;
inline constexpr std::uint32_t ModText           = 0xFFE7EEDF;
inline constexpr std::uint32_t ModBorder         = 0xFF586852;

inline constexpr std::uint32_t Accent           = 0xFFC98A6B;
inline constexpr std::uint32_t AccentHover       = 0xFFD0967A;
inline constexpr std::uint32_t AccentPressed     = 0xFFB77658;
inline constexpr std::uint32_t AccentText        = 0xFF2B2119;

inline constexpr std::uint32_t Rose             = 0xFFD8A9A2;
inline constexpr std::uint32_t RoseHover         = 0xFFE0B6AF;
inline constexpr std::uint32_t RosePressed       = 0xFFC4918A;
inline constexpr std::uint32_t RoseText          = 0xFF2E2422;

// Caps Lock lock state — cool dusty blue in the dark theme.
inline constexpr std::uint32_t CapsFace         = 0xFF5B6B7E;
inline constexpr std::uint32_t CapsFaceHover    = 0xFF66788C;
inline constexpr std::uint32_t CapsFacePressed  = 0xFF72859A;
inline constexpr std::uint32_t CapsText         = 0xFFF1F5F8;
inline constexpr std::uint32_t CapsBorder       = 0xFF72859A;

inline constexpr std::uint32_t FocusRing        = 0xFFD8A9A2;
} // namespace dark

// ---------------------------------------------------------------------------
// Metrics (device-independent pixels at scale 1.0).
// ---------------------------------------------------------------------------
namespace metrics {
inline constexpr int WindowPadding   = 14;
inline constexpr int KeyGap          = 7;
inline constexpr int KeyRadius       = 12;
inline constexpr int WindowRadius    = 18;
inline constexpr int KeyMinHeight    = 52;
inline constexpr int KeyMaxHeight    = 58;
inline constexpr int WindowBorderPx  = 1;
inline constexpr int ShadowBlur      = 26;
inline constexpr int ShadowYOffset   = 6;

inline constexpr int LabelSize       = 19; // 1u key glyph
inline constexpr int LabelSizeSmall  = 15; // shift/mods
inline constexpr int LabelSizeTiny   = 13; // legends
inline constexpr int LabelSizeIcon   = 18; // arrows / symbols

// Window footprint defaults live in core/Settings.h; canonical minimums live
// in core/Placement.h. Keeping them out of the visual palette prevents the
// persistence, resize, and theme layers from drifting apart.
} // namespace metrics

// Font family preference list (first available wins). Resolved at runtime.
inline constexpr const char *FontFamilies[] = {
    "Inter", "Noto Sans", "Cantarell", "Liberation Sans", "DejaVu Sans"};
inline constexpr int FontFamilyCount =
    static_cast<int>(sizeof(FontFamilies) / sizeof(FontFamilies[0]));

} // namespace pastelkeys::theme
