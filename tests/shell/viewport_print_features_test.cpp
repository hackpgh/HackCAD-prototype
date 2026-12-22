// The Print features tool in the window: R-FEAT-032 TC-3, R-FEAT-030 C1, R-FEAT-031 C3, R-FEAT-033 C1, C3, C5, SCR-MODEL-15 E1 to
// E6, S1 to S4, A1.
#include "viewport_fixture.h"

#include "fit_mode.h"
#include "preview_ghost.h"
#include "print_feature_mode.h"
#include "print_feature_panel.h"
#include "print_scenes.h"
#include "selection.h"
#include "tool_register.h"
#include "value_field.h"

#include <QComboBox>
#include <QElapsedTimer>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>

#include <cmath>
#include <functional>
#include <set>
#include <vector>

using namespace Qt::StringLiterals;

class ViewportPrintFeaturesTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void aCompressedSpringMovesTheLeverByItsTravel();
    void aSpringWithoutRoomIsRed();
    void oneBodyPickedAsksForTheOther();
    void aHingeThinnerThanTheNozzleIsRed();
    void aSnapFitJoinsLidAndBox();
    void oneUndoTakesBackWholeStep();
    void aDiffuserFillsTheClickedWindow();
    void anOuterEdgeIsNoOpening();
};

VIEWPORT_INIT_TEST_CASE(ViewportPrintFeaturesTest)

namespace {

bool answered(const PreviewGhost &ghost) { return ghost.isCurrent() && (ghost.body() || ghost.isFailed()); }

bool ready(const PreviewGhost &ghost, int within = 30000) {
    QElapsedTimer clock;
    clock.start();
    while (!answered(ghost) && clock.elapsed() < within)
        QTest::qWait(5);
    return answered(ghost);
}

// A project made by `scene` with the printer of flex_test, the bodies selected in their order, and Print features on with `kind`.
struct Tool : Opened {
    Tool(const std::function<bool(Project &)> &scene, const std::vector<const char *> &bodies, const QString &kind) : Opened("") {
        if (!QTest::qWaitForWindowActive(&window))
            qWarning("the window did not become active");
        QVERIFY(print_scenes::printer(project));
        QVERIFY(scene(project));
        QVERIFY(project.waitForRebuild());
        look(StandardView::isometric, {20, 20, 20}, 120, false);
        std::vector<render::Item> picked;
        for (const auto *body : bodies)
            picked.push_back(render::Item{.body = body, .kind = render::Kind::body, .number = 0});
        window.selection().set(picked);
        window.tools().start(u"print_features"_s);
        QApplication::processEvents();
        panel().setKind(kind);
        QApplication::processEvents();
    }
    PrintFeatureMode &mode() { return *window.findChild<PrintFeatureMode *>(); }
    PrintFeaturePanel &panel() { return mode().panel(); }
    const PreviewGhost &ghost() { return *mode().findChild<PreviewGhost *>(); }
    void type(QLineEdit &line, const QString &text) {
        line.setFocus();
        line.selectAll();
        QTest::keyClicks(&line, text);
        QApplication::processEvents();
    }
    bool hasStep(const QString &id) {
        for (const auto &part : project.parts())
            for (const auto &feature : part.features)
                if (feature.id == id)
                    return true;
        return false;
    }
    void ok() {
        panel().findChild<QPushButton *>(u"printFeatureOk"_s)->click();
        QVERIFY(project.waitForRebuild());
        QApplication::processEvents();
    }
};

bool liner(Project &project) { return print_scenes::linerAndLever(project, 45); }

// The flat faces of the ghost between the walls of the liner, by their height: the lever's top is the highest, and two turns that
// touched would lose faces between them.
std::set<long> flatHeights(const render::Body &body) {
    std::set<long> heights;
    for (const auto &vertex : body.vertices)
        if (vertex.position[0] > 6 && vertex.position[0] < 34 && std::abs(vertex.normal[2]) > 0.99)
            heights.insert(std::lround(vertex.position[2] * 100));
    return heights;
}

} // namespace

