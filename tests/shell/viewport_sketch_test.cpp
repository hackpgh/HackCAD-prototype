// Attaching a sketch to a plane or a face in the 3D view, and the mode in which it is open (R-SKT-005 to R-SKT-007,
// SCR-SKETCH-01, DLG-SKETCH-01, FL-SKETCH-01).
#include "model.h"
#include "plane_buttons.h"
#include "sketch_bar.h"
#include "sketch_mode.h"
#include "theme.h"
#include "tool_bar.h"
#include "viewport_fixture.h"
#include "workspace_frame.h"

#include <QEnterEvent>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QPushButton>
#include <QRegularExpression>
#include <QToolButton>
#include <QTreeWidget>

#include <optional>
#include <tuple>
#include <vector>

using namespace Qt::StringLiterals;

namespace {

struct Sketching : Opened {
    // A key reaches a tool only in the active window.
    explicit Sketching(const QByteArray &sizes = R"("width":40,"depth":20,"distance":10)") : Opened(sizes) {
        if (!QTest::qWaitForWindowActive(&window))
            qWarning("the window did not become active");
    }
    using Opened::look;

    SketchMode &mode() { return window.findChild<WorkspaceFrame *>()->sketchMode(); }
    void press(Qt::Key key) { QTest::keyClick(&window, key); }
    QString hint() const { return window.findChild<QLabel *>(u"hint"_s)->text(); }
    bool shows(const QString &name) const {
        const auto *widget = window.findChild<QWidget *>(name);
        return widget && widget->isVisibleTo(&window);
    }
    void look(double azimuth, double elevation, const Vec3 &centre, double height, bool perspective = false) {
        view.setCamera({centre, azimuth, elevation, height, perspective});
        window.selection().clear();
    }
    bool arrives() {
        return QTest::qWaitFor([this] { return !view.isMoving(); });
    }
    // Whether the view looks straight at the open sketch, with its x axis level, and sees its origin.
    bool looksStraight() {
        const auto &place = mode().sketch()->place;
        const auto &camera = view.camera();
        const auto at = seen(place.origin);
        return degrees(camera.back(), place.normal) < 0.01 && camera.is_upright() && view.rect().contains(at.toPoint());
    }
    int sketches() const {
        int count = 0;
        for (const auto &part : project.parts())
            for (const auto &feature : part.features)
                count += feature.type == u"sketch";
        return count;
    }
};

QStringList buttons(const QWidget *popup) {
    QStringList texts;
    for (const auto *button : popup->findChildren<QPushButton *>())
        texts << button->text();
    return texts;
}

bool nearby(const Vec3 &a, const Vec3 &b, double most = 0.01) { return length(a - b) < most; }

} // namespace

class ViewportSketchTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void startsOnAPlane();
    void startsOnAFace();
    void drawsToTheCornerOfTheBody();
    void pointsAtWhatIsThere();
    void startsWhateverIsSelected();
    void planeButtons();
    void planesReachAroundTheModel();
    void aLostFaceIsReplaced();
    void aNarrowFaceOffersPlanes();
    void aFaceTurnedAwaySaysSo();
    void aTiltedModelComesBack();
    void toolsWaitForTheSketch();
    void opensFromTheLists();
    void followsTheProject();
    void drawsTheSketch();
    void inAndOut();
    void theCameraFacesThePlane();
    void escapeGoesOneStepAtATime();
    void enterBelongsToTheFieldFirst();
    void nothingDrawnNothingKept();
    void sharedKeys();
};

VIEWPORT_INIT_TEST_CASE(ViewportSketchTest)

// FL-SKETCH-01, SCR-SKETCH-01.I1, I2: without a model, the first part comes with the sketch, as one step.
void ViewportSketchTest::startsOnAPlane() {
    Sketching on("");
    const auto before = on.view.camera();
    on.press(Qt::Key_S);
    QVERIFY(on.mode().isPicking());
    QVERIFY2(on.hint().startsWith(u"Click a flat face or a plane"_s), qPrintable(on.hint()));
    on.settings.setGuided(false);
    QVERIFY(!on.hint().isEmpty()); // it says how to go on, so everybody sees it
    on.settings.setGuided(true);
    on.press(Qt::Key_Escape);
    QVERIFY(!on.mode().isPicking());
    QCOMPARE(on.sketches(), 0);

    on.press(Qt::Key_S);
    on.look(StandardView::top, {}, 300);
    on.click(on.seen({20, 20, 0}));
    QVERIFY(on.mode().sketch());
    QCOMPARE(on.sketches(), 1);
    QCOMPARE(on.project.parts().size(), 1);
    QVERIFY(on.arrives());
    QVERIFY(on.looksStraight());
    QCOMPARE(on.mode().whereItLies(), u"On the Top plane"_s);
    QVERIFY(on.shows(u"SCR-SKETCH-01.E1"_s));
    QVERIFY(!on.shows(u"SCR-SHELL-02.E4"_s));
    on.view.setPlace({before, false});
    QVERIFY(runCommand(on.project, "draw_shape", R"({"feature":"sketch-1","shape":"circle","points":[[0,0],[10,0]],"values":[],"automatic":true,"reach":0.5})"));
    on.press(Qt::Key_Escape); // nothing is selected, so it ends the sketch
    QVERIFY(!on.mode().sketch());
    QVERIFY(!on.shows(u"SCR-SKETCH-01.E1"_s));
    QCOMPARE(on.sketches(), 1);
    on.project.undo(); // the circle
    QCOMPARE(on.sketches(), 1);
    on.project.undo();
    QCOMPARE(on.project.parts().size(), 0);
    on.project.redo();
    QCOMPARE(on.sketches(), 1);
}

