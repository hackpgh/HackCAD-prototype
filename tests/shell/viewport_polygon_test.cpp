// The Polygon section of the right panel: a polygon keeps its number of sides and its width (R-SKT-052, SCR-SKETCH-02 E8 S5 S6 I4).
#include "dimension_fixture.h"

#include <QAbstractButton>
#include <QAction>
#include <QLabel>
#include <QLineEdit>
#include <QStringList>
#include <QTemporaryDir>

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

QTEST_MAIN(ViewportPolygonTest)
#include "viewport_polygon_test.moc"
