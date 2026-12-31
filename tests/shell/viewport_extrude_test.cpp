// The tools Extrude and Push-pull in the window: SCR-MODEL-05, R-FEAT-002 TC-5, R-FEAT-003 TC-5 and R-FEAT-004 TC-2.
#include "viewport_fixture.h"

#include "dialogs.h"
#include "extrude_mode.h"
#include "extrude_panel.h"
#include "matching_card.h"
#include "parameters.h"
#include "rebuild_state.h"
#include "sketch_canvas.h"
#include "selection.h"
#include "tool_register.h"
#include "value_field.h"

#include <QComboBox>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>

#include <algorithm>
#include <limits>
#include <numbers>

using namespace Qt::StringLiterals;

class ViewportExtrudeTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void twoRegionsWithAFormula();
    void aNegativeDistanceGoesTheOtherWay();
    void nothingPickedAsksForSomething();
    void aTopIsPulledByAParameter();
    void matchingSlotsAreCutInOneStep();
    void typingAnswersNo();
    void aStepThatCannotBeBuiltIsTakenBack();
    void escapeLeavesTheProjectAsItWas();
    void narrowingKeepsTheFields();
    void theSignChoosesTheOperation();
    void theNextToolStartsFromTheStepJustMade();
};

VIEWPORT_INIT_TEST_CASE(ViewportExtrudeTest)

namespace {

// Two rectangles of other sizes on the ground plane: 10 × 5 at the origin, 8 × 8 from (20, 0).
const QByteArray TWO_RECTANGLES = R"({"part":"part-1","constraints":[],"entities":[
    {"id":"line-1","kind":"line","start":[0,0],"end":[10,0]},{"id":"line-2","kind":"line","start":[10,0],"end":[10,5]},
    {"id":"line-3","kind":"line","start":[10,5],"end":[0,5]},{"id":"line-4","kind":"line","start":[0,5],"end":[0,0]},
    {"id":"line-5","kind":"line","start":[20,0],"end":[28,0]},{"id":"line-6","kind":"line","start":[28,0],"end":[28,8]},
    {"id":"line-7","kind":"line","start":[28,8],"end":[20,8]},{"id":"line-8","kind":"line","start":[20,8],"end":[20,0]}]})";

struct Tool : Opened {
    explicit Tool(const QByteArray &sizes = {}) : Opened(sizes) {
        if (!QTest::qWaitForWindowActive(&window))
            qWarning("the window did not become active");
        QApplication::processEvents();
    }
    ExtrudeMode &mode() { return *window.findChild<ExtrudeMode *>(); }
    ExtrudePanel &panel() { return mode().panel(); }
    MatchingCard &card() { return mode().card(); }
    QLineEdit &distance() { return *panel().distance().line(); }
    QString picked() { return panel().findChild<QWidget *>(u"SCR-MODEL-05.E1"_s)->findChild<QLabel *>()->text(); }
    QString problem() {
        const auto *label = panel().findChild<QLabel *>(u"extrudeProblem"_s);
        return label->isVisible() ? label->text() : QString();
    }
    // E, as somebody presses it over the view.
    void pressE() {
        view.setFocus();
        QTest::keyClick(&view, Qt::Key_E);
        QApplication::processEvents();
    }
    void type(const QString &text) {
        QTest::keyClicks(QApplication::focusWidget(), text);
        QApplication::processEvents();
    }
    void enter() {
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Return);
        settle();
    }
    void settle() {
        QApplication::processEvents();
        QVERIFY(project.waitForRebuild());
        QApplication::processEvents();
    }
    // A point of sketch-1 in the view.
    QPointF onSketch(double x, double y) { return seen(readSketch(project, u"sketch-1"_s)->place.at({x, y})); }
    QStringList features() {
        QStringList ids;
        for (const auto &part : project.parts())
            for (const auto &feature : part.features)
                ids << feature.id;
        return ids;
    }
    // The highest point of a body.
    double top(const QString &body) {
        const auto *found = view.scene().find(body.toStdString());
        return found ? found->bounds.high.z : -std::numeric_limits<double>::max();
    }
    // The middle of the highest face of the block.
    QPointF topOfBlock() {
        const auto *block = view.scene().find("extrude-1");
        Vec3 middle{};
        int count = 0;
        const double highest = top(u"extrude-1"_s);
        for (const auto &corner : block->corners)
            if (std::abs(corner.z - highest) < 1e-6) {
                middle = middle + corner;
                ++count;
            }
        return seen(middle * (1.0 / count));
    }
};

} // namespace

