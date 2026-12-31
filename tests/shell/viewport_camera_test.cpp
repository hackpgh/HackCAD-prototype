// The 3D view without a display, the camera: standard views, orbit, pan and zoom, trackpad, projection, fit (R-VIEW-002).
#include "viewport_fixture.h"
#include "camera_keys.h"
#include "left_behind.h"
#include "theme.h"
#include "view_cube.h"
#include "workspace_frame.h"
#include "sketch_mode.h"

#include "../core/timing.h"

#include <QAction>
#include <QClipboard>
#include <QLabel>
#include <QLineF>
#include <QMenu>
#include <QMenuBar>
#include <QAbstractButton>
#include <QStyle>
#include <QStyleFactory>
#include <QTemporaryDir>

#include <algorithm>
#include <map>
#include <optional>
#include <utility>

namespace {

constexpr auto CONTROL_KEY = MAC_KEYS ? Qt::MetaModifier : Qt::ControlModifier;

// What R-VIEW-002 promises for a jump to a standard view, in milliseconds.
constexpr qint64 LONGEST_JUMP = 300;

// Whether the view is turned by as much, in degrees.
bool turned(const render::Camera &from, const render::Camera &to, double azimuth, double elevation) {
    return std::abs(to.azimuth - from.azimuth - azimuth) < 0.01 && std::abs(to.elevation - from.elevation - elevation) < 0.01;
}

// A cube of 100 mm on a side, with one way of moving the view, or the one of the settings.
struct Cube : Opened {
    explicit Cube(std::optional<Navigation> navigation = std::nullopt) : Opened(R"("width":100,"depth":100,"distance":100)") {
        if (navigation)
            view.setNavigation(*navigation);
    }
    // Looks at its front, from 300 mm away.
    void lookAtTheFront() { look(StandardView::front, {50, 50, 50}, 300); }
};

} // namespace

class ViewportCameraTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void init() { useTheme(Theme::Light); }

    void standardViews();
    void cubeCorners();
    void orbitPanZoom();
    void trackpad();
    void sidewaysFingersPan();
    void oneGestureKeepsItsMove();
    void wheelWithKeys();
    void altScrollOpensNoMenu();
    void optionDragPans();
    void optionClickSelects();
    void plainDragOrbits();
    void plainDragInASketch();
    void keysOfEachSystem();
    void projection();
    void zoomToFit();
    void emptyProject();
    void fitsUntilTheMemberMoves();
};

VIEWPORT_INIT_TEST_CASE(ViewportCameraTest)

// R-VIEW-002 TC-1
void ViewportCameraTest::standardViews() {
    Opened opened;
    auto &view = opened.view;
    QVERIFY(QTest::qWaitForWindowActive(&opened.window));
    view.setCamera({{20, 10, 5}, 77, 12, 80});
    const std::pair<Qt::Key, Vec3> views[] = {{Qt::Key_1, {0, 1, 0}},  {Qt::Key_2, {0, 0, -1}}, {Qt::Key_3, {-1, 0, 0}},
                                              {Qt::Key_4, normalized(Vec3{-1, 1, -1})},         {Qt::Key_5, {0, -1, 0}},
                                              {Qt::Key_6, {0, 0, 1}},  {Qt::Key_7, {1, 0, 0}}};
    std::map<int, render::Camera> by_key;
    // What opening a window still has to do, its first pictures and Qt's look through the fonts, is no part of a jump.
    opened.window.grab();
    QCoreApplication::processEvents();
    const auto jump = [&view](Qt::Key key) {
        QElapsedTimer timer;
        timer.start();
        QTest::keyClick(&view, key);
        if (!view.isMoving())
            return qint64(0);
        while (view.isMoving() && timer.elapsed() < 5000)
            QCoreApplication::processEvents(QEventLoop::WaitForMoreEvents, 5);
        return timer.elapsed();
    };
    for (const auto &[key, direction] : views) {
        const auto before = view.camera();
        // A computer that is busy with something else makes a jump longer, never shorter: the shortest of five counts.
        QList<qint64> took;
        while (took.size() < 5 && (took.isEmpty() || std::ranges::min(took) > LONGEST_JUMP)) {
            view.setCamera(before);
            took.append(jump(key));
        }
        qInfo() << "The jump to" << key << "took" << took << "ms";
        QVERIFY(took.first() > 0); // it turns there, and is not just there
        QVERIFY2(degrees(-view.camera().back(), direction) < 0.01, qPrintable(QString::number(key)));
        by_key[key] = view.camera();
        if (timing::SLOW_BUILD.empty())
            QVERIFY(std::ranges::min(took) <= LONGEST_JUMP);
    }

    auto &cube = *view.findChild<ViewCube *>(QStringLiteral("SCR-SHELL-06.E1"));
    for (const auto key : {Qt::Key_1, Qt::Key_2, Qt::Key_3, Qt::Key_5, Qt::Key_6, Qt::Key_7}) {
        const auto wanted = render::direction(StandardView(key - Qt::Key_1));
        // From a view in which that face can be seen.
        view.setCamera({{20, 10, 5}, wanted.azimuth + 30, wanted.elevation > 0 ? 50.0 : wanted.elevation < 0 ? -50.0 : 20.0, 80});
        const auto place = cube.placeOf(wanted);
        QVERIFY(place);
        opened.click(cube.mapTo(&view, *place));
        QTRY_VERIFY(!view.isMoving());
        QVERIFY(degrees(view.camera().back(), by_key[key].back()) < 1e-6);
        QVERIFY(opened.selected().empty());
    }
}

