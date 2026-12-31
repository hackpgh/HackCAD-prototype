// Pockets and contours in the window: the cuts that a new job gets from its model, what the panel reads from the shapes, the paths in the
// view and what the bit does not reach (R-CAM-009 TC-4, R-CAM-010, R-CAM-011, R-CAM-012 TC-3, SCR-CAM-01 E7, SCR-CAM-02 E2, E7, E8).
#include "cam_milling.h"
#include "cam_paths.h"
#include "cut_shape.h"
#include "selection.h"
#include "toolpath_layer.h"

#include <QCheckBox>
#include <QSpinBox>

#include <algorithm>
#include <numeric>

namespace {

using namespace Qt::StringLiterals;
using joinery_table::INCH;
using joinery_table::run;
using cam_milling::Milling;
using cam_table::Corners;

/** A pocket of 3 × 3 in with a neck of 0.2 in that leads out of it to the right. */
const Corners NECK{{4, 4}, {7, 4}, {7, 5}, {9, 5}, {9, 5.2}, {7, 5.2}, {7, 7}, {4, 7}};

} // namespace

class ViewportToolpathTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void aNewJobHasTheCutsOfItsModel();
    void theOneThatIsChosenIsSolid();
    void theSizesComeFromTheModel();
    void theDepthCountsFromTheTopOfTheBlank();
    void aSetupStartsFromWhatIsLeft();
    void aPocketForWhatIsSelected();
    void tabsHoldThePart();
    void aSmallerBitForTheNeck();
    void onlyTheLastOfTwoChangesIsShown();
    void noPathOfAnEarlierModel();
    void aDragIsLeftAlone();
};

VIEWPORT_INIT_TEST_CASE(ViewportToolpathTest)

// trace: R-CAM-009.C1, C2, C4, SCR-CAM-01.E3, SCR-CAM-01.E4
void ViewportToolpathTest::aNewJobHasTheCutsOfItsModel() {
    const Milling shop;
    QCOMPARE(shop.tree().topLevelItem(0)->childCount(), 2);
    QVERIFY2(shop.row(u"pocket"_s)->text(0).startsWith("1 Pocket"_L1) && shop.row(u"pocket"_s)->text(0).contains("needs a bit"_L1), qPrintable(shop.row(u"pocket"_s)->text(0)));
    QVERIFY(shop.row(u"contour"_s)->text(0).startsWith("2 Outline"_L1));
    QVERIFY(shop.row(u"pocket"_s)->toolTip(0).startsWith("Pocket\n"_L1));
    shop.takeBit(u"pocket"_s);
    QVERIFY2(shop.row(u"pocket"_s)->text(0).contains("ready"_L1), qPrintable(shop.row(u"pocket"_s)->text(0)));
    shop.choose(u"pocket"_s);
    QVERIFY2(shop.words(shop.overview(), u"camCut"_s).contains("deep from the top of the blank, in"_L1), qPrintable(shop.words(shop.overview(), u"camCut"_s)));
    QVERIFY2(shop.words(shop.overview(), u"camCutTrouble"_s).contains("4 corners"_L1), qPrintable(shop.words(shop.overview(), u"camCutTrouble"_s)));

    // A cut that was deleted is offered again.
    QVERIFY(!shop.overview().findChild<QPushButton *>(u"camFromModel"_s)->isVisible());
    QTest::keyClick(&shop.tree(), Qt::Key_Delete);
    QVERIFY(shop.ready());
    QCOMPARE(shop.words(shop.overview(), u"camNext"_s), u"1 shape(s) of the model have no cut yet."_s);
    QVERIFY(shop.press(shop.overview(), u"camFromModel"_s));
    QCOMPARE(shop.tree().topLevelItem(0)->childCount(), 2);
    QVERIFY(shop.row(u"pocket"_s));
}

