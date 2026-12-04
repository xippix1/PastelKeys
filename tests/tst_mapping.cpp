#include <QtTest>

#include "core/EvdevCodes.h"

#include <linux/input-event-codes.h>

using namespace pastelkeys;

class MappingTest : public QObject {
    Q_OBJECT
private slots:
    void lettersUseExplicitNonSequentialCodes();
    void uppercaseRequiresShift();
    void digitsAreMapped();
    void shiftedPunctuation();
    void unmappableCharacters();
    void asciiCapability();
    void controlNames();
};

void MappingTest::lettersUseExplicitNonSequentialCodes() {
    QCOMPARE(evdev::forAscii(QChar('a'))->code, int(KEY_A));
    QCOMPARE(evdev::forAscii(QChar('b'))->code, int(KEY_B));
    QCOMPARE(evdev::forAscii(QChar('q'))->code, int(KEY_Q));
    QCOMPARE(evdev::forAscii(QChar('z'))->code, int(KEY_Z));
    QVERIFY(!evdev::forAscii(QChar('a'))->shift);
}

void MappingTest::uppercaseRequiresShift() {
    const auto a = evdev::forAscii(QChar('A'));
    QVERIFY(a.has_value());
    QCOMPARE(a->code, int(KEY_A));
    QVERIFY(a->shift);
}

void MappingTest::digitsAreMapped() {
    QCOMPARE(evdev::forAscii(QChar('0'))->code, int(KEY_0));
    QCOMPARE(evdev::forAscii(QChar('1'))->code, int(KEY_1));
    QCOMPARE(evdev::forAscii(QChar('9'))->code, int(KEY_9));
}

void MappingTest::shiftedPunctuation() {
    QCOMPARE(evdev::forAscii(QChar('!'))->code, int(KEY_1));
    QVERIFY(evdev::forAscii(QChar('!'))->shift);
    QCOMPARE(evdev::forAscii(QChar('@'))->code, int(KEY_2));
    QVERIFY(evdev::forAscii(QChar('@'))->shift);
    QCOMPARE(evdev::forAscii(QChar('?'))->code, int(KEY_SLASH));
    QVERIFY(evdev::forAscii(QChar('?'))->shift);
    QCOMPARE(evdev::forAscii(QChar('_'))->code, int(KEY_MINUS));
    QVERIFY(evdev::forAscii(QChar('_'))->shift);
}

void MappingTest::unmappableCharacters() {
    QVERIFY(!evdev::forAscii(QChar(0x00E9)));   // é
    QVERIFY(!evdev::forAscii(QChar(0x03C0)));   // π
    QVERIFY(!evdev::forAscii(QChar('\r')));
}

void MappingTest::asciiCapability() {
    QVERIFY(evdev::canTypeAscii(QStringLiteral("Hello, World! 123")));
    QVERIFY(!evdev::canTypeAscii(QStringLiteral("café")));
    QVERIFY(!evdev::canTypeAscii(QString()));
}

void MappingTest::controlNames() {
    QCOMPARE(evdev::controlCode(QStringLiteral("Backspace")), int(KEY_BACKSPACE));
    QCOMPARE(evdev::controlCode(QStringLiteral("Enter")), int(KEY_ENTER));
    QCOMPARE(evdev::controlCode(QStringLiteral("Tab")), int(KEY_TAB));
    QCOMPARE(evdev::controlCode(QStringLiteral("Space")), int(KEY_SPACE));
    QCOMPARE(evdev::controlCode(QStringLiteral("Escape")), int(KEY_ESC));
    QCOMPARE(evdev::controlCode(QStringLiteral("Left")), int(KEY_LEFT));
    QCOMPARE(evdev::controlCode(QStringLiteral("Nope")), -1);
}

QTEST_GUILESS_MAIN(MappingTest)
#include "tst_mapping.moc"