void ViewportCameraTest::cubeCorners() {
    Opened opened;
    auto &view = opened.view;
    auto &cube = *view.findChild<ViewCube *>(QStringLiteral("SCR-SHELL-06.E1"));
    opened.look(StandardView::front, {20, 10, 5}, 80);
    for (const auto &[x, z] : {std::pair{1, 1}, {-1, 1}, {1, -1}, {-1, -1}}) {
        opened.look(StandardView::front, {20, 10, 5}, 80);
        QVERIFY(!cube.placeOf(render::corner(x, 1, z))); // on the far side
        const auto place = cube.placeOf(render::corner(x, -1, z));
        QVERIFY(place);
        opened.click(cube.mapTo(&view, *place));
        QTRY_VERIFY(!view.isMoving());
        QVERIFY(degrees(view.camera().back(), {double(x), -1, double(z)}) < 0.01);
    }
}

// R-VIEW-002 TC-2
void ViewportCameraTest::orbitPanZoom() {
    for (const auto navigation : {Navigation::SketchUp, Navigation::Fusion}) {
        Cube opened(navigation);
        auto &view = opened.view;
        const Vec3 corner{100, 0, 100};
        const auto start = [&] {
            opened.look(StandardView::isometric, {50, 50, 50}, 300);
            return opened.seen(corner) + QPointF(0, 0.6); // just on the block
        };
        const auto orbits = navigation == Navigation::SketchUp ? Qt::KeyboardModifiers() : Qt::ShiftModifier;
        const auto pans = navigation == Navigation::SketchUp ? Qt::ShiftModifier : Qt::KeyboardModifiers();

        auto at = start();
        const auto corner_before = opened.seen(corner);
        auto before = view.camera();
        opened.drag(Qt::MiddleButton, at, at + QPointF(90, -40), orbits);
        QVERIFY(std::abs(view.camera().azimuth - before.azimuth) > 10);
        QVERIFY(std::abs(view.camera().elevation - before.elevation) > 5);
        QVERIFY2(apart(corner_before, view.camera().project(corner, opened.size()).at) < 1, "the corner stays");
        view.turnTo(StandardView::front);
        QTRY_VERIFY(!view.isMoving());
        view.setCamera({view.camera().centre, 0, 0, 300, false}); // without perspective, upright edges are exactly upright
        QVERIFY(std::abs(opened.seen({100, 0, 0}).x() - opened.seen({100, 0, 100}).x()) < 1e-6);

        at = start();
        before = view.camera();
        opened.drag(Qt::MiddleButton, at, at + QPointF(90, -40), pans);
        QCOMPARE(view.camera().azimuth, before.azimuth);
        QCOMPARE(view.camera().elevation, before.elevation);
        QVERIFY(apart(corner_before + QPointF(90, -40), view.camera().project(corner, opened.size()).at) < 1);

        at = start();
        for (const int steps : {1, 1, 1, -2}) {
            const double height = view.camera().height;
            opened.wheel(at, steps);
            QVERIFY(steps > 0 ? view.camera().height < height : view.camera().height > height);
            QVERIFY(apart(corner_before, view.camera().project(corner, opened.size()).at) < 1);
        }
        QVERIFY(opened.selected().empty());
    }
}