// An engraving that has no line yet has no path: the path of the pocket fades for it all the same, and the outline shows how a path is drawn.
// trace: R-CAM-009.TC-4, C10, SCR-CAM-01.E7
void ViewportToolpathTest::theOneThatIsChosenIsSolid() {
    const Milling shop;
    QVERIFY(run(shop.project, u"add_operation"_s, {{u"setup"_s, u"setup-1"_s}, {u"type"_s, u"engrave"_s}}));
    QVERIFY(shop.ready());
    shop.takeBit(u"pocket"_s);
    shop.takeBit(u"contour"_s);
    shop.tree().setCurrentItem(shop.tree().topLevelItem(0));
    QVERIFY(shop.ready());
    QCOMPARE(shop.drawn(u"pocket"_s).strength, 1.0F);
    QCOMPARE(shop.drawn(u"contour"_s).strength, 1.0F);
    shop.choose(u"engrave"_s);
    QVERIFY(shop.drawn(u"pocket"_s).cuts && shop.drawn(u"pocket"_s).strength < 0.5F);
    shop.choose(u"contour"_s);
    const auto chosen = shop.drawn(u"contour"_s);
    QCOMPARE(chosen.strength, 1.0F);
    QVERIFY(chosen.cuts && chosen.above);
    QVERIFY(shop.drawn(u"pocket"_s).strength < 0.5F);
    QVERIFY(!shop.drawn(u"pocket"_s).marks);
    // Dots: the way above the blank is in many short pieces, the cut in none.
    const auto &paths = shop.mode().paths().paths();
    const auto path = std::ranges::find(paths, shop.id(u"contour"_s), &OperationPath::id);
    QVERIFY(path != paths.end());
    const auto pieces = [](const render::Lines &lines) {
        return std::accumulate(lines.begin(), lines.end(), std::size_t{0}, [](std::size_t sum, const auto &line) { return sum + line.size() - 1; });
    };
    QVERIFY(chosen.above->edges.size() > 2 * pieces(path->above));
    QVERIFY(chosen.cuts->edges.size() <= pieces(path->cuts));
    for (const auto &line : path->above)
        for (std::size_t i = 1; i < line.size(); ++i)
            if (line[i].x != line[i - 1].x || line[i].y != line[i - 1].y)
                QVERIFY2(std::min(line[i].z, line[i - 1].z) >= 0.75 * INCH, "without cutting the bit goes to the side only above the blank");
    // Only on this tab.
    shop.window.findChild<WorkspaceSwitch *>()->go(WorkspaceSwitch::Model);
    QVERIFY(shop.ready());
    QVERIFY(!shop.drawn(u"contour"_s).cuts);
}

// trace: SCR-CAM-02.E2, SCR-CAM-02.S1
void ViewportToolpathTest::theSizesComeFromTheModel() {
    const Milling shop;
    shop.open(u"pocket"_s);
    QCOMPARE(shop.words(shop.cut(), u"cutShape"_s), u"Cuts 1 shape(s) of the model."_s);
    QCOMPARE(shop.part<LengthField>(u"cut-narrowest"_s).text(), u"3"_s);
    QCOMPARE(shop.part<LengthField>(u"cutDepth"_s).text(), u"3/8"_s);
    auto &reset = shop.part<QPushButton>(u"cutResetToModel"_s);
    QVERIFY(!reset.isVisible());
    shop.type(shop.part<LengthField>(u"cutDepth"_s), u"1/4 in"_s);
    QVERIFY(reset.isVisible());
    QVERIFY(shop.press(shop.cut(), u"cutResetToModel"_s));
    QCOMPARE(shop.part<LengthField>(u"cutDepth"_s).text(), u"3/8"_s);
    QVERIFY(!reset.isVisible());
    QVERIFY(shop.press(shop.cut(), u"cutUseBit"_s));
    QVERIFY(shop.press(shop.cut(), u"cutOk"_s));
    QVERIFY(!shop.job()["setups"_L1][0]["operations"_L1][0]["settings"_L1].toObject().contains("depth"_L1)); // it follows the model
    shop.open(u"pocket"_s);
    QVERIFY2(shop.words(shop.cut(), u"cutPath"_s).startsWith("3/8 in deep from the top of the blank, in "_L1), qPrintable(shop.words(shop.cut(), u"cutPath"_s)));
}