// R-FEAT-032 TC-3, E3, E5: the spring of TC-1 in the panel, shown compressed: the lever is 30 mm further and the turns stay apart.
void ViewportPrintFeaturesTest::aCompressedSpringMovesTheLeverByItsTravel() {
    Tool on(liner, {"extrude-4", "extrude-1"}, u"spring"_s);
    QVERIFY(on.mode().isOn());
    QCOMPARE(on.mode().bodies()[0], u"extrude-4"_s);
    QCOMPARE(on.mode().bodies()[1], u"extrude-1"_s);
    QCOMPARE(on.panel().clearanceField().formula(), u"0.4 mm"_s);
    QCOMPARE(on.panel().why().text(), u"0.4 mm: print-in-place gap for this printer"_s); // E5
    QVERIFY(on.panel().why().isVisibleTo(&on.panel()));
    on.type(*on.panel().travelField().line(), u"30"_s);
    QVERIFY(ready(on.ghost()));
    QVERIFY2(!on.ghost().isFailed(), qPrintable(on.ghost().reason()));
    QVERIFY(on.ghost().body());
    const auto released = flatHeights(*on.ghost().body());
    QVERIFY(!released.empty());

    auto &shown = *on.panel().findChild<QComboBox *>(u"printFeatureShown"_s);
    shown.setCurrentIndex(shown.findData(u"compressed"_s));
    QApplication::processEvents();
    QVERIFY(ready(on.ghost()));
    QVERIFY2(!on.ghost().isFailed(), qPrintable(on.ghost().reason()));
    const auto compressed = flatHeights(*on.ghost().body());
    QCOMPARE(*released.rbegin() - *compressed.rbegin(), 3000L); // the lever's top, 30 mm lower
    QCOMPARE(compressed.size(), released.size());                // no two turns touch

    on.ok();
    QVERIFY(on.hasStep(u"spring-1"_s));
    QVERIFY(!on.mode().isOn());
    QVERIFY2(on.mode().said().contains(u" added between "_s), qPrintable(on.mode().said())); // A1
}

// S3, R-FEAT-032 TC-2: 27.2 mm of room is 12 mm too little; the ghost is red and OK is off.
void ViewportPrintFeaturesTest::aSpringWithoutRoomIsRed() {
    Tool on([](Project &project) { return print_scenes::linerAndLever(project, 27.2); }, {"extrude-4", "extrude-1"}, u"spring"_s);
    on.type(*on.panel().travelField().line(), u"30"_s);
    QVERIFY(ready(on.ghost()));
    QVERIFY(on.ghost().isFailed());
    QVERIFY2(on.ghost().reason().contains(u"The spring needs 12 mm more room for this travel"_s), qPrintable(on.ghost().reason()));
    QVERIFY(!on.panel().isAcceptable());
}

// S1: with one body the hint asks for the other; a click on it fills the second place. E6: Test fit opens the Fit tool on the first.
void ViewportPrintFeaturesTest::oneBodyPickedAsksForTheOther() {
    Tool on(liner, {"extrude-4"}, u"spring"_s);
    QCOMPARE(on.mode().hint().value_or(QString()), u"Now click the body it moves against"_s);
    QVERIFY(on.mode().hintIsNeeded());
    on.click(on.seen({2.5, 10, 30})); // the left wall of the liner
    QApplication::processEvents();
    QCOMPARE(on.mode().bodies()[1], u"extrude-1"_s);
    QVERIFY(!on.mode().hintIsNeeded());

    on.panel().findChild<QPushButton *>(u"SCR-MODEL-15.E6"_s)->click();
    QApplication::processEvents();
    QVERIFY(!on.mode().isOn());
    auto *fit = on.window.findChild<FitMode *>();
    QVERIFY(fit && fit->isOn());
    QCOMPARE(fit->body(), u"extrude-4"_s);
    on.window.tools().endActive();
}

// S2, E2, R-FEAT-031 TC-2: a strip of 0.3 mm is thinner than the nozzle; the gap between the shells is measured.
void ViewportPrintFeaturesTest::aHingeThinnerThanTheNozzleIsRed() {
    Tool on(print_scenes::twoShells, {"extrude-1", "extrude-2"}, u"living_hinge"_s);
    QCOMPARE(on.panel().gap(), u"2 mm"_s);
    QVERIFY(!on.panel().clearanceField().line()->isVisibleTo(&on.panel()));
    const auto *lasting = on.panel().findChild<QLabel *>(u"printFeatureLasting"_s); // E2's note, a row of its own below the box
    QVERIFY(lasting && lasting->isVisibleTo(&on.panel()));
    QCOMPARE(lasting->text(), u"PETG, PP or TPU last longer in a hinge than PLA."_s);
    on.type(*on.panel().stripField().line(), u"0.3"_s);
    QVERIFY(ready(on.ghost()));
    QVERIFY(on.ghost().isFailed());
    QVERIFY2(on.ghost().reason().contains(u"Thinnest this printer can make is 0.4 mm"_s), qPrintable(on.ghost().reason()));
    QVERIFY(!on.panel().isAcceptable());
    on.type(*on.panel().stripField().line(), u"0.5"_s);
    QVERIFY(ready(on.ghost()));
    QVERIFY2(!on.ghost().isFailed(), qPrintable(on.ghost().reason()));
    on.ok();
    QVERIFY(on.hasStep(u"living_hinge-1"_s));
}

// E1, R-FEAT-030 C1: two hooks of 8 mm on the lid and their catches in the box, with the printer's slip fit.
void ViewportPrintFeaturesTest::aSnapFitJoinsLidAndBox() {
    Tool on(print_scenes::boxAndLid, {"extrude-2", "extrude-1"}, u"snap_fit"_s);
    QCOMPARE(on.panel().clearanceField().formula(), u"0.2 mm"_s);
    QCOMPARE(on.panel().why().text(), u"0.2 mm: slip fit for this printer"_s);
    QVERIFY(!on.panel().findChild<QLabel *>(u"printFeatureLasting"_s)->isVisibleTo(&on.panel())); // only with a hinge
    QCOMPARE(on.panel().commandType(), u"add_snap_fit"_s);
    QVERIFY(ready(on.ghost()));
    QVERIFY2(!on.ghost().isFailed(), qPrintable(on.ghost().reason()));
    on.ok();
    QVERIFY(on.hasStep(u"snap_fit-1"_s));
}