// R-VIEW-002 TC-2, the trackpad
void ViewportCameraTest::trackpad() {
    for (const auto navigation : {Navigation::SketchUp, Navigation::Fusion}) {
        Cube opened(navigation);
        auto &view = opened.view;
        const Vec3 corner{100, 0, 100};
        opened.look(StandardView::isometric, {50, 50, 50}, 300);
        const auto start = view.camera();
        const auto corner_before = opened.seen(corner);
        const auto at = corner_before + QPointF(0, 0.6), by = QPointF(60, -25);
        const auto stays = [&] { return apart(corner_before, view.camera().project(corner, opened.size()).at) < 1; };

        opened.fingers(at, {0, 60});
        QVERIFY(view.camera().height < 300);
        QVERIFY(turned(start, view.camera(), 0, 0));
        QVERIFY(stays());
        opened.fingers(at, {0, -120});
        QVERIFY(view.camera().height > 300);
        QVERIFY(stays());

        view.setCamera(start);
        opened.drag(Qt::MiddleButton, at, at + by, navigation == Navigation::SketchUp ? Qt::NoModifier : Qt::ShiftModifier);
        const auto orbited = view.camera();
        view.setCamera(start);
        opened.fingers(at, by.toPoint(), Qt::AltModifier);
        QVERIFY(turned(orbited, view.camera(), 0, 0));
        QVERIFY(std::abs(view.camera().azimuth - start.azimuth) > 10);
        QCOMPARE(view.camera().height, start.height);
        QVERIFY(stays());

        view.setCamera(start);
        opened.fingers(at, by.toPoint(), CONTROL_KEY);
        QVERIFY(turned(start, view.camera(), 0, 0));
        QCOMPARE(view.camera().height, start.height);
        QVERIFY(apart(corner_before + by, view.camera().project(corner, opened.size()).at) < 1);

        view.setCamera(start);
        opened.pinch(at, 0.25);
        QVERIFY(view.camera().height < 300);
        QVERIFY(stays());
        QVERIFY(opened.selected().empty());
    }
}

// R-VIEW-002 TC-8. The first movement of a two-finger drag with no key held decides: sideways pans, up or down zooms, to the end.
void ViewportCameraTest::sidewaysFingersPan() {
    for (const auto navigation : {Navigation::SketchUp, Navigation::Fusion}) {
        Cube opened(navigation);
        auto &view = opened.view;
        const Vec3 corner{100, 0, 100};
        opened.lookAtTheFront();
        const auto start = view.camera();
        const auto corner_before = opened.seen(corner);
        const QPointF at = corner_before + QPointF(-1, 1);
        const auto where = [&] { return view.camera().project(corner, opened.size()).at; };

        // Mostly sideways at first, then up, sideways, and on by itself after the fingers lift.
        opened.finger(at, {}, Qt::ScrollBegin);
        QPointF moved;
        for (const auto &[by, phase] : {std::pair{QPoint(20, -5), Qt::ScrollUpdate}, {QPoint(0, -10), Qt::ScrollUpdate},
                                        {QPoint(10, 0), Qt::ScrollUpdate}, {QPoint(0, 0), Qt::ScrollEnd},
                                        {QPoint(-6, 4), Qt::ScrollMomentum}, {QPoint(0, 3), Qt::ScrollMomentum}}) {
            opened.finger(at, by, phase);
            moved += by;
            QVERIFY(turned(start, view.camera(), 0, 0));
            QCOMPARE(view.camera().height, start.height);
            QVERIFY2(apart(corner_before + moved, where()) < 1, "the corner moves with the fingers");
        }
        opened.finger(at, {}, Qt::ScrollEnd);

        // Mostly up at first, then sideways: it zooms all the way and never pans.
        view.setCamera(start);
        opened.finger(at, {}, Qt::ScrollBegin);
        opened.finger(at, {5, -20}, Qt::ScrollUpdate);
        const double zoomed = view.camera().height;
        QVERIFY(zoomed > start.height);
        for (const QPoint by : {QPoint(20, 0), QPoint(-15, 2), QPoint(20, 6)}) {
            opened.finger(at, by, Qt::ScrollUpdate);
            QVERIFY(turned(start, view.camera(), 0, 0));
            QVERIFY2(apart(corner_before, where()) < 1, "the corner stays under the pointer");
        }
        QVERIFY(view.camera().height < zoomed); // the last ones went down a little
        opened.finger(at, {}, Qt::ScrollEnd);
        QVERIFY(opened.selected().empty());
    }
}

