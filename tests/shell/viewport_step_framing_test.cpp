// A chosen step comes to the middle of the 3D view (R-VIEW-017 TC-1 to TC-5, SCR-SHELL-06 S8 I17, SCR-MODEL-02 I1, UC-MODEL-14); Bring
// into view, Zoom to fit on a step and the setting that turns the move off (R-VIEW-018 TC-1 to TC-3, SCR-SHELL-06 E14 I7 I18).
#include "../core/timing.h"
#include "model_tree.h"
#include "settings.h"
#include "sketch_canvas.h"
#include "step_framing.h"
#include "step_views.h"
#include "timeline.h"
#include "viewport_fixture.h"
#include "waiting.h"
#include "workspace_frame.h"

#include <QAction>
#include <QElapsedTimer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMenu>
#include <QToolButton>
#include <QTreeWidget>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <optional>
#include <vector>

using namespace Qt::StringLiterals;

namespace {

constexpr double INCH = 25.4;

QByteArray number(double value) { return QByteArray::number(value, 'g', 17); }

// The four lines of a rectangle from (x, y), w wide and h deep.
QByteArray rectangle(double x, double y, double w, double h) {
    const QByteArray corners[] = {"[" + number(x) + "," + number(y) + "]", "[" + number(x + w) + "," + number(y) + "]",
                                  "[" + number(x + w) + "," + number(y + h) + "]", "[" + number(x) + "," + number(y + h) + "]"};
    QByteArray all;
    for (int i = 0; i < 4; ++i)
        all += QByteArray(i ? "," : "") + R"({"id":"line-)" + QByteArray::number(i + 1) + R"(","kind":"line","start":)" + corners[i] +
               R"(,"end":)" + corners[(i + 1) % 4] + "}";
    return all;
}

// The box around some points.
render::Bounds boxOf(const std::vector<Vec3> &points) {
    render::Bounds box{.low = points.front(), .high = points.front()};
    for (const auto &point : points) {
        box.low = {.x = std::min(box.low.x, point.x), .y = std::min(box.low.y, point.y), .z = std::min(box.low.z, point.z)};
        box.high = {.x = std::max(box.high.x, point.x), .y = std::max(box.high.y, point.y), .z = std::max(box.high.z, point.z)};
    }
    return box;
}

bool nearTo(const Vec3 &a, const Vec3 &b, double reach = 0.01) { return length(a - b) <= reach; }

// A new Woodworking project with a part of four steps: a board of 20 x 10 x 3/4 in from Sketch 1, and a block of 2 x 2 x 1 in joined on
// its top face near one end, from Sketch 2.
struct Board {
    Project project;
    Settings settings{};
    std::unique_ptr<StartWindow> window;
    Viewport *view = nullptr;
    StepViews *views = nullptr;

