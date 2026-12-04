#include <QtTest>

#include <QSet>

#include <algorithm>

#include "core/Layout.h"

using namespace pastelkeys;

namespace {

QSet<QString> charsFor(Layer layer) {
    QSet<QString> chars;
    for (const auto& row : layout::rows(layer)) {
        for (const KeyDef& k : row) {
            if (k.type == KeyType::Char)
                chars.insert(k.base);
        }
    }
    return chars;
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
    void allLayersHaveFourRows();
    void idsAreUniqueAndNonEmpty();
    void lettersAreComplete();
    void numbersAreComplete();
    void modifiersPresent();
    void injectionModifiersPresent();
    void escapePresent();
    void bottomRowIsComplete();
    void rowsShareWidth();
    void rowUnitsPositive();
    void spaceHasColumnAndNoLabel();
};

void LayoutTest::allLayersHaveFourRows() {
    QCOMPARE(layout::rows(Layer::Letters).size(), 4);
    QCOMPARE(layout::rows(Layer::Numbers).size(), 4);
    QCOMPARE(layout::rows(Layer::Symbols).size(), 4);
}

void LayoutTest::idsAreUniqueAndNonEmpty() {
    for (Layer layer : {Layer::Letters, Layer::Numbers, Layer::Symbols}) {
        QSet<QString> seen;
        for (const auto& row : layout::rows(layer)) {
            for (const KeyDef& k : row) {
                if (k.type == KeyType::Spacer)
                    continue;
                QVERIFY2(!k.id.isEmpty(), "key id must not be empty");
                QVERIFY(!seen.contains(k.id));
                seen.insert(k.id);
            }
        }
    }
}

void LayoutTest::lettersAreComplete() {
    const QSet<QString> chars = charsFor(Layer::Letters);
    for (char c = 'a'; c <= 'z'; ++c)
        QVERIFY2(chars.contains(QString(QChar(c))), qPrintable(QString(QChar(c))));
    QCOMPARE(countType(Layer::Letters, KeyType::Char), 26 + 4); // letters + ; ' , .
    QCOMPARE(countType(Layer::Letters, KeyType::Shift), 2);
    QCOMPARE(countType(Layer::Letters, KeyType::Backspace), 1);
}

void LayoutTest::numbersAreComplete() {
    const QSet<QString> chars = charsFor(Layer::Numbers);
    for (char c = '0'; c <= '9'; ++c)
        QVERIFY(chars.contains(QString(QChar(c))));
    QVERIFY(chars.contains(QStringLiteral("-")));
    QVERIFY(chars.contains(QStringLiteral("/")));
    QVERIFY(chars.contains(QStringLiteral(":")));
    QVERIFY(chars.contains(QStringLiteral(";")));
    QVERIFY(chars.contains(QStringLiteral("(")));
    QVERIFY(chars.contains(QStringLiteral(")")));
    QVERIFY(chars.contains(QStringLiteral("$")));
    QVERIFY(chars.contains(QStringLiteral("&")));
    QVERIFY(chars.contains(QStringLiteral("@")));
    QVERIFY(chars.contains(QStringLiteral("\"")));
}

void LayoutTest::modifiersPresent() {
    QCOMPARE(countType(Layer::Letters, KeyType::Caps), 1);
    QCOMPARE(countType(Layer::Letters, KeyType::Shift), 2);
    QCOMPARE(countType(Layer::Letters, KeyType::LayerNext), 1);
    QCOMPARE(countType(Layer::Numbers, KeyType::LayerNext), 1);
    QCOMPARE(countType(Layer::Symbols, KeyType::LayerNext), 1);
}

void LayoutTest::injectionModifiersPresent() {
    for (Layer layer : {Layer::Letters, Layer::Numbers, Layer::Symbols}) {
        QCOMPARE(countType(layer, KeyType::Ctrl), 1);
        QCOMPARE(countType(layer, KeyType::Alt), 1);
        QCOMPARE(countType(layer, KeyType::Super), 1);
    }
}

void LayoutTest::escapePresent() {
    QCOMPARE(countType(Layer::Symbols, KeyType::Escape), 1);
}

void LayoutTest::rowsShareWidth() {
    // Every row in a layer should match the widest row; otherwise the keyboard
    // looks ragged and the stretch-based layout steals space from keys.
    for (Layer layer : {Layer::Letters, Layer::Numbers, Layer::Symbols}) {
        double widest = 0.0;
        for (const auto& row : layout::rows(layer))
            widest = std::max(widest, layout::rowUnits(row));
        for (const auto& row : layout::rows(layer))
            QVERIFY2(qFuzzyCompare(layout::rowUnits(row), widest),
                     "row widths must match");
    }
}

void LayoutTest::bottomRowIsComplete() {
    for (Layer layer : {Layer::Letters, Layer::Numbers, Layer::Symbols}) {
        const auto rows = layout::rows(layer);
        const auto& bottom = rows.last();
        QCOMPARE(countType(layer, KeyType::Space), 1);
        QCOMPARE(countType(layer, KeyType::Enter), 1);
        QCOMPARE(countType(layer, KeyType::Hide), 1);
        QCOMPARE(countType(layer, KeyType::Tab), 1);
        QVERIFY(!bottom.isEmpty());
    }
}

void LayoutTest::rowUnitsPositive() {
    for (Layer layer : {Layer::Letters, Layer::Numbers, Layer::Symbols}) {
        for (const auto& row : layout::rows(layer))
            QVERIFY(layout::rowUnits(row) > 0.0);
    }
}

void LayoutTest::spaceHasColumnAndNoLabel() {
    for (Layer layer : {Layer::Letters, Layer::Numbers, Layer::Symbols}) {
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
