// Editing an earlier step: the amber banner, Back to latest and the question when a change cannot be built (R-HIST-013 TC-1 to
// TC-3, SCR-MODEL-04 E1, E2, S1, I1, SCR-MODEL-02 S6, I3, I4), and Edit on a face (R-HIST-015 TC-2).
#include "edges_mode.h"
#include "edges_panel.h"
#include "extrude_mode.h"
#include "extrude_panel.h"
#include "face_menu.h"
#include "hole_mode.h"
#include "pattern_mode.h"
#include "rebuild_state.h"
#include "shape_mode.h"
#include "step_edit.h"
#include "timeline.h"
#include "timeline_step.h"
#include "value_field.h"
#include "viewport_fixture.h"
#include "waiting.h"
#include "workspace_frame.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QLabel>
#include <QApplication>
#include <QLayout>
#include <QPushButton>

#include <algorithm>

using namespace Qt::StringLiterals;

class ViewportStepEditTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void anEarlierStepShowsTheBanner();
    void backToLatestKeepsTheChangeAsOneStep();
    void aChangeThatCannotBeBuiltAsks();
    void aFaceListsItsSteps();
    void everyToolOpensItsStep_data();
    void everyToolOpensItsStep();
    void backToLatestRollsToTheEnd();
    void theBannerGivesWayWhenThereIsNoRoom();
};

VIEWPORT_INIT_TEST_CASE(ViewportStepEditTest)

namespace {

QByteArray number(double value) { return QByteArray::number(value, 'g', 17); }

// The four lines of a square of 6 mm from (x, y) on the ground plane.
QByteArray square(double x, double y) {
    const QByteArray corners[] = {"[" + number(x) + "," + number(y) + "]", "[" + number(x + 6) + "," + number(y) + "]",
                                  "[" + number(x + 6) + "," + number(y + 6) + "]", "[" + number(x) + "," + number(y + 6) + "]"};
    QByteArray all;
    for (int i = 0; i < 4; ++i)
        all += QByteArray(i ? "," : "") + R"({"id":"line-)" + QByteArray::number(i + 1) + R"(","kind":"line","start":)" + corners[i] +
               R"(,"end":)" + corners[(i + 1) % 4] + "}";
    return all;
}

// Whether what is typed now goes into a field of the panel.
bool typesInto(const QWidget &panel) {
    const auto *focus = QApplication::focusWidget();
    return focus && panel.isAncestorOf(focus) &&
           (qobject_cast<const QLineEdit *>(focus) || qobject_cast<const QAbstractSpinBox *>(focus) || qobject_cast<const QComboBox *>(focus));
}

// A block of 40 x 40 x 20 mm and the steps that the tests add to it.
struct Steps : Opened {
    Steps() : Opened(R"("width":40,"depth":40,"distance":20)") {
        if (!QTest::qWaitForWindowActive(&window))
            qWarning("the window did not become active");
    }
    void sketch(double x, double y) {
        QVERIFY2(runCommand(project, "add_sketch", R"({"part":"part-1","entities":[)" + square(x, y) + R"(],"constraints":[]})"),
                 qPrintable(project.problem()));
    }
    // A pocket cut up into the bottom of the block, as deep as given.
    void cut(const char *sketch, double depth) {
        const auto text = project.query(u"sketch"_s, R"({"sketch":")" + QByteArray(sketch) + "\"}");
        const auto regions = QJsonDocument::fromJson(text.value_or(QByteArray())).object()["regions"_L1].toArray();
        QVERIFY(!regions.isEmpty());
        QVERIFY2(runCommand(project, "add_extrude", R"({"part":"part-1","sketch":")" + QByteArray(sketch) + R"(","regions":[")" +
                                                        regions[0]["name"_L1].toString().toUtf8() +
                                                        R"("],"operation":"cut","distance":)" + number(depth) + "}"),
                 qPrintable(project.problem()));
    }
    Timeline &timeline() { return *window.findChild<Timeline *>(); }
    EditBanner &banner() { return *window.findChild<EditBanner *>(); }
    QString shown() { return banner().isVisible() ? banner().text() : QString(); }
    bool amber(const QString &step) { return dynamic_cast<TimelineStep *>(timeline().button(step))->isEdited(); }
    ExtrudeMode &extrude() { return *window.findChild<ExtrudeMode *>(); }
    QLineEdit &distance() { return *extrude().panel().distance().line(); }
    void type(const QString &text) {
        distance().selectAll();
        QTest::keyClicks(&distance(), text);
        QApplication::processEvents();
    }
    QMessageBox *question() {
        auto *box = window.findChild<QMessageBox *>(u"keepChanges"_s);
        return box && box->isVisible() ? box : nullptr;
    }
    // The distance of a step, below 0 when it goes the other way.
    double distanceOf(const QString &step) {
        const auto text = project.query(u"step_settings"_s, QJsonDocument(QJsonObject{{u"feature"_s, step}}).toJson());
        const auto settings = QJsonDocument::fromJson(text.value_or(QByteArray())).object()["settings"_L1].toObject();
        return settings["distance"_L1].toDouble() * (settings["reverse"_L1].toBool() ? -1 : 1);
    }
    StepEdit &hub() { return *window.findChild<WorkspaceFrame *>()->modes().find<StepEdit>(); }
    QJsonObject settingsOf(const QString &step) {
        const auto text = project.query(u"step_settings"_s, QJsonDocument(QJsonObject{{u"feature"_s, step}}).toJson());
        return QJsonDocument::fromJson(text.value_or(QByteArray())).object()["settings"_L1].toObject();
    }
    // Back to latest, and the model built again.
    void back() {
        banner().back().click();
        QTRY_VERIFY(!banner().isVisible());
        QVERIFY(rebuilt(project));
    }
    bool failed(const QString &step) {
        const auto state = readRebuildState(project.query(u"rebuild"_s).value_or(QByteArray()));
        return std::ranges::any_of(state.toFix, [&](const StepToFix &one) { return one.id == step && one.failed; });
    }
};

} // namespace

