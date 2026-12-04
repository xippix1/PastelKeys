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

KeyDef enterKey(double units = 1.75) {
    KeyDef k;
    k.id = QStringLiteral("enter");
    k.label = QStringLiteral("\u21B5"); // ↵
    k.units = units;
    k.type = KeyType::Enter;
    k.isEnter = true;
    return k;
}

KeyDef spacer(double units) {
    KeyDef k;
    k.id = QStringLiteral("spacer");
    k.units = units;
    k.type = KeyType::Spacer;
    return k;
}

// Shared bottom row. The three sticky injection modifiers live here so they are
// reachable from every layer without a fifth row. The row totals 12.5 units,
// matching the widest character row.
QVector<KeyDef> commonBottomRow(const QString& layerLabel) {
    return {
        mod(QStringLiteral("layer"), layerLabel, KeyType::LayerNext, 1.25),
        mod(QStringLiteral("tab"), QStringLiteral("\u21E5"), KeyType::Tab, 1.25),
        mod(QStringLiteral("caps"), QStringLiteral("\u21EA"), KeyType::Caps, 1.25),
        mod(QStringLiteral("ctrl"), QStringLiteral("Ctrl"), KeyType::Ctrl, 1.0),
        mod(QStringLiteral("alt"), QStringLiteral("Alt"), KeyType::Alt, 1.0),
        mod(QStringLiteral("super"), QStringLiteral("Super"), KeyType::Super, 1.0),
        mod(QStringLiteral("space"), QString(), KeyType::Space, 3.0),
        enterKey(1.75),
        mod(QStringLiteral("hide"), QStringLiteral("\u2304"), KeyType::Hide, 1.0),
    };
}

QVector<QVector<KeyDef>> buildLetters() {
    QVector<QVector<KeyDef>> rows;
    rows.append({spacer(0.5),
                 letter('q'), letter('w'), letter('e'), letter('r'), letter('t'),
                 letter('y'), letter('u'), letter('i'), letter('o'), letter('p'),
                 mod(QStringLiteral("backspace"), QStringLiteral("\u232B"),
                     KeyType::Backspace, 1.5),
                 spacer(0.5)});

    rows.append({spacer(0.75),
                 letter('a'), letter('s'), letter('d'), letter('f'), letter('g'),
                 letter('h'), letter('j'), letter('k'), letter('l'),
                 ch(QStringLiteral("semicolon"), QStringLiteral(";"),
                    QStringLiteral(":")),
                 ch(QStringLiteral("apostrophe"), QStringLiteral("'"),
                    QStringLiteral("\"")),
                 spacer(0.75)});

    rows.append({
        mod(QStringLiteral("shift_l"), QStringLiteral("\u21E7"), KeyType::Shift, 1.75),
        letter('z'), letter('x'), letter('c'), letter('v'), letter('b'),
        letter('n'), letter('m'),
        ch(QStringLiteral("comma"), QStringLiteral(","), QStringLiteral("<")),
        ch(QStringLiteral("period"), QStringLiteral("."), QStringLiteral(">")),
        mod(QStringLiteral("shift_r"), QStringLiteral("\u21E7"), KeyType::Shift, 1.75)});

    rows.append(commonBottomRow(QStringLiteral("123")));
    return rows;
}

