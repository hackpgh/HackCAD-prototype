// The Polygon section of the right panel: a polygon keeps its number of sides and its width (R-SKT-052), and its angle stays
// changeable (R-SKT-058, SCR-SKETCH-02 E8 S5 S6 S8 I4 I7).
#include "dimension_fixture.h"

#include <QAbstractButton>
#include <QAction>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QStringList>
#include <QTemporaryDir>

#include <algorithm>
#include <cmath>
#include <numbers>

class ViewportPolygonTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void aHexagonBecomesAnOctagon();
    void theWidthTakesAFormula();
    void rulesOnRemovedSidesAndCountsRefused();
    void aPolygonFromBefore();
    void itTurnsAboutItsCentre();
    void enterHoldsTheAngleShown();
    void aRuleHoldsTheAngle();
    void anAngleOffALockedPoint();
};

VIEWPORT_INIT_TEST_CASE(ViewportPolygonTest)

namespace {

// A sketch in a window wide enough for the right panel, with what the Polygon section is made of.
struct Polygonal : Measuring {
    Polygonal() : Measuring({1600, 1000}) {}

    void polygon(const QByteArray &points, int sides) {
        QVERIFY2(runCommand(project, "draw_shape", R"({"feature":")" + sketch().id.toUtf8() + R"(","shape":"polygon","points":[)" + points +
                                                       R"(],"sides":)" + QByteArray::number(sides) + "}"),
                 qPrintable(project.problem()));
    }
    void rule(const QByteArray &type, const QByteArray &entity, const QByteArray &more = {}) {
        QVERIFY2(runCommand(project, "add_rule", R"({"feature":")" + sketch().id.toUtf8() + R"(","type":")" + type + R"(","items":[{"entity":")" +
                                                     entity + R"("}])" + more + "}"),
                 qPrintable(project.problem()));
    }
    QWidget *section() { return window.findChild<QWidget *>(u"SCR-SKETCH-02.E8"_s); }
    bool shown() { return section() && section()->isVisible(); }
    QLineEdit *sides() { return section() ? section()->findChild<QLineEdit *>(u"polygonSides"_s) : nullptr; }
    QLineEdit *width() {
        auto *field = section() ? section()->findChild<ValueField *>(u"polygonWidth"_s) : nullptr;
        return field ? field->line() : nullptr;
    }
    QAbstractButton *more() { return section() ? section()->findChild<QAbstractButton *>(u"countMore"_s) : nullptr; }
    QString message() {
        const auto *label = section() ? section()->findChild<QLabel *>(u"polygonMessage"_s) : nullptr;
        return label && label->isVisible() ? label->text() : QString();
    }
    ValueField *angleField() { return section() ? section()->findChild<ValueField *>(u"polygonAngle"_s) : nullptr; }
    QLineEdit *angle() { return angleField() ? angleField()->line() : nullptr; }
    QAbstractButton *turn() { return section() ? section()->findChild<QAbstractButton *>(u"polygonTurn"_s) : nullptr; }
    QString heldBy() {
        const auto *label = section() ? section()->findChild<QLabel *>(u"polygonHeld"_s) : nullptr;
        return label && label->isVisible() ? label->text() : QString();
    }
    // Clicks in the middle of the n-th line of the sketch.
    QPointF middle(int n) {
        const auto line = shapes(u"line"_s)[n];
        const auto start = line["start"_L1].toArray(), end = line["end"_L1].toArray();
        return {(start[0].toDouble() + end[0].toDouble()) / 2, (start[1].toDouble() + end[1].toDouble()) / 2};
    }
    void pickSide(int n) { pick(middle(n).x(), middle(n).y()); }
    // Types into a field of the section and presses Enter there.
    void enter(QLineEdit *field, const QString &text) {
        QVERIFY(field);
        field->setFocus();
        field->selectAll();
        QTest::keyClicks(field, text);
        QTest::keyClick(field, Qt::Key_Return);
    }
    // How far down the window a widget is.
    int top(const QWidget *widget) { return widget->mapTo(&window, QPoint(0, 0)).y(); }
    void undo() { window.findChild<QAction *>(u"editUndo"_s)->trigger(); }
};

