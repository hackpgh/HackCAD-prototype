// Pockets and contours in the window: the cuts that a new job gets from its model, what the panel reads from the shapes, the paths in the
// view and what the bit does not reach (R-CAM-009 TC-4, R-CAM-010, R-CAM-011, R-CAM-012 TC-3, SCR-CAM-01 E7, SCR-CAM-02 E2, E7, E8).
#include "cam_bits.h"
#include "cam_paths.h"
#include "cam_shop.h"
#include "cut_panel.h"
#include "cut_shape.h"
#include "selection.h"
#include "setup_tree.h"
#include "toolpath_layer.h"

#include <QCheckBox>
#include <QSpinBox>

#include <algorithm>
#include <numeric>

namespace {

using namespace Qt::StringLiterals;
using joinery_table::INCH;
using joinery_table::run;
using cam_table::Corners;

const Corners SQUARE{{4, 4}, {8, 4}, {8, 7}, {4, 7}};
/** A pocket of 3 × 3 in with a neck of 0.2 in that leads out of it to the right. */
const Corners NECK{{4, 4}, {7, 4}, {7, 5}, {9, 5}, {9, 5.2}, {7, 5.2}, {7, 7}, {4, 7}};

/** The table top with a pocket of 3/8 in in it, a job on the Shapeoko and the bits of a space. */
struct Milling : cam_shop::Shop {
    QTemporaryDir space;

    explicit Milling(const Corners &corners = SQUARE) {
        [&] {
            QVERIFY(cam_bits::fill(space.path()));
            app.settings.setSpaceFolder(space.path());
            QVERIFY(cam_table::pocket(project, corners));
            go();
            QVERIFY(create());
            QVERIFY(run(project, u"change_job"_s, {{u"job"_s, u"job-1"_s}, {u"material"_s, u"softwood"_s}}));
            QVERIFY(ready());
        }();
    }
    CutPanel &cut() const { return mode().cut(); }
    SetupTree &tree() const { return overview().setups(); }
    template <typename Widget> Widget &part(const QString &name) const { return *cut().findChild<Widget *>(name); }
    bool press(const QWidget &where, const QString &name) const {
        auto *button = where.findChild<QPushButton *>(name);
        if (!button || !button->isVisible() || !button->isEnabled())
            return false;
        button->click();
        return ready();
    }
    QString id(const QString &type) const {
        for (const auto &one : job()["setups"_L1][0]["operations"_L1].toArray())
            if (one["type"_L1].toString() == type)
                return one["id"_L1].toString();
        return {};
    }
    QTreeWidgetItem *row(const QString &type) const {
        const auto operations = job()["setups"_L1][0]["operations"_L1].toArray();
        for (int i = 0; i < operations.size(); ++i)
            if (operations[i]["type"_L1].toString() == type)
                return tree().topLevelItem(0)->child(i);
        return nullptr;
    }
    void choose(const QString &type) const {
        QVERIFY(row(type));
        tree().setCurrentItem(row(type));
        QVERIFY(ready());
    }
    void open(const QString &type) const {
        choose(type);
        QTest::keyClick(&tree(), Qt::Key_Return);
        QVERIFY(ready());
        QVERIFY(cut().isVisible());
    }
    /** Gives the cut the bit that is recommended for it. */
    void takeBit(const QString &type) const {
        open(type);
        QVERIFY2(press(cut(), u"cutUseBit"_s), qPrintable(words(cut(), u"cutNeeds"_s)));
        QVERIFY2(press(cut(), u"cutOk"_s), qPrintable(words(cut(), u"cutProblem"_s)));
        QVERIFY(!cut().isVisible());
    }
    ToolpathLayer::Drawn drawn(const QString &type) const { return mode().lines().drawn(id(type)); }
};

} // namespace

class ViewportToolpathTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void aNewJobHasTheCutsOfItsModel();
    void theOneThatIsChosenIsSolid();
    void theSizesComeFromTheModel();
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
    QVERIFY2(shop.words(shop.overview(), u"camCut"_s).contains("deep in"_L1), qPrintable(shop.words(shop.overview(), u"camCut"_s)));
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

// An engraving has no path before issue #93: the path of the pocket fades for it all the same, and the outline shows how a path is drawn.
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
    QVERIFY2(shop.words(shop.cut(), u"cutPath"_s).startsWith("3/8 in deep in "_L1), qPrintable(shop.words(shop.cut(), u"cutPath"_s)));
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