// R-FEAT-002 TC-5, with the regions clicked after E: two regions, a formula of two units, one step.
void ViewportExtrudeTest::twoRegionsWithAFormula() {
    Tool on;
    QVERIFY(runCommand(on.project, "create_part", R"({"name":"Plate"})"));
    QVERIFY(runCommand(on.project, "add_sketch", TWO_RECTANGLES));
    on.look(StandardView::top, {14, 4, 0}, 40, false);
    on.pressE();
    QVERIFY(on.mode().isOn());
    on.click(on.onSketch(5, 2.5));
    QVERIFY(!on.card().isVisible()); // the other one has another size
    on.click(on.onSketch(24, 4));
    QCOMPARE(on.picked(), u"2 regions"_s);
    QCOMPARE(on.mode().regions().size(), 2);
    QCOMPARE(QApplication::focusWidget(), &on.distance()); // I2: typing replaces the value
    QVERIFY(on.distance().hasSelectedText());
    on.type(u"1/2 in + 2mm"_s);
    const auto before = on.features();
    on.enter();
    QVERIFY2(!on.mode().isOn(), qPrintable(on.problem() + on.panel().distance().problem()));
    QCOMPARE(on.features().size(), before.size() + 1);
    QCOMPARE(on.features().last(), u"extrude-1"_s);
    QVERIFY(std::abs(on.top(u"extrude-1"_s) - 14.7) < 1e-6);
    QCOMPARE(on.mode().said(), u"Extrude 1 added, 14.7 mm"_s); // A1
    QCOMPARE(on.selected(), (std::vector<Item>{{"extrude-1", Kind::body, 0}})); // I4
}

// R-FEAT-002 C9: a negative distance on One side is that distance in the other direction, the field showing it as typed.
void ViewportExtrudeTest::aNegativeDistanceGoesTheOtherWay() {
    Tool on;
    QVERIFY(runCommand(on.project, "create_part", R"({"name":"Plate"})"));
    QVERIFY(runCommand(on.project, "add_sketch", TWO_RECTANGLES));
    on.look(StandardView::top, {14, 4, 0}, 40, false);
    on.pressE();
    on.click(on.onSketch(5, 2.5));
    on.type(u"-6"_s);
    on.enter();
    QVERIFY2(!on.mode().isOn(), qPrintable(on.problem() + on.panel().distance().problem()));
    const auto *made = on.view.scene().find("extrude-1");
    QVERIFY(made);
    QVERIFY(std::abs(made->bounds.low.z + 6) < 1e-6);
    QVERIFY(std::abs(made->bounds.high.z) < 1e-6);
    // The step holds the length and the way, not a negative length.
    const auto text = on.project.query(u"step_settings"_s, R"({"feature":"extrude-1"})");
    QVERIFY(text.has_value());
    const auto settings = QJsonDocument::fromJson(*text).object()["settings"_L1].toObject();
    QCOMPARE(settings["distance"_L1].toDouble(), 6.0);
    QVERIFY(settings["reverse"_L1].toBool());
}

// S1: the hint bar asks for something, and the panel shows no fields.
void ViewportExtrudeTest::nothingPickedAsksForSomething() {
    Tool on;
    QVERIFY(runCommand(on.project, "create_part", R"({"name":"Plate"})"));
    QVERIFY(runCommand(on.project, "add_sketch", TWO_RECTANGLES));
    on.look(StandardView::top, {14, 4, 0}, 40, false);
    on.pressE();
    QCOMPARE(on.mode().hint(), u"Click a closed region or a flat face"_s);
    QVERIFY(on.mode().hintIsNeeded());
    QVERIFY(!on.panel().findChild<QWidget *>(u"SCR-MODEL-05.E2"_s)->isVisible());
    on.click(on.onSketch(15, 2)); // empty space between them
    QVERIFY(on.mode().regions().isEmpty());
    QVERIFY(on.mode().isOn());
    on.click(on.onSketch(5, 2.5));
    QCOMPARE(on.picked(), u"1 region"_s);
    QVERIFY(on.mode().isOn());
    QVERIFY(on.panel().isVisible());
    QVERIFY(on.panel().findChild<QWidget *>(u"SCR-MODEL-05.E2"_s)->isVisible());
    on.click(on.onSketch(5, 2.5)); // a second click lets it go
    QVERIFY(on.mode().regions().isEmpty());
}