// Whether the lines that are not construction make a regular polygon of `count` sides around (x, y) on a circle of radius
// `radius`, with a corner at `first` degrees.
void isRegular(Polygonal &on, int count, double x, double y, double radius, double first) {
    const auto lines = on.shapes(u"line"_s);
    QCOMPARE(lines.size(), count);
    const double side = 2 * radius * std::sin(std::numbers::pi / count);
    const double angle = first * std::numbers::pi / 180;
    bool firstFound = false;
    for (const auto &line : lines) {
        const auto start = line["start"_L1].toArray(), end = line["end"_L1].toArray();
        const double x1 = start[0].toDouble(), y1 = start[1].toDouble(), x2 = end[0].toDouble(), y2 = end[1].toDouble();
        QVERIFY(std::abs(std::hypot(x1 - x, y1 - y) - radius) < 1e-6);
        QVERIFY(std::abs(std::hypot(x2 - x, y2 - y) - radius) < 1e-6);
        QVERIFY(std::abs(std::hypot(x2 - x1, y2 - y1) - side) < 1e-6);
        firstFound = firstFound || (std::abs(x1 - x - radius * std::cos(angle)) < 1e-6 && std::abs(y1 - y - radius * std::sin(angle)) < 1e-6);
    }
    QVERIFY2(firstFound, "no corner at the first angle");
    const auto circles = on.shapes(u"circle"_s, true);
    QCOMPARE(circles.size(), 1);
    const auto centre = circles[0]["center"_L1].toArray();
    QVERIFY(std::abs(centre[0].toDouble() - x) < 1e-6 && std::abs(centre[1].toDouble() - y) < 1e-6);
}

} // namespace

// R-SKT-052 TC-1: C1, C2, C3, C4 and C8
void ViewportPolygonTest::aHexagonBecomesAnOctagon() {
    QTemporaryDir folder;
    const auto path = folder.filePath(u"hexagon.hcad"_s);
    {
        Polygonal drawn;
        drawn.polygon("[10,5],[30,5]", 6);
        drawn.mode().finish();
        QVERIFY2(drawn.project.save(path), qPrintable(drawn.project.problem()));
    }
    Polygonal on;
    QVERIFY2(on.project.open(path), qPrintable(on.project.problem()));
    on.mode().open(u"sketch-1"_s);
    on.straight();
    QVERIFY(!on.shown());
    const double apothem = 20 * std::cos(std::numbers::pi / 6);
    on.pick(10 + apothem * std::cos(std::numbers::pi / 6), 5 + apothem * std::sin(std::numbers::pi / 6)); // the first side, from 0° to 60°
    QVERIFY2(on.shown(), "a side of the hexagon is selected");
    QCOMPARE(on.sides()->text(), u"6"_s);
    QVERIFY2(on.width()->text().startsWith(u"40"_s), qPrintable(on.width()->text()));
    const auto *name = on.window.findChild<QWidget *>(u"propertiesNameField"_s);
    const auto *constraints = on.window.findChild<QWidget *>(u"SCR-SKETCH-02.E1"_s);
    QVERIFY(name && name->isVisible() && constraints);
    QVERIFY(on.top(name) < on.top(on.section()));
    QVERIFY(on.top(on.section()) < on.top(constraints));

    on.enter(on.sides(), u"8"_s);
    isRegular(on, 8, 10, 5, 20, 0);
    QCOMPARE(on.sides()->text(), u"8"_s);
    QVERIFY(on.more());
    on.more()->click();
    isRegular(on, 9, 10, 5, 20, 0);
    QCOMPARE(on.sides()->text(), u"9"_s);
    on.sides()->setFocus();
    QTest::keyClick(on.sides(), Qt::Key_Down);
    isRegular(on, 8, 10, 5, 20, 0);

    on.undo();
    isRegular(on, 9, 10, 5, 20, 0);
    on.undo();
    isRegular(on, 8, 10, 5, 20, 0);
    on.undo();
    isRegular(on, 6, 10, 5, 20, 0);
}