// tests: R-CAM-040/TC-6
// trace: SCR-CAM-02.E2, R-CAM-040.C1, R-CAM-040.C2, R-CAM-040.C3
void ViewportToolpathTest::theDepthCountsFromTheTopOfTheBlank() {
    const Milling shop;
    const auto depth = [&]() -> LengthField & { return shop.part<LengthField>(u"cutDepth"_s); };
    const auto kept = [&](const QString &type) { return shop.job()["setups"_L1][0]["operations"_L1][type == "pocket"_L1 ? 0 : 1]["settings"_L1].toObject(); };
    shop.takeBit(u"pocket"_s);
    shop.open(u"pocket"_s);
    QCOMPARE(shop.words(shop.cut(), u"cutDepthFrom"_s), u"Counted from the top of the blank as it lies on the machine."_s);
    QVERIFY(shop.press(shop.cut(), u"cutCancel"_s));

    // The table top is cut out of a board that is 1/4 in thicker above it.
    QVERIFY(run(shop.project, u"create_part"_s, {{u"name"_s, u"Rest"_s}})); // part-2, so that the next one has the number of its sketch
    QVERIFY(joinery_table::board(shop.project, 3, u"Blank"_s, {-1, -1, 0}, {22, 16, 1}));
    QVERIFY(run(shop.project, u"change_job"_s, {{u"job"_s, u"job-1"_s}, {u"blank"_s, QJsonObject{{u"kind"_s, u"body"_s}, {u"body"_s, u"extrude-3"_s}}}}));
    QVERIFY(shop.ready());
    shop.open(u"pocket"_s);
    QCOMPARE(depth().text(), u"5/8"_s);
    QVERIFY(depth().accessibleName().contains("top of the blank"_L1));
    QCOMPARE(shop.words(shop.cut(), u"cutDepthFrom"_s), u"Counted from the top of the blank as it lies on the machine. The part begins 1/4 in lower, so this is 3/8 in into the part."_s);
    QVERIFY2(shop.words(shop.cut(), u"cutPath"_s).startsWith("5/8 in deep from the top of the blank, in "_L1), qPrintable(shop.words(shop.cut(), u"cutPath"_s)));

    // The number that is shown changes nothing.
    shop.type(depth(), u"5/8 in"_s);
    QVERIFY(shop.press(shop.cut(), u"cutOk"_s));
    QVERIFY(!kept(u"pocket"_s).contains("depth"_L1));

    // Another one is kept as how deep it is in the part, and is shown as it was typed.
    shop.open(u"pocket"_s);
    shop.type(depth(), u"1/2 in"_s);
    QCOMPARE(depth().text(), u"1/2"_s);
    QVERIFY(shop.words(shop.cut(), u"cutDepthFrom"_s).endsWith("so this is 1/4 in into the part."_L1));
    QVERIFY(shop.press(shop.cut(), u"cutOk"_s));
    QVERIFY(std::abs(kept(u"pocket"_s)["depth"_L1].toDouble() - 0.25 * INCH) < 1e-5);
    shop.open(u"pocket"_s);
    QCOMPARE(depth().text(), u"1/2"_s);
    shop.type(depth(), u"1/8 in"_s); // ends in the air above the part
    QVERIFY2(shop.words(shop.cut(), u"cutDepthFrom"_s).endsWith("so 1/8 in above it stays."_L1), qPrintable(shop.words(shop.cut(), u"cutDepthFrom"_s)));
    QVERIFY(shop.press(shop.cut(), u"cutCancel"_s));

    // An engraved line is as deep as its width asks for, so its depth is only to be read.
    shop.button(u"cam-engrave"_s).click();
    QVERIFY(shop.ready());
    QVERIFY(depth().isReadOnly());
}

