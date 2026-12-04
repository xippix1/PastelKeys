#include <QtTest>

#include <QSet>
#include <algorithm>

#include "core/Layout.h"

using namespace pastelkeys;

namespace {

QSet<QString> charsFor(Layer layer) {
    QSet<QString> result;
    for (const auto& row : layout::rows(layer)) {
        for (const KeyDef& k : row) {
            if (k.type == KeyType::Char)
                result.insert(k.base);
        }
    }
    return result;
}

int countType(Layer layer, KeyType type) {
    int n = 0;
    for (const auto& row : layout::rows(layer)) {
        for (const KeyDef& k : row) {
            if (k.type == type)
                ++n;
        }
    }
    return n;
}

} // namespace

class LayoutTest : public QObject {
    Q_OBJECT
private slots:
    void bothLayoutsHaveFiveRows();
    void idsAreUniqueAndNonEmpty();
    void classicNumbersAreOnTopRow();
    void classicLettersAndPunctuationAreComplete();
    void classicLeftColumn();
    void classicRightSideControls();
    void symbolsHaveSpecialCharacters();
    void layerSwitchPresent();
    void modifiersPresent();
    void controlKeysPresent();
    void rowsShareWidth();
    void rowUnitsPositive();
    void spaceHasColumnAndNoLabel();
};

void LayoutTest::bothLayoutsHaveFiveRows() {
    QCOMPARE(layout::rows(Layer::Classic).size(), 5);
    QCOMPARE(layout::rows(Layer::Symbols).size(), 5);
}

void LayoutTest::idsAreUniqueAndNonEmpty() {
    for (Layer layer : {Layer::Classic, Layer::Symbols}) {
        QSet<QString> seen;
        for (const auto& row : layout::rows(layer)) {
            for (const KeyDef& k : row) {
                QVERIFY2(!k.id.isEmpty(), "key id must not be empty");
                QVERIFY(!seen.contains(k.id));
                seen.insert(k.id);
            }
        }
    }
}

void LayoutTest::classicNumbersAreOnTopRow() {
    const auto& top = layout::rows(Layer::Classic).first();
    QCOMPARE(top.first().type, KeyType::Escape);
    QCOMPARE(top.last().type, KeyType::Backspace);

    QSet<QString> topChars;
    for (const KeyDef& k : top) {
        if (k.type == KeyType::Char)
            topChars.insert(k.base);
    }
    for (char c = '0'; c <= '9'; ++c)
        QVERIFY2(topChars.contains(QString(QChar(c))), qPrintable(QString(QChar(c))));
    QVERIFY(topChars.contains(QStringLiteral("-")));
    QVERIFY(topChars.contains(QStringLiteral("=")));
}

void LayoutTest::classicLettersAndPunctuationAreComplete() {
    const QSet<QString> keys = charsFor(Layer::Classic);
    for (char c = 'a'; c <= 'z'; ++c)
        QVERIFY2(keys.contains(QString(QChar(c))), qPrintable(QString(QChar(c))));
    for (char c = '0'; c <= '9'; ++c)
        QVERIFY2(keys.contains(QString(QChar(c))), qPrintable(QString(QChar(c))));
    for (const QString& s : {QStringLiteral("-"), QStringLiteral("="),
                             QStringLiteral("["), QStringLiteral("]"),
                             QStringLiteral("\\"), QStringLiteral(";"),
                             QStringLiteral("'"), QStringLiteral(","),
                             QStringLiteral("."), QStringLiteral("/")}) {
        QVERIFY2(keys.contains(s), qPrintable(s));
    }
    QCOMPARE(countType(Layer::Classic, KeyType::Char), 46);
}

void LayoutTest::classicLeftColumn() {
    const auto& rows = layout::rows(Layer::Classic);
    QCOMPARE(rows[0].first().type, KeyType::Escape);
    QCOMPARE(rows[1].first().type, KeyType::Tab);
    QCOMPARE(rows[2].first().type, KeyType::Caps);
    QCOMPARE(rows[3].first().type, KeyType::Shift);
    QCOMPARE(rows[4].first().type, KeyType::Ctrl);
}

void LayoutTest::classicRightSideControls() {
    const auto& rows = layout::rows(Layer::Classic);
    QCOMPARE(rows[0].last().type, KeyType::Backspace);
    QCOMPARE(rows[2].last().type, KeyType::Enter);
    QCOMPARE(rows[3].last().type, KeyType::Shift);
    QCOMPARE(rows[4].last().type, KeyType::Hide);
}