// R-VIEW-002 TC-7, the gesture. The fingers lift and the scrolling runs on: a key pressed or released meanwhile changes nothing until the next gesture.
void ViewportCameraTest::oneGestureKeepsItsMove() {
    Cube opened;
    auto &view = opened.view;
    const QPointF at = QPointF(view.width(), view.height()) / 2;
    const Qt::KeyboardModifiers none, option = Qt::AltModifier, control = CONTROL_KEY;
    const auto check = [&](Qt::KeyboardModifiers first, Qt::KeyboardModifiers then, bool ends) {
        opened.look(StandardView::isometric, {50, 50, 50}, 300);
        auto before = view.camera();
        const auto onlyItsMove = [&] {
            const auto &now = view.camera();
            const auto move = scrollMove(first);
            const bool fits = (now.height != before.height) == (move == CameraMove::Zoom) &&
                              !turned(before, now, 0, 0) == (move == CameraMove::Orbit) && now != before;
            before = now;
            return fits;
        };
        opened.finger(at, {}, Qt::ScrollBegin, first);
        opened.finger(at, {9, 12}, Qt::ScrollUpdate, first);
        QVERIFY(onlyItsMove());
        opened.finger(at, {9, 12}, Qt::ScrollUpdate, then);
        QVERIFY(onlyItsMove());
        if (ends) // Qt does not always know yet that the scrolling runs on
            opened.finger(at, {}, Qt::ScrollEnd, then);
        opened.finger(at, {9, 12}, Qt::ScrollMomentum, then);
        QVERIFY(onlyItsMove());
        opened.finger(at, {}, Qt::ScrollEnd, then);
        QCOMPARE(view.camera(), before);
        first = then;
        opened.finger(at, {9, 12}, Qt::ScrollUpdate, then); // a new one, whose beginning was not told
        QVERIFY(onlyItsMove());
    };
    for (const auto first : {none, option, control})
        for (const auto then : {none, option, control})
            for (const bool ends : {false, true})
                check(first, then, ends);

    // Two fingers that only rest on the trackpad do not move the camera.
    Opened resting;
    const auto fitted = resting.view.camera();
    resting.fingers(at, {});
    QCOMPARE(resting.view.camera(), fitted);
    QVERIFY(resting.view.place().untouched);
}

// R-VIEW-002 TC-5, the wheel
void ViewportCameraTest::wheelWithKeys() {
    for (const auto navigation : {Navigation::SketchUp, Navigation::Fusion}) {
        Cube opened(navigation);
        auto &view = opened.view;
        const Vec3 corner{100, 0, 100};
        opened.lookAtTheFront();
        const auto start = view.camera();
        const auto corner_before = opened.seen(corner);
        const QPointF at = corner_before + QPointF(-1, 1);

        for (const QPoint angle : {QPoint(0, 120), QPoint(120, 0), QPoint(0, -120), QPoint(-120, 0)}) {
            view.setCamera(start);
            opened.wheelBy(at, angle, Qt::AltModifier);
            QVERIFY(turned(start, view.camera(), angle.x() + angle.y() > 0 ? -15 : 15, 0));
            QCOMPARE(view.camera().height, start.height);
            auto flat = view.camera(); // without perspective, upright edges are exactly upright
            flat.perspective = false;
            QVERIFY(std::abs(flat.project({100, 0, 0}, opened.size()).at.x - flat.project(corner, opened.size()).at.x) < 1e-6);

            view.setCamera(start);
            opened.wheelBy(at, angle, CONTROL_KEY);
            QVERIFY(turned(start, view.camera(), 0, 0));
            QCOMPARE(view.camera().height, start.height);
            const auto wanted = corner_before + QPointF(angle) / 120 * (view.height() / 10.0);
            QVERIFY(apart(wanted, view.camera().project(corner, opened.size()).at) < 1);
        }
        // Up and down zooms; a sideways step pans by a tenth of the width. A Mac turns the step sideways while Shift is held.
        for (const auto keys : {Qt::KeyboardModifiers(), Qt::KeyboardModifiers(Qt::ShiftModifier)}) {
            view.setCamera(start);
            opened.wheelBy(at, {0, 120}, keys);
            QVERIFY(view.camera().height < start.height);
            QVERIFY(turned(start, view.camera(), 0, 0));
            QVERIFY(apart(corner_before, view.camera().project(corner, opened.size()).at) < 2);
            for (const int x : {120, -120}) {
                view.setCamera(start);
                opened.wheelBy(at, {x, 0}, keys);
                QVERIFY(turned(start, view.camera(), 0, 0));
                QCOMPARE(view.camera().height, start.height);
                const auto wanted = corner_before + QPointF(x / 120 * (view.width() / 10.0), 0);
                QVERIFY2(apart(wanted, view.camera().project(corner, opened.size()).at) < 1, "a tenth of the width");
            }
        }
        QVERIFY(opened.selected().empty());
    }
}