// trace: R-CAM-040.TC-13, C6, C7, SCR-CAM-01.S8, SCR-CAM-02.E2
void ViewportToolpathTest::aSetupStartsFromWhatIsLeft() {
    const Milling shop;
    QVERIFY(run(shop.project, u"create_part"_s, {{u"name"_s, u"Rest"_s}})); // part-2, so that the next one has the number of its sketch
    QVERIFY(joinery_table::board(shop.project, 3, u"Blank"_s, {-1, -1, 0}, {22, 16, 1}));
    QVERIFY(run(shop.project, u"change_job"_s, {{u"job"_s, u"job-1"_s}, {u"blank"_s, QJsonObject{{u"kind"_s, u"body"_s}, {u"body"_s, u"extrude-3"_s}}}}));
    QVERIFY(run(shop.project, u"add_setup"_s, {{u"job"_s, u"job-1"_s}, {u"flip"_s, u"x"_s}}));
    QVERIFY(run(shop.project, u"add_operation"_s, {{u"setup"_s, u"setup-2"_s}, {u"type"_s, u"contour"_s}}));
    QVERIFY(shop.ready());
    const auto below = [&] { return shop.tree().topLevelItem(1); };
    const auto notes = [&] {
        shop.tree().setCurrentItem(below());
        [&] { QVERIFY(shop.ready()); }();
        return shop.words(shop.overview(), u"camSetupNotes"_s);
    };
    const auto thickness = [&] { return (shop.mode().layer().blank()->high.z - shop.mode().layer().blank()->low.z) / INCH; };
    QCOMPARE(notes(), QString());
    QVERIFY(std::abs(thickness() - 1) < 1e-6);

    // Facing in the first setup takes the 1/4 in above the part away.
    shop.tree().setCurrentItem(shop.tree().topLevelItem(0));
    QVERIFY(shop.ready());
    shop.button(u"cam-face"_s).click();
    QVERIFY(shop.ready());
    QVERIFY(shop.press(shop.cut(), u"cutUseBit"_s));
    QVERIFY(shop.press(shop.cut(), u"cutOk"_s));
    QVERIFY2(notes().startsWith("Cut first what comes before: Face in "_L1) && notes().contains("takes 1/4 in off the blank. This setup counts on the 3/4 in that are left."_L1), qPrintable(notes()));
    QVERIFY(std::abs(thickness() - 0.75) < 1e-6);
    shop.tree().setCurrentItem(below()->child(0));
    QTest::keyClick(&shop.tree(), Qt::Key_Return);
    QVERIFY(shop.ready());
    QVERIFY2(shop.words(shop.cut(), u"cutDepthFrom"_s).contains("Cut first what comes before: Face in "_L1), qPrintable(shop.words(shop.cut(), u"cutDepthFrom"_s)));
    QVERIFY(shop.press(shop.cut(), u"cutCancel"_s));

    // The first setup starts from the whole blank, and so does the second one while the facing is off.
    shop.choose(u"face"_s);
    QCOMPARE(shop.words(shop.overview(), u"camSetupNotes"_s), QString());
    QVERIFY(std::abs(thickness() - 1) < 1e-6);
    QVERIFY(run(shop.project, u"change_operation"_s, {{u"operation"_s, shop.id(u"face"_s)}, {u"on"_s, false}}));
    QVERIFY(shop.ready());
    QCOMPARE(notes(), QString());
    QVERIFY(std::abs(thickness() - 1) < 1e-6);
}

// trace: SCR-CAM-02.I1, SCR-CAM-01.I1, SCR-CAM-01.E1
void ViewportToolpathTest::aPocketForWhatIsSelected() {
    const Milling shop;
    QVERIFY(run(shop.project, u"delete_operation"_s, {{u"operation"_s, shop.id(u"pocket"_s)}}));
    QVERIFY(shop.ready());
    // Nothing is selected yet.
    auto &pocket = shop.button(u"cam-pocket"_s);
    QVERIFY2(pocket.toolTip().startsWith("Pocket\n"_L1) || pocket.defaultAction()->toolTip().startsWith("Pocket\n"_L1), qPrintable(pocket.toolTip()));
    pocket.click();
    QVERIFY(shop.ready());
    QVERIFY(shop.cut().isVisible());
    QVERIFY(shop.words(shop.cut(), u"cutShape"_s).startsWith("Nothing to cut is chosen yet."_L1));
    QVERIFY(shop.press(shop.cut(), u"cutUseSelection"_s));
    QVERIFY(shop.words(shop.cut(), u"cutShape"_s).startsWith("Nothing is selected."_L1));
    shop.look(StandardView::top, 20 * INCH, false);
    shop.click(shop.seen({6 * INCH, 5.5 * INCH, 0.375 * INCH}));
    QVERIFY(shop.press(shop.cut(), u"cutUseSelection"_s));
    QCOMPARE(shop.words(shop.cut(), u"cutShape"_s), u"Cuts 1 shape(s) of the model."_s);
    QCOMPARE(shop.part<LengthField>(u"cutDepth"_s).text(), u"3/8"_s);
    QVERIFY(shop.press(shop.cut(), u"cutUseBit"_s));
    QVERIFY(shop.press(shop.cut(), u"cutOk"_s));
    QVERIFY(shop.drawn(u"pocket"_s).cuts);
    QVERIFY(shop.row(u"pocket"_s)->text(0).startsWith("1 "_L1)); // before the outline

    // With the face selected the tool takes it at once.
    shop.click(shop.seen({6 * INCH, 5.5 * INCH, 0.375 * INCH}));
    if (shop.window.selection().items().empty())
        shop.click(shop.seen({6 * INCH, 5.5 * INCH, 0.375 * INCH}));
    pocket.click();
    QVERIFY(shop.ready());
    QCOMPARE(shop.words(shop.cut(), u"cutShape"_s), u"Cuts 1 shape(s) of the model."_s);
}

