// The tool Test fit in the window (R-WOOD-011, R-WOOD-012, SCR-WOOD-04) and what the tool Joinery says when a joint does not fit
// (SCR-WOOD-03 S3): the places with their marks and their repair, the test that runs unasked, and the build order that is played.
#include "../core/timing.h"
#include "app_window.h"
#include "fit_notice.h"
#include "fit_places.h"
#include "fit_test.h"
#include "graphics.h"
#include "joinery_table.h"
#include "rack.h"
#include "render_image.h"
#include "renderer.h"
#include "selection.h"
#include "step_pictures.h"
#include "step_views.h"
#include "test_fit_mode.h"
#include "test_fit_panel.h"
#include "theme.h"
#include "tool_register.h"
#include "viewport.h"
#include "viewport_fixture.h"
#include "waiting.h"

#include <QElapsedTimer>
#include <QJsonDocument>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <cmath>

namespace {

using namespace Qt::StringLiterals;
using joinery_table::INCH;
using joinery_table::run;

// The rack of rack.h in a window.
struct Shop {
    QTemporaryDir folder;
    AppWindow app{{}, u"woodworking"_s};
    Project &project = app.project;
    StartWindow &window = app.window;

    Shop() {
        app.settings.setProfileFolder(folder.path());
        view().setWantsNoMotion([] { return false; });
    }
    Viewport &view() const { return *window.findChild<Viewport *>(); }
    TestFitMode &mode() const { return *window.findChild<TestFitMode *>(); }
    TestFitPanel &panel() const { return mode().panel(); }
    ExplodedView &exploded() const { return mode().exploded(); }
    FitNotice &notice() const { return *window.findChild<FitNotice *>(); }
    FitTest &test() const { return *window.findChild<FitTest *>(); }

    bool parts() const { return rack::parts(project); }
    bool joined() const { return rack::joints(project); }
    bool make(const QString &divider, double inches) const { return rack::make(project, divider, inches); }
    bool tested() const {
        return QTest::qWaitFor([this] { return test().isCurrent(); }, 20000);
    }
    bool open() const {
        window.tools().start(u"exploded_view"_s);
        settleLayout();
        return QTest::qWaitFor([this] { return mode().isCurrent() && test().isCurrent(); }, 20000);
    }
    // All steps with their settings, the order and where the bodies are.
    QByteArray model() const {
        QByteArray all = project.query(u"history"_s).value_or("?") + project.query(u"build_order"_s).value_or("?");
        for (int i = 1; i <= 5; ++i) {
            const auto id = u"extrude-%1"_s.arg(i);
            all += project.query(u"step_settings"_s, QJsonDocument(QJsonObject{{u"feature"_s, id}}).toJson()).value_or("?");
            const auto &box = view().bodies().find(id.toStdString())->bounds;
            for (const auto &at : {box.low, box.high})
                all += u"%1 %2 %3;"_s.arg(at.x).arg(at.y).arg(at.z).toUtf8();
        }
        return all;
    }
    QStringList order() const {
        QStringList names;
        for (const auto &step : exploded().steps())
            names << step.name;
        return names;
    }
    // How far the picture has moved a body from where the model has it.
    double moved(const QString &body) const {
        const auto &shown = view().scene().bodies();
        const auto found = shown.find(body.toStdString());
        const auto *real = view().bodies().find(body.toStdString());
        return found != shown.end() && real ? render::length(render::box_of(found->second).low - real->bounds.low) : -1;
    }
    // The part of the height or width of the view, whichever is larger, that a box takes.
    double fills(const render::Bounds &box) const {
        const QSizeF size = view().size();
        double left = 1e9, right = -1e9, high = 1e9, low = -1e9;
        for (const auto &corner : cornersOf(box)) {
            const auto at = view().place().camera.project(corner, {size.width(), size.height()}).at;
            left = std::min(left, at.x);
            right = std::max(right, at.x);
            high = std::min(high, at.y);
            low = std::max(low, at.y);
        }
        return std::max((right - left) / size.width(), (low - high) / size.height());
    }
};

} // namespace

class ViewportTestFitTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void says_what_it_needs_without_joints();
    void a_gap_is_listed_outlined_shown_and_repaired();
    void a_changed_joint_is_tested_without_asking();
    void a_length_from_a_parameter_says_so();
    void the_parts_go_together_one_a_second();
    void with_less_motion_the_parts_jump();
    void the_slider_pulls_them_apart_and_the_model_stays();
    void step_pictures_that_come_late_leave_the_parts_apart();
    void an_order_that_does_not_work_is_told_and_kept();
    void the_tool_leaves_everything_as_it_was();
};

VIEWPORT_INIT_TEST_CASE(ViewportTestFitTest)

// SCR-WOOD-04: S1, E5
void ViewportTestFitTest::says_what_it_needs_without_joints() {
    Shop shop;
    QVERIFY(shop.parts());
    QVERIFY(shop.open());
    QCOMPARE(shop.panel().headline(), u"Join two parts to test the fit"_s);
    QVERIFY(shop.panel().cards().isEmpty());
    QVERIFY(!shop.panel().controls().order().isVisible());
    QVERIFY(!shop.panel().controls().play().isVisible());
    const auto *print = shop.panel().findChild<QPushButton *>(u"SCR-WOOD-04.E5"_s);
    QVERIFY(print && !print->isEnabled());
    QCOMPARE(print->toolTip(), u"Join two parts first"_s);
}

// R-WOOD-011: TC-4 (C6, C7), C3, C5; SCR-WOOD-04: I1, I2
void ViewportTestFitTest::a_gap_is_listed_outlined_shown_and_repaired() {
    Shop shop;
    QVERIFY(shop.parts() && shop.joined());
    QVERIFY(shop.make(u"extrude-5"_s, 19.9375) && shop.tested());
    QVERIFY(shop.open());
    QCOMPARE(shop.panel().headline(), u"⚠ 1 place to look at"_s);
    QCOMPARE(shop.panel().cards().size(), 1);
    auto *card = shop.panel().cards()[0];
    const auto place = shop.test().places()[0];
    QCOMPARE(place.words(), u"Gap 1/16 in · Divider 3 in Top"_s);

    ViewColours colours;
    colours.ghostCheck = QColor(255, 160, 0);
    colours.ghostFailed = QColor(255, 0, 0);
    render::View seen;
    shop.mode().draw(seen, colours);
    QVERIFY(std::ranges::any_of(seen.layers, [](const auto &one) { return one.body && one.line.alpha == 1 && one.line.red == 1 && one.line.green > 0.5 && one.line.blue == 0; }));

    QVERIFY(shop.fills(place.bounds()) < 0.2);
    QTest::mouseClick(card, Qt::LeftButton, {}, {card->width() / 2, 6});
    QVERIFY2(shop.fills(place.bounds()) >= 0.2, qPrintable(QString::number(shop.fills(place.bounds()))));

    const auto before = shop.model();
    card->findChild<QPushButton *>(u"fixFit"_s)->click();
    QVERIFY(QTest::qWaitFor([&] { return shop.panel().headline() == u"✓ All joints fit"_s; }, 20000));
    QVERIFY(shop.panel().cards().isEmpty());
    render::View after;
    shop.mode().draw(after, colours);
    QVERIFY(after.layers.empty());
    QVERIFY(shop.model() != before && !before.contains('?'));
    shop.project.undo(); // one step
    QVERIFY(shop.project.waitForRebuild() && shop.tested());
    QCOMPARE(shop.model(), before);
}