// TC-1: nine steps, one of them suppressed; the third, Sketch 1, opened again stands in the banner and is amber; the last has none.
void ViewportStepEditTest::anEarlierStepShowsTheBanner() {
    Steps on;
    QVERIFY(runCommand(on.project, "add_extrude", R"({"part":"part-1","width":10,"depth":10,"distance":30})")); // extrude-2
    on.sketch(5, 5);                                                                                           // sketch-1
    on.sketch(20, 5);                                                                                          // sketch-2
    on.sketch(5, 20);                                                                                          // sketch-3
    on.cut("sketch-1", 2);                                                                                     // extrude-3
    on.cut("sketch-2", 3);                                                                                     // extrude-4
    on.cut("sketch-3", 4);                                                                                     // extrude-5
    on.sketch(28, 28);                                                                                         // sketch-4
    QVERIFY(runCommand(on.project, "suppress_steps", R"({"features":["extrude-4"],"suppressed":true})"));
    QVERIFY(rebuilt(on.project));
    QVERIFY(!on.banner().isVisible());

    on.timeline().edit(u"sketch-1"_s); // as a double-click on it (SCR-MODEL-02 I3)
    QTRY_COMPARE(on.shown(), u"Editing step 3 of 9 · Sketch 1"_s);
    QVERIFY(on.amber(u"sketch-1"_s)); // SCR-MODEL-02 S6
    QVERIFY(!on.amber(u"sketch-2"_s));
    QCOMPARE(on.banner().back().text(), u"Back to latest"_s);
    QVERIFY(!on.banner().back().accessibleName().isEmpty());

    on.banner().back().click(); // as Finish sketch (I2)
    QTRY_VERIFY(!on.banner().isVisible());
    QVERIFY(!on.amber(u"sketch-1"_s));

    on.timeline().edit(u"sketch-4"_s); // the last step: no banner (S1, C5)
    QTest::qWait(200);
    QVERIFY(!on.banner().isVisible());
    QVERIFY(!on.amber(u"sketch-4"_s));
}

// TC-2: a pocket of 2 mm made 2.5 and then 3 mm; Back to latest keeps 3 mm and closes; one undo gives 2 mm again (C3, C6).
void ViewportStepEditTest::backToLatestKeepsTheChangeAsOneStep() {
    Steps on;
    on.window.resize(1600, 800); // the panel stands beside the view
    on.sketch(5, 5);       // sketch-1
    on.cut("sketch-1", 2); // extrude-2
    on.sketch(20, 20);     // sketch-2
    QVERIFY(rebuilt(on.project));

    on.timeline().edit(u"extrude-2"_s);
    QTRY_COMPARE(on.shown(), u"Editing step 3 of 4 · Extrude 2"_s);
    QVERIFY(on.extrude().isOn());
    QCOMPARE(QApplication::focusWidget(), &on.distance()); // typing goes on into it (#424)
    QVERIFY(on.amber(u"extrude-2"_s));
    QCOMPARE(on.distance().text(), u"2"_s); // the settings of the step
    on.type(u"2.5"_s);
    on.type(u"3"_s);
    on.banner().back().click();
    QTRY_VERIFY(!on.extrude().isOn());
    QVERIFY(rebuilt(on.project));
    QVERIFY(!on.banner().isVisible());
    QVERIFY(!on.amber(u"extrude-2"_s));
    QCOMPARE(on.distanceOf(u"extrude-2"_s), 3.0);
    on.project.undo();
    QVERIFY(rebuilt(on.project));
    QCOMPARE(on.distanceOf(u"extrude-2"_s), 2.0);
}