// R-VIEW-002 TC-7, the menu bar. On Windows and Linux, Alt pressed and released by itself goes to the menu bar; after scrolling with it the keys stay with the view.
void ViewportCameraTest::altScrollOpensNoMenu() {
    Opened opened;
    auto &view = opened.view;
    auto &bar = *opened.window.menuBar();
    const std::unique_ptr<QStyle> style(QStyleFactory::create(QStringLiteral("Fusion")));
    bar.setNativeMenuBar(false);
    bar.setStyle(style.get());
    QVERIFY(QTest::qWaitForWindowActive(&opened.window));
    for (const bool scrolls : {false, true}) {
        view.setFocus();
        QTest::keyPress(&view, Qt::Key_Alt);
        if (scrolls)
            opened.wheelBy({300, 300}, {120, 0}, Qt::AltModifier);
        QTest::keyRelease(&view, Qt::Key_Alt);
        QCOMPARE(view.hasFocus(), scrolls);
        QCOMPARE(bar.activeAction() == nullptr, scrolls);
    }
    bar.setStyle(nullptr);
}

// R-VIEW-002 TC-5, the left button: Option + drag pans in both styles, with Shift too, and keeps the point under the pointer under it.
void ViewportCameraTest::optionDragPans() {
    for (const auto navigation : {Navigation::SketchUp, Navigation::Fusion}) {
        Cube opened(navigation);
        auto &view = opened.view;
        opened.lookAtTheFront();
        const auto start = view.camera();
        const Vec3 point{50, 0, 50};
        const auto at = opened.seen(point), to = at + QPointF(90, -40);
        const std::vector<Item> chosen{{"extrude-1", Kind::body, 0}};
        opened.window.selection().set(chosen);
        for (const bool shift : {false, true}) {
            const Qt::KeyboardModifiers keys = shift ? Qt::ShiftModifier : Qt::NoModifier;
            view.setCamera(start);
            opened.drag(Qt::LeftButton, at, to, keys | Qt::AltModifier);
            QVERIFY(turned(start, view.camera(), 0, 0));
            QVERIFY2(QLineF(to, opened.seen(point)).length() < 1, "the point stays under the pointer");
            QCOMPARE(opened.selected(), chosen);

            // Released before the button, the key changes nothing.
            view.setCamera(start);
            opened.mouse(QEvent::MouseButtonPress, at, Qt::LeftButton, Qt::LeftButton, keys | Qt::AltModifier);
            opened.mouse(QEvent::MouseMove, (at + to) / 2, Qt::NoButton, Qt::LeftButton, keys | Qt::AltModifier);
            QVERIFY(!view.hovered());
            opened.mouse(QEvent::MouseMove, to, Qt::NoButton, Qt::LeftButton);
            opened.mouse(QEvent::MouseButtonRelease, to, Qt::LeftButton, Qt::NoButton);
            QVERIFY(turned(start, view.camera(), 0, 0));
            QVERIFY(QLineF(to, opened.seen(point)).length() < 1);
            QCOMPARE(opened.selected(), chosen);
        }
    }
}

