// Pattern, Mirror, Combine and the idler end in the window: R-FEAT-018 to R-FEAT-020 and R-FEAT-035 through SCR-MODEL-11 E1 to E11,
// S1, S2, S4, S5, I1 and A1; R-FEAT-020 TC-2.
#include "viewport_fixture.h"

#include "pattern_mode.h"
#include "pattern_panel.h"
#include "preview_ghost.h"
#include "selection.h"
#include "tool_register.h"
#include "value_field.h"

#include <QAbstractItemModel>
#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QElapsedTimer>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>

#include <algorithm>
#include <cstddef>

using namespace Qt::StringLiterals;

class ViewportPatternTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void aGridSaysHowMany();
    void countsOfNoneAndOne();
    void mergedCopiesThatStayApart();
    void mirrorAcrossAPlane();
    void combineCutsOneWithAnother();
    void onlyAMirroredMotorMountBecomesAnIdlerEnd();
};

VIEWPORT_INIT_TEST_CASE(ViewportPatternTest)

namespace {

/** The highest point of a body, in Z. */
float highest(Project &project, const QString &body) {
    const auto mesh = project.mesh(body);
    float top = -1e9f;
    for (std::size_t point = 0; mesh && point < mesh->point_count; ++point)
        top = std::max(top, mesh->positions[3 * point + 2]);
    return top;
}

bool answered(const PreviewGhost &ghost) { return ghost.isCurrent() && (ghost.body() || ghost.isFailed()); }

bool ready(const PreviewGhost &ghost, int within = 20000) {
    QElapsedTimer clock;
    clock.start();
    while (!answered(ghost) && clock.elapsed() < within)
        QTest::qWait(5);
    return answered(ghost);
}

// A block whose corner is in the origin, 40 x 20 x 10, looking down on it.
struct Tool : Opened {
    Tool() {
        if (!QTest::qWaitForWindowActive(&window))
            qWarning("the window did not become active");
        QVERIFY(project.waitForRebuild());
        look(StandardView::top, {20, 10, 10}, 80, false);
        view.setFocus();
    }
    PatternMode &mode() { return *window.findChild<PatternMode *>(); }
    PatternPanel &panel() { return mode().panel(); }
    const PreviewGhost &ghost() { return *mode().findChild<PreviewGhost *>(); }
    void start(const QString &tool) {
        window.tools().start(tool);
        QApplication::processEvents();
    }
    void select(const QString &body) {
        window.selection().set({Item{.body = body.toStdString(), .kind = Kind::body, .number = 0}});
        QApplication::processEvents();
    }
    void type(QLineEdit &line, const QString &text) {
        line.setFocus();
        line.selectAll();
        QTest::keyClicks(&line, text);
        QApplication::processEvents();
    }
    void choose(QComboBox &list, const QString &data) {
        list.setCurrentIndex(list.findData(data));
        QApplication::processEvents();
    }
    bool ok() {
        panel().findChild<QPushButton *>(u"patternOk"_s)->click();
        const bool built = project.waitForRebuild();
        QApplication::processEvents();
        return built;
    }
    bool hasStep(const QString &id) {
        for (const auto &part : project.parts())
            for (const auto &feature : part.features)
                if (feature.id == id)
                    return true;
        return false;
    }
};

} // namespace

// R-FEAT-018 TC-1 in the window: P, a click on the block, two directions of 3 and 2 make "3 by 2, 6 copies" (I1, E1, E2, E3, E6, A1).
void ViewportPatternTest::aGridSaysHowMany() {
    Tool on;
    QTest::keyClick(&on.view, Qt::Key_P); // I1
    QApplication::processEvents();
    QVERIFY(on.mode().isOn());
    QCOMPARE(*on.mode().hint(), u"Click the body to repeat"_s);
    on.click(on.seen({20, 10, 10}));
    QApplication::processEvents();
    QCOMPARE(on.mode().body(), u"extrude-1"_s);
    QVERIFY(on.panel().findChild<QWidget *>(u"SCR-MODEL-11.E1"_s)->findChild<QLabel *>()->text().endsWith(u"(body)"_s));
    QCOMPARE(on.panel().total(), u"3 copies"_s);
    const auto *kinds = on.panel().kinds().model(); // E2: Along path is grey and says why
    const auto path = kinds->index(on.panel().kinds().findData(u"path"_s), 0);
    QVERIFY(!(kinds->flags(path) & Qt::ItemIsEnabled));
    QCOMPARE(kinds->data(path, Qt::ToolTipRole).toString(), u"Along path comes in a later version; the API can do it already"_s);
    on.type(*on.panel().spacing(1).line(), u"50"_s);
    on.panel().secondDirection().setChecked(true); // E3: off until ticked
    on.type(*on.panel().spacing(2).line(), u"30"_s);
    QCOMPARE(on.panel().total(), u"3 by 2, 6 copies"_s); // A1
    QVERIFY(ready(on.ghost()));
    QVERIFY2(!on.ghost().isFailed(), qPrintable(on.ghost().reason()));
    const auto args = on.panel().arguments();
    QCOMPARE(args[u"count1"_s].toString(), u"3"_s);
    QCOMPARE(args[u"spacing2"_s].toString(), u"30"_s);
    QVERIFY(on.ok());
    QVERIFY(on.hasStep(u"pattern-1"_s));
    QCOMPARE(on.mode().said(), u"Pattern 1 added, 3 by 2, 6 copies"_s);
    QVERIFY(!on.mode().isOn());
}