// R-HIST-013 C3 (#424): opened while the part is rolled back to it, Back to latest closes the step and builds the later ones again.
void ViewportStepEditTest::backToLatestRollsToTheEnd() {
    Steps on;
    on.sketch(5, 5);       // sketch-1
    on.cut("sketch-1", 2); // extrude-2
    on.sketch(20, 20);     // sketch-2
    QVERIFY(rebuilt(on.project));
    for (const auto &step : {u"extrude-2"_s, u"sketch-1"_s}) { // a panel and a sketch
        on.timeline().rollBackTo(step);
        QVERIFY(rebuilt(on.project));
        QVERIFY(on.timeline().isRolledBack());
        on.timeline().edit(step);
        QTRY_VERIFY(on.banner().isVisible());
        QVERIFY(on.timeline().isRolledBack()); // it opens on the part as it was there
        on.back();
        QTRY_VERIFY(!on.timeline().isRolledBack());
    }
}

// TC-3: a change that cannot be built asks; Cancel leaves the panel open with the reason, Keep leaves the step red.
void ViewportStepEditTest::aChangeThatCannotBeBuiltAsks() {
    Steps on;
    on.sketch(5, 5);       // sketch-1
    on.cut("sketch-1", 2); // extrude-2
    on.sketch(20, 20);     // sketch-2
    QVERIFY(rebuilt(on.project));

    on.timeline().edit(u"extrude-2"_s);
    QTRY_VERIFY(on.extrude().isOn());
    on.type(u"-5"_s); // down, away from the block: the cut touches nothing
    on.banner().back().click();
    QTRY_VERIFY(on.question());
    QCOMPARE(on.question()->text(), u"Keep the changes to Extrude 2?"_s);
    on.question()->findChild<QPushButton *>(u"cancel"_s)->click();
    QTRY_VERIFY(!on.question());
    QVERIFY(on.extrude().isOn()); // the panel stays open
    QVERIFY(on.banner().isVisible());
    QVERIFY(rebuilt(on.project));
    QCOMPARE(on.distanceOf(u"extrude-2"_s), 2.0);

    on.type(u"-5"_s);
    on.banner().back().click();
    QTRY_VERIFY(on.question());
    on.question()->findChild<QPushButton *>(u"keep"_s)->click();
    QTRY_VERIFY(!on.extrude().isOn());
    QVERIFY(!on.banner().isVisible());
    QCOMPARE(on.distanceOf(u"extrude-2"_s), -5.0);
    QVERIFY(on.failed(u"extrude-2"_s));
}