// R-FEAT-003 TC-5, with the parameter made in the field before Enter: the top of a block selected, E, a new name, its value 5.
void ViewportExtrudeTest::aTopIsPulledByAParameter() {
    Tool on(R"("width":40,"depth":20,"distance":10)");
    on.look(StandardView::isometric, {20, 10, 5}, 80, false);
    on.click(on.topOfBlock());
    QCOMPARE(on.selected().size(), 1U);
    QCOMPARE(on.selected()[0].kind, Kind::face);
    QCOMPARE(on.window.tools().action(u"extrude"_s)->iconText(), u"Push-pull"_s);
    on.pressE();
    QVERIFY(on.mode().isOn());
    QCOMPARE(on.picked(), u"1 face"_s);
    QVERIFY(!on.panel().findChild<QWidget *>(u"SCR-MODEL-05.E3"_s)->isVisible()); // a face has only the distance
    QCOMPARE(QApplication::focusWidget(), &on.distance());
    on.type(u"=lift"_s);
    inTheDialog([](QDialog &dialog) {
        auto *line = dialog.findChildren<ValueField *>().first()->line();
        QTest::keyClicks(line, u"5"_s);
        QTest::keyClick(line, Qt::Key_Return);
    });
    on.enter();
    QVERIFY2(!on.mode().isOn(), qPrintable(on.problem() + on.panel().distance().problem()));
    QVERIFY(on.features().contains(u"push_pull-1"_s));
    QVERIFY(std::abs(on.top(u"extrude-1"_s) - 15) < 1e-6);
    const auto parameters = readParameters(on.project);
    const auto lift = std::ranges::find(parameters, u"lift"_s, &ParameterShown::name);
    QVERIFY(lift != parameters.end());
    QCOMPARE(lift->text, u"5"_s);
    QCOMPARE(lift->uses.size(), 1);
    QCOMPARE(lift->uses.first().id, u"push_pull-1"_s);
    on.project.undo(); // the step and the parameter are one
    QVERIFY(!on.features().contains(u"push_pull-1"_s));
    QVERIFY(std::ranges::none_of(readParameters(on.project), [](const auto &one) { return one.name == u"lift"_s; }));
}

namespace {

// A block of 40 × 20 × 10 with two slots of the same shape in a sketch on its top.
void twoSlots(Tool &on) {
    QVERIFY(runCommand(on.project, "add_sketch",
                       R"({"part":"part-1","constraints":[],"attachment":{"face":{"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"}},
                           "entities":[{"id":"circle-1","kind":"circle","center":[-10,0],"radius":3},{"id":"circle-2","kind":"circle","center":[10,0],"radius":3}]})"));
    on.look(StandardView::top, {0, 0, 10}, 60, false);
}

} // namespace

