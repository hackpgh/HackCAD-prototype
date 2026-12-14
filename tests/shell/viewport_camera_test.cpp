// The 3D view without a display, the camera: standard views, orbit, pan and zoom, trackpad, projection, fit (R-VIEW-002).
#include "viewport_fixture.h"
#include "left_behind.h"
#include "theme.h"
#include "view_cube.h"

#include <QAction>
#include <QClipboard>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QTemporaryDir>

class ViewportCameraTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void init() { useTheme(Theme::Light); }

    void standardViews();
    void cubeCorners();
    void orbitPanZoom();
    void trackpad();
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
    qint64 longest = 0;
    for (const auto &[key, direction] : views) {
        QElapsedTimer timer;
        timer.start();
        QTest::keyClick(&view, key);
        QVERIFY(view.isMoving());
        while (view.isMoving() && timer.elapsed() < 5000)
            QCoreApplication::processEvents(QEventLoop::WaitForMoreEvents, 5);
        longest = std::max(longest, timer.elapsed());
        QVERIFY2(degrees(-view.camera().back(), direction) < 0.01, qPrintable(QString::number(key)));
        by_key[key] = view.camera();
    }
    qInfo() << "The longest jump took" << longest << "ms";
    QVERIFY2(longest <= 300, qPrintable(QString::number(longest)));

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
        Opened opened(R"("width":100,"depth":100,"distance":100)");
        auto &view = opened.view;
        view.setNavigation(navigation);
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

void ViewportCameraTest::trackpad() {
    Opened opened(R"("width":100,"depth":100,"distance":100)");
    auto &view = opened.view;
    const Vec3 corner{100, 0, 100};
    opened.look(StandardView::isometric, {50, 50, 50}, 300);
    const auto corner_before = opened.seen(corner);
    const auto at = corner_before + QPointF(0, 0.6), by = QPointF(60, -25);

    opened.drag(Qt::MiddleButton, at, at + by);
    const auto orbited = view.camera();
    opened.look(StandardView::isometric, {50, 50, 50}, 300);
    opened.fingers(at, by.toPoint());
    QVERIFY(std::abs(view.camera().azimuth - orbited.azimuth) < 1e-6);
    QVERIFY(std::abs(view.camera().elevation - orbited.elevation) < 1e-6);
    QVERIFY(apart(corner_before, view.camera().project(corner, opened.size()).at) < 1);

    opened.look(StandardView::isometric, {50, 50, 50}, 300);
    opened.fingers(at, by.toPoint(), Qt::ShiftModifier);
    QCOMPARE(view.camera().azimuth, 45.0);
    QVERIFY(apart(corner_before + by, view.camera().project(corner, opened.size()).at) < 1);

    opened.look(StandardView::isometric, {50, 50, 50}, 300);
    opened.pinch(at, 0.25);
    QVERIFY(view.camera().height < 300);
    QVERIFY(apart(corner_before, view.camera().project(corner, opened.size()).at) < 1);
}

// R-VIEW-002 TC-3, first part
void ViewportCameraTest::projection() {
    Opened opened;
    auto &view = opened.view;
    QVERIFY(QTest::qWaitForWindowActive(&opened.window));
    opened.look(StandardView::isometric, {35, 2, 8}, 70);
    auto *button = view.findChild<QPushButton *>(QStringLiteral("SCR-SHELL-06.E2"));
    QCOMPARE(button->text(), QStringLiteral("Perspective"));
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
        QCOMPARE(button->text(), perspective ? QStringLiteral("Perspective") : QStringLiteral("Orthographic"));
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
}


QTEST_MAIN(ViewportCameraTest)
#include "viewport_camera_test.moc"