// R-SKT-005 C1, SCR-SKETCH-01.I1: with a face selected, the sketch is there at once.
void ViewportSketchTest::startsOnAFace() {
    Sketching on;
    on.look(StandardView::top, {20, 10, 5}, 60, false);
    on.click(on.seen({5, 5, 10}));
    QCOMPARE(on.selected().size(), std::size_t(1));
    on.press(Qt::Key_S);
    QVERIFY(on.mode().sketch());
    QVERIFY(nearby(on.mode().sketch()->place.origin, {20, 10, 10}));
    QCOMPARE(on.mode().whereItLies(), u"On a face of Extrude 1"_s);
    QCOMPARE(on.window.findChild<QLabel *>(u"propertiesOf"_s)->text(), u"Sketch 1"_s);
    QCOMPARE(on.window.findChild<QLabel *>(u"propertiesText"_s)->text(), u"On a face of Extrude 1"_s);
    QVERIFY(on.arrives());
    QVERIFY(on.looksStraight());
    on.press(Qt::Key_Return);
    QVERIFY(!on.mode().sketch());

    // An edge is nothing to sketch on: Sketch starts all the same, without the edge (R-SKT-051 C1).
    on.window.selection().set({edgeOf(on.project, "extrude-1", 40)});
    QVERIFY(on.window.tools().action(u"sketch"_s)->isEnabled());
    QVERIFY(on.window.tools().whyNot(u"sketch"_s).isEmpty());
    on.window.tools().start(u"sketch"_s);
    QVERIFY(on.mode().isPicking());
    QVERIFY(on.selected().empty());
}

// R-SKT-010 C13 (#424): a click near a corner of the face is a click on it, and with Alt it is where it was made.
void ViewportSketchTest::drawsToTheCornerOfTheBody() {
    Sketching on;
    on.look(StandardView::top, {20, 10, 5}, 60, false);
    on.click(on.seen({5, 5, 10}));
    on.press(Qt::Key_S);
    QVERIFY(on.mode().sketch() && on.arrives());
    const auto drawn = [&on] { // the ends of the lines that somebody drew, from the corner of the face at the origin
        std::vector<Vec3> ends;
        for (const auto &one : on.mode().sketch()->entities) {
            const auto line = one.toObject();
            if (line["kind"_L1] != "line"_L1 || line["reference"_L1].toBool())
                continue;
            for (const auto *end : {"start", "end"}) {
                const auto at = line[QLatin1StringView(end)].toArray();
                ends.push_back(on.mode().sketch()->place.at({at[0].toDouble(), at[1].toDouble()}));
            }
        }
        return ends;
    };
    const auto draw = [&on](const QPointF &from, const QPointF &to, Qt::KeyboardModifiers keys) {
        QTest::mouseClick(&on.view, Qt::LeftButton, keys, from.toPoint());
        QTest::mouseClick(&on.view, Qt::LeftButton, keys, to.toPoint());
        on.press(Qt::Key_Escape); // ends the line and leaves the tool
        QApplication::processEvents();
    };
    on.press(Qt::Key_L);
    draw(on.seen({0, 0, 10}) + QPointF(4, -3), on.seen({12, 7, 10}), {});
    auto ends = drawn();
    QCOMPARE(int(ends.size()), 2);
    QVERIFY(nearby(ends[0], {0, 0, 10}, 1e-9));
    draw(on.seen({40, 20, 10}) + QPointF(-4, 3), on.seen({30, 9, 10}), Qt::AltModifier);
    ends = drawn();
    QCOMPARE(int(ends.size()), 4);
    QVERIFY(!nearby(ends[2], {40, 20, 10}, 1e-3));
    QVERIFY(nearby(ends[2], {40, 20, 10}, 1));
}