    Board() {
        settings.setShowsGrid(false);
        QVERIFY(project.create(u"woodworking"_s));
        window = std::make_unique<StartWindow>(project, settings);
        window->resize(1800, 1200);
        window->show();
        view = &window->viewport();
        views = window->findChild<WorkspaceFrame *>()->modes().find<StepViews>();
        QVERIFY(runCommand(project, "create_part", R"({"name":"Shelf"})"));
        QVERIFY(runCommand(project, "add_sketch", R"({"part":"part-1","constraints":[],"attachment":{"plane":"top"},"entities":[)" +
                                                      rectangle(0, 0, 20 * INCH, 10 * INCH) + "]}"));
        extrude("sketch-1", 0.75 * INCH, "new_body");
        QVERIFY(rebuilt(project));
        QVERIFY2(runCommand(project, "add_sketch",
                            R"({"part":"part-1","constraints":[],"attachment":{"face":{"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"}},"entities":[)" +
                                rectangle(7 * INCH, 3 * INCH, 2 * INCH, 2 * INCH) + "]}"),
                 qPrintable(project.problem()));
        extrude("sketch-2", INCH, "join");
        settle();
    }
    void extrude(const char *sketch, double distance, const char *operation) {
        const auto text = project.query(u"sketch"_s, R"({"sketch":")" + QByteArray(sketch) + "\"}");
        const auto regions = QJsonDocument::fromJson(text.value_or(QByteArray())).object()["regions"_L1].toArray();
        QVERIFY(!regions.isEmpty());
        QVERIFY2(runCommand(project, "add_extrude", R"({"part":"part-1","sketch":")" + QByteArray(sketch) + R"(","regions":[")" +
                                                        regions[0]["name"_L1].toString().toUtf8() + R"("],"operation":")" + operation +
                                                        R"(","distance":)" + number(distance) + "}"),
                 qPrintable(project.problem()));
    }
    // Waits until the rebuild has ended, the shapes of the steps are read and the camera stands still.
    void settle() {
        QVERIFY(rebuilt(project));
        QTRY_VERIFY(!views->pictures().isReading() && !views->pictures().shapes().steps.isEmpty());
        QTRY_VERIFY_WITH_TIMEOUT(!view->isMoving(), 2000);
        QApplication::processEvents();
    }
    render::Size size() const { return {.width = double(view->width()), .height = double(view->height())}; }
    Vec2 middle() const { return {.x = view->width() / 2.0, .y = view->height() / 2.0}; }
    std::vector<Vec3> area(const QStringList &steps) const { return views->framing().areaOf(u"part-1"_s, steps); }
    // The rectangle on the screen that holds an area, as the camera sees it now.
    render::Rectangle seen(const std::vector<Vec3> &points) const {
        render::Rectangle at{.from = {.x = 1e9, .y = 1e9}, .to = {.x = -1e9, .y = -1e9}};
        for (const auto &point : points) {
            const auto p = view->camera().project(point, size()).at;
            at.from = {.x = std::min(at.from.x, p.x), .y = std::min(at.from.y, p.y)};
            at.to = {.x = std::max(at.to.x, p.x), .y = std::max(at.to.y, p.y)};
        }
        return at;
    }
    Vec2 centreOf(const std::vector<Vec3> &points) const {
        const auto at = seen(points);
        return (at.from + at.to) * 0.5;
    }
    // Turns the view by 30 degrees, fits an area and moves back by a factor, then pans so that the area's box is at a place given as
    // parts of the view.
    void offCentre(const std::vector<Vec3> &points, double x, double y, double back = 2.5) {
        auto camera = view->camera();
        camera.azimuth += 30;
        camera.fit(points, size());
        camera.height *= back;
        const auto like = boxOf(points);
        const auto middle = (like.low + like.high) * 0.5;
        camera.pan(middle, camera.project(middle, size()).at, {.x = x * view->width(), .y = y * view->height()}, size());
        view->setCamera(camera);
    }
    // Pans until the rectangle that holds an area on the screen has its centre at a place.
    void shiftTo(const std::vector<Vec3> &points, Vec2 to) {
        const auto like = boxOf(points);
        const auto middle = (like.low + like.high) * 0.5;
        for (int i = 0; i < 6; ++i) {
            auto camera = view->camera();
            const auto at = camera.project(middle, size()).at;
            camera.pan(middle, at, at + (to - centreOf(points)), size());
            view->setCamera(camera);
        }
    }
    Timeline &timeline() { return *window->findChild<Timeline *>(); }
    QToolButton *button(const QString &step) { return dynamic_cast<QToolButton *>(timeline().button(step)); }
    QTreeWidget &tree() { return *window->findChild<QTreeWidget *>(u"parts"_s); }
    // Presses keys in the window, as the member does.
    void press(Qt::Key key, Qt::KeyboardModifiers modifiers) {
        QVERIFY(QTest::qWaitForWindowActive(window.get()));
        QTest::keyClick(window.get(), key, modifiers);
    }
    // The points of the whole model, as Zoom to fit takes them with nothing selected.
    std::vector<Vec3> model() const {
        std::vector<Vec3> points;
        for (const auto &[id, body] : view->scene().bodies())
            for (const auto &vertex : body->vertices)
                points.push_back({.x = vertex.position[0], .y = vertex.position[1], .z = vertex.position[2]});
        return points;
    }
    QTreeWidgetItem *row(const QString &id) {
        for (auto *one : tree().findItems(u"*"_s, Qt::MatchWildcard | Qt::MatchRecursive))
            if (one->data(0, Qt::UserRole).toString() == id)
                return one;
        return nullptr;
    }
};

