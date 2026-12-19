// The tools Revolve, Sweep and Loft in the window: SCR-MODEL-13, R-FEAT-005 TC-4 and R-FEAT-007 TC-3.
#include "viewport_fixture.h"

#include "shape_mode.h"
#include "shape_panel.h"
#include "sketch_canvas.h"
#include "tool_register.h"
#include "value_field.h"

#include <QComboBox>
#include <QLabel>
#include <QDoubleSpinBox>
#include <QLineEdit>
#include <QListWidget>

#include <algorithm>
#include <limits>

using namespace Qt::StringLiterals;

class ViewportShapeTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void oneConstructionLineIsTheAxis();
    void aProfileAcrossTheAxisIsRed();
    void aRevolveIsAdded();
    void theOriginLinesAreAxes();
    void theSketchAxesAreAxes();
    void aPipeAlongTwoLines();
    void loftProfilesAreReordered();
};

VIEWPORT_INIT_TEST_CASE(ViewportShapeTest)

namespace {

// The lines of a rectangle, from an ID number on, with the corners (x0, y0) and (x1, y1).
QByteArray rectangle(int first, double x0, double y0, double x1, double y1) {
    const auto line = [&](int n, double ax, double ay, double bx, double by) {
        return u"{\"id\":\"line-%1\",\"kind\":\"line\",\"start\":[%2,%3],\"end\":[%4,%5]}"_s.arg(n).arg(ax).arg(ay).arg(bx).arg(by);
    };
    return QStringList{line(first, x0, y0, x1, y0), line(first + 1, x1, y0, x1, y1), line(first + 2, x1, y1, x0, y1),
                       line(first + 3, x0, y1, x0, y0)}
        .join(u',')
        .toUtf8();
}

// The region inside the lines of a rectangle, by the curves around it.
#define SQUARE "line-1+line-2+line-3+line-4"_s

QByteArray construction(int n, double ax, double ay, double bx, double by) {
    return u"{\"id\":\"line-%1\",\"kind\":\"line\",\"construction\":true,\"start\":[%2,%3],\"end\":[%4,%5]}"_s.arg(n).arg(ax).arg(ay).arg(bx).arg(by).toUtf8();
}

// A sketch on the top plane, or so high above it.
QByteArray sketch(const QByteArray &entities, double height = 0) {
    return R"({"part":"part-1","constraints":[],"attachment":{"plane":"top","offset":)" + QByteArray::number(height) + R"(},"entities":[)" + entities + "]}";
}

struct Tool : Opened {
    Tool() : Opened({}) {
        if (!QTest::qWaitForWindowActive(&window))
            qWarning("the window did not become active");
        runCommand(project, "create_part", R"({"name":"Turned"})");
        QApplication::processEvents();
    }
    ShapeMode &mode(ShapeMode::Kind kind) {
        for (auto *one : window.findChildren<ShapeMode *>())
            if (one->kind() == kind)
                return *one;
        qFatal("no such tool");
    }
    void pressR() {
        view.setFocus();
        QTest::keyClick(&view, Qt::Key_R);
        QApplication::processEvents();
    }
    void use(const QString &tool) {
        window.tools().action(tool)->trigger();
        QApplication::processEvents();
    }
    // Esc where the focus is; in a window this narrow the first one may close the properties over the view.
    void escape() {
        for (int i = 0; i < 2; ++i) {
            QTest::keyClick(QApplication::focusWidget() ? QApplication::focusWidget() : &view, Qt::Key_Escape);
            QApplication::processEvents();
        }
    }
    void enter() {
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Return);
        QApplication::processEvents();
        QVERIFY(project.waitForRebuild());
        QApplication::processEvents();
    }
    QPointF on(const QString &id, double x, double y) { return seen(readSketch(project, id)->place.at({x, y})); }
    // What the panel shows as the axis of a revolve (E2).
    static QString axisShown(ShapeMode &revolve) {
        for (const auto *label : revolve.panel().findChildren<QLabel *>())
            if (label->accessibleName() == u"Axis"_s)
                return label->text();
        return {};
    }
    QStringList features() {
        QStringList ids;
        for (const auto &part : project.parts())
            for (const auto &feature : part.features)
                ids << feature.id;
        return ids;
    }
};

} // namespace

