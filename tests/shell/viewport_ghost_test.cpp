// The ghost of a step in the window: R-FEAT-009 TC-1 to TC-4, SCR-MODEL-05 E8, E9, S2, S4 and I3.
#include "viewport_fixture.h"

#include "extrude_mode.h"
#include "extrude_panel.h"
#include "preview_ghost.h"
#include "shape_mode.h"
#include "sketch_canvas.h"
#include "tool_register.h"
#include "value_field.h"

#include <QComboBox>
#include <QElapsedTimer>
#include <QLabel>
#include <QLineEdit>

#include <cmath>

using namespace Qt::StringLiterals;

class ViewportGhostTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void draggedAndTypedValuesAgree();
    void dragJoinsAndCuts();
    void aStepThatCannotBeBuiltIsRed();
    void everySolidToolHasAGhost();
};

VIEWPORT_INIT_TEST_CASE(ViewportGhostTest)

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

// A sketch on the top plane, or so high above it.
QByteArray sketch(const QByteArray &entities, double height = 0) {
    return R"({"part":"part-1","constraints":[],"attachment":{"plane":"top","offset":)" + QByteArray::number(height) + R"(},"entities":[)" + entities + "]}";
}

// A sketch on the top of the block.
QByteArray onTheBlock(const QByteArray &entities) {
    return R"({"part":"part-1","constraints":[],"attachment":{"face":{"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"}},"entities":[)" +
           entities + "]}";
}

struct Tool : Opened {
    explicit Tool(const QByteArray &sizes = {}) : Opened(sizes) {
        if (!QTest::qWaitForWindowActive(&window))
            qWarning("the window did not become active");
        if (sizes.isEmpty())
            runCommand(project, "create_part", R"({"name":"Plate"})");
        QApplication::processEvents();
    }
    ExtrudeMode &extrude() { return *window.findChild<ExtrudeMode *>(); }
    ExtrudePanel &panel() { return extrude().panel(); }
    ShapeMode &shape(ShapeMode::Kind kind) {
        for (auto *one : window.findChildren<ShapeMode *>())
            if (one->kind() == kind)
                return *one;
        qFatal("no such tool");
    }
    QString problem() {
        const auto *label = panel().findChild<QLabel *>(u"extrudeProblem"_s);
        return label->isVisible() ? label->text() : QString();
    }
    // Cut, as a click in the list of operations chooses it.
    void chooseCut() {
        auto &list = *panel().findChild<QWidget *>(u"SCR-MODEL-05.E6"_s)->findChild<QComboBox *>();
        list.setCurrentIndex(list.findData(u"cut"_s));
        emit list.activated(list.currentIndex());
        QApplication::processEvents();
    }
    void pressE() {
        view.setFocus();
        QTest::keyClick(&view, Qt::Key_E);
        QApplication::processEvents();
    }
    void use(const QString &tool) {
        window.tools().action(tool)->trigger();
        QApplication::processEvents();
    }
    void type(const QString &text) {
        QTest::keyClicks(QApplication::focusWidget(), text);
        QApplication::processEvents();
    }
    // Esc until the tool is off; in a window this narrow the first one may close the properties over the view.
    void escape(const ModelOperationMode &mode) {
        for (int i = 0; i < 2 && mode.isOn(); ++i) {
            QTest::keyClick(QApplication::focusWidget() ? QApplication::focusWidget() : &view, Qt::Key_Escape);
            QApplication::processEvents();
        }
    }
    void settle() {
        QVERIFY(project.waitForRebuild());
        QApplication::processEvents();
    }
    QPointF on(const QString &id, double x, double y) { return seen(readSketch(project, id)->place.at({x, y})); }
    QStringList features() {
        QStringList ids;
        for (const auto &part : project.parts())
            for (const auto &feature : part.features)
                ids << feature.id;
        return ids;
    }
    // Drags the arrow by its tip until the extrude ends at a distance from where it starts.
    void dragTo(const Vec3 &start, const Vec3 &normal, double distance) {
        const auto tip = extrude().arrowTip();
        QVERIFY(tip);
        const double now = *panel().distanceInMm();
        drag(Qt::LeftButton, *tip, *tip + seen(start + normal * distance) - seen(start + normal * now));
        QApplication::processEvents();
    }
};

const PreviewGhost &ghostOf(const QObject &mode) { return *mode.findChild<PreviewGhost *>(); }

