// Fillet and Chamfer in the window: R-FEAT-010 TC-4, R-FEAT-011 TC-3, SCR-MODEL-06 E1, E2, E4, E7 to E9, S1, S2, S4, I1 to I3.
#include "viewport_fixture.h"

#include "edges_mode.h"
#include "edges_panel.h"
#include "preview_ghost.h"
#include "tool_register.h"
#include "value_field.h"

#include <QComboBox>
#include <QElapsedTimer>
#include <QJsonArray>
#include <QLineEdit>
#include <QPushButton>

#include <cstdint>

using namespace Qt::StringLiterals;

class ViewportFilletTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void badgesMoveEdgesBetweenGroups();
    void switchingKeepsTheEdges();
    void tooLargeIsRed();
};

VIEWPORT_INIT_TEST_CASE(ViewportFilletTest)

namespace {

bool answered(const PreviewGhost &ghost) { return ghost.isCurrent() && (ghost.body() || ghost.isFailed()); }

// Waits for the ghost of what was asked last, as long as this computer needs.
bool ready(const PreviewGhost &ghost, int within = 20000) {
    QElapsedTimer clock;
    clock.start();
    while (!answered(ghost) && clock.elapsed() < within)
        QTest::qWait(5);
    return answered(ghost);
}

// A block 40 x 20 x 10 with its corner in the origin, seen from the front right above, with Fillet (F) or Chamfer (C) on.
struct Tool : Opened {
    explicit Tool(Qt::Key key = Qt::Key_F) {
        if (!QTest::qWaitForWindowActive(&window))
            qWarning("the window did not become active");
        QVERIFY(project.waitForRebuild());
        look(StandardView::isometric, {20, 10, 5}, 70, false);
        view.setFocus();
        QTest::keyClick(&view, key); // I1
        QApplication::processEvents();
    }
    EdgesMode &edges() { return *window.findChild<EdgesMode *>(); }
    EdgesPanel &panel() { return edges().panel(); }
    const PreviewGhost &ghost() { return *edges().findChild<PreviewGhost *>(); }
    // Clicks the edge through this point; the number of the edge, or 0 when none was picked.
    std::uint32_t pickAt(const Vec3 &point) {
        const int before = panel().edgeCount();
        click(seen(point));
        QApplication::processEvents();
        if (panel().edgeCount() != before + 1)
            return 0;
        return panel().edges(panel().activeGroup()).back().number;
    }
    // Where the badge of an edge is, once the view has drawn it.
    QPointF badge(std::uint32_t edge) {
        view.update();
        QElapsedTimer clock;
        clock.start();
        while (!edges().badgeOf(edge) && clock.elapsed() < 5000)
            QTest::qWait(5);
        const auto place = edges().badgeOf(edge);
        return place ? place->center() : QPointF();
    }
    void type(QLineEdit &line, const QString &text) {
        line.setFocus();
        line.selectAll();
        QTest::keyClicks(&line, text);
        QApplication::processEvents();
    }
};

// The four top edges of the block, by a point in their middle.
const Vec3 FRONT{20, 0, 10}, RIGHT{40, 10, 10}, BACK{20, 20, 10}, LEFT{0, 10, 10};

} // namespace

// R-FEAT-010 TC-4: two edges in A, two in B; an A badge dropped on a B badge, then the other A edge clicked: B has three, A is gone,
// B keeps its letter (E9, S4, I2).
void ViewportFilletTest::badgesMoveEdgesBetweenGroups() {
    Tool on;
    QVERIFY(on.edges().isOn());
    QCOMPARE(*on.edges().hint(), u"Click the edges to round"_s); // S1
    QVERIFY(on.edges().hintIsNeeded());
    const auto front = on.pickAt(FRONT);
    const auto right = on.pickAt(RIGHT);
    QVERIFY(front && right);
    QCOMPARE(on.panel().groupCount(), 1);
    QCOMPARE(on.panel().edges(0).size(), 2); // edges at right angles are no tangent chain (E4)
    on.panel().findChild<QPushButton *>(u"SCR-MODEL-06.E2"_s)->click();
    QCOMPARE(on.panel().groupCount(), 2);
    QCOMPARE(on.panel().activeGroup(), 1);
    const auto back = on.pickAt(BACK);
    const auto left = on.pickAt(LEFT);
    QVERIFY(back && left);
    QCOMPARE(on.panel().groupOf(back), 1);

    const QPointF from = on.badge(front), to = on.badge(back);
    QVERIFY(!from.isNull() && !to.isNull());
    on.drag(Qt::LeftButton, from, to);
    QApplication::processEvents();
    QCOMPARE(on.panel().groupOf(front), 1);
    QCOMPARE(on.panel().edges(0).size(), 1);

    on.click(on.seen(RIGHT)); // I2: the last edge of A goes, and A with it (S4)
    QApplication::processEvents();
    QCOMPARE(on.panel().groupCount(), 1);
    QCOMPARE(on.panel().letter(0), QChar(u'B'));
    QCOMPARE(on.panel().edges(0).size(), 3);
    QCOMPARE(on.panel().groupOf(right), -1);

    QVERIFY(ready(on.ghost()));
    QVERIFY2(!on.ghost().isFailed(), qPrintable(on.ghost().reason()));
    on.panel().findChild<QPushButton *>(u"edgesOk"_s)->click();
    QVERIFY(on.project.waitForRebuild());
    QApplication::processEvents();
    QVERIFY(!on.edges().isOn());
    QVERIFY2(on.edges().said().endsWith(u" added"_s), qPrintable(on.edges().said()));
}