// R-VIEW-002 TC-5, a click that trembles
void ViewportCameraTest::optionClickSelects() {
    for (const auto navigation : {Navigation::SketchUp, Navigation::Fusion}) {
        Cube opened(navigation);
        auto &view = opened.view;
        opened.lookAtTheFront();
        const auto start = view.camera();
        const auto at = opened.seen({50, 0, 50});
        opened.move(at);
        const auto face = view.hovered();
        QVERIFY(face && face->kind == Kind::face);
        opened.drag(Qt::LeftButton, at, at + QPointF(1, 0), Qt::AltModifier);
        QCOMPARE(opened.selected(), std::vector<Item>{*face});
        QCOMPARE(view.camera(), start);
        opened.drag(Qt::LeftButton, {5, 5}, {6, 5}, Qt::AltModifier); // beside the block, as a plain click there
        QVERIFY(opened.selected().empty());
    }
}

// R-VIEW-002 TC-9: a plain left drag turns the view, from empty space or from the model, also in an open sketch (#268).
void ViewportCameraTest::plainDragOrbits() {
    const auto option = MAC_KEYS ? QStringLiteral("Option") : QStringLiteral("Alt");
    for (const auto navigation : {Navigation::SketchUp, Navigation::Fusion}) {
        Cube opened(navigation);
        auto &view = opened.view;
        QCOMPARE(opened.window.findChild<QLabel *>(QStringLiteral("hint"))->text(),
                 QStringLiteral("Click to select · Drag turns the view · %1 + drag moves it · Shift + drag for a box").arg(option));
        const auto orbits = [&](const QPointF &from, const Vec3 &pivot) {
            opened.lookAtTheFront();
            view.setCamera({view.camera().centre, 0, 0, 300, false}); // without perspective, upright edges are exactly upright
            const auto start = view.camera();
            const auto stays = opened.seen(pivot);
            opened.drag(Qt::LeftButton, from, from + QPointF(40, -30));
            QVERIFY(std::abs(view.camera().azimuth - start.azimuth) > 5);
            QVERIFY(std::abs(view.camera().elevation - start.elevation) > 5);
            QVERIFY2(QLineF(stays, opened.seen(pivot)).length() < 1, "the point it turns about stays");
            QVERIFY(view.camera().is_upright());
            QVERIFY(opened.selected().empty());
        };
        orbits({40, 40}, {50, 50, 50}); // from empty space, about the middle of the model
        opened.lookAtTheFront();
        orbits(opened.seen({50, 0, 50}), {50, 0, 50}); // from the front face, about the point under the pointer

        // A press that moves less than the drag distance is a click.
        opened.lookAtTheFront();
        const auto start = view.camera();
        const auto face = opened.seen({50, 0, 50});
        opened.move(face);
        const auto lit = view.hovered();
        QVERIFY(lit && lit->kind == Kind::face);
        opened.drag(Qt::LeftButton, face, face + QPointF(1, 0));
        QCOMPARE(opened.selected(), std::vector<Item>{*lit});
        QCOMPARE(view.camera(), start);
        opened.window.selection().clear();

        // A drag that starts on the view cube does what a press on the cube does.
        auto &cube = *view.findChild<ViewCube *>(QStringLiteral("SCR-SHELL-06.E1"));
        const auto front = render::direction(StandardView::front);
        view.setCamera({{50, 50, 50}, front.azimuth + 30, 20, 300});
        const auto place = cube.placeOf(front);
        QVERIFY(place);
        const auto pressed = cube.mapTo(&view, *place);
        opened.drag(Qt::LeftButton, pressed, pressed + QPointF(40, -30));
        QTRY_VERIFY(!view.isMoving());
        QVERIFY(degrees(view.camera().back(), Vec3{0, -1, 0}) < 0.01);
        QVERIFY(opened.selected().empty());
    }
}