// R-SKT-052 C3: the width is a size like others.
void ViewportPolygonTest::theWidthTakesAFormula() {
    Polygonal on;
    on.polygon("[10,5],[30,5]", 6);
    const double apothem = 20 * std::cos(std::numbers::pi / 6);
    on.pick(10 + apothem * std::cos(std::numbers::pi / 6), 5 + apothem * std::sin(std::numbers::pi / 6));
    QVERIFY(on.shown());
    on.enter(on.width(), u"2*25"_s);
    isRegular(on, 6, 10, 5, 25, 0);
    QCOMPARE(on.width()->text(), u"2*25"_s); // the formula stays, as in other size fields
}

// R-SKT-052 TC-2: C5, C6 and C7
void ViewportPolygonTest::rulesOnRemovedSidesAndCountsRefused() {
    Polygonal on;
    on.polygon("[0,0],[20,0]", 8);
    on.rule("horizontal", "line-2");
    on.rule("length", "line-8", R"(,"value":15)");
    QVERIFY(!on.shown());
    const auto first = on.shapes(u"line"_s)[0];
    const auto start = first["start"_L1].toArray(), end = first["end"_L1].toArray();
    on.pick((start[0].toDouble() + end[0].toDouble()) / 2, (start[1].toDouble() + end[1].toDouble()) / 2);
    QVERIFY(on.shown());
    QCOMPARE(on.sides()->text(), u"8"_s);

    on.enter(on.sides(), u"6"_s);
    QCOMPARE(on.shapes(u"line"_s).size(), 6);
    QCOMPARE(on.message(), u"1 rule on the removed sides was removed"_s);
    bool horizontal = false;
    for (const auto &value : on.constraints()) {
        const auto rule = value.toObject();
        for (const auto &ref : rule["refs"_L1].toArray())
            QVERIFY(ref.toObject()["entity"_L1].toString() != u"line-8"_s);
        horizontal = horizontal || (rule["type"_L1].toString() == u"horizontal"_s && rule["refs"_L1].toArray()[0].toObject()["entity"_L1].toString() == u"line-2"_s);
    }
    QVERIFY2(horizontal, "the rule on the first side stays");
    const auto lines = on.shapes(u"line"_s);
    for (const auto *wrong : {"2", "65", "5.5"}) {
        on.enter(on.sides(), QString::fromLatin1(wrong));
        QCOMPARE(on.message(), u"A polygon has 3 to 64 sides"_s);
        QCOMPARE(on.shapes(u"line"_s), lines);
    }
    on.pick(500, 500); // nothing there: the selection changes
    QVERIFY(!on.shown());
    QCOMPARE(on.message(), QString());
}

// R-SKT-052 TC-3: C9
void ViewportPolygonTest::aPolygonFromBefore() {
    Polygonal on;
    on.polygon("[0,0],[25,0]", 5);
    QByteArray entities, constraints;
    const auto drawing = QJsonDocument::fromJson(on.project.query(u"sketch"_s, on.asked()).value_or(QByteArray())).object();
    for (const auto &one : drawing["entities"_L1].toArray())
        entities += (entities.isEmpty() ? "" : ",") + QJsonDocument(one.toObject()).toJson(QJsonDocument::Compact);
    for (const auto &one : drawing["constraints"_L1].toArray())
        constraints += (constraints.isEmpty() ? "" : ",") + QJsonDocument(one.toObject()).toJson(QJsonDocument::Compact);
    const double at[5][2] = {{100, 0}, {140, 0}, {150, 30}, {120, 50}, {95, 25}};
    for (int i = 0; i < 5; ++i) {
        const auto &from = at[i], &to = at[(i + 1) % 5];
        entities += u",{\"id\":\"line-%1\",\"kind\":\"line\",\"start\":[%2,%3],\"end\":[%4,%5]}"_s.arg(20 + i).arg(from[0]).arg(from[1]).arg(to[0]).arg(to[1]).toUtf8();
        constraints += u",{\"id\":\"c-%1\",\"type\":\"coincident\",\"refs\":[{\"entity\":\"line-%2\",\"at\":\"end\"},{\"entity\":\"line-%3\",\"at\":\"start\"}]}"_s
                           .arg(40 + i)
                           .arg(20 + i)
                           .arg(20 + (i + 1) % 5)
                           .toUtf8();
    }
    on.openWith(entities, constraints);
    QVERIFY2(!on.shown(), "nothing is selected");
    const double angle = std::numbers::pi / 5, apothem = 25 * std::cos(angle);
    on.pick(apothem * std::cos(angle), apothem * std::sin(angle)); // the first side of the pentagon
    QVERIFY2(on.shown(), "a pentagon from before is a polygon");
    QCOMPARE(on.sides()->text(), u"5"_s);
    QVERIFY2(on.width()->text().startsWith(u"50"_s), qPrintable(on.width()->text()));
    on.pick(120, 0); // the first line of the uneven chain
    QVERIFY2(!on.shown(), "an uneven chain is no polygon");
}

