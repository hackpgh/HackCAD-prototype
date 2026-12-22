// The Split tool in the window: R-FEAT-021 C1, C6, C7, R-FEAT-022 C1, C2, C4, R-FEAT-034 C1, SCR-MODEL-10 E2 to E9, S1, I1, I3, A1.
#include "viewport_fixture.h"

#include "preview_ghost.h"
#include "print_scenes.h"
#include "selection.h"
#include "split_mode.h"
#include "split_panel.h"
#include "tool_register.h"
#include "value_field.h"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QElapsedTimer>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>

using namespace Qt::StringLiterals;

class ViewportSplitTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void splitsABlockThroughTheMiddleWithPins();
    void aPlaneThatMissesTheBodyIsRed();
    void makesATwoPartEnclosureAsOneGroup();
    void aLipJoinsTwoBodiesClickedInTurn();
};

VIEWPORT_INIT_TEST_CASE(ViewportSplitTest)

namespace {

bool answered(const PreviewGhost &ghost) { return ghost.isCurrent() && (ghost.body() || ghost.isFailed()); }

bool ready(const PreviewGhost &ghost, int within = 20000) {
    QElapsedTimer clock;
    clock.start();
    while (!answered(ghost) && clock.elapsed() < within)
        QTest::qWait(5);
    return answered(ghost);
}

// A block 40 x 20 x 10 whose corner is in the origin, selected (I1), with Split on.
struct Tool : Opened {
    Tool() {
        if (!QTest::qWaitForWindowActive(&window))
            qWarning("the window did not become active");
        QVERIFY(project.waitForRebuild());
        look(StandardView::top, {20, 10, 5}, 60, false);
        window.selection().set({render::Item{.body = "extrude-1", .kind = render::Kind::body, .number = 0}});
        window.tools().start(u"split"_s);
        QApplication::processEvents();
    }
    SplitMode &mode() { return *window.findChild<SplitMode *>(); }
    SplitPanel &panel() { return mode().panel(); }
    const PreviewGhost &ghost() { return *mode().findChild<PreviewGhost *>(); }
    template <typename Widget> Widget &part(const char *clause) {
        auto *row = panel().findChild<QWidget *>(QLatin1StringView(clause));
        if (!row)
            qFatal("no part %s", clause);
        return *row->findChild<Widget *>();
    }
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
        panel().findChild<QPushButton *>(u"splitOk"_s)->click();
        QVERIFY(project.waitForRebuild());
        QApplication::processEvents();
    }
};

} // namespace

// E2 to E5, R-FEAT-021 C1, A1: the cut starts in the middle of the selected body, with 3 pins and the printer's slip fit, and the
// split leaves two bodies.
void ViewportSplitTest::splitsABlockThroughTheMiddleWithPins() {
    Tool on;
    QVERIFY(on.mode().isOn());
    QCOMPARE(on.mode().body(), u"extrude-1"_s);
    QCOMPARE(on.panel().kind(), u"split"_s);
    QCOMPARE(on.part<QComboBox>("SCR-MODEL-10.E2").currentData().toString(), u"right"_s);
    QCOMPARE(on.panel().offsetField().formula(), u"20"_s); // the middle of the block, 40 long
    QCOMPARE(on.part<QComboBox>("SCR-MODEL-10.E3").currentData().toString(), u"pins"_s);
    QCOMPARE(on.part<QSpinBox>("SCR-MODEL-10.E4").value(), 3);
    QCOMPARE(on.part<QDoubleSpinBox>("SCR-MODEL-10.E5").value(), 0.0); // the printer's slip fit (C6)
    QCOMPARE(on.part<QDoubleSpinBox>("SCR-MODEL-10.E5").text(), u"Slip fit of the printer"_s);
    QVERIFY(ready(on.ghost()));
    QVERIFY2(!on.ghost().isFailed(), qPrintable(on.ghost().reason()));

    auto &join = on.part<QComboBox>("SCR-MODEL-10.E3");
    join.setCurrentIndex(join.findData(u"bosses"_s));
    QApplication::processEvents();
    QCOMPARE(on.part<QSpinBox>("SCR-MODEL-10.E4").value(), 2);
    QCOMPARE(on.panel().arguments()[u"screw"_s].toString(), u"M2"_s);
    join.setCurrentIndex(join.findData(u"pins"_s));
    QApplication::processEvents();

    const auto before = on.project.bodies().size();
    on.ok();
    QVERIFY(on.hasStep(u"split-1"_s));
    QVERIFY(!on.mode().isOn());
    QCOMPARE(on.project.bodies().size(), before + 1);
    QVERIFY2(on.mode().said().endsWith(u"the body is in two halves"_s), qPrintable(on.mode().said())); // A1
}