// R-WOOD-011: TC-3 (C4) in the window; SCR-WOOD-03: S3, I5
void ViewportTestFitTest::a_changed_joint_is_tested_without_asking() {
    Shop shop;
    QVERIFY(shop.parts() && shop.joined() && shop.tested());
    QVERIFY(!shop.notice().told()->isVisible());
    QVERIFY(shop.make(u"extrude-5"_s, 19.9375));
    QVERIFY(QTest::qWaitFor([&] { return shop.notice().told()->isVisible(); }, 20000));
    QVERIFY(shop.window.tools().active().isEmpty()); // nobody opened the tool
    QCOMPARE(shop.notice().places().size(), 1);
    QVERIFY(shop.make(u"extrude-4"_s, 19.875) && shop.tested());
    settleLayout();
    QCOMPARE(shop.notice().places()[0].words(), u"Gap 1/8 in · Divider 2 in Top"_s);
    QCOMPARE(shop.notice().places().size(), 2); // the one before is still open

    auto *fix = shop.notice().told()->findChild<QPushButton *>(u"fixFit"_s);
    QVERIFY(fix && fix->isVisible());
    fix->click();
    QVERIFY(QTest::qWaitFor([&] { return shop.test().isCurrent() && shop.test().places().size() == 1; }, 20000));
    settleLayout();
    fix = shop.notice().told()->findChild<QPushButton *>(u"fixFit"_s);
    QVERIFY(fix && fix->isVisible());
    fix->click();
    QVERIFY(QTest::qWaitFor([&] { return !shop.notice().told()->isVisible(); }, 20000));
    QVERIFY(shop.tested() && shop.test().places().isEmpty());

    // "Show" goes to the tool, with the view at the place.
    QVERIFY(shop.make(u"extrude-3"_s, 19.75));
    QVERIFY(QTest::qWaitFor([&] { return shop.notice().told()->isVisible(); }, 20000));
    const auto place = shop.notice().places()[0];
    shop.notice().told()->findChild<QPushButton *>(u"showFit"_s)->click();
    QCOMPARE(shop.window.tools().active(), u"exploded_view"_s);
    QVERIFY(shop.fills(place.bounds()) >= 0.2);
    QVERIFY(!shop.notice().told()->isVisible()); // the tool shows them all
}

// R-WOOD-011: C5
void ViewportTestFitTest::a_length_from_a_parameter_says_so() {
    Shop shop;
    QVERIFY(run(shop.project, u"add_parameter"_s, {{u"name"_s, u"divider_h"_s}, {u"formula"_s, u"19 15/16 in"_s}}));
    QVERIFY(shop.parts() && shop.joined());
    QVERIFY(run(shop.project, u"edit_extrude"_s, {{u"feature"_s, u"extrude-5"_s}, {u"distance"_s, u"divider_h"_s}}) && shop.project.waitForRebuild());
    QVERIFY(shop.tested() && shop.open());
    QCOMPARE(shop.panel().cards().size(), 1);
    auto *card = shop.panel().cards()[0];
    const auto before = shop.model();
    card->findChild<QPushButton *>(u"fixFit"_s)->click();
    const auto *problem = shop.panel().findChild<QLabel *>(u"testFitProblem"_s);
    QVERIFY(QTest::qWaitFor([&] { return problem->isVisible(); }, 20000));
    QVERIFY2(problem->text().contains(u"divider_h"_s), qPrintable(problem->text()));
    QCOMPARE(shop.model(), before);
}