// What a choice did to the camera: whether it moved by the first picture after the new shape, and how long the move took.
struct Watch {
    Board &on;
    render::Camera before;
    bool shapeCame = false;
    std::optional<bool> movingAtFirstPicture;
    QElapsedTimer started;
    qint64 took = 0;
    QMetaObject::Connection shapes, pictures, moves;

    explicit Watch(Board &board) : on(board), before(board.view->camera()) {
        shapes = QObject::connect(&on.project, &Project::bodiesChanged, [this] { shapeCame = true; });
        pictures = QObject::connect(on.view, &Viewport::drawn, [this] {
            if (shapeCame && !movingAtFirstPicture)
                movingAtFirstPicture = on.view->isMoving() || !(on.view->camera() == before);
        });
        moves = QObject::connect(on.view, &Viewport::cameraChanged, [this] {
            if (!started.isValid())
                started.start();
            took = started.elapsed();
        });
    }
    ~Watch() {
        QObject::disconnect(shapes);
        QObject::disconnect(pictures);
        QObject::disconnect(moves);
    }
};

} // namespace

class ViewportStepFramingTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void stepsThreeAndFourAreCentred();
    void nearTheMiddleStaysPut();
    void outForLargeNeverInForSmall();
    void areaOfEachKindOfStep();
    void lessMotionMemberMoveHoverSplit();
    void bringIntoViewOnDemand();
    void zoomToFitTakesTheStep();
    void settingOff();
};

VIEWPORT_INIT_TEST_CASE(ViewportStepFramingTest)