// R-FEAT-011 TC-3: the top loop chamfered with two distances, 2 and 4, Flip side; Fillet, then Chamfer again: the same edges and values (I3).
void ViewportFilletTest::switchingKeepsTheEdges() {
    Tool on(Qt::Key_C);
    QVERIFY(on.edges().isOn());
    QVERIFY(on.panel().isChamfer());
    for (const auto &point : {FRONT, RIGHT, BACK, LEFT})
        QVERIFY(on.pickAt(point));
    auto &type = *on.panel().findChild<QWidget *>(u"SCR-MODEL-06.E7"_s)->findChild<QComboBox *>();
    type.setCurrentIndex(type.findData(u"two"_s));
    on.type(*on.panel().sizeField(0).line(), u"2"_s);
    for (auto *line : on.panel().findChildren<QLineEdit *>())
        if (line->accessibleName() == u"Second distance of group A"_s)
            on.type(*line, u"4"_s);
    on.panel().findChild<QPushButton *>(u"SCR-MODEL-06.E8"_s)->click();
    QApplication::processEvents();
    QVERIFY(on.panel().isFlipped(0));
    const auto asked = on.panel().arguments();
    QCOMPARE(asked[u"type"_s].toString(), u"two"_s);
    QCOMPARE(asked[u"sizeA"_s].toString(), u"2"_s);
    QCOMPARE(asked[u"size2A"_s].toString(), u"4"_s);
    QVERIFY(asked[u"groups"_s].toArray()[0].toObject()[u"flip"_s].toBool());

    on.view.setFocus();
    QTest::keyClick(&on.view, Qt::Key_F); // to Fillet by its key
    QApplication::processEvents();
    QVERIFY(on.edges().isOn());
    QVERIFY(!on.panel().isChamfer());
    QCOMPARE(on.panel().edgeCount(), 4);
    on.view.setFocus();
    QTest::keyClick(&on.view, Qt::Key_C); // and back
    QApplication::processEvents();
    QVERIFY(on.edges().isOn());
    QVERIFY(on.panel().isChamfer());
    QCOMPARE(on.panel().arguments(), asked);

    QVERIFY(ready(on.ghost()));
    QVERIFY2(!on.ghost().isFailed(), qPrintable(on.ghost().reason()));
    on.panel().findChild<QPushButton *>(u"edgesCancel"_s)->click(); // leaves the project as it was
    QApplication::processEvents();
    QVERIFY(!on.edges().isOn());
}

// S2: a round larger than the block is red, says what fits, and Enter does nothing.
void ViewportFilletTest::tooLargeIsRed() {
    Tool on;
    QVERIFY(on.pickAt(FRONT));
    on.type(*on.panel().sizeField(0).line(), u"30"_s);
    QVERIFY(ready(on.ghost()));
    QVERIFY(on.ghost().isFailed());
    QVERIFY2(on.ghost().reason().startsWith(u"Too large for this edge"_s), qPrintable(on.ghost().reason()));
    QVERIFY(on.ghost().reason().contains(u"Try "_s));
    QVERIFY(on.panel().problem().startsWith(u"Too large for this edge"_s));
    QVERIFY(!on.panel().isAcceptable());
    QTest::keyClick(on.panel().sizeField(0).line(), Qt::Key_Return);
    QApplication::processEvents();
    QVERIFY(on.edges().isOn());
}

QTEST_MAIN(ViewportFilletTest)
#include "viewport_fillet_test.moc"