// R-WOOD-012: TC-3 (C5, C6); SCR-WOOD-04: S3, I3
void ViewportTestFitTest::the_parts_go_together_one_a_second() {
    Shop shop;
    QVERIFY(shop.parts() && shop.joined() && shop.tested() && shop.open());
    QCOMPARE(shop.order(), (QStringList{u"Base"_s, u"Divider 1"_s, u"Divider 2"_s, u"Divider 3"_s, u"Top"_s}));
    const auto before = shop.model();
    QList<int> marked;
    bool isBetween = false;
    connect(&shop.exploded(), &ExplodedView::moved, &shop.exploded(), [&] {
        if (const int row = shop.panel().controls().order().currentRow(); shop.exploded().isPlaying() && row >= 0 && (marked.isEmpty() || marked.last() != row))
            marked << row;
        const auto length = shop.moved(u"extrude-3"_s), full = render::length(shop.exploded().steps()[1].offset);
        isBetween = isBetween || (length > 0.1 * full && length < 0.9 * full);
    });
    QElapsedTimer clock;
    clock.start();
    QTest::keyClick(&shop.view(), Qt::Key_Space);
    QVERIFY(shop.exploded().isPlaying());
    QVERIFY(shop.panel().controls().play().text().contains(u"Pause"_s));
    QVERIFY(QTest::qWaitFor([&] { return !shop.exploded().isPlaying(); }, 20000));
    const auto took = clock.elapsed();
    QVERIFY2(took >= 4500, qPrintable(QString::number(took)));
    QVERIFY2(took <= 5500 * timing::slower(), qPrintable(QString::number(took)));
    QCOMPARE(marked, (QList<int>{0, 1, 2, 3, 4}));
    QVERIFY(isBetween);
    QVERIFY(shop.exploded().isTogether());

    QTest::keyClick(&shop.view(), Qt::Key_Left); // the top comes off again
    QVERIFY(QTest::qWaitFor([&] { return !shop.exploded().isMoving(); }, 20000));
    QVERIFY(shop.moved(u"extrude-2"_s) > 100);
    QCOMPARE(shop.moved(u"extrude-5"_s), 0.0);
    QCOMPARE(shop.panel().controls().order().currentRow(), 3);
    QCOMPARE(shop.model(), before);

    // Space stops in the middle, and goes on from there.
    QTest::keyClick(&shop.view(), Qt::Key_Space);
    QVERIFY(shop.exploded().isPlaying());
    QTest::keyClick(&shop.view(), Qt::Key_Space);
    QVERIFY(!shop.exploded().isPlaying());
    QVERIFY(!shop.exploded().isTogether());
}

// R-WOOD-012: TC-3 (C5); SCR-WOOD-04: A1
void ViewportTestFitTest::with_less_motion_the_parts_jump() {
    Shop shop;
    shop.view().setWantsNoMotion([] { return true; });
    QVERIFY(shop.parts() && shop.joined() && shop.tested() && shop.open());
    const auto before = shop.model();
    const auto &steps = shop.exploded().steps();
    int between = 0;
    connect(&shop.exploded(), &ExplodedView::moved, &shop.exploded(), [&] {
        for (const auto &step : steps)
            if (const auto length = shop.moved(step.body), full = render::length(step.offset); length > 1e-3 && std::abs(length - full) > 1e-3)
                ++between;
    });
    QElapsedTimer clock;
    clock.start();
    QTest::keyClick(&shop.view(), Qt::Key_Space);
    QVERIFY(QTest::qWaitFor([&] { return !shop.exploded().isPlaying(); }, 20000));
    QVERIFY2(clock.elapsed() >= 4500, qPrintable(QString::number(clock.elapsed()))); // the steps can still be followed
    QTest::keyClick(&shop.view(), Qt::Key_Left);
    QVERIFY(!shop.exploded().isMoving()); // at once
    QVERIFY(shop.moved(u"extrude-2"_s) > 100);
    QCOMPARE(between, 0);
    QCOMPARE(shop.model(), before);
}

// R-WOOD-012: C2, C6; SCR-WOOD-04: E4
void ViewportTestFitTest::the_slider_pulls_them_apart_and_the_model_stays() {
    Shop shop;
    QVERIFY(shop.parts() && shop.joined() && shop.tested() && shop.open());
    const auto before = shop.model();
    auto &slider = shop.panel().controls().slider();
    slider.setValue(slider.maximum());
    settleLayout();
    // Half of the longest side of the model, 30 in, and none overlaps another.
    QVERIFY2(std::abs(shop.moved(u"extrude-3"_s) - 15 * INCH) < 1, qPrintable(QString::number(shop.moved(u"extrude-3"_s))));
    QVERIFY(shop.moved(u"extrude-2"_s) > shop.moved(u"extrude-3"_s) + 1);
    slider.setValue(slider.maximum() / 2);
    QVERIFY(std::abs(shop.moved(u"extrude-3"_s) - 7.5 * INCH) < 1);
    slider.setFocus();
    QTest::keyClick(&slider, Qt::Key_Space);
    QVERIFY(shop.exploded().isPlaying());
    shop.exploded().together();
    QCOMPARE(slider.value(), 0);
    QCOMPARE(shop.moved(u"extrude-3"_s), 0.0);
    QCOMPARE(shop.model(), before);
}