// R-FEAT-030 TC-3, C6: Add of Print features is one undoable step for a snap fit, a living hinge and a spring: one Undo takes the whole
// of it back, and Redo brings it again.
void ViewportPrintFeaturesTest::oneUndoTakesBackWholeStep() {
    struct Case {
        std::function<bool(Project &)> scene;
        std::vector<const char *> bodies;
        QString kind, step;
    };
    const std::vector<Case> cases{{print_scenes::boxAndLid, {"extrude-2", "extrude-1"}, u"snap_fit"_s, u"snap_fit-1"_s},
                                  {print_scenes::twoShells, {"extrude-1", "extrude-2"}, u"living_hinge"_s, u"living_hinge-1"_s},
                                  {liner, {"extrude-4", "extrude-1"}, u"spring"_s, u"spring-1"_s}};
    for (const auto &each : cases) {
        Tool on(each.scene, each.bodies, each.kind);
        QVERIFY2(ready(on.ghost()), qPrintable(each.kind));
        QVERIFY2(!on.ghost().isFailed(), qPrintable(on.ghost().reason()));
        const auto before = on.project.undoStep();
        const auto command = on.panel().commandType();
        on.ok();
        QVERIFY2(on.hasStep(each.step), qPrintable(each.kind));
        QVERIFY(on.project.undoStep());
        QCOMPARE(on.project.undoStep()->command, command); // the step that Undo would take back is this one
        on.project.undo();
        QVERIFY(on.project.waitForRebuild());
        QVERIFY2(!on.hasStep(each.step), qPrintable(each.kind)); // the whole step, in one Undo
        QCOMPARE(on.project.undoStep().has_value(), before.has_value());
        if (before)
            QCOMPARE(on.project.undoStep()->command, before->command);
        on.project.redo();
        QVERIFY(on.project.waitForRebuild());
        QVERIFY2(on.hasStep(each.step), qPrintable(each.kind));
    }
}

namespace {

// The plate of print_scenes::windowPlate from above, with Print features on for a diffuser and nothing picked.
struct Window : Tool {
    Window() : Tool(print_scenes::windowPlate, {}, u"diffuser"_s) { look(StandardView::top, {30, 20, 1}, 60, false); }
};

} // namespace

// E4, R-FEAT-033 C1, C3, C5: a click on the edge of the window names it; the diffuser is 1.2 mm thick, 0.2 mm in from the sides and
// of translucent white, and OK adds it as a body of its own.
void ViewportPrintFeaturesTest::aDiffuserFillsTheClickedWindow() {
    Window on;
    QVERIFY(on.mode().isOn());
    QCOMPARE(on.mode().hint().value_or(QString()), u"Click an edge round the opening to fill"_s);
    QVERIFY(on.mode().hintIsNeeded());
    QCOMPARE(on.panel().diffuserThicknessField().formula(), u"1.2 mm"_s);
    QCOMPARE(on.panel().insetField().formula(), u"0.2 mm"_s);
    QVERIFY(!on.panel().clearanceField().line()->isVisibleTo(&on.panel()));
    on.click(on.seen({30, 11, 2})); // the front edge of the window, on top
    QApplication::processEvents();
    QVERIFY(!on.mode().edge().isEmpty());
    QVERIFY(!on.mode().hintIsNeeded());
    QCOMPARE(on.panel().commandType(), u"add_diffuser"_s);
    QVERIFY(ready(on.ghost()));
    QVERIFY2(!on.ghost().isFailed(), qPrintable(on.ghost().reason()));
    on.ok();
    QVERIFY(on.hasStep(u"diffuser-1"_s));
    QVERIFY(!on.mode().isOn());
    QVERIFY2(on.mode().said().contains(u" added in the opening of "_s), qPrintable(on.mode().said())); // A1
}

// S4, R-FEAT-033 TC-2: the outer edge of the plate runs round no opening; the ghost is red, says why, and OK is off.
void ViewportPrintFeaturesTest::anOuterEdgeIsNoOpening() {
    Window on;
    on.click(on.seen({30, 0, 2}));
    QApplication::processEvents();
    QVERIFY(!on.mode().edge().isEmpty());
    QVERIFY(ready(on.ghost()));
    QVERIFY(on.ghost().isFailed());
    QVERIFY2(on.ghost().reason().contains(u"Pick the edge of a closed opening"_s), qPrintable(on.ghost().reason()));
    QVERIFY(!on.panel().isAcceptable());
}

QTEST_MAIN(ViewportPrintFeaturesTest)
#include "viewport_print_features_test.moc"