// trace: R-CAM-011.C1, C5, SCR-CAM-02.E7
void ViewportToolpathTest::tabsHoldThePart() {
    const Milling shop;
    shop.open(u"contour"_s);
    auto &tabs = shop.part<QCheckBox>(u"cutTabs"_s);
    QVERIFY(tabs.isVisible() && tabs.isChecked());
    QCOMPARE(shop.part<QSpinBox>(u"cutTabCount"_s).value(), 4);
    QCOMPARE(shop.part<QComboBox>(u"cutSide"_s).currentData().toString(), u"outside"_s);
    QVERIFY(!shop.part<QPushButton>(u"cutResetToModel"_s).isVisible()); // the side is the one of the model
    QVERIFY(shop.press(shop.cut(), u"cutUseBit"_s));
    shop.part<QSpinBox>(u"cutTabCount"_s).setValue(6);
    QVERIFY(shop.ready());
    QVERIFY(shop.press(shop.cut(), u"cutOk"_s));
    const auto kept = shop.job()["setups"_L1][0]["operations"_L1][1]["settings"_L1]["tabs"_L1].toObject();
    QCOMPARE(kept["count"_L1].toInt(), 6);
    QCOMPARE(kept["width"_L1].toDouble(), 6.0);
    shop.choose(u"contour"_s);
    QCOMPARE(shop.words(shop.overview(), u"camCutTrouble"_s), QString());
    // Without them it says what happens.
    shop.open(u"contour"_s);
    shop.part<QComboBox>(u"cutSide"_s).setCurrentIndex(shop.part<QComboBox>(u"cutSide"_s).findData(u"on"_s));
    emit shop.part<QComboBox>(u"cutSide"_s).activated(shop.part<QComboBox>(u"cutSide"_s).currentIndex());
    QVERIFY(shop.ready());
    QVERIFY(shop.press(shop.cut(), u"cutOk"_s));
    shop.open(u"contour"_s);
    shop.part<QLineEdit>(u"cutName"_s).setText(u"Edge"_s);
    QVERIFY(shop.press(shop.cut(), u"cutOk"_s));
    QCOMPARE(shop.job()["setups"_L1][0]["operations"_L1][1]["settings"_L1]["side"_L1].toString(), u"on"_s); // a new name does not choose the side again
    QVERIFY(run(shop.project, u"change_operation"_s, {{u"operation"_s, shop.id(u"contour"_s)}, {u"settings"_s, QJsonObject{{u"side"_s, u"outside"_s}}}}));
    QVERIFY(shop.ready());
    shop.open(u"contour"_s);
    tabs.click();
    QVERIFY(shop.ready());
    QVERIFY(!shop.part<QSpinBox>(u"cutTabCount"_s).isVisible());
    QVERIFY(shop.press(shop.cut(), u"cutOk"_s));
    shop.choose(u"contour"_s);
    QVERIFY2(shop.words(shop.overview(), u"camCutTrouble"_s).startsWith("Without tabs the part comes loose"_L1), qPrintable(shop.words(shop.overview(), u"camCutTrouble"_s)));
}