// R-WOOD-012 C2: the pictures of the history are read beside the window, on a busy computer long after the slider was moved (#368).
void ViewportTestFitTest::step_pictures_that_come_late_leave_the_parts_apart() {
    Shop shop;
    QVERIFY(shop.parts() && shop.joined() && shop.tested() && shop.open());
    auto &slider = shop.panel().controls().slider();
    slider.setValue(slider.maximum() / 2);
    const auto apart = [&shop] { return std::abs(shop.moved(u"extrude-3"_s) - 7.5 * INCH) < 1; };
    QVERIFY(apart());
    auto &pictures = shop.window.findChild<StepViews *>()->pictures();
    QSignalSpy came(&pictures, &StepPictures::shapesChanged);
    pictures.showPart(u"part-1"_s);
    pictures.showPart(u"part-2"_s);
    QVERIFY(QTest::qWaitFor([&] { return !pictures.isReading(); }, 20000));
    QVERIFY(!came.isEmpty());
    QVERIFY2(apart(), qPrintable(QString::number(shop.moved(u"extrude-3"_s))));
}

// R-WOOD-012: C3, C4, C6
void ViewportTestFitTest::an_order_that_does_not_work_is_told_and_kept() {
    Shop shop;
    QVERIFY(shop.parts() && shop.joined() && shop.tested() && shop.open());
    auto &order = shop.panel().controls().order();
    order.setCurrentRow(4);
    order.setFocus();
    QTest::keyClick(&order, Qt::Key_Up, Qt::AltModifier); // the top goes on before the last divider
    const QStringList wanted{u"Base"_s, u"Divider 1"_s, u"Divider 2"_s, u"Top"_s, u"Divider 3"_s};
    QVERIFY(QTest::qWaitFor([&] { return shop.mode().isCurrent() && shop.order() == wanted; }, 20000));
    QCOMPARE(shop.exploded().steps()[4].warning, u"Divider 3 does not go in: Base and Top are in the way."_s);
    const auto *blocked = shop.panel().findChild<QLabel *>(u"buildOrderBlocked"_s);
    QVERIFY(blocked && blocked->isVisible());
    QVERIFY2(blocked->text().contains(u"Base and Top"_s), qPrintable(blocked->text()));
    shop.project.undo();
    QVERIFY(QTest::qWaitFor([&] { return shop.mode().isCurrent() && shop.order().last() == u"Top"_s; }, 20000));
    QVERIFY(!blocked->isVisible());

    // The same by dragging: the list says from where to where.
    emit order.rowMoved(4, 3);
    QVERIFY(QTest::qWaitFor([&] { return shop.mode().isCurrent() && shop.order() == wanted; }, 20000));
}

// SCR-WOOD-04: the tool shows, and takes away what it showed
void ViewportTestFitTest::the_tool_leaves_everything_as_it_was() {
    Shop shop;
    QVERIFY(shop.parts() && shop.joined() && shop.tested());
    const auto before = shop.view().place();
    const auto model = shop.model();
    QVERIFY(shop.open());
    auto &slider = shop.panel().controls().slider();
    slider.setValue(slider.maximum());
    QVERIFY(shop.moved(u"extrude-2"_s) > 1);
    QTest::keyClick(&shop.view(), Qt::Key_Escape);
    QVERIFY(shop.window.tools().active().isEmpty());
    QVERIFY(!shop.panel().isVisible());
    QCOMPARE(shop.moved(u"extrude-2"_s), 0.0);
    const auto one = shop.view().place().camera.project({0, 0, 0}, {800, 600}).at, other = before.camera.project({0, 0, 0}, {800, 600}).at;
    QVERIFY(std::abs(one.x - other.x) < 0.01 && std::abs(one.y - other.y) < 0.01);
    QCOMPARE(shop.model(), model);
}

QTEST_MAIN(ViewportTestFitTest)
#include "viewport_test_fit_test.moc"