// S1, R-FEAT-021 C7: a cut beyond the body is red, says why, and OK is off.
void ViewportSplitTest::aPlaneThatMissesTheBodyIsRed() {
    Tool on;
    QVERIFY(ready(on.ghost()));
    on.type(*on.panel().offsetField().line(), u"95"_s);
    QVERIFY(ready(on.ghost()));
    QVERIFY(on.ghost().isFailed());
    QVERIFY2(on.ghost().reason().contains(u"The plane does not cross this body"_s), qPrintable(on.ghost().reason()));
    QVERIFY(!on.panel().isAcceptable());
    QVERIFY(!on.hasStep(u"split-1"_s));
}

// E6 to E8, I3, R-FEAT-022 C1, C2, C4: a two-part enclosure is a shell, a split at the height and a lip on the back shell, added at once.
void ViewportSplitTest::makesATwoPartEnclosureAsOneGroup() {
    Tool on;
    auto &make = *on.panel().findChild<QComboBox *>(u"splitMake"_s);
    make.setCurrentIndex(make.findData(u"enclosure"_s));
    QApplication::processEvents();
    QVERIFY(!on.part<QComboBox>("SCR-MODEL-10.E2").isVisibleTo(&on.panel()));
    QCOMPARE(on.panel().wallField().formula(), u"2"_s);
    QCOMPARE(on.panel().heightField().formula(), u"5"_s); // half way up the block, 10 high
    QCOMPARE(on.part<QComboBox>("SCR-MODEL-10.E8").currentData().toString(), u"back"_s);
    QCOMPARE(on.panel().commandType(), u"add_enclosure"_s);
    QVERIFY(ready(on.ghost()));
    on.ok();
    for (const auto *step : {"shell-1", "split-1", "lip-1"})
        QVERIFY2(on.hasStep(QString::fromLatin1(step)), step);
    QCOMPARE(on.mode().said(), u"Two-part enclosure added: Front shell and Back shell"_s);

    // E9: a lip tool for a split that is there; its split is offered.
    on.window.tools().start(u"split"_s);
    QApplication::processEvents();
    make.setCurrentIndex(make.findData(u"lip"_s));
    QApplication::processEvents();
    QCOMPARE(on.part<QComboBox>("SCR-MODEL-10.E9").currentData().toString(), u"split-1"_s);
    QVERIFY(!on.panel().heightField().line()->isVisibleTo(&on.panel()));
    on.window.tools().endActive();
}

// E9, R-FEAT-034 C1: a lip between two halves made by hand: the first body clicked gets the lip, the second the groove.
void ViewportSplitTest::aLipJoinsTwoBodiesClickedInTurn() {
    Opened on("");
    if (!QTest::qWaitForWindowActive(&on.window))
        qWarning("the window did not become active");
    QVERIFY(print_scenes::twoHalves(on.project));
    QVERIFY(on.project.waitForRebuild());
    on.look(StandardView::front, {50, 30, 13}, 60, false);
    on.window.selection().set({});
    on.window.tools().start(u"split"_s);
    QApplication::processEvents();
    auto &mode = *on.window.findChild<SplitMode *>();
    auto &panel = mode.panel();
    auto &make = *panel.findChild<QComboBox *>(u"splitMake"_s);
    make.setCurrentIndex(make.findData(u"lip"_s));
    QApplication::processEvents();
    auto &split = *panel.findChild<QWidget *>(u"SCR-MODEL-10.E9"_s)->findChild<QComboBox *>();
    split.setCurrentIndex(split.count() - 1); // there is no split: two bodies is the only choice
    QApplication::processEvents();
    QVERIFY(panel.betweenBodies());
    QCOMPARE(mode.hint().value_or(QString()), u"Click the body that gets the lip"_s);
    on.click(on.seen({50, 0, 5}));  // the front of the lower half
    on.click(on.seen({50, 0, 20})); // the front of the upper half
    QApplication::processEvents();
    QCOMPARE(mode.lipBodies()[0], u"extrude-1"_s);
    QCOMPARE(mode.lipBodies()[1], u"extrude-2"_s);
    QVERIFY(!mode.hintIsNeeded());
    QVERIFY(ready(*mode.findChild<PreviewGhost *>()));
    QVERIFY2(!mode.findChild<PreviewGhost *>()->isFailed(), qPrintable(mode.findChild<PreviewGhost *>()->reason()));
    panel.findChild<QPushButton *>(u"splitOk"_s)->click();
    QVERIFY(on.project.waitForRebuild());
    QApplication::processEvents();
    QVERIFY2(mode.said().endsWith(u"the lip on one body, the groove in the other"_s), qPrintable(mode.said())); // A1
}

QTEST_MAIN(ViewportSplitTest)
#include "viewport_split_test.moc"