// S1 and S2: a count of 0 says that the original goes too; a count of 1 is the original only. Fit evenly names its length (E6).
void ViewportPatternTest::countsOfNoneAndOne() {
    Tool on;
    on.select(u"extrude-1"_s);
    on.start(u"pattern"_s);
    QCOMPARE(on.mode().body(), u"extrude-1"_s); // what is selected is what is repeated
    on.type(*on.panel().count(1).line(), u"0"_s);
    QCOMPARE(on.panel().findChild<QLabel *>(u"patternTotal"_s)->text(), u"0 copies: the original goes too"_s);
    on.type(*on.panel().count(1).line(), u"1"_s);
    QCOMPARE(on.panel().total(), u"1 copy"_s); // S2: the original only
    on.panel().fit(1).setChecked(true);
    QApplication::processEvents();
    on.type(*on.panel().spacing(1).line(), u"100"_s);
    const auto args = on.panel().arguments();
    QVERIFY(args[u"fit1"_s].toBool());
    QCOMPARE(args[u"length1"_s].toString(), u"100"_s);
    QVERIFY(!args.contains(u"spacing1"_s));
}

// S4 and R-FEAT-018 C6: copies that are to be merged but do not touch stay apart, and the panel says so in amber.
void ViewportPatternTest::mergedCopiesThatStayApart() {
    Tool on;
    on.select(u"extrude-1"_s);
    on.start(u"pattern"_s);
    on.type(*on.panel().spacing(1).line(), u"50"_s);
    on.panel().merge().setChecked(true);
    QApplication::processEvents();
    QVERIFY(ready(on.ghost()));
    QVERIFY2(!on.ghost().isFailed(), qPrintable(on.ghost().reason()));
    QCOMPARE(on.panel().warning(), u"These bodies do not touch, so they stay separate."_s);
    QVERIFY(on.panel().isAcceptable());
    on.type(*on.panel().spacing(1).line(), u"30"_s); // they overlap now, and become one body
    QVERIFY(ready(on.ghost()));
    QCOMPARE(on.panel().warning(), QString());
}

// R-FEAT-019 C1, C4, C5 in the window: a mirror across the right plane moved by 60 mm; Keep linked is on until it is taken off (E8, E9).
void ViewportPatternTest::mirrorAcrossAPlane() {
    Tool on;
    on.select(u"extrude-1"_s);
    on.start(u"mirror"_s);
    QCOMPARE(on.panel().tool(), PatternPanel::Tool::Mirror);
    QVERIFY(on.panel().linked().isChecked()); // E9: on by default
    QVERIFY(on.panel().findChild<QWidget *>(u"SCR-MODEL-11.E8"_s)->isVisible());
    QVERIFY(!on.panel().findChild<QWidget *>(u"SCR-MODEL-11.E2"_s)->isVisible()); // no kind for a mirror
    auto &offset = *on.panel().findChild<QWidget *>(u"SCR-MODEL-11.E8"_s)->findChild<QDoubleSpinBox *>();
    offset.setValue(60);
    QApplication::processEvents();
    QVERIFY(ready(on.ghost()));
    QVERIFY2(!on.ghost().isFailed(), qPrintable(on.ghost().reason()));
    on.choose(on.panel().planes(), u"mid-x"_s);
    QCOMPARE(on.panel().arguments()[u"midPlane"_s].toObject()[u"axis"_s].toString(), u"x"_s);
    on.choose(on.panel().planes(), u"face"_s);
    QCOMPARE(*on.mode().hint(), u"Click the flat face to mirror across"_s);
    on.choose(on.panel().planes(), u"right"_s);
    on.panel().linked().setChecked(false);
    QVERIFY(on.ok());
    QVERIFY(on.hasStep(u"mirror-1"_s));
    QCOMPARE(on.mode().said(), u"Mirror 1 added"_s);
    // Without Keep linked the copy keeps its shape: a thicker block leaves it as it was (C5).
    QVERIFY(runCommand(on.project, "edit_extrude", R"({"feature":"extrude-1","distance":15})"));
    QVERIFY(on.project.waitForRebuild());
    QCOMPARE(highest(on.project, u"extrude-1"_s), 15.0f);
    QCOMPARE(highest(on.project, u"mirror-1"_s), 10.0f);
}