// R-FEAT-004 TC-2: one slot clicked, Yes, −3/8 in, Enter; both are cut in one step.
void ViewportExtrudeTest::matchingSlotsAreCutInOneStep() {
    Tool on(R"("width":40,"depth":20,"distance":10)");
    twoSlots(on);
    on.pressE();
    on.click(on.onSketch(-10, 0));
    QVERIFY(on.card().isVisible());
    QCOMPARE(on.card().findChild<QLabel *>()->text(), u"Select the matching one too?"_s);
    on.card().findChild<QPushButton *>(u"matchingYes"_s)->click();
    QApplication::processEvents();
    QVERIFY(!on.card().isVisible());
    QCOMPARE(on.picked(), u"2 regions"_s);
    auto *operation = on.panel().findChild<QWidget *>(u"SCR-MODEL-05.E6"_s)->findChild<QComboBox *>();
    operation->setCurrentIndex(operation->findData(u"cut"_s));
    on.panel().enter();
    on.type(u"-3/8 in"_s);
    const auto before = on.features();
    on.enter();
    QVERIFY2(!on.mode().isOn(), qPrintable(on.problem()));
    QCOMPARE(on.features().size(), before.size() + 1);
    const auto state = readRebuildState(on.project.query(u"rebuild"_s).value_or(QByteArray()));
    QVERIFY(state.toFix.isEmpty());
    // Both holes go down 3/8 in, 9.525 mm, from the top at 10 mm; the block keeps its name.
    const auto *block = on.view.scene().find("extrude-1");
    QVERIFY(block);
    const auto place = readSketch(on.project, u"sketch-1"_s)->place;
    // The rim of a floor of radius r about a centre, 3/8 in below the top.
    const auto floorAt = [&](const Vec3 &centre, double r) {
        return std::ranges::any_of(block->vertices, [&](const auto &v) {
            return std::abs(v.position[2] - (10 - 9.525)) < 1e-4 &&
                   std::abs(std::hypot(v.position[0] - centre.x, v.position[1] - centre.y) - r) < 0.01;
        });
    };
    QVERIFY(floorAt(place.at({-10, 0}), 3));
    QVERIFY(floorAt(place.at({10, 0}), 3));

    // Later one slot is made wider: the step keeps both, as separate references (C4), and cuts the wider one.
    QVERIFY(runCommand(on.project, "add_rule", R"({"feature":"sketch-1","type":"radius","items":[{"entity":"circle-2"}],"value":4})"));
    on.settle();
    QVERIFY(readRebuildState(on.project.query(u"rebuild"_s).value_or(QByteArray())).toFix.isEmpty());
    block = on.view.scene().find("extrude-1");
    QVERIFY(block);
    QVERIFY(floorAt(place.at({-10, 0}), 3));
    QVERIFY(floorAt(place.at({10, 0}), 4));
    QVERIFY(!floorAt(place.at({10, 0}), 3));
}

// R-FEAT-004 C3: typing at once closes the card, and only the slot that was clicked is used.
void ViewportExtrudeTest::typingAnswersNo() {
    Tool on(R"("width":40,"depth":20,"distance":10)");
    twoSlots(on);
    on.pressE();
    on.click(on.onSketch(-10, 0));
    QVERIFY(on.card().isVisible());
    on.type(u"3"_s);
    QVERIFY(!on.card().isVisible());
    QCOMPARE(on.picked(), u"1 region"_s);
    const auto operation = on.panel().operation();
    on.enter();
    QVERIFY2(!on.mode().isOn(), qPrintable(on.problem() + on.panel().distance().problem()));
    // A sketch on a face of the block, going out of it: the step joins the block (E6).
    QCOMPARE(operation, u"join"_s);
    QVERIFY(std::abs(on.top(u"extrude-1"_s) - 13) < 1e-6);
}

// S3 and S6: a cut that touches nothing is taken back, and the reason stands under the distance.
void ViewportExtrudeTest::aStepThatCannotBeBuiltIsTakenBack() {
    Tool on(R"("width":40,"depth":20,"distance":10)");
    twoSlots(on);
    on.pressE();
    on.click(on.onSketch(-10, 0));
    on.card().findChild<QPushButton *>(u"matchingNo"_s)->click();
    auto *operation = on.panel().findChild<QWidget *>(u"SCR-MODEL-05.E6"_s)->findChild<QComboBox *>();
    operation->setCurrentIndex(operation->findData(u"cut"_s));
    emit operation->activated(operation->currentIndex()); // chosen in the list: the distance leaves it
    on.panel().enter();
    on.type(u"5"_s); // away from the block
    const auto before = on.features();
    on.enter();
    QVERIFY(on.mode().isOn());
    QCOMPARE(on.features(), before);
    QVERIFY2(on.problem().startsWith(u"Nothing to cut here"_s), qPrintable(on.problem()));
}

// I4: Esc leaves the project as it was.
void ViewportExtrudeTest::escapeLeavesTheProjectAsItWas() {
    Tool on;
    QVERIFY(runCommand(on.project, "create_part", R"({"name":"Plate"})"));
    QVERIFY(runCommand(on.project, "add_sketch", TWO_RECTANGLES));
    on.look(StandardView::top, {14, 4, 0}, 40, false);
    const auto before = on.features();
    on.pressE();
    on.click(on.onSketch(5, 2.5));
    on.view.setFocus();
    QTest::keyClick(&on.view, Qt::Key_Escape); // in a window this narrow the first one closes the properties over the view
    QApplication::processEvents();
    QVERIFY(on.mode().isOn());
    QTest::keyClick(&on.view, Qt::Key_Escape);
    QApplication::processEvents();
    QVERIFY(!on.mode().isOn());
    QCOMPARE(on.features(), before);
    QVERIFY(!on.panel().isVisible());
}