// R-VIEW-002 TC-9 in a sketch on the top of the block: a drag from empty space turns the view, a drag on a line moves the line.
void ViewportCameraTest::plainDragInASketch() {
    Cube opened;
    auto &view = opened.view;
    QVERIFY2(runCommand(opened.project, "add_sketch", R"({"part":"part-1","constraints":[],
        "attachment":{"face":{"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"}},
        "entities":[{"id":"line-1","kind":"line","start":[-30,0],"end":[30,0]}]})"),
             qPrintable(opened.project.problem()));
    auto &mode = opened.window.findChild<WorkspaceFrame *>()->sketchMode();
    mode.open(QStringLiteral("sketch-1"));
    QTRY_VERIFY(!view.isMoving());
    const auto start = view.camera();
    const auto line = [&] { return mode.sketch()->entities[0].toObject(); };
    const auto before = line();
    const auto middle = opened.seen(mode.sketch()->place.at({0, 0}));

    opened.drag(Qt::LeftButton, middle, middle + QPointF(0, 40)); // on the line
    QCOMPARE(view.camera(), start);
    QVERIFY(line() != before);
    opened.project.undo();
    QCOMPARE(line(), before);

    const QPointF empty{20, view.height() - 20.0};
    opened.move(empty);
    QVERIFY(!view.hovered());
    opened.drag(Qt::LeftButton, empty, empty + QPointF(40, -30));
    QVERIFY(std::abs(view.camera().azimuth - start.azimuth) > 5);
    QCOMPARE(line(), before);
    QVERIFY(mode.sketch());
}

// R-VIEW-002.C11: what Qt calls the keys on each system.
void ViewportCameraTest::keysOfEachSystem() {
    for (const bool mac : {false, true}) {
        const auto control = mac ? Qt::MetaModifier : Qt::ControlModifier, other = mac ? Qt::ControlModifier : Qt::MetaModifier;
        QCOMPARE(scrollMove(Qt::NoModifier, mac), CameraMove::Zoom);
        QCOMPARE(scrollMove(Qt::ShiftModifier, mac), CameraMove::Zoom);
        QCOMPARE(scrollMove(Qt::AltModifier, mac), CameraMove::Orbit);
        QCOMPARE(scrollMove(control, mac), CameraMove::Pan);
        QCOMPARE(scrollMove(other, mac), CameraMove::Zoom); // Command, or the Windows key
    }
#ifdef Q_OS_MACOS
    QCOMPARE(scrollMove(Qt::MetaModifier), CameraMove::Pan);
#else
    QCOMPARE(scrollMove(Qt::ControlModifier), CameraMove::Pan);
#endif
}

// R-VIEW-002 TC-3, first part
void ViewportCameraTest::projection() {
    Opened opened;
    auto &view = opened.view;
    QVERIFY(QTest::qWaitForWindowActive(&opened.window));
    opened.look(StandardView::isometric, {35, 2, 8}, 70);
    auto *button = view.findChild<QAbstractButton *>(QStringLiteral("SCR-SHELL-06.E2"));
    QCOMPARE(button->accessibleName(), QStringLiteral("Perspective"));
    // An edge through the centre of the model, around which the view turns when the pointer is beside it.
    const Vec3 middle{20, 10, 5}, along = view.camera().right() * 5;
    const auto length_on_screen = [&] {
        const auto a = opened.seen(middle - along), b = opened.seen(middle + along);
        return std::hypot(a.x() - b.x(), a.y() - b.y());
    };
    const double before = length_on_screen();
    const auto back = view.camera().back();
    for (const bool perspective : {false, true}) {
        QTest::keyClick(&view, Qt::Key_O);
        QCOMPARE(view.camera().perspective, perspective);
        QCOMPARE(button->accessibleName(), perspective ? QStringLiteral("Perspective") : QStringLiteral("Orthographic"));
        QVERIFY2(std::abs(length_on_screen() / before - 1) < 0.02, qPrintable(QString::number(length_on_screen() / before)));
        QVERIFY(degrees(view.camera().back(), back) < 1e-6);
    }
    button->click();
    QVERIFY(!view.camera().perspective);
}