// R-SKT-051 TC-1: whatever is selected after an extrude, Sketch starts; only a single flat face is kept to sketch on.
void ViewportSketchTest::startsWhateverIsSelected() {
    Sketching on(R"("width":508,"depth":254,"distance":19.05)"); // a board of 20 by 10 by 3/4 in
    QVERIFY(runCommand(on.project, "set_type", R"({"type":"woodworking","basedOn":"woodworking","toolSets":[]})"));
    auto &tools = on.window.tools();
    const std::vector<std::vector<Item>> selections{{{"extrude-1", Kind::body, 0}}, {edgeOf(on.project, "extrude-1", 508)}, {}};
    for (const auto &selection : selections) {
        on.window.selection().set(selection);
        QVERIFY(tools.action(u"sketch"_s)->isEnabled());
        QVERIFY2(tools.whyNot(u"sketch"_s).isEmpty(), qPrintable(tools.whyNot(u"sketch"_s)));
        tools.action(u"sketch"_s)->trigger(); // as the toolbar button does
        QVERIFY(on.mode().isPicking());
        QVERIFY(!on.mode().sketch());
        QVERIFY(on.selected().empty());
        QVERIFY2(on.hint().startsWith(u"Click a flat face or a plane"_s), qPrintable(on.hint()));
        on.press(Qt::Key_Escape);
        QVERIFY(!on.mode().isPicking());
    }
    on.look(StandardView::top, {254, 127, 19.05}, 400, false);
    on.click(on.seen({254, 127, 19.05}));
    QCOMPARE(on.selected().size(), std::size_t(1));
    QCOMPARE(on.selected()[0].kind, Kind::face);
    tools.action(u"sketch"_s)->trigger();
    QVERIFY(on.mode().sketch());
    QCOMPARE(on.mode().whereItLies(), u"On a face of Extrude 1"_s);
}

// R-SKT-051 TC-2: the planes are named in the hint bar while Sketch waits; pointing or focusing lights one, a click or Enter takes it.
void ViewportSketchTest::planeButtons() {
    Sketching on;
    on.window.selection().clear();
    QVERIFY(!on.shows(u"planeTop"_s));
    on.press(Qt::Key_S);
    QVERIFY(on.mode().isPicking());
    auto *placement = on.mode().placement();
    const auto button = [&](const char *name) { return on.window.findChild<QPushButton *>(QLatin1StringView(name)); };
    for (const auto &[name, text, tip] : {std::tuple{"planeTop", u"Top (XY)"_s, u"Sketch on the Top plane (XY)"_s},
                                          std::tuple{"planeFront", u"Front (XZ)"_s, u"Sketch on the Front plane (XZ)"_s},
                                          std::tuple{"planeRight", u"Right (YZ)"_s, u"Sketch on the Right plane (YZ)"_s}}) {
        QVERIFY2(on.shows(QLatin1StringView(name)), name);
        QCOMPARE(button(name)->text(), text);
        QCOMPARE(button(name)->toolTip(), tip);
        QCOMPARE(button(name)->focusPolicy(), Qt::TabFocus);
    }
    QVERIFY(placement->litPlane().isEmpty());
    QEnterEvent enter(QPointF(4, 4), QPointF(4, 4), button("planeFront")->mapToGlobal(QPointF(4, 4)));
    QApplication::sendEvent(button("planeFront"), &enter);
    QCOMPARE(placement->litPlane(), u"front"_s);
    QEvent leave(QEvent::Leave);
    QApplication::sendEvent(button("planeFront"), &leave);
    QVERIFY(placement->litPlane().isEmpty());
    button("planeRight")->setFocus(Qt::TabFocusReason);
    QTRY_COMPARE(placement->litPlane(), u"right"_s);

    QTest::mouseClick(button("planeFront"), Qt::LeftButton);
    QVERIFY(on.mode().sketch());
    QVERIFY(nearby(on.mode().sketch()->place.normal, {0, -1, 0}));
    QCOMPARE(on.mode().whereItLies(), u"On the Front plane"_s);
    QVERIFY(!on.shows(u"planeFront"_s));
    on.mode().finish();
    QVERIFY(!on.mode().sketch());

    on.press(Qt::Key_S);
    QVERIFY(on.shows(u"planeTop"_s));
    button("planeTop")->setFocus(Qt::TabFocusReason);
    QTRY_COMPARE(placement->litPlane(), u"top"_s);
    QTest::keyClick(button("planeTop"), Qt::Key_Return);
    QVERIFY(on.mode().sketch());
    QVERIFY(nearby(on.mode().sketch()->place.normal, {0, 0, 1}));
    QVERIFY(!on.shows(u"planeTop"_s));
}

