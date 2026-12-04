#include "core/Layout.h"

namespace pastelkeys::layout {
namespace {

KeyDef letter(char lower) {
    KeyDef k;
    k.id = QString(QChar(lower));
    k.units = 1.0;
    k.type = KeyType::Char;
    k.base = QString(QChar(lower));
    k.shifted = QString(QChar(lower)).toUpper();
    k.isLetter = true;
    return k;
}

KeyDef ch(const QString& id, const QString& base, const QString& shifted = {},
          double units = 1.0) {
    KeyDef k;
    k.id = id;
    k.units = units;
    k.type = KeyType::Char;
    k.base = base;
    k.shifted = shifted;
    return k;
}

KeyDef mod(const QString& id, const QString& label, KeyType type,
           double units = 1.0) {
    KeyDef k;
    k.id = id;
    k.label = label;
    k.units = units;
    k.type = type;
    k.isModifier = true;
    return k;
}

KeyDef enterKey(double units = 2.25) {
    KeyDef k;
    k.id = QStringLiteral("enter");
    k.label = QStringLiteral("\u21B5"); // ↵
    k.units = units;
    k.type = KeyType::Enter;
    k.isEnter = true;
    return k;
}

KeyDef spaceKey(double units) {
    KeyDef k;
    k.id = QStringLiteral("space");
    k.units = units;
    k.type = KeyType::Space;
    return k;
}

// Classic ANSI-style QWERTY rows. Every row totals 15 units, so the left and
// right edges stay aligned while the key sizes follow familiar keyboard
// proportions.
QVector<QVector<KeyDef>> buildClassic() {
    QVector<QVector<KeyDef>> rows;

    rows.append({
        mod(QStringLiteral("escape"), QStringLiteral("Esc"), KeyType::Escape),
        ch(QStringLiteral("n1"), QStringLiteral("1"), QStringLiteral("!")),
        ch(QStringLiteral("n2"), QStringLiteral("2"), QStringLiteral("@")),
        ch(QStringLiteral("n3"), QStringLiteral("3"), QStringLiteral("#")),
        ch(QStringLiteral("n4"), QStringLiteral("4"), QStringLiteral("$")),
        ch(QStringLiteral("n5"), QStringLiteral("5"), QStringLiteral("%")),
        ch(QStringLiteral("n6"), QStringLiteral("6"), QStringLiteral("^")),
        ch(QStringLiteral("n7"), QStringLiteral("7"), QStringLiteral("&")),
        ch(QStringLiteral("n8"), QStringLiteral("8"), QStringLiteral("*")),
        ch(QStringLiteral("n9"), QStringLiteral("9"), QStringLiteral("(")),
        ch(QStringLiteral("n0"), QStringLiteral("0"), QStringLiteral(")")),
        ch(QStringLiteral("minus"), QStringLiteral("-"), QStringLiteral("_")),
        ch(QStringLiteral("equal"), QStringLiteral("="), QStringLiteral("+")),
        mod(QStringLiteral("backspace"), QStringLiteral("\u232B"),
            KeyType::Backspace, 2.0),
    });

    rows.append({
        mod(QStringLiteral("tab"), QStringLiteral("\u21E5"), KeyType::Tab, 1.5),
        letter('q'), letter('w'), letter('e'), letter('r'), letter('t'),
        letter('y'), letter('u'), letter('i'), letter('o'), letter('p'),
        ch(QStringLiteral("lbracket"), QStringLiteral("["), QStringLiteral("{")),
        ch(QStringLiteral("rbracket"), QStringLiteral("]"), QStringLiteral("}")),
        ch(QStringLiteral("backslash"), QStringLiteral("\\"),
           QStringLiteral("|"), 1.5),
    });

    rows.append({
        mod(QStringLiteral("caps"), QStringLiteral("\u21EA"), KeyType::Caps, 1.75),
        letter('a'), letter('s'), letter('d'), letter('f'), letter('g'),
        letter('h'), letter('j'), letter('k'), letter('l'),
        ch(QStringLiteral("semicolon"), QStringLiteral(";"), QStringLiteral(":")),
        ch(QStringLiteral("apostrophe"), QStringLiteral("'"),
           QStringLiteral("\"")),
        enterKey(),
    });

    rows.append({
        mod(QStringLiteral("shift_l"), QStringLiteral("\u21E7"), KeyType::Shift,
            2.25),
        letter('z'), letter('x'), letter('c'), letter('v'), letter('b'),
        letter('n'), letter('m'),
        ch(QStringLiteral("comma"), QStringLiteral(","), QStringLiteral("<")),
        ch(QStringLiteral("period"), QStringLiteral("."), QStringLiteral(">")),
        ch(QStringLiteral("slash"), QStringLiteral("/"), QStringLiteral("?")),
        mod(QStringLiteral("shift_r"), QStringLiteral("\u21E7"), KeyType::Shift,
            2.75),
    });

    rows.append({
        mod(QStringLiteral("ctrl_l"), QStringLiteral("Ctrl"), KeyType::Ctrl,
            1.25),
        mod(QStringLiteral("super_l"), QStringLiteral("Super"), KeyType::Super,
            1.25),
        mod(QStringLiteral("alt_l"), QStringLiteral("Alt"), KeyType::Alt, 1.25),
        spaceKey(5.0),
        mod(QStringLiteral("alt_r"), QStringLiteral("Alt"), KeyType::Alt, 1.25),
        mod(QStringLiteral("super_r"), QStringLiteral("Super"), KeyType::Super,
            1.25),
        mod(QStringLiteral("ctrl_r"), QStringLiteral("Ctrl"), KeyType::Ctrl,
            1.25),
        mod(QStringLiteral("layer"), QStringLiteral("Sym"), KeyType::LayerNext,
            1.25),
        mod(QStringLiteral("hide"), QStringLiteral("\u2304"), KeyType::Hide,
            1.25),
    });

    return rows;
}

// Secondary layout: a dense special-character page. It keeps the same
// left/right control columns as the classic layout so muscle memory carries
// over, but fills the center with characters that have no dedicated classic
// key.
QVector<QVector<KeyDef>> buildSymbols() {
    QVector<QVector<KeyDef>> rows;

    rows.append({
        mod(QStringLiteral("escape"), QStringLiteral("Esc"), KeyType::Escape),
        ch(QStringLiteral("tilde"), QStringLiteral("~")),
        ch(QStringLiteral("grave"), QStringLiteral("`")),
        ch(QStringLiteral("bar"), QStringLiteral("|")),
        ch(QStringLiteral("bullet"), QStringLiteral("\u2022")),
        ch(QStringLiteral("sqrt"), QStringLiteral("\u221A")),
        ch(QStringLiteral("pi"), QStringLiteral("\u03C0")),
        ch(QStringLiteral("divide"), QStringLiteral("\u00F7")),
        ch(QStringLiteral("times"), QStringLiteral("\u00D7")),
        ch(QStringLiteral("euro"), QStringLiteral("\u20AC")),
        ch(QStringLiteral("pound"), QStringLiteral("\u00A3")),
        ch(QStringLiteral("caret"), QStringLiteral("^")),
        ch(QStringLiteral("degree"), QStringLiteral("\u00B0")),
        mod(QStringLiteral("backspace"), QStringLiteral("\u232B"),
            KeyType::Backspace, 2.0),
    });

    rows.append({
        mod(QStringLiteral("tab"), QStringLiteral("\u21E5"), KeyType::Tab, 1.5),
        ch(QStringLiteral("equal"), QStringLiteral("=")),
        ch(QStringLiteral("plus"), QStringLiteral("+")),
        ch(QStringLiteral("percent"), QStringLiteral("%")),
        ch(QStringLiteral("copyright"), QStringLiteral("\u00A9")),
        ch(QStringLiteral("registered"), QStringLiteral("\u00AE")),
        ch(QStringLiteral("check"), QStringLiteral("\u2713")),
        ch(QStringLiteral("cent"), QStringLiteral("\u00A2")),
        ch(QStringLiteral("section"), QStringLiteral("\u00A7")),
        ch(QStringLiteral("micro"), QStringLiteral("\u00B5")),
        ch(QStringLiteral("pilcrow"), QStringLiteral("\u00B6")),
        ch(QStringLiteral("yen"), QStringLiteral("\u00A5")),
        ch(QStringLiteral("backslash"), QStringLiteral("\\"), {}, 1.5),
        ch(QStringLiteral("slash"), QStringLiteral("/")),
    });

    rows.append({
        mod(QStringLiteral("caps"), QStringLiteral("\u21EA"), KeyType::Caps, 1.75),
        ch(QStringLiteral("lbrace"), QStringLiteral("{")),
        ch(QStringLiteral("rbrace"), QStringLiteral("}")),
        ch(QStringLiteral("lt"), QStringLiteral("<")),
        ch(QStringLiteral("gt"), QStringLiteral(">")),
        ch(QStringLiteral("le"), QStringLiteral("\u2264")),
        ch(QStringLiteral("ge"), QStringLiteral("\u2265")),
        ch(QStringLiteral("ne"), QStringLiteral("\u2260")),
        ch(QStringLiteral("approx"), QStringLiteral("\u2248")),
        ch(QStringLiteral("lbracket"), QStringLiteral("[")),
        ch(QStringLiteral("rbracket"), QStringLiteral("]")),
        ch(QStringLiteral("qmark"), QStringLiteral("?")),
        enterKey(),
    });

    rows.append({
        mod(QStringLiteral("shift_l"), QStringLiteral("\u21E7"), KeyType::Shift,
            2.25),
        ch(QStringLiteral("semicolon"), QStringLiteral(";")),
        ch(QStringLiteral("colon"), QStringLiteral(":")),
        ch(QStringLiteral("apostrophe"), QStringLiteral("'")),
        ch(QStringLiteral("quote"), QStringLiteral("\"")),
        ch(QStringLiteral("comma"), QStringLiteral(",")),
        ch(QStringLiteral("period"), QStringLiteral(".")),
        ch(QStringLiteral("bang"), QStringLiteral("!")),
        ch(QStringLiteral("at"), QStringLiteral("@")),
        ch(QStringLiteral("hash"), QStringLiteral("#")),
        ch(QStringLiteral("dollar"), QStringLiteral("$")),
        mod(QStringLiteral("shift_r"), QStringLiteral("\u21E7"), KeyType::Shift,
            2.75),
    });

    rows.append({
        mod(QStringLiteral("ctrl_l"), QStringLiteral("Ctrl"), KeyType::Ctrl,
            1.25),
        mod(QStringLiteral("super_l"), QStringLiteral("Super"), KeyType::Super,
            1.25),
        mod(QStringLiteral("alt_l"), QStringLiteral("Alt"), KeyType::Alt, 1.25),
        spaceKey(5.0),
        mod(QStringLiteral("alt_r"), QStringLiteral("Alt"), KeyType::Alt, 1.25),
        mod(QStringLiteral("super_r"), QStringLiteral("Super"), KeyType::Super,
            1.25),
        mod(QStringLiteral("ctrl_r"), QStringLiteral("Ctrl"), KeyType::Ctrl,
            1.25),
        mod(QStringLiteral("layer"), QStringLiteral("ABC"), KeyType::LayerNext,
            1.25),
        mod(QStringLiteral("hide"), QStringLiteral("\u2304"), KeyType::Hide,
            1.25),
    });

    return rows;
}

} // namespace

const QVector<QVector<KeyDef>>& rows(Layer layer) {
    static const QVector<QVector<KeyDef>> classic = buildClassic();
    static const QVector<QVector<KeyDef>> symbols = buildSymbols();
    switch (layer) {
    case Layer::Classic: return classic;
    case Layer::Symbols: return symbols;
    }
    return classic;
}

double rowUnits(const QVector<KeyDef>& row) {
    double total = 0.0;
    for (const KeyDef& k : row)
        total += k.units;
    return total;
}

} // namespace pastelkeys::layout