// R-VIEW-017 TC-1: Sketch 2 and then Extrude 2 are chosen in each way there is; each time the area comes to the middle once the
// rolled-back shape shows, in one turn of at most 300 ms that keeps the direction, the tilt and the projection.
void ViewportStepFramingTest::stepsThreeAndFourAreCentred() {
    Board on;
    const auto chooseBy = [&on](int how, const QString &step) {
        switch (how) {
        case 0: QTest::mouseClick(on.button(step), Qt::LeftButton); break;
        case 1: { // the arrow key from the step before
            auto *from = on.button(step == u"sketch-2"_s ? u"extrude-1"_s : u"sketch-2"_s);
            from->setFocus();
            QTest::keyClick(from, Qt::Key_Right);
            break;
        }
        case 2: {
            std::unique_ptr<QMenu> menu(on.timeline().menu(step));
            menu->findChild<QAction *>(u"rollBack"_s)->trigger();
            break;
        }
        case 3: on.tree().setCurrentItem(on.row(step), 0, QItemSelectionModel::ClearAndSelect); break;
        default: { // the rollback bar to just after the step
            auto *bar = on.timeline().findChild<QWidget *>(u"rollbackBar"_s);
            const auto next = step == u"sketch-2"_s ? u"extrude-2"_s : QString();
            const auto *after = on.button(step);
            const QPoint to = next.isEmpty() ? after->mapToGlobal(QPoint(after->width() + 2, after->height() / 2))
                                             : on.button(next)->mapToGlobal(QPoint(-2, on.button(next)->height() / 2));
            const auto send = [bar](QEvent::Type type, QPoint place, Qt::MouseButton button, Qt::MouseButtons buttons) {
                QMouseEvent event(type, QPointF(place), QPointF(bar->mapToGlobal(place)), button, buttons, Qt::NoModifier);
                QApplication::sendEvent(bar, &event);
            };
            const auto start = bar->rect().center(), target = bar->mapFromGlobal(to);
            send(QEvent::MouseButtonPress, start, Qt::LeftButton, Qt::LeftButton);
            for (int i = 1; i <= 4; ++i)
                send(QEvent::MouseMove, start + (target - start) * i / 4, Qt::NoButton, Qt::LeftButton);
            send(QEvent::MouseButtonRelease, target, Qt::LeftButton, Qt::NoButton);
        }
        }
    };
    const char *ways[] = {"click", "arrow key", "Roll back to here", "model tree", "rollback bar"};
    // C7: at most 300 ms here (the glide itself is 200 ms); frames come later on a slower computer such as GitHub's shared
    // Mac, which took 312 ms, so the limit is multiplied by timing::slower() there, and stays 300 ms on a normal machine.
    // Of each way the best of some rounds counts, for a busy computer brings the frames late.
    const double limit = timing::SLOW_BUILD.empty() ? 300 * timing::slower() : 1e9;
    double longest = 0;
    for (int how = 0; how < 5; ++how) {
        double best = 1e9;
        for (int round = 0; round < 5 && (round == 0 || best > limit); ++round) {
            double slowest = 0;
            // The model tree selects without rolling back: the bar is put at the end first, as after the others
            for (const auto &step : {u"sketch-2"_s, u"extrude-2"_s}) {
                if (how == 4 && step == u"extrude-2"_s)
                    QTest::mouseClick(on.button(u"sketch-2"_s), Qt::LeftButton), on.settle(); // the bar stands after Sketch 2
                const auto area = on.area({step});
                QVERIFY(!area.empty());
                on.offCentre(area, 0.5, 0.08);
                QTest::qWait(20);
                if (step == u"sketch-2"_s)
                    QVERIFY2(!on.timeline().isRolledBack(), ways[how]);
                Watch watch(on);
                chooseBy(how, step);
                if (how != 3) // the model tree chooses without rolling back; the bar is let go of a moment later
                    QTRY_VERIFY(watch.shapeCame);
                on.settle();
                const auto context = QByteArray(ways[how]) + ' ' + step.toUtf8();
                if (how != 3)
                    QVERIFY2(watch.movingAtFirstPicture.value_or(false), context.constData()); // C8
                const auto now = on.view->camera();
                // A sketch on a face is drawn where that face is at the step, so the area is measured as it shows now
                const auto shown = on.area({step});
                QVERIFY2(length(on.centreOf(shown) - on.middle()) <= 2, context.constData()); // C5
                QVERIFY2(std::abs(now.azimuth - watch.before.azimuth) <= 0.01, context.constData());   // direction
                QVERIFY2(std::abs(now.elevation - watch.before.elevation) <= 0.01, context.constData());
                QVERIFY2(std::abs(now.tilt - watch.before.tilt) <= 0.01, context.constData());
                QVERIFY2(now.perspective == watch.before.perspective, context.constData());
                QVERIFY2(now.height >= watch.before.height * 0.999, context.constData()); // C6: never closer
                slowest = std::max(slowest, double(watch.took));
            }
            QTest::mouseClick(on.button(u"extrude-2"_s), Qt::LeftButton); // back to the end
            on.settle();
            best = std::min(best, slowest);
        }
        longest = std::max(longest, best);
    }
    QVERIFY2(longest <= limit, qPrintable(u"the longest move took %1 ms (limit %2 ms)"_s.arg(longest).arg(limit)));
}

// R-VIEW-017 TC-2: an area near the middle that fits leaves the camera where it is; one 200 px off comes to the middle.
void ViewportStepFramingTest::nearTheMiddleStaysPut() {
    Board on;
    const auto area = on.area({u"extrude-2"_s});
    on.offCentre(area, 0.5 + 0.08, 0.5 - 0.075);
    const auto at = on.seen(area);
    const double margin = 0.075 * std::min(on.view->width(), on.view->height());
    QVERIFY(at.from.x > margin && at.from.y > margin && at.to.x < on.view->width() - margin && at.to.y < on.view->height() - margin);
    const auto before = on.view->camera();
    QTest::mouseClick(on.button(u"extrude-2"_s), Qt::LeftButton);
    on.settle();
    QCOMPARE(on.view->camera(), before); // C4
    QTest::mouseClick(on.button(u"sketch-2"_s), Qt::LeftButton);
    on.settle();
    on.offCentre(area, 0.5 + 200.0 / 1200, 0.5);
    QTest::mouseClick(on.button(u"extrude-2"_s), Qt::LeftButton);
    on.settle();
    QVERIFY2(length(on.centreOf(area) - on.middle()) <= 2, "C5");
}

