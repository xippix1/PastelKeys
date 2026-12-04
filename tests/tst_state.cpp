#include <QtTest>

#include "core/KeyboardState.h"

using namespace pastelkeys;

class StateTest : public QObject {
    Q_OBJECT
private slots:
    void defaults();
    void modifierCycles_data();
    void modifierCycles();
    void oneShotConsumes();
    void latchedPersistsUntilTapped();
    void capsIsIndependent();
    void shiftCapsXor();
    void layerChangeResetsModifiersKeepsCaps();
    void resetModifiers();
    void setters();
};

void StateTest::defaults() {
    KeyboardState s;
    QCOMPARE(s.layer(), Layer::Letters);
    QCOMPARE(s.shift(), ModifierState::Off);
    QCOMPARE(s.ctrl(), ModifierState::Off);
    QCOMPARE(s.alt(), ModifierState::Off);
    QCOMPARE(s.super(), ModifierState::Off);
    QVERIFY(!s.caps());
    QVERIFY(!s.anyModifierActive());
    QVERIFY(!s.lettersUpper());
}

void StateTest::modifierCycles_data() {
    QTest::addColumn<Modifier>("modifier");
    QTest::newRow("shift") << Modifier::Shift;
    QTest::newRow("ctrl") << Modifier::Ctrl;
    QTest::newRow("alt") << Modifier::Alt;
    QTest::newRow("super") << Modifier::Super;
}

void StateTest::modifierCycles() {
    QFETCH(Modifier, modifier);
    KeyboardState s;

    s.tapModifier(modifier);
    QCOMPARE(s.state(modifier), ModifierState::OneShot);
    QVERIFY(s.anyModifierActive());

    s.tapModifier(modifier);
    QCOMPARE(s.state(modifier), ModifierState::Latched);

    s.tapModifier(modifier);
    QCOMPARE(s.state(modifier), ModifierState::Off);
    QVERIFY(!s.anyModifierActive());
}

void StateTest::oneShotConsumes() {
    KeyboardState s;
    s.tapShift();
    s.tapCtrl();
    s.tapAlt();
    s.tapSuper();
    s.consumeOneShot();
    QCOMPARE(s.shift(), ModifierState::Off);
    QCOMPARE(s.ctrl(), ModifierState::Off);
    QCOMPARE(s.alt(), ModifierState::Off);
    QCOMPARE(s.super(), ModifierState::Off);
}

void StateTest::latchedPersistsUntilTapped() {
    KeyboardState s;
    s.tapCtrl();
    s.tapCtrl();
    QCOMPARE(s.ctrl(), ModifierState::Latched);
    s.consumeOneShot();
    QCOMPARE(s.ctrl(), ModifierState::Latched);
    s.tapCtrl();
    QCOMPARE(s.ctrl(), ModifierState::Off);
}

void StateTest::capsIsIndependent() {
    KeyboardState s;
    s.tapCaps();
    QVERIFY(s.caps());
    QCOMPARE(s.shift(), ModifierState::Off);
    s.consumeOneShot();
    QVERIFY(s.caps());
    s.resetModifiers();
    QVERIFY(s.caps());
    s.tapCaps();
    QVERIFY(!s.caps());
}

void StateTest::shiftCapsXor() {
    KeyboardState s;

    QVERIFY(!s.lettersUpper()); // caps off, shift off
    s.tapCaps();
    QVERIFY(s.lettersUpper());  // caps on, shift off
    s.tapShift();
    QVERIFY(!s.lettersUpper()); // caps on, shift on
    s.tapCaps();
    QVERIFY(s.lettersUpper());  // caps off, shift on
}

void StateTest::layerChangeResetsModifiersKeepsCaps() {
    KeyboardState s;
    s.tapCaps();
    s.tapShift();
    s.tapShift(); // latched
    s.tapCtrl();
    s.tapAlt();
    s.tapSuper();
    s.nextLayer();
    QCOMPARE(s.layer(), Layer::Numbers);
    QCOMPARE(s.shift(), ModifierState::Off);
    QCOMPARE(s.ctrl(), ModifierState::Off);
    QCOMPARE(s.alt(), ModifierState::Off);
    QCOMPARE(s.super(), ModifierState::Off);
    QVERIFY(s.caps());
    s.nextLayer();
    QCOMPARE(s.layer(), Layer::Symbols);
    s.nextLayer();
    QCOMPARE(s.layer(), Layer::Letters);
}

void StateTest::resetModifiers() {
    KeyboardState s;
    s.tapShift();
    s.tapShift();
    s.tapCtrl();
    s.tapAlt();
    s.tapSuper();
    s.resetModifiers();
    QVERIFY(!s.anyModifierActive());
}

void StateTest::setters() {
    KeyboardState s;
    s.setLayer(Layer::Symbols);
    s.setShift(ModifierState::Latched);
    s.setModifier(Modifier::Ctrl, ModifierState::OneShot);
    s.setCaps(true);
    QCOMPARE(s.layer(), Layer::Symbols);
    QCOMPARE(s.shift(), ModifierState::Latched);
    QCOMPARE(s.ctrl(), ModifierState::OneShot);
    QVERIFY(s.caps());
}

QTEST_GUILESS_MAIN(StateTest)
#include "tst_state.moc"