// R-FEAT-005 TC-4: with one construction line the ghost shows at once; with two the hint bar asks for the axis.
void ViewportShapeTest::oneConstructionLineIsTheAxis() {
    Tool on;
    QVERIFY(runCommand(on.project, "add_sketch", sketch(rectangle(1, 10, 0, 20, 10) + ',' + construction(5, 0, -5, 0, 15))));
    QVERIFY(runCommand(on.project, "add_sketch",
                       sketch(rectangle(1, 50, 0, 60, 10) + ',' + construction(5, 40, -5, 40, 15) + ',' + construction(6, 70, -5, 70, 15))));
    on.look(StandardView::top, {35, 5, 0}, 90, false);
    auto &revolve = on.mode(ShapeMode::Kind::Revolve);
    on.pressR();
    QVERIFY(revolve.isOn());
    QCOMPARE(revolve.hint().value_or(QString()), u"Click a closed region to turn"_s);
    on.click(on.on(u"sketch-1"_s, 15, 5));
    QCOMPARE(revolve.regions().size(), 1);
    QCOMPARE(revolve.axis(), u"line-5"_s);
    QVERIFY(revolve.hasGhost());
    QVERIFY(!revolve.ghostIsWrong());
    QVERIFY(!revolve.hintIsNeeded());
    on.escape();
    QVERIFY(!revolve.isOn());

    on.pressR();
    on.click(on.on(u"sketch-2"_s, 55, 5));
    QCOMPARE(revolve.regions().size(), 1);
    QVERIFY(revolve.axis().isEmpty());
    QVERIFY(!revolve.hasGhost());
    QCOMPARE(revolve.hint().value_or(QString()), u"Now click the axis"_s); // S1
    QVERIFY(revolve.hintIsNeeded());
    on.click(on.on(u"sketch-2"_s, 70, 12)); // on the second construction line
    QCOMPARE(revolve.axis(), u"line-6"_s);
    QVERIFY(revolve.hasGhost());
    on.escape();
    QCOMPARE(on.features(), (QStringList{u"sketch-1"_s, u"sketch-2"_s})); // Esc leaves the project as it was
}

// S2: a profile on both sides of its axis has a red ghost, and the panel and the hint say why.
void ViewportShapeTest::aProfileAcrossTheAxisIsRed() {
    Tool on;
    QVERIFY(runCommand(on.project, "add_sketch", sketch(rectangle(1, -5, 0, 5, 10) + ',' + construction(5, 0, -5, 0, 15))));
    on.look(StandardView::top, {0, 5, 0}, 40, false);
    auto &revolve = on.mode(ShapeMode::Kind::Revolve);
    on.pressR();
    on.click(on.on(u"sketch-1"_s, 2, 5));
    QVERIFY(revolve.hasGhost());
    QVERIFY(revolve.ghostIsWrong());
    QCOMPARE(revolve.hint().value_or(QString()), u"The profile crosses the axis"_s);
    QCOMPARE(revolve.panel().problem(), u"The profile crosses the axis"_s);
    on.enter(); // the core does not build it: the step is taken back, with its reason
    QVERIFY(revolve.isOn());
    QCOMPARE(on.features(), QStringList{u"sketch-1"_s});
    QVERIFY(!revolve.panel().problem().isEmpty());
    on.escape();
}

// A ring of a 10 mm square turned 90° about a line 10 mm away, added with Enter and selected.
void ViewportShapeTest::aRevolveIsAdded() {
    Tool on;
    QVERIFY(runCommand(on.project, "add_sketch", sketch(rectangle(1, 10, 0, 20, 10) + ',' + construction(5, 0, -5, 0, 15))));
    on.look(StandardView::top, {10, 5, 0}, 50, false);
    auto &revolve = on.mode(ShapeMode::Kind::Revolve);
    on.pressR();
    on.click(on.on(u"sketch-1"_s, 15, 5));
    auto *angle = revolve.panel().findChild<QWidget *>(u"SCR-MODEL-13.E3"_s)->findChild<QDoubleSpinBox *>();
    QVERIFY(angle && angle->isVisible());
    QCOMPARE(QApplication::focusWidget(), angle);
    angle->setValue(90);
    on.enter();
    QVERIFY2(!revolve.isOn(), qPrintable(revolve.panel().problem()));
    QVERIFY(on.features().contains(u"revolve-1"_s));
    QCOMPARE(revolve.said(), u"Revolve 1 added"_s);
    QCOMPARE(on.selected(), (std::vector<Item>{{"revolve-1", Kind::body, 0}}));
}