// R-SKT-051 TC-3: the planes reach 10 % of the model beyond it, so they can be clicked beside a board; 100 mm across without bodies.
void ViewportSketchTest::planesReachAroundTheModel() {
    QCOMPARE(render::origin_plane_half(std::nullopt), 50.0);
    QCOMPARE(render::origin_plane_half(render::Bounds{{0, 0, 0}, {508, 254, 19.05}}), 558.8);
    QCOMPARE(render::origin_plane_half(render::Bounds{{-5, -5, 0}, {5, 5, 2}}), 50.0);
    {
        Sketching on(R"("width":508,"depth":254,"distance":19.05)");
        QVERIFY(runCommand(on.project, "set_type", R"({"type":"woodworking","basedOn":"woodworking","toolSets":[]})"));
        on.look(StandardView::top, {254, 127, 0}, 1400, false);
        on.press(Qt::Key_S);
        auto *placement = on.mode().placement();
        QVERIFY(placement->targetAt(on.seen({550, -550, 0}))); // inside the corner of the planes
        QVERIFY(!placement->targetAt(on.seen({570, -570, 0})));
        on.click(on.seen({254, 254 + 50.8, 0})); // 2 in beyond the far end of the board
        QVERIFY(on.mode().sketch());
        QCOMPARE(on.mode().whereItLies(), u"On the Top plane"_s);
    }
    Sketching empty("");
    empty.look(StandardView::top, {}, 300, false);
    empty.press(Qt::Key_S);
    auto *placement = empty.mode().placement();
    QVERIFY(placement->targetAt(empty.seen({45, 45, 0})));
    QVERIFY(!placement->targetAt(empty.seen({55, 55, 0})));
    empty.click(empty.seen({20, -20, 0}));
    QVERIFY(empty.mode().sketch());
    QCOMPARE(empty.mode().whereItLies(), u"On the Top plane"_s);
}

// While it asks, a click takes what is nearest, and one beside everything explains what is needed.
void ViewportSketchTest::pointsAtWhatIsThere() {
    Sketching on;
    on.look(0, 30, {0, 0, 0}, 200);
    on.press(Qt::Key_S);
    on.click(QPointF(4, 4));
    QVERIFY(on.mode().isPicking());
    QVERIFY2(on.hint().startsWith(u"Nothing flat is there"_s), qPrintable(on.hint()));
    on.click(on.seen({20, 10, 10})); // the block's top, through the plane in front of it
    QVERIFY(on.mode().sketch());
    QCOMPARE(on.mode().whereItLies(), u"On a face of Extrude 1"_s);
    on.mode().finish();
    QVERIFY(on.arrives());

    on.look(StandardView::top, {0, 0, 0}, 200, false);
    on.press(Qt::Key_S);
    on.click(on.seen({-30, -30, 0}));
    QVERIFY(on.mode().sketch());
    QCOMPARE(on.mode().whereItLies(), u"On the Top plane"_s);
}

// R-SKT-006 TC-3
void ViewportSketchTest::aLostFaceIsReplaced() {
    Sketching on;
    QVERIFY(runCommand(on.project, "add_extrude", R"({"part":"part-1","width":12,"depth":12,"distance":20})")); // the boss
    QVERIFY(runCommand(on.project, "add_sketch", R"({"part":"part-1","entities":[
        {"id":"line-1","kind":"line","start":[-5,-5],"end":[5,-5]},{"id":"line-2","kind":"line","start":[5,-5],"end":[5,5]},
        {"id":"line-3","kind":"line","start":[5,5],"end":[-5,5]},{"id":"line-4","kind":"line","start":[-5,5],"end":[-5,-5]}],
        "constraints":[
        {"id":"constraint-1","type":"horizontal","refs":[{"entity":"line-1"}]},{"id":"constraint-2","type":"vertical","refs":[{"entity":"line-2"}]},
        {"id":"constraint-3","type":"horizontal","refs":[{"entity":"line-3"}]},{"id":"constraint-4","type":"vertical","refs":[{"entity":"line-4"}]},
        {"id":"constraint-5","type":"parallel","refs":[{"entity":"line-1"},{"entity":"line-3"}]},{"id":"constraint-6","type":"parallel","refs":[{"entity":"line-2"},{"entity":"line-4"}]}],
        "attachment":{"face":{"feature":"extrude-2","path":"extrude-2/region(line-1,line-2,line-3,line-4)/end"}}})"));
    QVERIFY(runCommand(on.project, "delete_feature", R"({"feature":"extrude-2"})"));
    on.mode().open(u"sketch-1"_s);
    QVERIFY(on.mode().sketch());
    QVERIFY(on.shows(u"lostFaceBanner"_s));
    QVERIFY(nearby(on.mode().sketch()->place.origin, {6, 6, 20})); // where the face was
    QCOMPARE(on.mode().sketch()->entities.size(), 4);
    QVERIFY(on.arrives());

    auto *pick = on.window.findChild<QPushButton *>(u"pickNewFace"_s);
    pick->click();
    QVERIFY(on.mode().isPicking());
    on.press(Qt::Key_Escape); // the sketch stays as it is
    QVERIFY(on.mode().sketch() && !on.mode().isPicking());
    QVERIFY(on.shows(u"lostFaceBanner"_s));
    pick->click();
    on.look(0, 60, {20, 10, 10}, 60);
    on.click(on.seen({30, 8, 10}));
    QVERIFY(!on.shows(u"lostFaceBanner"_s));
    QVERIFY(nearby(on.mode().sketch()->place.origin, {20, 10, 10}));
    QCOMPARE(on.mode().sketch()->entities.size(), 4);
    QVERIFY(on.arrives());
    QVERIFY(on.looksStraight());
    on.project.undo();
    QVERIFY(on.shows(u"lostFaceBanner"_s));
    QVERIFY(on.mode().sketch()->lostFace);
}