// R-SKT-058 TC-1: C1, C2, C4 and C8; R-SKT-052 C2, the three fields of the section
void ViewportPolygonTest::itTurnsAboutItsCentre() {
    Polygonal on;
    on.polygon("[10,5],[30,5]", 6);
    // Its centre keeps its place to the origin by two sizes.
    for (const auto *type : {"horizontal_distance", "vertical_distance"})
        QVERIFY2(runCommand(on.project, "add_rule",
                            R"({"feature":"sketch-1","type":")" + QByteArray(type) + R"(","items":[{"entity":"circle-1","at":"center"}],"value":)" +
                                (type[0] == 'h' ? "10" : "5") + "}"),
                 qPrintable(on.project.problem()));
    const auto rules = on.constraints().size();
    const auto side = on.middle(0);
    on.rightClick(on.at(side.x(), side.y()));
    QMenu *menu = nullptr;
    for (auto *open : on.view.findChildren<QMenu *>(u"sketchMenu"_s))
        if (open->isVisible())
            menu = open;
    QVERIFY(menu);
    auto *entry = menu->findChild<QAction *>(u"turnPolygon"_s);
    QVERIFY2(entry, "the menu of a side has Turn polygon…");
    QCOMPARE(entry->text(), u"Turn polygon…"_s);
    entry->trigger();
    menu->close();
    QApplication::processEvents();
    QVERIFY(on.shown());
    QVERIFY(on.sides() && on.width() && on.angle() && on.turn());
    QVERIFY(on.top(on.sides()) < on.top(on.width()) && on.top(on.width()) < on.top(on.angle()));
    QCOMPARE(on.window.focusWidget(), on.angle()); // where the keys go in the window; the test has no window system that makes it active
    QCOMPARE(on.angle()->text(), u"0°"_s);
    QCOMPARE(on.heldBy(), QString());

    QTest::keyClicks(on.angle(), u"30"_s);
    QTest::keyClick(on.angle(), Qt::Key_Return);
    isRegular(on, 6, 10, 5, 20, 30);
    const auto lines = on.shapes(u"line"_s);
    QVERIFY2(std::any_of(lines.begin(), lines.end(), [](const auto &line) {
        return std::abs(line["start"_L1].toArray()[0].toDouble() - line["end"_L1].toArray()[0].toDouble()) < 1e-6;
    }), "a side is vertical");
    QCOMPARE(on.constraints().size(), rules + 1);
    QVERIFY(on.turn()->isEnabled());
    on.turn()->click();
    isRegular(on, 6, 10, 5, 20, 60);
    QVERIFY2(on.angle()->text().startsWith(u"60"_s), qPrintable(on.angle()->text()));
    QCOMPARE(on.constraints().size(), rules + 1);

    on.undo();
    isRegular(on, 6, 10, 5, 20, 30);
    on.undo();
    isRegular(on, 6, 10, 5, 20, 0);
    QCOMPARE(on.constraints().size(), rules); // free again

    // Not in the menu of something else.
    on.pick(500, 500);
    on.rightClick(on.at(500, 500));
    for (auto *open : on.view.findChildren<QMenu *>(u"sketchMenu"_s))
        if (open->isVisible()) {
            QVERIFY(!open->findChild<QAction *>(u"turnPolygon"_s));
            open->close();
        }
}