// #254, R-FEAT-005 C1, E2: once the profile is picked, the X and Y lines of the origin are axes; hovering one lights it, a click takes it
// and the panel names it, and a click on nothing says what can be clicked. A square 10 mm from the X line, turned about it, is a ring
// 40 mm high.
void ViewportShapeTest::theOriginLinesAreAxes() {
    Tool on;
    QVERIFY(runCommand(on.project, "add_sketch", sketch(rectangle(1, 10, 10, 20, 20))));
    on.look(StandardView::top, {10, 10, 0}, 60, false);
    auto &revolve = on.mode(ShapeMode::Kind::Revolve);
    on.pressR();
    const auto onY = on.seen({0, 25, 0}), onX = on.seen({25, 0, 0}), nothing = on.seen({30, 30, 0});
    on.click(on.on(u"sketch-1"_s, 15, 15));
    QCOMPARE(revolve.regions().size(), 1);
    QVERIFY(revolve.axis().isEmpty());
    QCOMPARE(Tool::axisShown(revolve), u"Click a line or an axis"_s);

    on.click(nothing);
    QVERIFY(revolve.axis().isEmpty());
    QCOMPARE(revolve.hint().value_or(QString()), u"That is not an axis. Click a line of the sketch, its x or y, or the X, Y or Z line of the origin"_s);
    QVERIFY(revolve.hintIsNeeded());

    on.move(onY);
    QCOMPARE(revolve.lit().value_or(QString()), u"axis:origin-y"_s); // the axis is lit
    on.click(onY);
    QCOMPARE(revolve.axis(), u"origin-y"_s);
    QCOMPARE(Tool::axisShown(revolve), u"Y"_s);
    QVERIFY(revolve.hasGhost());
    QVERIFY(!revolve.ghostIsWrong());
    QCOMPARE(revolve.hint().value_or(QString()), u"Enter adds the step · Esc cancels"_s);

    on.click(onX);
    QCOMPARE(revolve.axis(), u"origin-x"_s);
    QCOMPARE(Tool::axisShown(revolve), u"X"_s);
    on.enter();
    QVERIFY2(!revolve.isOn(), qPrintable(revolve.panel().problem()));
    const auto *body = on.view.scene().find("revolve-1");
    QVERIFY(body);
    QVERIFY(std::abs(body->bounds.high.z - 20) < 0.1 && std::abs(body->bounds.low.z + 20) < 0.1); // drawn as triangles
    QVERIFY(std::abs(body->bounds.low.x - 10) < 1e-3 && std::abs(body->bounds.high.x - 20) < 1e-3);
}

// #254, R-FEAT-005 C1 and C3: a sketch 30 mm above the Top plane offers its own x and y, named in the panel; the X and Z lines of the
// origin do not lie in its plane, so a click on them takes nothing and the hint bar says why.
void ViewportShapeTest::theSketchAxesAreAxes() {
    Tool on;
    QVERIFY(runCommand(on.project, "add_sketch", sketch(rectangle(1, 10, 10, 20, 20), 30)));
    on.look(StandardView::isometric, {10, 10, 15}, 120, false);
    auto &revolve = on.mode(ShapeMode::Kind::Revolve);
    on.pressR();
    on.click(on.on(u"sketch-1"_s, 15, 15));
    QCOMPARE(revolve.regions().size(), 1);
    on.click(on.on(u"sketch-1"_s, 0, 25)); // the sketch's own y, 30 mm up
    QCOMPARE(revolve.axis(), u"y"_s);
    QCOMPARE(Tool::axisShown(revolve), u"Sketch y"_s);
    QVERIFY(revolve.hasGhost());

    on.click(on.seen({0, 0, 50})); // the Z line of the origin
    QCOMPARE(revolve.axis(), u"y"_s);
    QCOMPARE(revolve.hint().value_or(QString()), u"Z does not lie in the plane of Sketch 1. Click an axis in it"_s);
    on.click(on.seen({-25, 0, 0})); // the X line of the origin, below the sketch
    QCOMPARE(revolve.axis(), u"y"_s);
    QCOMPARE(revolve.hint().value_or(QString()), u"X does not lie in the plane of Sketch 1. Click an axis in it"_s);
    on.click(on.on(u"sketch-1"_s, 25, 0)); // the sketch's own x
    QCOMPARE(revolve.axis(), u"x"_s);
    QCOMPARE(Tool::axisShown(revolve), u"Sketch x"_s);
    QCOMPARE(revolve.hint().value_or(QString()), u"Enter adds the step · Esc cancels"_s);
    on.escape();
}