// R-SKT-007 TC-2
void ViewportSketchTest::aNarrowFaceOffersPlanes() {
    Sketching on(R"("width":51,"depth":533,"distance":700)");
    on.look(80, 20, {25, 250, 700}, 250); // from the right and slightly above, near enough to hit the strip and not its edges
    const Vec3 point{30, 250, 700};
    const auto strip = on.seen(point);
    on.click(strip);
    QCOMPARE(on.selected().size(), std::size_t(1));
    on.press(Qt::Key_S);
    auto *popup = QApplication::activePopupWidget();
    QVERIFY(popup);
    QCOMPARE(popup->objectName(), u"DLG-SKETCH-01"_s);
    QCOMPARE(popup->findChild<QLabel *>()->text(), u"This face is too narrow to sketch on"_s);
    const auto names = buttons(popup);
    QCOMPARE(names.size(), 4);
    QCOMPARE(names.first(), u"Right plane"_s);
    QCOMPARE(names.last(), u"Use this face anyway"_s);
    const auto *first = popup->findChildren<QPushButton *>().first();
    QTRY_VERIFY(first->hasFocus() || popup->focusWidget() == first);
    const auto all = popup->findChildren<QPushButton *>();
    QTest::keyClick(popup->focusWidget(), Qt::Key_Down);
    QCOMPARE(popup->focusWidget(), all[1]);
    QTest::keyClick(popup->focusWidget(), Qt::Key_Up);
    QTest::keyClick(popup->focusWidget(), Qt::Key_Up); // round to the last
    QCOMPARE(popup->focusWidget(), all.last());
    QTest::keyClick(popup->focusWidget(), Qt::Key_Escape);
    QTRY_VERIFY(!QApplication::activePopupWidget());
    QCOMPARE(on.sketches(), 0);
    QVERIFY(on.window.tools().active().isEmpty());
    QCOMPARE(on.selected().size(), std::size_t(1));

    on.press(Qt::Key_S);
    popup = QApplication::activePopupWidget();
    QVERIFY(popup);
    popup->findChildren<QPushButton *>().first()->click();
    QCOMPARE(on.sketches(), 1);
    QVERIFY(on.mode().sketch());
    const auto &place = on.mode().sketch()->place;
    QVERIFY(nearby(place.normal, {1, 0, 0}));
    QVERIFY2(std::abs(dot(point - place.origin, place.normal)) < 2, "the plane goes through the point that was clicked");
    QCOMPARE(on.mode().whereItLies(), u"On a plane parallel to the Right plane"_s);
    QVERIFY(on.arrives());
    QVERIFY2(on.view.rect().contains(on.seen(point).toPoint()), "the view shows where the member clicked");
    QVERIFY(on.looksStraight());
}

// R-SKT-007 TC-3
void ViewportSketchTest::aFaceTurnedAwaySaysSo() {
    Sketching on(R"("width":40,"depth":40,"distance":40)");
    const Vec3 middle{40, 20, 20};
    on.look(5, 0, {20, 20, 20}, 100); // the normal of the side goes 85 degrees away from the viewer
    on.click(on.seen(middle));
    on.press(Qt::Key_S);
    auto *popup = QApplication::activePopupWidget();
    QVERIFY(popup);
    QCOMPARE(popup->findChild<QLabel *>()->text(), u"This face points away from you"_s);
    QCOMPARE(buttons(popup).first(), u"Front plane"_s);
    popup->close();
    QCOMPARE(on.sketches(), 0);

    on.look(30, 0, {20, 20, 20}, 100); // 60 degrees
    on.click(on.seen(middle));
    on.press(Qt::Key_S);
    QVERIFY(!QApplication::activePopupWidget());
    QVERIFY(on.mode().sketch());
    QVERIFY(nearby(on.mode().sketch()->place.origin, middle));
}