// R-FEAT-035 C2, C3 in the window: the first body clicked is kept, the second is cut from it (E10).
void ViewportPatternTest::combineCutsOneWithAnother() {
    Tool on;
    QVERIFY(runCommand(on.project, "add_extrude", R"({"part":"part-1","width":12,"depth":12,"distance":20})"));
    on.start(u"combine"_s);
    QCOMPARE(*on.mode().hint(), u"Click the body that is kept"_s);
    on.click(on.seen({30, 10, 10}));
    QApplication::processEvents();
    QCOMPARE(on.mode().body(), u"extrude-1"_s);
    on.click(on.seen({6, 6, 20}));
    QApplication::processEvents();
    QCOMPARE(on.mode().others(), QStringList{u"extrude-2"_s});
    on.click(on.seen({6, 6, 20})); // a second click takes it away
    QApplication::processEvents();
    QVERIFY(on.mode().others().isEmpty());
    on.click(on.seen({6, 6, 20}));
    QApplication::processEvents();
    QVERIFY(on.panel().findChild<QWidget *>(u"SCR-MODEL-11.E10"_s)->isVisible());
    on.choose(on.panel().operation(), u"cut"_s);
    QVERIFY(!on.panel().keep().isChecked());
    QVERIFY(ready(on.ghost()));
    QVERIFY2(!on.ghost().isFailed(), qPrintable(on.ghost().reason()));
    QVERIFY(on.ok());
    QVERIFY(on.hasStep(u"combine-1"_s));
}

// R-FEAT-020 TC-2: "Make this an idler end…" is grey on a plain box and says why (S5), and enabled on the mirror of a motor
// mount, where it asks for the slot length, 10 mm (E11).
void ViewportPatternTest::onlyAMirroredMotorMountBecomesAnIdlerEnd() {
    Tool on;
    QVERIFY(runCommand(on.project, "add_extrude", R"({"part":"part-1","width":42,"depth":42,"distance":5})"));
    const QByteArray face = R"({"feature":"extrude-2","path":"extrude-2/region(line-1,line-2,line-3,line-4)/end"})";
    QVERIFY(runCommand(on.project, "add_hole",
                       R"({"part":"part-1","face":)" + face + R"(,"kind":"simple","size":"custom","diameter":22,"through":true,)" +
                           R"("positions":[{"x":21,"y":21}]})"));
    QVERIFY(runCommand(on.project, "add_hole",
                       R"({"part":"part-1","face":)" + face + R"(,"kind":"simple","size":"custom","diameter":3.4,"through":true,)" +
                           R"("positions":[{"x":5.5,"y":5.5},{"x":36.5,"y":5.5},{"x":5.5,"y":36.5},{"x":36.5,"y":36.5}]})"));
    QVERIFY(runCommand(on.project, "add_mirror", R"({"part":"part-1","body":"extrude-2","plane":{"plane":"right","offset":100}})"));
    auto &item = on.mode().idlerItem();
    QCOMPARE(item.objectName(), u"SCR-MODEL-11.E11"_s);
    on.select(u"extrude-1"_s);
    QVERIFY(!item.isEnabled());
    QCOMPARE(item.toolTip(), u"Works on a copy of a motor mount"_s); // S5
    on.select(u"mirror-1"_s);
    QVERIFY2(item.isEnabled(), qPrintable(item.toolTip()));
    item.trigger();
    QApplication::processEvents();
    QVERIFY(on.mode().isOn());
    QCOMPARE(on.panel().tool(), PatternPanel::Tool::Idler);
    QCOMPARE(on.panel().slotLength().liveFormula(), u"10"_s);
    QVERIFY(on.ok());
    QVERIFY(on.hasStep(u"idler_end-1"_s));
}

QTEST_MAIN(ViewportPatternTest)
#include "viewport_pattern_test.moc"