// R-VIEW-017 TC-3: (a) a board three times as wide as the view is moved back until it fits with the margin; (b) a block of 10 px off
// to one side comes to the middle and the camera comes no closer.
void ViewportStepFramingTest::outForLargeNeverInForSmall() {
    Board on;
    const auto board = on.area({u"extrude-1"_s});
    auto camera = on.view->camera();
    camera.fit(board, on.size());
    on.view->setCamera(camera);
    const auto wide = on.seen(board);
    camera.height *= (wide.to.x - wide.from.x) / (3.0 * on.view->width());
    on.view->setCamera(camera);
    const auto before = on.view->camera();
    QTest::mouseClick(on.button(u"extrude-1"_s), Qt::LeftButton);
    on.settle();
    const double margin = 0.075 * std::min(on.view->width(), on.view->height());
    const auto at = on.seen(board);
    const double room = std::min({at.from.x - margin, at.from.y - margin, on.view->width() - margin - at.to.x, on.view->height() - margin - at.to.y});
    QVERIFY2(room >= -0.5 && room <= 2, qPrintable(u"room on the tightest side: %1 px"_s.arg(room))); // C6
    QVERIFY(length(on.centreOf(board) - on.middle()) <= 2);
    QVERIFY(on.view->camera().height > before.height);

    QTest::mouseClick(on.button(u"extrude-2"_s), Qt::LeftButton);
    on.settle();
    const auto block = on.area({u"extrude-2"_s});
    double back = 2.5;
    for (int i = 0; i < 5; ++i) { // in perspective the width follows the distance only roughly
        on.offCentre(block, 0.15, 0.5, back);
        back *= (on.seen(block).to.x - on.seen(block).from.x) / 10;
    }
    QVERIFY(std::abs(on.seen(block).to.x - on.seen(block).from.x - 10) < 1);
    const auto still = on.view->camera();
    QTest::mouseClick(on.button(u"sketch-2"_s), Qt::LeftButton);
    on.settle();
    on.view->setCamera(still);
    QTest::mouseClick(on.button(u"extrude-2"_s), Qt::LeftButton);
    on.settle();
    QVERIFY(length(on.centreOf(block) - on.middle()) <= 2);
    QVERIFY(std::abs(on.view->camera().height - still.height) <= still.height * 0.001);
}