void LayoutTest::symbolsHaveSpecialCharacters() {
    const QSet<QString> keys = charsFor(Layer::Symbols);
    const QStringList required = {
        QStringLiteral("~"), QStringLiteral("`"), QStringLiteral("|"),
        QStringLiteral("\u2022"), QStringLiteral("\u221A"),
        QStringLiteral("\u03C0"), QStringLiteral("\u00F7"),
        QStringLiteral("\u00D7"), QStringLiteral("\u20AC"),
        QStringLiteral("\u00A3"), QStringLiteral("^"),
        QStringLiteral("\u00B0"), QStringLiteral("\u00A9"),
        QStringLiteral("\u00AE"), QStringLiteral("\u2713"),
        QStringLiteral("\u00A2"), QStringLiteral("\u00A7"),
        QStringLiteral("\u00B5"), QStringLiteral("\u00B6"),
        QStringLiteral("\u00A5"), QStringLiteral("\u2264"),
        QStringLiteral("\u2265"), QStringLiteral("\u2260"),
        QStringLiteral("\u2248"), QStringLiteral("{"), QStringLiteral("}"),
        QStringLiteral("<"), QStringLiteral(">"), QStringLiteral("?"),
        QStringLiteral(";"), QStringLiteral(":"), QStringLiteral("'"),
        QStringLiteral("\""), QStringLiteral(","), QStringLiteral("."),
        QStringLiteral("!"), QStringLiteral("@"), QStringLiteral("#"),
        QStringLiteral("$"), QStringLiteral("%"), QStringLiteral("+"),
        QStringLiteral("="), QStringLiteral("/"), QStringLiteral("\\"),
    };
    for (const QString& s : required)
        QVERIFY2(keys.contains(s), qPrintable(s));
    QCOMPARE(countType(Layer::Symbols, KeyType::Char), 46);
}

void LayoutTest::layerSwitchPresent() {
    QCOMPARE(countType(Layer::Classic, KeyType::LayerNext), 1);
    QCOMPARE(countType(Layer::Symbols, KeyType::LayerNext), 1);
}

void LayoutTest::modifiersPresent() {
    for (Layer layer : {Layer::Classic, Layer::Symbols}) {
        QCOMPARE(countType(layer, KeyType::Caps), 1);
        QCOMPARE(countType(layer, KeyType::Shift), 2);
        QCOMPARE(countType(layer, KeyType::Ctrl), 2);
        QCOMPARE(countType(layer, KeyType::Alt), 2);
        QCOMPARE(countType(layer, KeyType::Super), 2);
    }
}

void LayoutTest::controlKeysPresent() {
    for (Layer layer : {Layer::Classic, Layer::Symbols}) {
        QCOMPARE(countType(layer, KeyType::Escape), 1);
        QCOMPARE(countType(layer, KeyType::Tab), 1);
        QCOMPARE(countType(layer, KeyType::Backspace), 1);
        QCOMPARE(countType(layer, KeyType::Enter), 1);
        QCOMPARE(countType(layer, KeyType::Space), 1);
        QCOMPARE(countType(layer, KeyType::Hide), 1);
    }
}

void LayoutTest::rowsShareWidth() {
    // Every row in both layouts must total 15 units.
    for (Layer layer : {Layer::Classic, Layer::Symbols}) {
        const double widest = 15.0;
        for (const auto& row : layout::rows(layer))
            QVERIFY2(qFuzzyCompare(layout::rowUnits(row), widest),
                     "row widths must match");
    }
}

void LayoutTest::rowUnitsPositive() {
    for (Layer layer : {Layer::Classic, Layer::Symbols}) {
        for (const auto& row : layout::rows(layer))
            QVERIFY(layout::rowUnits(row) > 0.0);
    }
}

void LayoutTest::spaceHasColumnAndNoLabel() {
    for (Layer layer : {Layer::Classic, Layer::Symbols}) {
        for (const auto& row : layout::rows(layer)) {
            for (const KeyDef& k : row) {
                if (k.type == KeyType::Space) {
                    QVERIFY(k.base.isEmpty());
                    QVERIFY(k.label.isEmpty());
                }
            }
        }
    }
}

QTEST_GUILESS_MAIN(LayoutTest)
#include "tst_layout.moc"