// R-HIST-015 TC-2: Edit on the round face of a fillet lists Fillet 1 with its formula, then Extrude 1 and Sketch 1; pointing at the
// second lights the faces of the extrude, and the first opens the fillet in its panel with the banner.
void ViewportStepEditTest::aFaceListsItsSteps() {
    Steps on;
    QVERIFY(runCommand(on.project, "add_parameter", R"({"name":"r_top","formula":"3 mm"})"));
    const auto picked = on.project.query(u"edge_pick"_s, R"({"body":"extrude-1","edge":1,"chain":false})");
    const auto edge = QJsonDocument::fromJson(picked.value_or(QByteArray())).object()["edges"_L1][0].toObject();
    QVERIFY(!edge.isEmpty());
    QVERIFY(runCommand(on.project, "add_fillet", R"({"part":"part-1","groups":[{"letter":"A","edges":[)" +
                                                     QJsonDocument(edge).toJson(QJsonDocument::Compact) + R"(]}],"sizeA":"r_top"})"));
    on.sketch(20, 20);       // sketch-1
    on.cut("sketch-1", 2);   // extrude-2
    QVERIFY(rebuilt(on.project));
    auto &menus = *on.window.findChild<FaceMenu *>();
    QJsonArray steps;
    std::uint32_t round = 0;
    for (std::uint32_t face = 1; face < 40 && !round; ++face) {
        const auto text = on.project.query(u"face_steps"_s, R"({"body":"extrude-1","face":)" + QByteArray::number(face) + "}");
        steps = QJsonDocument::fromJson(text.value_or(QByteArray())).object()["steps"_L1].toArray();
        if (!steps.isEmpty() && steps[0]["id"_L1].toString() == u"fillet-1"_s)
            round = face;
    }
    QVERIFY(round);
    QVERIFY(menus.showFor({.body = "extrude-1", .kind = render::Kind::face, .number = round}, {100, 100}));
    auto *entries = menus.menu()->findChild<QMenu *>(u"faceSteps"_s);
    QVERIFY(entries);
    QCOMPARE(entries->title(), u"Edit"_s);
    const auto actions = entries->actions();
    QCOMPARE(actions.size(), steps.size());
    QCOMPARE(actions[0]->text(), u"Fillet 1 — r_top"_s);
    QVERIFY(actions[1]->text().startsWith(u"Extrude 1"_s));
    emit actions[1]->hovered(); // C2
    QVERIFY(menus.lit().size() >= 6); // the top, the bottom and the sides of the block
    actions[0]->trigger();
    menus.menu()->close();
    QTRY_COMPARE(on.shown(), u"Editing step 2 of 4 · Fillet 1"_s);
    auto &edges = *on.window.findChild<EdgesMode *>();
    QVERIFY(edges.isOn());
    QCOMPARE(edges.panel().edges(0).size(), 1);
    QCOMPARE(edges.panel().sizeField(0).formula(), u"r_top"_s);
    QVERIFY(menus.lit().empty());
    edges.panel().sizeField(0).setFormula(u"2"_s);
    on.banner().back().click();
    QTRY_VERIFY(!edges.isOn());
    QVERIFY(rebuilt(on.project));
    const auto text = on.project.query(u"step_settings"_s, R"({"feature":"fillet-1"})");
    QCOMPARE(QJsonDocument::fromJson(text.value_or(QByteArray())).object()["settings"_L1]["sizeA"_L1].toDouble(), 2.0);
}

void ViewportStepEditTest::everyToolOpensItsStep_data() {
    QTest::addColumn<int>("width");
    QTest::newRow("beside the view") << 1600;
    QTest::newRow("over the view") << 1280;
}