// E4 and E7: a round profile of 4 mm along two connected lines, without a profile of a sketch.
void ViewportShapeTest::aPipeAlongTwoLines() {
    Tool on;
    QVERIFY(runCommand(on.project, "add_sketch",
                       sketch(R"({"id":"line-1","kind":"line","start":[0,0],"end":[30,0]},{"id":"line-2","kind":"line","start":[30,0],"end":[30,30]})")));
    on.look(StandardView::top, {15, 15, 0}, 50, false);
    auto &sweep = on.mode(ShapeMode::Kind::Sweep);
    on.use(u"sweep"_s);
    QVERIFY(sweep.isOn());
    QCOMPARE(sweep.hint().value_or(QString()), u"Click a closed region, or click the path for a round profile"_s);
    QVERIFY(sweep.panel().findChild<QWidget *>(u"SCR-MODEL-13.E7"_s)->isVisibleTo(&sweep.panel()));
    on.click(on.on(u"sketch-1"_s, 15, 0));
    on.click(on.on(u"sketch-1"_s, 30, 15));
    QCOMPARE(sweep.path(), (QStringList{u"line-1"_s, u"line-2"_s}));
    QTest::keyClicks(QApplication::focusWidget(), u"4"_s); // the diameter has the focus, all of it chosen
    on.enter();
    QVERIFY2(!sweep.isOn(), qPrintable(sweep.panel().problem()));
    QVERIFY(on.features().contains(u"sweep-1"_s));
    const auto *body = on.view.scene().find("sweep-1");
    QVERIFY(body);
    QVERIFY(std::abs(body->bounds.high.z - body->bounds.low.z - 4) < 1e-3);
}

// R-FEAT-007 TC-3: picked at Z 0, 60 and 30 the ghost folds back; Alt+Up puts the last one in the middle, and Join makes one body
// with the block it touches.
void ViewportShapeTest::loftProfilesAreReordered() {
    Tool on;
    QVERIFY(runCommand(on.project, "add_sketch", sketch(rectangle(1, -15, -15, 15, 15), -10)));
    QVERIFY(runCommand(on.project, "add_extrude", R"({"part":"part-1","sketch":"sketch-1","regions":["line-1+line-2+line-3+line-4"],"distance":"10"})"));
    QVERIFY(on.project.waitForRebuild());
    QVERIFY(runCommand(on.project, "add_sketch", sketch(rectangle(1, -10, -10, 10, 10), 0)));
    QVERIFY(runCommand(on.project, "add_sketch", sketch(rectangle(1, -4, -4, 4, 4), 60)));
    QVERIFY(runCommand(on.project, "add_sketch", sketch(rectangle(1, -7, -7, 7, 7), 30)));
    QVERIFY(on.project.waitForRebuild());
    QApplication::processEvents();
    on.look(StandardView::top, {0, 0, 0}, 40, false);
    auto &loft = on.mode(ShapeMode::Kind::Loft);
    on.use(u"loft"_s);
    QVERIFY(loft.isOn());
    on.click(on.on(u"sketch-2"_s, -9, -9));
    QCOMPARE(loft.hint().value_or(QString()), u"Now click the next profile"_s);
    on.click(on.on(u"sketch-3"_s, 0, 0));
    on.click(on.on(u"sketch-4"_s, -6, -6));
    auto &list = loft.panel().list();
    QCOMPARE(loft.panel().profiles(), (QStringList{u"sketch-2/" SQUARE, u"sketch-3/" SQUARE, u"sketch-4/" SQUARE}));
    QVERIFY(loft.ghostIsWrong()); // it folds back
    QVERIFY(loft.hintIsNeeded());
    list.setFocus();
    QCOMPARE(list.currentRow(), 2);
    QTest::keyClick(&list, Qt::Key_Up, Qt::AltModifier); // A1
    QCOMPARE(loft.panel().profiles(), (QStringList{u"sketch-2/" SQUARE, u"sketch-4/" SQUARE, u"sketch-3/" SQUARE}));
    QVERIFY(loft.hasGhost());
    QVERIFY(!loft.ghostIsWrong());
    auto *operation = loft.panel().findChild<QWidget *>(u"SCR-MODEL-13.E9"_s)->findChild<QComboBox *>();
    operation->setCurrentIndex(operation->findData(u"join"_s));
    list.setFocus();
    on.enter();
    QVERIFY2(!loft.isOn(), qPrintable(loft.panel().problem()));
    QVERIFY(on.features().contains(u"loft-1"_s));
    QCOMPARE(on.view.scene().bodies().size(), 1U); // one body with the block
    const auto &[id, body] = *on.view.scene().bodies().begin();
    QVERIFY(std::abs(body->bounds.high.z - 60) < 1e-3 && std::abs(body->bounds.low.z + 10) < 1e-3);
}

QTEST_MAIN(ViewportShapeTest)
#include "viewport_shape_test.moc"