// R-SKT-058 TC-4: Enter on the angle that the field shows holds it, leaving the field does not; Turn puts the number in the place of a formula.
void ViewportPolygonTest::enterHoldsTheAngleShown() {
    Polygonal on;
    on.polygon("[10,5],[30,5]", 6);
    const auto rules = on.constraints().size();
    on.pickSide(0);
    QVERIFY(on.angle());
    on.angle()->setFocus();
    on.view.setFocus();
    QCOMPARE(on.constraints().size(), rules);
    on.angle()->setFocus();
    QTest::keyClick(on.angle(), Qt::Key_Return);
    QCOMPARE(on.constraints().size(), rules + 1);
    isRegular(on, 6, 10, 5, 20, 0);
    QTest::keyClick(on.angle(), Qt::Key_Return);
    QCOMPARE(on.constraints().size(), rules + 1);
    on.enter(on.angle(), u"15*3"_s);
    isRegular(on, 6, 10, 5, 20, 45);
    on.turn()->click(); // in the place of the formula
    isRegular(on, 6, 10, 5, 20, 75);
    QVERIFY2(on.angle()->text().startsWith(u"75"_s), qPrintable(on.angle()->text()));
    on.enter(on.angle(), u"400"_s);
    isRegular(on, 6, 10, 5, 20, 75);
    QVERIFY2(on.angleField()->problem().contains(u"less than 360°"_s), qPrintable(on.angleField()->problem()));
}

// R-SKT-058 TC-2: C5
void ViewportPolygonTest::aRuleHoldsTheAngle() {
    Polygonal on;
    on.polygon("[10,5],[30,5]", 6);
    on.rule("horizontal", "line-6"); // the bottom side
    on.pickSide(4);
    QVERIFY(on.shown());
    QVERIFY(on.angle() && on.turn());
    QVERIFY(!on.angle()->isEnabled() && !on.turn()->isEnabled());
    QVERIFY(on.angle()->text().startsWith(u"0"_s));
    const auto rows = QJsonDocument::fromJson(on.project.query(u"sketch_rules"_s, on.asked()).value_or(QByteArray())).object()["rows"_L1].toArray();
    QString listed, rule;
    for (const auto &row : rows)
        if (row["type"_L1].toString() == u"horizontal"_s) {
            listed = row["text"_L1].toString();
            rule = row["rules"_L1].toArray()[0].toString();
        }
    QVERIFY(!listed.isEmpty());
    QCOMPARE(on.heldBy(), u"Held by: "_s + listed);
    QVERIFY2(runCommand(on.project, "remove_rules", R"({"feature":"sketch-1","rules":[")" + rule.toUtf8() + R"("]})"), qPrintable(on.project.problem()));
    QVERIFY(on.shown());
    QVERIFY(on.angle()->isEnabled() && on.turn()->isEnabled());
    QCOMPARE(on.heldBy(), QString());
}

// R-SKT-058 TC-2: C6
void ViewportPolygonTest::anAngleOffALockedPoint() {
    Polygonal on;
    on.openWith(R"({"id":"point-50","kind":"point","position":[30,5]})", "");
    QVERIFY(runCommand(on.project, "lock_position", R"({"feature":"sketch-2","items":[{"entity":"point-50"}]})"));
    on.polygon("[10,5],[30,5]", 6);
    const auto rules = on.rules().size();
    runCommand(on.project, "add_rule",
               R"({"feature":"sketch-2","type":"coincident","items":[{"entity":")" + on.shapes(u"line"_s)[0]["id"_L1].toString().toUtf8() +
                   R"(","at":"start"},{"entity":"point-50"}]})"); // refused when drawing it there made this rule already
    QVERIFY(on.rules().size() >= rules);
    on.pickSide(0);
    QVERIFY(on.shown());
    QVERIFY(on.angle() && on.angle()->isEnabled());
    const auto lines = on.shapes(u"line"_s);
    const auto all = on.constraints();
    on.enter(on.angle(), u"20"_s);
    QVERIFY2(on.angleField()->problem().contains(u"can't turn to 20°"_s), qPrintable(on.angleField()->problem()));
    QCOMPARE(on.shapes(u"line"_s), lines);
    QCOMPARE(on.constraints(), all);
}

QTEST_MAIN(ViewportPolygonTest)
#include "viewport_polygon_test.moc"
