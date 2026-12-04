#include <QtTest>

#include "core/Placement.h"

using namespace pastelkeys;

class PlacementTest : public QObject {
    Q_OBJECT
private slots:
    void enforcesMinimums();
    void clampsOversizeToScreen();
    void clampsNegativeMargins();
    void preservesValidPlacement();
    void absoluteRectBottomRight();
    void absoluteRectWithScreenOffset();
    void degenerateScreen();
};

void PlacementTest::enforcesMinimums() {
    const Placement p = clampPlacement(QRect(0, 0, 2560, 1440), 100, 100, 24, 24);
    QCOMPARE(p.width, 640);
    QCOMPARE(p.height, 280);
}

void PlacementTest::clampsOversizeToScreen() {
    const Placement p =
        clampPlacement(QRect(0, 0, 1024, 768), 5000, 5000, 24, 24);
    QCOMPARE(p.width, 1024);
    QCOMPARE(p.height, 768);
    QCOMPARE(p.marginRight, 0);
    QCOMPARE(p.marginBottom, 0);
}

void PlacementTest::clampsNegativeMargins() {
    const Placement p = clampPlacement(QRect(0, 0, 1920, 1080), 960, 430, -50, -50);
    QCOMPARE(p.marginRight, 0);
    QCOMPARE(p.marginBottom, 0);
}

void PlacementTest::preservesValidPlacement() {
    const Placement p = clampPlacement(QRect(0, 0, 2560, 1440), 960, 430, 24, 24);
    QCOMPARE(p.width, 960);
    QCOMPARE(p.height, 430);
    QCOMPARE(p.marginRight, 24);
    QCOMPARE(p.marginBottom, 24);
}

void PlacementTest::absoluteRectBottomRight() {
    const QRect screen(0, 0, 2560, 1440);
    const Placement p{960, 430, 24, 24};
    const QRect r = placementRect(screen, p);
    QCOMPARE(r, QRect(2560 - 960 - 24, 1440 - 430 - 24, 960, 430));
}

void PlacementTest::absoluteRectWithScreenOffset() {
    const QRect screen(1920, 200, 1280, 720);
    const Placement p{800, 300, 16, 16};
    const QRect r = placementRect(screen, p);
    QCOMPARE(r, QRect(1920 + 1280 - 800 - 16, 200 + 720 - 300 - 16, 800, 300));
}

void PlacementTest::degenerateScreen() {
    const Placement p = clampPlacement(QRect(0, 0, 0, 0), 960, 430, 24, 24);
    QCOMPARE(p.width, 640);
    QCOMPARE(p.height, 280);
    QVERIFY(p.marginRight >= 0);
    QVERIFY(p.marginBottom >= 0);
}

QTEST_GUILESS_MAIN(PlacementTest)
#include "tst_placement.moc"