// E3: straight on, also when the model was turned freely before, which comes back afterwards.
void ViewportSketchTest::aTiltedModelComesBack() {
    Sketching on;
    auto camera = on.view.camera();
    camera.centre = {20, 10, 5};
    camera.azimuth = 30;
    camera.elevation = 40;
    camera.tilt = 25;
    on.view.setCamera(camera);
    QVERIFY(!on.view.camera().is_upright());
    on.click(on.seen({20, 10, 10}));
    on.press(Qt::Key_S);
    QVERIFY(on.mode().sketch());
    QVERIFY(on.arrives());
    QVERIFY(on.looksStraight());
    on.wheel(on.seen(on.mode().sketch()->place.origin), 2); // zooming and orbiting go on
    on.drag(Qt::MiddleButton, {300, 300}, {340, 320});
    QVERIFY(on.mode().sketch());
    on.window.findChild<QPushButton *>(u"SCR-SKETCH-01.E2"_s)->click();
    QVERIFY(on.arrives());
    QCOMPARE(on.view.camera().tilt, 25.0);
    QCOMPARE(on.view.camera().azimuth, 30.0);
    QVERIFY(nearby(on.view.camera().centre, {20, 10, 5}));
}

// A tool of the model cannot start while a sketch is open, and says why.
void ViewportSketchTest::toolsWaitForTheSketch() {
    Sketching on;
    QVERIFY(runCommand(on.project, "add_sketch", R"({"part":"part-1","entities":[],"constraints":[]})"));
    on.mode().open(u"sketch-1"_s);
    auto &tools = on.window.tools();
    QCOMPARE(tools.whyNot(u"sketch"_s), u"Finish the sketch first"_s);
    QVERIFY(!tools.action(u"sketch"_s)->isEnabled());
    on.press(Qt::Key_S);
    tools.start(u"sketch"_s);
    QVERIFY(!on.mode().isPicking());
    for (const auto *action : on.window.findChild<SketchBar *>()->findChildren<QAction *>(QRegularExpression(u"^sketch-"_s))) {
        const bool isConstruction = action->objectName() == u"sketch-construction"_s;
        QVERIFY2(action->isEnabled() != isConstruction, qPrintable(action->toolTip()));
        QCOMPARE(action->toolTip().endsWith(u"Select lines or curves first"_s), isConstruction);
    }
    // Esc clears the selection before it ends the sketch.
    on.window.selection().set({faceOf(on.project, "extrude-1", 800)});
    on.press(Qt::Key_Escape);
    QVERIFY(on.mode().sketch());
    QVERIFY(on.selected().empty());
    on.press(Qt::Key_Escape);
    QVERIFY(!on.mode().sketch());
    QVERIFY(tools.action(u"sketch"_s)->isEnabled());
    QVERIFY(tools.whyNot(u"sketch"_s).isEmpty());
}

// SCR-SKETCH-01.I1: a double-click in the timeline, or Enter in the tree (R-APP-028 C9), opens a sketch, also from another workspace.
void ViewportSketchTest::opensFromTheLists() {
    Sketching on;
    QVERIFY(runCommand(on.project, "add_sketch",
                       R"({"part":"part-1","entities":[{"id":"line-1","kind":"line","start":[0,0],"end":[30,0]}],"constraints":[]})"));
    auto *frame = on.window.findChild<WorkspaceFrame *>();
    frame->setWorkspace(WorkspaceFrame::Assembly);
    auto *step = on.window.findChild<QToolButton *>(u"step-sketch-1"_s);
    QTest::mouseDClick(step, Qt::LeftButton);
    QTRY_VERIFY(on.mode().sketch());
    QCOMPARE(frame->workspace(), WorkspaceFrame::Model);
    QVERIFY(step->isChecked());
    auto *list = on.window.findChild<QTreeWidget *>(u"sketches"_s);
    QCOMPARE(list->topLevelItemCount(), 1);
    QCOMPARE(list->topLevelItem(0)->text(0), u"Sketch 1 (open)"_s);
    frame->setWorkspace(WorkspaceFrame::Assembly); // which ends it
    QVERIFY(!on.mode().sketch());
    QCOMPARE(list->topLevelItem(0)->text(0), u"Sketch 1"_s);
    list->setCurrentItem(list->topLevelItem(0), 0, QItemSelectionModel::NoUpdate);
    QTest::keyClick(list, Qt::Key_Return);
    QTRY_VERIFY(on.mode().sketch());
    on.mode().finish();
    auto *parts = on.window.findChild<QTreeWidget *>(u"parts"_s);
    parts->setCurrentItem(parts->topLevelItem(0)->child(0), 0, QItemSelectionModel::NoUpdate);
    QTest::keyClick(parts, Qt::Key_Return); // the block is no sketch
    QTest::qWait(20);
    QVERIFY(!on.mode().sketch());

    // The next one goes into the part that was chosen in the tree.
    QVERIFY(runCommand(on.project, "create_part", R"({"name":"Other"})"));
    parts->topLevelItem(0)->setSelected(true);
    on.window.selection().clear();
    on.press(Qt::Key_S);
    QVERIFY2(on.hint().contains(u"in Block"_s), qPrintable(on.hint()));
    on.look(StandardView::top, {0, 0, 0}, 200, false);
    on.click(on.seen({-30, -30, 0}));
    QVERIFY(on.mode().sketch());
    QCOMPARE(on.mode().sketch()->part, u"part-1"_s);
}