// trace: R-CAM-010.C7, SCR-CAM-02.E8
void ViewportToolpathTest::aSmallerBitForTheNeck() {
    const Milling shop(NECK);
    shop.open(u"pocket"_s);
    shop.type(shop.part<LengthField>(u"cut-narrowest"_s), u"3 in"_s);
    QVERIFY(shop.press(shop.cut(), u"cutUseBit"_s));
    QCOMPARE(shop.words(shop.cut(), u"cutBit"_s).left(6), u"1/4 in"_s);
    QVERIFY(shop.press(shop.cut(), u"cutOk"_s));
    shop.open(u"pocket"_s);
    QVERIFY(shop.drawn(u"pocket"_s).marks);
    const auto reach = shop.words(shop.cut(), u"SCR-CAM-02.E8"_s);
    QVERIFY2(reach.contains("narrow place"_L1), qPrintable(reach));
    QVERIFY(shop.press(shop.cut(), u"cutSmaller"_s));
    QVERIFY(shop.press(shop.cut(), u"cutUseBit"_s));
    QCOMPARE(shop.words(shop.cut(), u"cutBit"_s).left(6), u"1/8 in"_s);
    QVERIFY(shop.press(shop.cut(), u"cutOk"_s));
    shop.open(u"pocket"_s);
    QVERIFY(!shop.words(shop.cut(), u"SCR-CAM-02.E8"_s).contains("narrow place"_L1));
    QVERIFY(!shop.part<QPushButton>(u"cutSmaller"_s).isVisible());
}

// trace: R-CAM-012.TC-3, C3, C4
void ViewportToolpathTest::onlyTheLastOfTwoChangesIsShown() {
    const Milling shop;
    shop.takeBit(u"pocket"_s);
    QList<double> depths;
    const auto &paths = shop.mode().paths();
    connect(&paths, &CamPaths::changed, this, [&] {
        for (const auto &path : paths.paths())
            if (path.id == shop.id(u"pocket"_s)) {
                double lowest = 1e9;
                for (const auto &line : path.cuts)
                    for (const auto &point : line)
                        lowest = std::min(lowest, point.z);
                depths << lowest / INCH;
            }
    });
    const auto deepen = [&](double inches) {
        return run(shop.project, u"change_operation"_s, {{u"operation"_s, shop.id(u"pocket"_s)}, {u"settings"_s, QJsonObject{{u"depth"_s, inches * INCH}}}});
    };
    QVERIFY(deepen(0.125));
    QVERIFY(QTest::qWaitFor([&] { return paths.isRunning(); }, 10000));
    QVERIFY(deepen(0.25));
    QVERIFY(paths.paths().isEmpty()); // the earlier path is gone at once
    QVERIFY(shop.ready());
    QCOMPARE(depths.size(), 1);
    QVERIFY(std::abs(depths.first() - 0.5) < 1e-6);
}

// trace: R-CAM-012.C1, C7
void ViewportToolpathTest::noPathOfAnEarlierModel() {
    const Milling shop;
    shop.takeBit(u"pocket"_s);
    QVERIFY(!shop.mode().paths().paths().isEmpty());
    auto &tabs = *shop.window.findChild<WorkspaceSwitch *>();
    tabs.go(WorkspaceSwitch::Model);
    QVERIFY(shop.ready());
    QVERIFY(run(shop.project, u"edit_extrude"_s, {{u"feature"_s, u"extrude-2"_s}, {u"distance"_s, 0.25 * INCH}}));
    QVERIFY(shop.mode().paths().paths().isEmpty());
    shop.go();
    shop.choose(u"pocket"_s);
    QVERIFY2(shop.words(shop.overview(), u"camCut"_s).contains("1/4 in deep"_L1), qPrintable(shop.words(shop.overview(), u"camCut"_s)));
}

// trace: R-HIST-016.C3
void ViewportToolpathTest::aDragIsLeftAlone() {
    const Milling shop;
    shop.takeBit(u"pocket"_s);
    const auto deepen = commandText(u"edit_extrude"_s, {{u"feature"_s, u"extrude-2"_s}, {u"distance"_s, 0.25 * INCH}}, {});
    QVERIFY2(shop.project.executeLater(deepen), qPrintable(shop.project.problem()));
    QVERIFY(shop.project.rebuildWaits());
    QVERIFY(shop.mode().paths().paths().isEmpty());
    QVERIFY(!QTest::qWaitFor([&] { return shop.mode().paths().isRunning(); }, 300));
    QVERIFY(shop.project.rebuildWaits());
    shop.project.requestRebuild();
    QVERIFY(shop.ready());
    QVERIFY(shop.drawn(u"pocket"_s).cuts);
}

QTEST_MAIN(ViewportToolpathTest)
#include "viewport_toolpath_test.moc"