// R-VIEW-002 TC-3, second part
void ViewportCameraTest::zoomToFit() {
    Opened opened("");
    auto &view = opened.view;
    const auto little = meshes::block(0, 0, 0, 10, 10, 10), big = meshes::block(100, 0, 0, 60, 40, 30);
    const auto first = little.view(), second = big.view();
    view.setBody(QStringLiteral("small"), &first);
    view.setBody(QStringLiteral("large"), &second);
    auto *fit = opened.window.findChild<QAction *>(QStringLiteral("viewZoomToFit"));
    QVERIFY(fit);
    const auto filled = [&](const std::vector<std::string> &ids) {
        Vec2 low{1e9, 1e9}, high{-1e9, -1e9};
        for (const auto &id : ids) {
            for (const auto &vertex : view.scene().find(id)->vertices) {
                const auto at = view.camera().project({vertex.position[0], vertex.position[1], vertex.position[2]}, opened.size()).at;
                low = {std::min(low.x, at.x), std::min(low.y, at.y)};
                high = {std::max(high.x, at.x), std::max(high.y, at.y)};
            }
        }
        return std::max(high.x - low.x, high.y - low.y) / std::min(opened.size().width, opened.size().height);
    };
    for (const bool perspective : {true, false}) {
        opened.look(StandardView::isometric, {0, 0, 0}, 500, perspective);
        opened.window.selection().set({{"small", Kind::body, 0}});
        fit->trigger();
        QTRY_VERIFY(!view.isMoving());
        QVERIFY2(filled({"small"}) >= 0.7 && filled({"small"}) <= 0.95, qPrintable(QString::number(filled({"small"}))));
        opened.window.selection().clear();
        fit->trigger();
        QTRY_VERIFY(!view.isMoving());
        QVERIFY(filled({"small", "large"}) >= 0.7 && filled({"small", "large"}) <= 0.95);
    }
    opened.window.selection().set({{"large", Kind::vertex, 1}}); // has no size: comes to the middle, as large as before
    const double height = view.camera().height;
    fit->trigger();
    QTRY_VERIFY(!view.isMoving());
    QCOMPARE(view.camera().height, height);
    QCOMPARE(view.camera().centre, view.scene().find("large")->corners[0]);
}

void ViewportCameraTest::emptyProject() {
    Opened opened("");
    auto &view = opened.view;
    QVERIFY(view.scene().bodies().empty());
    const auto image = view.offScreen();
    const auto planes = shape(image, viewColours(view.palette()).background);
    const double part = double(std::max(planes.width(), planes.height())) / std::min(image.width(), image.height());
    QVERIFY2(part > 0.7 && part < 0.95, qPrintable(QString::number(part)));
    opened.click({view.width() / 2.0, view.height() / 2.0}); // the planes are no items yet
    QVERIFY(opened.selected().empty());
    QVERIFY(view.renderer().mistakes().empty());
}

// R-VIEW-002 TC-4
void ViewportCameraTest::fitsUntilTheMemberMoves() {
    Opened opened;
    auto &view = opened.view;
    const auto fitted = view.camera();
    QVERIFY(runCommand(opened.project, "edit_extrude", R"({"feature":"extrude-1","width":400})"));
    QVERIFY(view.camera().height > fitted.height * 3);
    opened.wheel({300, 300}, 1);
    const auto moved = view.camera();
    QVERIFY(runCommand(opened.project, "edit_extrude", R"({"feature":"extrude-1","width":40})"));
    QCOMPARE(view.camera(), moved);

    // A change while the view turns by itself, as after a sketch: it arrives where it was going, and does not stay half way
    Opened turning;
    const auto home = turning.view.place();
    QVERIFY(home.untouched);
    turning.look(StandardView::top, {20, 10, 5}, 60);
    turning.view.setWantsNoMotion([] { return false; });
    turning.view.goTo(home);
    QVERIFY(turning.view.isMoving());
    QVERIFY(runCommand(turning.project, "edit_extrude", R"({"feature":"extrude-1","width":80})"));
    QTRY_VERIFY(!turning.view.isMoving());
    QCOMPARE(turning.view.camera().azimuth, home.camera.azimuth);
    QCOMPARE(turning.view.camera().elevation, home.camera.elevation);

    // A step chosen in the history bar is moving the camera too (C9)
    Opened other;
    QTRY_VERIFY(other.window.findChild<QAbstractButton *>(QStringLiteral("step-extrude-1")));
    QTest::mouseClick(other.window.findChild<QAbstractButton *>(QStringLiteral("step-extrude-1")), Qt::LeftButton);
    QTRY_VERIFY(!other.view.isMoving());
    const auto chosen = other.view.camera();
    QVERIFY(runCommand(other.project, "edit_extrude", R"({"feature":"extrude-1","width":400})"));
    QCOMPARE(other.view.camera(), chosen);
}


QTEST_MAIN(ViewportCameraTest)
#include "viewport_camera_test.moc"