// A sketch follows its face, ends when it is gone, and never stays over into another project.
void ViewportSketchTest::followsTheProject() {
    Sketching on;
    QVERIFY(runCommand(on.project, "add_sketch",
                       R"({"part":"part-1","entities":[],"constraints":[],"attachment":{"face":{"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"}}})"));
    on.mode().open(u"sketch-1"_s);
    QVERIFY(runCommand(on.project, "edit_extrude", R"({"feature":"extrude-1","distance":60})"));
    QVERIFY(nearby(on.mode().sketch()->place.origin, {20, 10, 60}));
    QVERIFY(on.arrives());
    QVERIFY(on.looksStraight());
    on.project.undo();
    QVERIFY(nearby(on.mode().sketch()->place.origin, {20, 10, 10}));
    on.project.undo(); // the sketch itself
    QVERIFY(!on.mode().sketch());
    QVERIFY(on.window.tools().held().isEmpty());

    on.project.redo();
    on.mode().open(u"sketch-1"_s);
    QVERIFY(on.mode().sketch());
    QVERIFY(on.project.create(u"print3d"_s));
    QVERIFY(!on.mode().sketch());
    QVERIFY(on.shows(u"SCR-SHELL-02.E4"_s));
}

// E3 and the shapes: the grid, the origin and the lines are in the picture.
void ViewportSketchTest::drawsTheSketch() {
    Sketching on;
    on.settings.setShowsPictures(false); // the view as high as it was before the pictures of the steps (#33)
    QVERIFY(runCommand(on.project, "add_sketch", R"({"part":"part-1","entities":[
        {"id":"line-1","kind":"line","start":[60,20],"end":[90,20]}],"constraints":[]})"));
    on.look(StandardView::top, {20, 10, 5}, 200, false);
    const auto without = mainColours(on.view.offScreen(), 0.01);
    on.mode().open(u"sketch-1"_s);
    QVERIFY(on.arrives());
    const auto picture = on.view.offScreen();
    const double ratio = double(picture.width()) / on.view.width();
    const auto colours = viewColours(on.view.palette());
    QVERIFY(hasColour(picture, on.seen({70, 20, 0}) * ratio, colours.sketchFree, 3, 60));
    int grid = 0;
    for (int x = 0; x < picture.width(); ++x)
        grid += difference(picture.pixel(x, int(picture.height() * 0.9)), colours.grid.rgb()) <= 6;
    QVERIFY2(grid > 10, qPrintable(u"%1 pixels of the grid in a line of %2"_s.arg(grid).arg(picture.width())));
    on.mode().finish();
    QVERIFY(on.arrives());
    const auto after = mainColours(on.view.offScreen(), 0.01);
    QCOMPARE(after.size(), without.size());
}

// R-SKT-015 TC-1
void ViewportSketchTest::inAndOut() {
    Sketching on;
    on.look(StandardView::isometric, {20, 10, 5}, 90);
    const auto before = on.view.camera();
    on.click(on.seen({20, 10, 10}));
    QCOMPARE(on.selected().size(), std::size_t(1));
    on.press(Qt::Key_S);
    QVERIFY(on.mode().sketch());
    QVERIFY(on.arrives());
    auto *finish = on.window.findChild<QPushButton *>(u"SCR-SKETCH-01.E2"_s);
    const auto *bar = on.window.findChild<SketchBar *>();
    QVERIFY(finish && finish->isVisible());
    for (const auto *button : bar->findChildren<QAbstractButton *>())
        if (button != finish && button->isVisible())
            QVERIFY2(button->mapTo(bar, QPoint(button->width(), 0)).x() <= finish->x(), qPrintable(button->text()));
    on.press(Qt::Key_C);
    on.click(on.seen({20, 10, 10}));
    on.click(on.seen({25, 10, 10}));
    on.press(Qt::Key_Escape);
    QVERIFY(on.mode().tool().isEmpty());
    QTest::mouseClick(finish, Qt::LeftButton);
    QVERIFY(!on.mode().sketch());
    QCOMPARE(on.sketches(), 1);
    QVERIFY(!on.shows(u"SCR-SKETCH-01.E1"_s));
    QVERIFY(on.shows(u"SCR-SHELL-02.E4"_s));
    QVERIFY(on.arrives());
    QVERIFY(nearby(on.view.camera().back(), before.back(), 1e-3));
    QVERIFY(nearby(on.view.camera().centre, before.centre, 1e-3));
    QVERIFY(std::abs(on.view.camera().height - before.height) < 1e-3);
    QCOMPARE(on.view.camera().perspective, before.perspective);
}