QVector<QVector<KeyDef>> buildNumbers() {
    QVector<QVector<KeyDef>> rows;
    rows.append({spacer(0.5),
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
                 mod(QStringLiteral("backspace"), QStringLiteral("\u232B"),
                     KeyType::Backspace, 1.5),
                 spacer(0.5)});

    rows.append({spacer(1.25),
                 ch(QStringLiteral("minus"), QStringLiteral("-"), QStringLiteral("_")),
                 ch(QStringLiteral("slash"), QStringLiteral("/"), QStringLiteral("?")),
                 ch(QStringLiteral("colon"), QStringLiteral(":"), QString()),
                 ch(QStringLiteral("semicolon"), QStringLiteral(";"), QString()),
                 ch(QStringLiteral("lparen"), QStringLiteral("("), QString()),
                 ch(QStringLiteral("rparen"), QStringLiteral(")"), QString()),
                 ch(QStringLiteral("dollar"), QStringLiteral("$"), QString()),
                 ch(QStringLiteral("amp"), QStringLiteral("&"), QString()),
                 ch(QStringLiteral("at"), QStringLiteral("@"), QString()),
                 ch(QStringLiteral("quote"), QStringLiteral("\""), QString()),
                 spacer(1.25)});

    rows.append({
        mod(QStringLiteral("shift_l"), QStringLiteral("\u21E7"), KeyType::Shift, 1.75),
        ch(QStringLiteral("period"), QStringLiteral("."), QString()),
        ch(QStringLiteral("comma"), QStringLiteral(","), QString()),
        ch(QStringLiteral("qmark"), QStringLiteral("?"), QString()),
        ch(QStringLiteral("bang"), QStringLiteral("!"), QString()),
        ch(QStringLiteral("apostrophe"), QStringLiteral("'"), QString()),
        ch(QStringLiteral("lbracket"), QStringLiteral("["), QStringLiteral("{")),
        ch(QStringLiteral("rbracket"), QStringLiteral("]"), QStringLiteral("}")),
        ch(QStringLiteral("lbrace"), QStringLiteral("{"), QString()),
        ch(QStringLiteral("rbrace"), QStringLiteral("}"), QString()),
        mod(QStringLiteral("shift_r"), QStringLiteral("\u21E7"), KeyType::Shift, 1.75)});

    rows.append(commonBottomRow(QStringLiteral("#+=")));
    return rows;
}

QVector<QVector<KeyDef>> buildSymbols() {
    QVector<QVector<KeyDef>> rows;
    rows.append({spacer(0.5),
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
                 mod(QStringLiteral("backspace"), QStringLiteral("\u232B"),
                     KeyType::Backspace, 1.5),
                 spacer(0.5)});

    rows.append({spacer(1.25),
                 mod(QStringLiteral("escape"), QStringLiteral("Esc"),
                     KeyType::Escape, 1.0),
                 ch(QStringLiteral("caret"), QStringLiteral("^")),
                 ch(QStringLiteral("degree"), QStringLiteral("\u00B0")),
                 ch(QStringLiteral("equal"), QStringLiteral("=")),
                 ch(QStringLiteral("plus"), QStringLiteral("+")),
                 ch(QStringLiteral("percent"), QStringLiteral("%")),
                 ch(QStringLiteral("copyright"), QStringLiteral("\u00A9")),
                 ch(QStringLiteral("registered"), QStringLiteral("\u00AE")),
                 ch(QStringLiteral("check"), QStringLiteral("\u2713")),
                 ch(QStringLiteral("cent"), QStringLiteral("\u00A2")),
                 spacer(1.25)});

    rows.append({
        mod(QStringLiteral("shift_l"), QStringLiteral("\u21E7"), KeyType::Shift, 1.75),
        ch(QStringLiteral("lbrace"), QStringLiteral("{")),
        ch(QStringLiteral("rbrace"), QStringLiteral("}")),
        ch(QStringLiteral("backslash"), QStringLiteral("\\")),
        ch(QStringLiteral("lt"), QStringLiteral("<")),
        ch(QStringLiteral("gt"), QStringLiteral(">")),
        ch(QStringLiteral("le"), QStringLiteral("\u2264")),
        ch(QStringLiteral("ge"), QStringLiteral("\u2265")),
        ch(QStringLiteral("ne"), QStringLiteral("\u2260")),
        ch(QStringLiteral("approx"), QStringLiteral("\u2248")),
        mod(QStringLiteral("shift_r"), QStringLiteral("\u21E7"), KeyType::Shift, 1.75)});

    rows.append(commonBottomRow(QStringLiteral("ABC")));
    return rows;
}

} // namespace

const QVector<QVector<KeyDef>>& rows(Layer layer) {
    static const QVector<QVector<KeyDef>> letters = buildLetters();
    static const QVector<QVector<KeyDef>> numbers = buildNumbers();
    static const QVector<QVector<KeyDef>> symbols = buildSymbols();
    switch (layer) {
    case Layer::Letters: return letters;
    case Layer::Numbers: return numbers;
    case Layer::Symbols: return symbols;
    }
    return letters;
}

double rowUnits(const QVector<KeyDef>& row) {
    double total = 0.0;
    for (const KeyDef& k : row)
        total += k.units;
    return total;
}

} // namespace pastelkeys::layout