bool answered(const PreviewGhost &ghost) { return ghost.isCurrent() && (ghost.body() || ghost.isFailed()); }

// Waits for the ghost of what was asked last; R-FEAT-009 TC-4 wants it within a second.
bool ready(const PreviewGhost &ghost, int within = 1000) {
    QElapsedTimer clock;
    clock.start();
    while (!answered(ghost) && clock.elapsed() < within)
        QTest::qWait(5);
    return answered(ghost);
}

bool about(double a, double b) { return std::abs(a - b) < 1e-3; }

} // namespace

// TC-1: a drag to 12.3 at a zoom of 0.5 mm steps gives 12.5; 12.3 typed is 12.3; "1/2 in" is 12.7; ghost, field and arrow agree (C3, C4).
void ViewportGhostTest::draggedAndTypedValuesAgree() {
    Tool on;
    QVERIFY(runCommand(on.project, "add_sketch", sketch(rectangle(1, 0, 0, 10, 5))));
    on.settle();
    on.look(StandardView::top, {5, 2.5, 0}, 40, false);
    on.pressE();
    on.click(on.on(u"sketch-1"_s, 5, 2.5));
    const auto &ghost = ghostOf(on.extrude());
    QVERIFY(ready(ghost));
    on.look(StandardView::isometric, {5, 2.5, 6}, 50, false);
    QCOMPARE(on.extrude().dragStep(), 0.5);
    on.dragTo({5, 2.5, 0}, {0, 0, 1}, 12.3);
    QCOMPARE(*on.panel().distanceInMm(), 12.5);
    QCOMPARE(on.panel().shownDistance(), u"12.5 mm"_s); // what the value at the arrow says
    QCOMPARE(QApplication::focusWidget(), on.panel().distance().line()); // typing replaces the dragged value (I2)
    QVERIFY(ready(ghost));
    QVERIFY2(!ghost.isFailed(), qPrintable(ghost.reason()));
    QVERIFY(about(ghost.body()->bounds.high.z, 12.5));

    on.type(u"12.3"_s);
    QVERIFY(ready(ghost));
    QVERIFY(about(ghost.body()->bounds.high.z, 12.3)); // a typed value is used exactly
    on.panel().enter();
    on.type(u"1/2 in"_s);
    QVERIFY(ready(ghost));
    QVERIFY(about(ghost.body()->bounds.high.z, 12.7));
    QVERIFY(about(*on.panel().distanceInMm(), 12.7));
    on.escape(on.extrude());
}

// TC-2: on a block, +10, −5 and +3 give Join, Cut and Join; Cut chosen in the list stays; at −5 the ghost is the piece cut away (C2, C5).
void ViewportGhostTest::dragJoinsAndCuts() {
    Tool on(R"("width":40,"depth":40,"distance":10)");
    QVERIFY(runCommand(on.project, "add_sketch", onTheBlock(rectangle(11, -60, -60, 60, 60))));
    on.settle();
    const auto place = readSketch(on.project, u"sketch-1"_s)->place;
    const auto middle = place.at({0, 0});
    on.look(StandardView::top, middle, 160, false);
    on.pressE();
    on.click(on.on(u"sketch-1"_s, 0, 0));
    QVERIFY(on.extrude().isOn());
    on.look(StandardView::isometric, middle, 160, false);
    const auto &ghost = ghostOf(on.extrude());
    QVERIFY(ready(ghost));

    on.dragTo(middle, place.normal, 10);
    QCOMPARE(on.panel().operation(), u"join"_s);
    on.dragTo(middle, place.normal, -5);
    QCOMPARE(*on.panel().distanceInMm(), -5.0);
    QCOMPARE(on.panel().operation(), u"cut"_s); // the value at the arrow shows the sign of a cut
    QVERIFY(ready(ghost));
    QVERIFY2(!ghost.isFailed(), qPrintable(ghost.reason()));
    QVERIFY(ghost.removes());
    const auto &box = ghost.body()->bounds;
    QVERIFY2(about(box.high.x - box.low.x, 40) && about(box.high.y - box.low.y, 40), "the piece is as wide as the block");
    QVERIFY(about(box.high.z, 10) && about(box.low.z, 5));
    on.dragTo(middle, place.normal, 3);
    QCOMPARE(on.panel().operation(), u"join"_s);

    on.chooseCut();
    on.dragTo(middle, place.normal, -5);
    on.dragTo(middle, place.normal, 3);
    QCOMPARE(on.panel().operation(), u"cut"_s);
    on.escape(on.extrude());
}