// R-SKT-015 TC-2. How a turn obeys the wish for less motion is in appearance_test.
void ViewportSketchTest::theCameraFacesThePlane() {
    Sketching on;
    on.look(StandardView::isometric, {20, 10, 5}, 90);
    on.click(on.seen({20, 0, 5}));
    QCOMPARE(on.selected().size(), std::size_t(1));
    on.press(Qt::Key_S);
    QVERIFY(on.mode().sketch());
    const auto place = on.mode().sketch()->place;
    QVERIFY(nearby(place.normal, {0, -1, 0}));
    QVERIFY(on.arrives());
    QVERIFY(nearby(on.view.camera().back(), place.normal, 1e-3));
    QVERIFY(nearby(on.view.camera().right(), place.x, 1e-3));
}

// R-SKT-015 TC-3, SCR-SKETCH-01.I2
void ViewportSketchTest::escapeGoesOneStepAtATime() {
    Sketching on("");
    QVERIFY(runCommand(on.project, "create_part", R"({"name":"Part 1"})"));
    QVERIFY(runCommand(on.project, "add_sketch",
                       R"({"part":"part-1","entities":[{"id":"line-1","kind":"line","start":[-20,0],"end":[20,0]}],"constraints":[]})"));
    on.mode().open(u"sketch-1"_s);
    QVERIFY(on.arrives());
    on.click(on.seen({10, 0, 0}));
    QCOMPARE(on.mode().picks().selected().size(), 1);
    on.press(Qt::Key_C);
    QCOMPARE(on.mode().tool(), u"circle"_s);
    on.press(Qt::Key_Escape);
    QVERIFY(on.mode().tool().isEmpty());
    QCOMPARE(on.mode().picks().selected().size(), 1);
    on.press(Qt::Key_Escape);
    QVERIFY(on.mode().picks().selected().isEmpty());
    QVERIFY(on.mode().sketch());
    on.press(Qt::Key_Escape);
    QVERIFY(!on.mode().sketch());
}

// R-SKT-015 TC-4
void ViewportSketchTest::enterBelongsToTheFieldFirst() {
    Sketching on("");
    on.press(Qt::Key_S);
    on.look(StandardView::top, {}, 300);
    on.click(on.seen({20, 20, 0}));
    QVERIFY(on.arrives());
    on.press(Qt::Key_R);
    on.click(on.seen({0, 0, 0}));
    on.move(on.seen({30, 20, 0}));
    const auto key = [&](Qt::Key which) { QTest::keyClick(on.window.focusWidget(), which); };
    key(Qt::Key_5);
    key(Qt::Key_0);
    key(Qt::Key_Return);
    QVERIFY(on.mode().sketch());
    QVERIFY(!on.mode().sketch()->entities.isEmpty()); // the width as typed, the height where the pointer is
    QVERIFY(QJsonDocument(on.mode().sketch()->constraints).toJson().contains("50"));
    for (int i = 0; i < 2 && !on.mode().tool().isEmpty(); ++i) // the unfinished shape, then the tool
        on.press(Qt::Key_Escape);
    QVERIFY(on.mode().tool().isEmpty());
    QVERIFY(on.mode().sketch());
    on.press(Qt::Key_Return);
    QVERIFY(!on.mode().sketch());
}

// R-SKT-015 TC-5
void ViewportSketchTest::nothingDrawnNothingKept() {
    Sketching on;
    on.look(StandardView::top, {20, 10, 5}, 60, false);
    on.press(Qt::Key_S);
    QVERIFY2(on.hint().startsWith(u"Click a flat face or a plane to sketch on"_s), qPrintable(on.hint()));
    on.click(on.seen({20, 10, 10}));
    QVERIFY(on.mode().sketch());
    QCOMPARE(on.sketches(), 1);
    on.window.findChild<QAction *>(u"finishSketch"_s)->trigger();
    QVERIFY(!on.mode().sketch());
    QCOMPARE(on.sketches(), 0);
    QCOMPARE(on.project.parts().size(), 1);
    QCOMPARE(on.project.parts().first().features.size(), 1);
}

// R-SKT-015 TC-6. The tool Chamfer is not built yet, so its key only must not mean Circle any more.
void ViewportSketchTest::sharedKeys() {
    Sketching on;
    on.look(StandardView::top, {20, 10, 5}, 60, false);
    on.click(on.seen({5, 5, 10}));
    on.press(Qt::Key_S);
    QVERIFY(on.arrives());
    on.press(Qt::Key_C);
    QCOMPARE(on.mode().tool(), u"circle"_s);
    on.press(Qt::Key_Escape);
    on.press(Qt::Key_Escape);
    QVERIFY(!on.mode().sketch());
    on.window.selection().set({edgeOf(on.project, "extrude-1", 40)});
    on.press(Qt::Key_C);
    QVERIFY(!on.mode().sketch());
    QVERIFY(on.mode().tool().isEmpty());
}

QTEST_MAIN(ViewportSketchTest)
#include "viewport_sketch_test.moc"