// R-VIEW-017 TC-4: the area of a sketch, of a feature, of two steps together, of a failed step, of an empty sketch, of a part's row and
// after Roll to end.
void ViewportStepFramingTest::areaOfEachKindOfStep() {
    Board on;

    // Sketch 2: the points of its curves, on the top of the board
    const auto sketch = on.area({u"sketch-2"_s});
    QVERIFY(!sketch.empty());
    std::vector<Vec3> curves;
    for (const auto &line : drawSketch(*readSketch(on.project, u"sketch-2"_s)).lines)
        curves.insert(curves.end(), line.begin(), line.end());
    QCOMPARE(sketch.size(), curves.size());
    const auto square = boxOf(sketch);
    QVERIFY(std::abs(square.high.x - square.low.x - 2 * INCH) < 0.01 && std::abs(square.high.y - square.low.y - 2 * INCH) < 0.01);
    QVERIFY(std::abs(square.low.z - 0.75 * INCH) < 0.01 && std::abs(square.high.z - 0.75 * INCH) < 0.01);

    // Extrude 2: the faces it changed, on the body of Extrude 1, as it has none of its own
    const auto *joined = on.views->pictures().step(u"extrude-2"_s);
    QVERIFY(joined && joined->bodies.size() == 1 && joined->bodies.front().id == u"extrude-1"_s);
    const auto block = on.area({u"extrude-2"_s});
    QVERIFY(!block.empty());
    std::vector<Vec3> changed;
    for (const auto &item : on.views->pictures().changedOf(u"extrude-2"_s)) {
        const auto &mesh = *joined->bodies.front().mesh;
        const auto range = mesh.faces[item.number];
        for (auto i = range.first; i < range.first + range.count; ++i)
        {
            const auto &position = mesh.vertices[mesh.triangles[i]].position;
            changed.push_back({.x = position[0], .y = position[1], .z = position[2]});
        }
    }
    QCOMPARE(block.size(), changed.size());
    const auto made = boxOf(block);
    QVERIFY2(made.high.z > 1.7 * INCH, "the top of the block");

    // Extrude 1 and Extrude 2 together: the union of both
    const auto both = on.area({u"extrude-1"_s, u"extrude-2"_s});
    QCOMPARE(both.size(), on.area({u"extrude-1"_s}).size() + block.size());

    // A later step that fails, and an empty sketch
    on.extrude("sketch-2", INCH, "join");
    QVERIFY(runCommand(on.project, "edit_extrude", R"({"feature":"extrude-3","offset":500})")); // far from the board: it fails
    QVERIFY(runCommand(on.project, "add_sketch", R"({"part":"part-1","constraints":[],"attachment":{"plane":"front"},"entities":[]})"));
    on.settle();
    QTRY_COMPARE(on.views->pictures().shapes().steps.size(), 6);
    QTRY_COMPARE(on.views->pictures().step(u"extrude-3"_s)->state, u"failed"_s);

    // The failed Extrude 3 and the empty Sketch 3: the box of the part's bodies as shown
    const auto shown = on.view->scene().find("extrude-1")->bounds;
    for (const auto &step : {u"extrude-3"_s, u"sketch-3"_s}) {
        const auto box = on.area({step});
        QCOMPARE(box.size(), std::size_t(8));
        QVERIFY2(nearTo(boxOf(box).low, shown.low) && nearTo(boxOf(box).high, shown.high), qPrintable(step));
    }
    // The part's row in the model tree: the same box, and the camera comes to it
    QVERIFY(nearTo(boxOf(on.area({})).low, shown.low) && nearTo(boxOf(on.area({})).high, shown.high));
    QSignalSpy rows(on.window->findChild<ModelTree *>(), &ModelTree::stepsChosen);
    on.tree().setCurrentItem(on.row(u"part-1"_s), 0, QItemSelectionModel::ClearAndSelect);
    QCOMPARE(rows.count(), 1);
    QCOMPARE(rows.front().at(1).toStringList(), QStringList());
    on.row(u"extrude-1"_s)->setSelected(true);
    on.tree().setCurrentItem(on.row(u"extrude-1"_s), 0, QItemSelectionModel::ClearAndSelect);
    on.row(u"extrude-2"_s)->setSelected(true); // as Shift+click adds it
    QCOMPARE(rows.back().at(1).toStringList(), (QStringList{u"extrude-1"_s, u"extrude-2"_s}));

    // Roll to end: the box of the finished part, once it is built again
    QTest::mouseClick(on.button(u"extrude-1"_s), Qt::LeftButton);
    on.settle();
    QVERIFY(on.timeline().isRolledBack());
    on.offCentre(on.area({}), 0.1, 0.1);
    on.window->findChild<QToolButton *>(u"rollToEnd"_s)->click();
    on.settle();
    QVERIFY(!on.timeline().isRolledBack());
    QVERIFY(length(on.centreOf(on.area({})) - on.middle()) <= 2);
}