// The steps of Hole, Pattern, Mirror, Combine and Revolve open again in their panels as they were made, and Back to latest gives
// them what the panel shows (R-HIST-013; Extrude and Fillet above).
void ViewportStepEditTest::everyToolOpensItsStep() {
    QFETCH(int, width);
    Steps on;
    on.window.resize(width, 800);
    const QByteArray top = R"({"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"})";
    QVERIFY(runCommand(on.project, "add_hole", R"({"part":"part-1","face":)" + top +
                                                   R"(,"kind":"simple","size":"custom","diameter":4,"depth":6,"positions":[{"x":10,"y":10}]})"));
    QVERIFY(runCommand(on.project, "add_pattern", R"({"part":"part-1","body":"extrude-1","items":"body","kind":"linear",)"
                                                  R"("direction1":[1,0,0],"count1":3,"spacing1":50})"));
    QVERIFY(runCommand(on.project, "add_mirror", R"({"part":"part-1","body":"extrude-1","plane":{"plane":"right","offset":100}})"));
    QVERIFY(runCommand(on.project, "add_extrude", R"({"part":"part-1","width":12,"depth":12,"distance":30})")); // extrude-2
    QVERIFY(runCommand(on.project, "add_combine", R"({"part":"part-1","body":"extrude-1","others":["extrude-2"],"operation":"cut","keep":true})"));
    QVERIFY(runCommand(on.project, "add_sketch",
                       R"({"part":"part-1","entities":[{"id":"line-1","kind":"line","start":[60,0],"end":[70,0]},)"
                       R"({"id":"line-2","kind":"line","start":[70,0],"end":[70,5]},{"id":"line-3","kind":"line","start":[70,5],"end":[60,5]},)"
                       R"({"id":"line-4","kind":"line","start":[60,5],"end":[60,0]},)"
                       R"({"id":"line-5","kind":"line","start":[55,0],"end":[55,10],"construction":true}],"constraints":[]})"));
    QVERIFY(runCommand(on.project, "add_revolve", R"({"part":"part-1","sketch":"sketch-1","regions":["line-1+line-2+line-3+line-4"],)"
                                                  R"("axis":"line-5","angle":180})"));
    QVERIFY(rebuilt(on.project));
    QVERIFY(!on.failed(u"combine-1"_s));

    auto &holes = *on.window.findChild<HoleMode *>();
    on.hub().edit(u"hole-1"_s);
    QVERIFY(holes.isOn());
    QVERIFY(typesInto(holes.panel())); // the keyboard is in the panel at once (#424)
    QCOMPARE(on.shown(), u"Editing step 2 of 8 · Hole 1"_s);
    QCOMPARE(holes.panel().positions().size(), 1);
    QCOMPARE(holes.panel().depthField().formula(), u"6"_s);
    holes.panel().depthField().setFormula(u"8"_s);
    on.back();
    QCOMPARE(on.settingsOf(u"hole-1"_s)["depth"_L1].toDouble(), 8.0);
    QCOMPARE(on.settingsOf(u"hole-1"_s)["diameter"_L1].toDouble(), 4.0);

    auto &patterns = *on.window.findChild<PatternMode *>();
    on.hub().edit(u"pattern-1"_s);
    QVERIFY(patterns.isOn());
    QVERIFY(typesInto(patterns.panel()));
    QCOMPARE(patterns.body(), u"extrude-1"_s);
    QCOMPARE(patterns.panel().count(1).formula(), u"3"_s);
    patterns.panel().count(1).setFormula(u"4"_s);
    on.back();
    QCOMPARE(on.settingsOf(u"pattern-1"_s)["count1"_L1].toDouble(), 4.0);

    on.hub().edit(u"mirror-1"_s);
    QVERIFY(patterns.isOn());
    QCOMPARE(patterns.panel().planes().currentData().toString(), u"right"_s);
    auto &planes = patterns.panel().planes();
    planes.setCurrentIndex(planes.findData(u"front"_s));
    on.back();
    QCOMPARE(on.settingsOf(u"mirror-1"_s)["plane"_L1]["plane"_L1].toString(), u"front"_s);

    on.hub().edit(u"combine-1"_s);
    QVERIFY(patterns.isOn());
    QCOMPARE(patterns.others(), QStringList{u"extrude-2"_s});
    QVERIFY(patterns.panel().keep().isChecked());
    QCOMPARE(patterns.panel().operation().currentData().toString(), u"cut"_s);
    patterns.panel().keep().setChecked(false);
    on.back();
    QVERIFY(!on.settingsOf(u"combine-1"_s)["keep"_L1].toBool());
    QCOMPARE(on.settingsOf(u"combine-1"_s)["others"_L1].toArray().size(), 1);

    ShapeMode *revolve = nullptr;
    for (auto *one : on.window.findChildren<ShapeMode *>())
        if (one->kind() == ShapeMode::Kind::Revolve)
            revolve = one;
    QVERIFY(revolve);
    on.hub().edit(u"revolve-1"_s);
    QVERIFY(revolve->isOn());
    QVERIFY(typesInto(revolve->panel()));
    QCOMPARE(revolve->axis(), u"line-5"_s);
    QCOMPARE(revolve->panel().angle().value(), 180.0);
    revolve->panel().angle().setValue(90);
    on.back();
    QCOMPARE(on.settingsOf(u"revolve-1"_s)["angle"_L1].toDouble(), 90.0);
    QCOMPARE(on.settingsOf(u"revolve-1"_s)["axis"_L1].toString(), u"line-5"_s);
}

// SCR-MODEL-04 E1 (#285): the banner with Result and At this step beside Back to latest, in a window too narrow for its text with wide
// letters at 200 %: the text gives way with "…" and says all of it in its tooltip, instead of running out of its label.
void ViewportStepEditTest::theBannerGivesWayWhenThereIsNoRoom() {
    auto letters = QApplication::font();
    const auto before = letters;
    letters.setLetterSpacing(QFont::PercentageSpacing, 130);
    QApplication::setFont(letters);
    {
        QWidget host;
        EditBanner banner(&host);
        QPushButton result(u"Result"_s);
        QPushButton atThisStep(u"At this step"_s);
        banner.addControl(result);
        banner.addControl(atThisStep);
        const QString name = u"A long name that people typed for this step of the history"_s;
        banner.showStep(2, 9, name);
        host.show();
        banner.show();
        auto *text = banner.findChild<QLabel *>(u"editedStep"_s);
        QVERIFY(text);
        for (const int width : {1280, 900, 700, 500, 360}) {
            host.resize(width, banner.sizeHint().height());
            banner.setGeometry(0, 0, width, banner.sizeHint().height());
            banner.layout()->activate();
            const bool fits = text->fontMetrics().horizontalAdvance(text->text()) <= text->contentsRect().width();
            QVERIFY2(fits || text->toolTip() == text->text(), qPrintable(u"at %1 px the text has %2 px"_s.arg(width).arg(text->width())));
            QCOMPARE(banner.text(), u"Editing step 2 of 9 · "_s + name);
        }
    }
    QApplication::setFont(before);
}

QTEST_MAIN(ViewportStepEditTest)
#include "viewport_step_edit_test.moc"