// TC-3, with a cut that touches nothing instead of a fillet, which HackCAD does not have: the ghost turns red with the reason, Enter is
// ignored, and Esc leaves the project as it was (C6, C7).
void ViewportGhostTest::aStepThatCannotBeBuiltIsRed() {
    Tool on(R"("width":40,"depth":20,"distance":10)");
    QVERIFY(runCommand(on.project, "add_sketch", onTheBlock(R"({"id":"circle-1","kind":"circle","center":[0,0],"radius":3})")));
    on.settle();
    on.look(StandardView::top, readSketch(on.project, u"sketch-1"_s)->place.at({0, 0}), 60, false);
    const auto before = on.features();
    const auto history = on.project.query(u"history"_s);
    on.pressE();
    on.click(on.on(u"sketch-1"_s, 0, 0));
    on.chooseCut();
    on.panel().enter();
    on.type(u"5"_s); // away from the block
    const auto &ghost = ghostOf(on.extrude());
    QVERIFY(ready(ghost));
    QVERIFY(ghost.isFailed());
    QVERIFY2(ghost.reason().startsWith(u"Nothing to cut here"_s), qPrintable(ghost.reason()));
    QVERIFY2(on.problem().startsWith(u"Nothing to cut here"_s), qPrintable(on.problem()));
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Return);
    QApplication::processEvents();
    QVERIFY(on.extrude().isOn()); // Enter did nothing
    QCOMPARE(on.features(), before);
    on.escape(on.extrude());
    QVERIFY(!on.extrude().isOn());
    QVERIFY(!ghost.body());
    QCOMPARE(on.features(), before);
    QCOMPARE(on.project.query(u"history"_s), history);
}

// TC-4: Extrude, Revolve, Sweep and Loft show a ghost within a second of the first valid input (C1).
void ViewportGhostTest::everySolidToolHasAGhost() {
    Tool on;
    QVERIFY(runCommand(on.project, "add_sketch",
                       sketch(rectangle(1, 10, 0, 20, 10) + R"(,{"id":"line-5","kind":"line","construction":true,"start":[0,-5],"end":[0,15]})")));
    QVERIFY(runCommand(on.project, "add_sketch", sketch(R"({"id":"line-1","kind":"line","start":[40,0],"end":[70,0]})")));
    QVERIFY(runCommand(on.project, "add_sketch", sketch(rectangle(1, 10, 20, 20, 30), 30))); // beside sketch-1 when seen from above
    on.settle();
    on.look(StandardView::top, {35, 12, 0}, 100, false);

    on.pressE();
    on.click(on.on(u"sketch-1"_s, 15, 5));
    QVERIFY2(ready(ghostOf(on.extrude())), "extrude");
    QVERIFY(!ghostOf(on.extrude()).isFailed());
    on.escape(on.extrude());

    auto &revolve = on.shape(ShapeMode::Kind::Revolve);
    on.use(u"revolve"_s);
    on.click(on.on(u"sketch-1"_s, 15, 5));
    QVERIFY2(ready(ghostOf(revolve)), "revolve");
    QVERIFY2(!ghostOf(revolve).isFailed(), qPrintable(ghostOf(revolve).reason()));
    on.escape(revolve);

    auto &sweep = on.shape(ShapeMode::Kind::Sweep);
    on.use(u"sweep"_s);
    on.click(on.on(u"sketch-2"_s, 55, 0));
    on.type(u"4"_s); // the diameter of a round profile
    QVERIFY2(ready(ghostOf(sweep)), "sweep");
    QVERIFY2(!ghostOf(sweep).isFailed(), qPrintable(ghostOf(sweep).reason()));
    on.escape(sweep);

    auto &loft = on.shape(ShapeMode::Kind::Loft);
    on.use(u"loft"_s);
    on.click(on.on(u"sketch-1"_s, 15, 5));
    on.click(on.on(u"sketch-3"_s, 15, 25));
    QVERIFY2(ready(ghostOf(loft)), "loft");
    QVERIFY2(!ghostOf(loft).isFailed(), qPrintable(ghostOf(loft).reason()));
    QVERIFY(about(ghostOf(loft).body()->bounds.high.z, 30));
    on.escape(loft);
}

QTEST_MAIN(ViewportGhostTest)
#include "viewport_ghost_test.moc"