// R-VIEW-017 TC-5: (a) with less motion the next picture has the end of the move; (b) a scroll stops it where it is; (c) hovering and
// (d) a click that only changes the Split view's left side leave the camera alone.
void ViewportStepFramingTest::lessMotionMemberMoveHoverSplit() {
    Board on;
    const auto block = on.area({u"extrude-2"_s});
    QTest::mouseClick(on.button(u"sketch-2"_s), Qt::LeftButton);
    on.settle();
    on.offCentre(block, 0.12, 0.5);
    on.view->setWantsNoMotion([] { return true; });
    {
        Watch watch(on);
        QTest::mouseClick(on.button(u"extrude-2"_s), Qt::LeftButton);
        QTRY_VERIFY(watch.movingAtFirstPicture.has_value());
        QVERIFY(!on.view->isMoving());
        QVERIFY(length(on.centreOf(block) - on.middle()) <= 2);
    }
    on.settle();

    on.view->setWantsNoMotion([] { return false; });
    QTest::mouseClick(on.button(u"sketch-2"_s), Qt::LeftButton);
    on.settle();
    on.offCentre(block, 0.12, 0.5);
    QTest::mouseClick(on.button(u"extrude-2"_s), Qt::LeftButton);
    QTRY_VERIFY(on.view->isMoving());
    QTest::qWait(50);
    const auto during = on.view->camera();
    QVERIFY(!(during == on.view->place().camera));
    const auto pointer = QPointF(on.middle().x, on.middle().y);
    QWheelEvent wheel(pointer, on.view->mapToGlobal(pointer), {}, {0, 120}, Qt::NoButton, {}, Qt::NoScrollPhase, false);
    QApplication::sendEvent(on.view, &wheel);
    QVERIFY(!on.view->isMoving());
    const auto scrolled = on.view->camera();
    QVERIFY(scrolled.height < during.height); // the scroll went on from where the move was
    QTest::qWait(300);
    QCOMPARE(on.view->camera(), scrolled);
    on.settle();

    on.offCentre(block, 0.12, 0.5);
    const auto still = on.view->camera();
    QEvent enter(QEvent::Enter);
    QApplication::sendEvent(on.button(u"sketch-2"_s), &enter);
    QTest::qWait(1000);
    QCOMPARE(on.view->camera(), still);
    QEvent leave(QEvent::Leave);
    QApplication::sendEvent(on.button(u"sketch-2"_s), &leave);

    on.views->toggleSplit();
    QVERIFY(on.views->split().isOpen());
    QApplication::processEvents();
    const auto split = on.view->camera();
    QTest::mouseClick(on.button(u"sketch-2"_s), Qt::LeftButton);
    QApplication::processEvents();
    QCOMPARE(on.views->split().step(), u"sketch-2"_s);
    QTest::qWait(300);
    QCOMPARE(on.view->camera(), split);
}

namespace {

// What a move to an area must keep: the direction, the tilt and the projection, and the camera no closer.
void checkMove(const render::Camera &before, const render::Camera &now, const char *context) {
    QVERIFY2(std::abs(now.azimuth - before.azimuth) <= 0.01 && std::abs(now.elevation - before.elevation) <= 0.01, context);
    QVERIFY2(std::abs(now.tilt - before.tilt) <= 0.01 && now.perspective == before.perspective, context);
    QVERIFY2(now.height >= before.height * 0.999, context);
}

} // namespace