// I4 in a narrow window: the fields come over the view when the window becomes narrow while something is picked, and stay when it is wide again.
void ViewportExtrudeTest::narrowingKeepsTheFields() {
    Tool on;
    QVERIFY(runCommand(on.project, "create_part", R"({"name":"Plate"})"));
    QVERIFY(runCommand(on.project, "add_sketch", TWO_RECTANGLES));
    on.window.resize(1500, 900);
    on.look(StandardView::top, {14, 4, 0}, 40, false);
    on.pressE();
    on.click(on.onSketch(5, 2.5));
    QVERIFY(on.panel().isVisible());
    on.window.resize(1100, 800);
    QApplication::processEvents();
    QVERIFY(on.panel().isVisible());
    QCOMPARE(QApplication::focusWidget(), &on.distance());
    on.window.resize(1500, 900);
    QApplication::processEvents();
    QVERIFY(on.panel().isVisible());
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Escape);
    QApplication::processEvents();
    QVERIFY(!on.mode().isOn());
}

// SCR-MODEL-05 E6 (#424): on a face of a body a distance typed below 0 cuts and one above 0 joins, until the operation is chosen by hand.
void ViewportExtrudeTest::theSignChoosesTheOperation() {
    Tool on(R"("width":40,"depth":20,"distance":10)");
    twoSlots(on);
    on.pressE();
    on.click(on.onSketch(-10, 0));
    on.distance().selectAll();
    on.type(u"-4"_s);
    QCOMPARE(on.panel().operation(), u"cut"_s);
    on.distance().selectAll();
    on.type(u"4"_s);
    QCOMPARE(on.panel().operation(), u"join"_s);
    on.distance().selectAll();
    on.type(u"-4"_s);
    on.enter();
    QVERIFY2(!on.mode().isOn(), qPrintable(on.problem()));
    const auto *block = on.view.scene().find("extrude-1");
    QVERIFY(block);
    QVERIFY(std::abs(volumeOf(*block) - (8000 - 4 * 9 * std::numbers::pi)) < 1); // 4 mm deep, radius 3
    QCOMPARE(on.features().last(), u"extrude-2"_s);

    // Chosen by hand it stays, whatever is typed.
    on.pressE();
    on.click(on.onSketch(10, 0));
    auto *operation = on.panel().findChild<QWidget *>(u"SCR-MODEL-05.E6"_s)->findChild<QComboBox *>();
    operation->setCurrentIndex(operation->findData(u"new_body"_s));
    emit operation->activated(operation->currentIndex());
    on.distance().setFocus();
    on.distance().selectAll();
    on.type(u"-3"_s);
    QCOMPARE(on.panel().operation(), u"new_body"_s);
}

// SCR-MODEL-05 I4 (#424): the step just made stays chosen, so that Delete, Pattern and Shell work on it, and Hole and Extrude can be pressed.
void ViewportExtrudeTest::theNextToolStartsFromTheStepJustMade() {
    Tool on(R"("width":40,"depth":20,"distance":10)");
    twoSlots(on);
    on.pressE();
    on.click(on.onSketch(-10, 0));
    on.type(u"3"_s);
    on.enter();
    const std::vector<Item> made{{.body = "extrude-2", .kind = Kind::body, .number = 0}};
    QCOMPARE(on.selected(), made);
    for (const auto &tool : {u"hole"_s, u"extrude"_s, u"edges"_s}) {
        auto *action = on.window.tools().action(tool);
        QVERIFY2(action->isEnabled(), qPrintable(tool));
        action->trigger();
        QApplication::processEvents();
        QCOMPARE(on.window.tools().active(), tool);
        on.window.tools().endActive();
        on.window.selection().set(made);
    }
}

QTEST_MAIN(ViewportExtrudeTest)
#include "viewport_extrude_test.moc"