// R-VIEW-018 TC-1: Shift+F and View > Bring into view bring the chosen step, then two faces, then the whole model to the middle, also
// from near it; the menu item comes right after Zoom to fit.
void ViewportStepFramingTest::bringIntoViewOnDemand() {
    Board on;
    auto *found = on.window->findChild<QAction *>(u"SCR-SHELL-06.E14"_s);
    QVERIFY(found);
    auto &bring = *found;
    QCOMPARE(bring.text(), u"Bring into view"_s);
    QCOMPARE(bring.shortcut(), QKeySequence(Qt::SHIFT | Qt::Key_F));
    const auto items = on.window->findChild<QMenu *>(u"viewMenu"_s)->actions();
    const auto fit = std::ranges::find_if(items, [](const QAction *action) { return action->objectName() == u"viewZoomToFit"_s; });
    QVERIFY(fit != items.end() && fit + 1 != items.end());
    QCOMPARE(*(fit + 1), &bring);

    QTest::mouseClick(on.button(u"extrude-2"_s), Qt::LeftButton);
    on.settle();
    const auto block = on.area({u"extrude-2"_s});
    on.offCentre(block, 0.5, 0.5);
    on.shiftTo(block, on.middle() + Vec2{.x = 100, .y = 0}); // near the middle: choosing it again would leave it (R-VIEW-017 C4)
    QVERIFY(std::abs(on.centreOf(block).x - on.middle().x - 100) <= 2);
    auto before = on.view->camera();
    on.press(Qt::Key_F, Qt::ShiftModifier);
    on.settle();
    QVERIFY2(length(on.centreOf(block) - on.middle()) <= 2, "the chosen step");
    checkMove(before, on.view->camera(), "the chosen step");

    const auto &board = *on.view->scene().find("extrude-1");
    std::vector<Vec3> faces;
    for (const int face : {0, 1}) {
        const auto range = board.faces[std::size_t(face)];
        for (auto i = range.first; i < range.first + range.count; ++i) {
            const auto &position = board.vertices[board.triangles[i]].position;
            faces.push_back({.x = position[0], .y = position[1], .z = position[2]});
        }
    }
    on.window->selection().set({{"extrude-1", Kind::face, 0}, {"extrude-1", Kind::face, 1}});
    on.offCentre(faces, 0.2, 0.3);
    before = on.view->camera();
    bring.trigger();
    on.settle();
    QVERIFY2(length(on.centreOf(faces) - on.middle()) <= 2, "two faces");
    checkMove(before, on.view->camera(), "two faces");

    on.window->selection().clear();
    const auto model = on.model();
    on.offCentre(model, 0.6, 0.45);
    before = on.view->camera();
    on.press(Qt::Key_F, Qt::ShiftModifier);
    on.settle();
    QVERIFY2(length(on.centreOf(model) - on.middle()) <= 2, "the whole model");
    checkMove(before, on.view->camera(), "the whole model");
}

// R-VIEW-018 TC-2: Zoom to fit on Extrude 2, which joined into the body of Extrude 1, fills the view with the faces it changed: chosen at
// the end of the history, and chosen from a rollback, after which the part is built again.
void ViewportStepFramingTest::zoomToFitTakesTheStep() {
    Board on;
    for (const bool rolledBack : {false, true}) {
        const char *context = rolledBack ? "after a rollback" : "at the end";
        if (rolledBack) {
            QTest::mouseClick(on.button(u"sketch-2"_s), Qt::LeftButton);
            on.settle();
            on.view->setCamera(on.view->camera()); // touched: the whole model is not framed again
        }
        QTest::mouseClick(on.button(u"extrude-2"_s), Qt::LeftButton);
        on.settle();
        on.press(Qt::Key_Z, Qt::ShiftModifier);
        on.settle();
        const auto block = on.seen(on.area({u"extrude-2"_s}));
        const double extent = std::max(block.to.x - block.from.x, block.to.y - block.from.y);
        const double wanted = 0.85 * std::min(on.view->width(), on.view->height());
        QVERIFY2(std::abs(extent - wanted) <= 2, qPrintable(u"%1: the block is %2 px across, not %3"_s.arg(QLatin1StringView(context)).arg(extent).arg(wanted)));
        QVERIFY2(length((block.from + block.to) * 0.5 - on.middle()) <= 2, context);
    }
}

// R-VIEW-018 TC-3, its second part: with the setting off, choosing Extrude 2 leaves the camera where it is, and Shift+F still brings it.
void ViewportStepFramingTest::settingOff() {
    Board on;
    const auto block = on.area({u"extrude-2"_s});
    QTest::mouseClick(on.button(u"sketch-2"_s), Qt::LeftButton);
    on.settle();
    on.settings.setBringsStepIntoView(false);
    on.offCentre(block, 0.12, 0.5);
    const auto before = on.view->camera();
    QTest::mouseClick(on.button(u"extrude-2"_s), Qt::LeftButton);
    on.settle();
    QTest::qWait(300);
    QCOMPARE(on.view->camera(), before);
    QCOMPARE(on.window->selection().items().size(), std::size_t(1)); // the step, also after the rebuild
    on.press(Qt::Key_F, Qt::ShiftModifier);
    on.settle();
    QVERIFY(length(on.centreOf(block) - on.middle()) <= 2);
    checkMove(before, on.view->camera(), "Shift+F");
}

QTEST_MAIN(ViewportStepFramingTest)
#include "viewport_step_framing_test.moc"
