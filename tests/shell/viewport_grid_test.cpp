// The grid on the ground plane of the 3D view: R-VIEW-016 TC-1 to TC-4, SCR-SHELL-06.E12, E13, S2, S7 and SCR-SHELL-04.E2.
#include "../core/timing.h"

#include "ground_grid.h"
#include "sketch_mode.h"
#include "theme.h"
#include "viewport_fixture.h"
#include "waiting.h"
#include "workspace_frame.h"

#include <QAction>
#include <QElapsedTimer>
#include <QFile>
#include <QImage>
#include <QTemporaryDir>
#include <QToolButton>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

using namespace Qt::StringLiterals;

namespace {

constexpr double INCH = 25.4;

// A window on a project whose member's settings are kept in a folder, so that a second one is the app started again.
struct Ground {
    Project project;
    Settings settings;
    StartWindow window{project, settings};
    Viewport &view = window.viewport();

    // The woodworking project of TC-1 with its board of 20 x 10 x 3/4 in, or an empty project of a type.
    Ground(const QString &folder, const QString &type, bool board) : settings(folder + u"/settings.json"_s) {
        project.create(type);
        if (board) {
            runCommand(project, "create_part", R"({"name":"Board"})");
            runCommand(project, "add_extrude", R"({"part":"part-1","width":508,"depth":254,"distance":19.05})");
        }
        window.resize(1280, 800);
        window.show();
    }

    GroundGrid &grid() const { return *view.findChild<GroundGrid *>(); }
    void look(StandardView from, const Vec3 &centre, double height, bool perspective = true) {
        const auto direction = render::direction(from);
        view.setCamera({centre, direction.azimuth, direction.elevation, height, perspective});
    }
    // The layers that the grid adds to a picture of the view as it is now.
    render::View layers() const {
        render::View drawn;
        drawn.camera = view.camera();
        drawn.size = view.pixelSize();
        drawn.scale = view.devicePixelRatio();
        grid().draw(drawn, viewColours(view.palette()));
        return drawn;
    }
    // What the units in the status bar say once the view has drawn.
    QString units() {
        view.offScreen();
        for (int i = 0; i < 3; ++i)
            QApplication::processEvents();
        return window.findChild<QToolButton *>(u"SCR-SHELL-04.E2"_s)->text();
    }
    QPointF seen(const Vec3 &point) const {
        const auto at = view.camera().project(point, {double(view.width()), double(view.height())}).at;
        return {at.x, at.y};
    }
};

bool sameColour(const render::Colour &a, const QColor &b, double alpha) {
    return std::abs(a.red - b.redF()) < 1e-3 && std::abs(a.green - b.greenF()) < 1e-3 && std::abs(a.blue - b.blueF()) < 1e-3 &&
           std::abs(a.alpha - alpha) < 1e-3;
}

bool flat(const render::Body &body) { return std::abs(body.bounds.low.z) < 1e-9 && std::abs(body.bounds.high.z) < 1e-9; }

} // namespace

class ViewportGridTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void onTheGroundBehindTheBoard();
    void stepsThatStayApart();
    void outOfSightNearThePlaneAndInASketch();
    void turnedOffForTheMember();
};

VIEWPORT_INIT_TEST_CASE(ViewportGridTest)

// TC-1: on the Top plane through the origin, in the grid colour with the axes red and green; the board hides it; fast while orbiting.
void ViewportGridTest::onTheGroundBehindTheBoard() {
    QTemporaryDir folder;
    Ground on(folder.path(), u"woodworking"_s, true);
    QVERIFY(rebuilt(on.project));
    QTRY_VERIFY(!on.view.scene().bodies().empty());
    const auto bounds = *on.view.scene().bounds();
    const auto middle = (bounds.low + bounds.high) * 0.5;
    on.look(StandardView::isometric, {middle.x, middle.y, 0}, 800);

    QVERIFY(on.grid().showAction().isChecked());
    const auto drawn = on.layers();
    QVERIFY(drawn.layers.size() >= 6);
    const auto colours = viewColours(on.view.palette());
    for (const auto &layer : drawn.layers) {
        QVERIFY(flat(*layer.body));
        QVERIFY(!layer.over); // behind what is nearer
        QCOMPARE(layer.width, 1.0F);
    }
    QVERIFY(sameColour(drawn.layers.front().line, colours.grid, 1));
    // The inner lines through the origin: X red, Y green, at half strength.
    const auto axis = [&](const QColor &colour) {
        return std::find_if(drawn.layers.begin(), drawn.layers.end(), [&](const auto &layer) { return sameColour(layer.line, colour, 0.5); });
    };
    const auto x = axis(colours.axes[0].strong), y = axis(colours.axes[1].strong);
    QVERIFY(x != drawn.layers.end() && y != drawn.layers.end());
    for (const auto &segment : x->body->segments)
        QCOMPARE(segment.from[1], 0.0F);
    for (const auto &segment : y->body->segments)
        QCOMPARE(segment.from[0], 0.0F);

    // The board hides the grid below it; around it the grid shows.
    const auto with = on.view.offScreen();
    on.settings.setShowsGrid(false);
    const auto without = on.view.offScreen();
    on.settings.setShowsGrid(true);
    const auto scale = on.view.devicePixelRatio();
    const auto top = on.seen({middle.x, middle.y, bounds.high.z}) * scale;
    int inside = 0, outside = 0;
    for (int py = 0; py < with.height(); ++py)
        for (int px = 0; px < with.width(); ++px)
            if (difference(with.pixel(px, py), without.pixel(px, py)) > 8)
                ++(std::abs(px - top.x()) < 40 * scale && std::abs(py - top.y()) < 20 * scale ? inside : outside);
    QCOMPARE(inside, 0);
    QVERIFY2(outside > 1000, qPrintable(QString::number(outside)));

    // C9: the grid takes little of a frame while the view turns about the board.
    const auto from = on.view.camera();
    const double median = timing::best_within(4, [&] {
        on.view.setCamera(from);
        std::vector<double> times;
        for (int i = 0; i < 31; ++i) {
            auto camera = on.view.camera();
            camera.azimuth += 3;
            camera.height *= 1.02;
            on.view.setCamera(camera);
            render::View picture;
            picture.camera = camera;
            picture.size = on.view.pixelSize();
            picture.scale = scale;
            QElapsedTimer clock;
            clock.start();
            on.grid().draw(picture, colours);
            times.push_back(double(clock.nsecsElapsed()) / 1e6);
        }
        std::sort(times.begin(), times.end());
        return times[times.size() / 2];
    });
    qInfo() << "the grid takes" << median << "ms of a frame";
    if (timing::SLOW_BUILD.empty() && !timing::SIMULATOR)
        QVERIFY(median < 4);
}

// TC-2: the smallest step that keeps the lines 20 px apart, in the project's units, said in the status bar; the extent and its fade.
void ViewportGridTest::stepsThatStayApart() {
    struct Zoom {
        QString type, units;
        double unit, step; // a length that is 100 px, and the step expected then, in millimetres
        QString said;
    };
    const std::vector<Zoom> zooms{{u"woodworking"_s, u"in_fractions"_s, INCH, INCH / 4, u"in · 1/32 · grid 1/4 in"_s},
                                  {u"woodworking"_s, u"in_fractions"_s, 10 * INCH, 2 * INCH, u"in · 1/32 · grid 2 in"_s},
                                  {u"print3d"_s, u"mm"_s, 10, 2, u"mm · 0.01 · grid 2 mm"_s},
                                  {u"print3d"_s, u"mm"_s, 100, 20, u"mm · 0.01 · grid 20 mm"_s}};
    for (const auto &zoom : zooms) {
        QTemporaryDir folder;
        Ground on(folder.path(), zoom.type, false);
        QVERIFY(runCommand(on.project, "set_units", R"({"units":")" + zoom.units.toUtf8() + R"("})"));
        on.units(); // the window as it is laid out with a grid
        on.look(StandardView::top, {3, 4, 0}, zoom.unit * on.view.height() / 100, false);
        const auto drawn = on.layers();
        QVERIFY(drawn.layers.size() >= 4);
        const double pixel = drawn.camera.height / drawn.size.height * drawn.scale; // millimetres in a pixel of the desktop
        const auto &inner = *drawn.layers.front().body;
        // The step: lines at least 20 px apart, and the next smaller step would not be.
        double step = 1e9;
        for (const auto &one : inner.segments)
            for (const auto &other : inner.segments)
                if (one.from[0] == one.to[0] && other.from[0] == other.to[0] && one.from[0] != other.from[0])
                    step = std::min(step, double(std::abs(one.from[0] - other.from[0])));
        QVERIFY2(std::abs(step - zoom.step) < 1e-3, qPrintable(QString::number(step)));
        QVERIFY(step / pixel >= 20 - 1e-3); // 2 in is 50.8 mm, which in single precision is a little less
        QVERIFY(step / 2 / pixel < 20);
        QCOMPARE(on.units(), zoom.said);
        // The extent: 1.5 times the diagonal, rounded up to a whole step; the outer quarter fainter in bands.
        const double half = std::hypot(drawn.size.width, drawn.size.height) * pixel / drawn.scale * 0.75;
        const auto &outer = *drawn.layers[3].body;
        const double extent = (outer.bounds.high.x - outer.bounds.low.x) / 2;
        QVERIFY2(extent >= half - 1e-3, qPrintable(u"%1 %2 %3"_s.arg(extent).arg(half).arg(zoom.said)));
        QVERIFY(extent < half + step);
        QVERIFY(inner.bounds.high.x < outer.bounds.high.x);
        for (std::size_t band = 1; band < 4; ++band)
            QVERIFY(drawn.layers[band].line.alpha < drawn.layers[band - 1].line.alpha);
    }
}

// TC-3: none from the front, fainter at 7 degrees; only the sketch's grid while a sketch is open, and the ground grid again after.
void ViewportGridTest::outOfSightNearThePlaneAndInASketch() {
    QTemporaryDir folder;
    Ground on(folder.path(), u"woodworking"_s, true);
    QVERIFY(rebuilt(on.project));
    on.look(StandardView::front, {250, 120, 0}, 800);
    QVERIFY(on.layers().layers.empty());
    QCOMPARE(on.units(), u"in · 1/32"_s);
    auto camera = on.view.camera();
    camera.elevation = 7;
    on.view.setCamera(camera);
    QVERIFY(std::abs(GroundGrid::strength(on.view.camera()) - 4.0 / 7) < 1e-6);
    const auto low = on.layers();
    QVERIFY(!low.layers.empty());
    QVERIFY(std::abs(low.layers.front().line.alpha - 4.0 / 7) < 1e-3);
    QVERIFY(on.units().contains(u" · grid "_s));

    QVERIFY(runCommand(on.project, "add_sketch", R"({"part":"part-1","entities":[],"constraints":[]})"));
    auto &sketching = on.window.findChild<WorkspaceFrame *>()->sketchMode();
    sketching.open(u"sketch-1"_s);
    QVERIFY(on.layers().layers.empty());
    QCOMPARE(on.units(), u"in · 1/32"_s);
    sketching.finish();
    on.look(StandardView::isometric, {250, 120, 0}, 800);
    QVERIFY(!on.layers().layers.empty());
    QVERIFY(on.units().contains(u" · grid "_s));
}

// TC-4: View ▸ Show grid turns it off for the member, also after a restart and in another project; the project file has no part in it.
void ViewportGridTest::turnedOffForTheMember() {
    QTemporaryDir folder;
    const auto file = folder.filePath(u"board.hackcad"_s);
    {
        Ground on(folder.path(), u"woodworking"_s, true);
        on.look(StandardView::isometric, {250, 120, 0}, 800);
        auto &show = on.grid().showAction();
        QCOMPARE(show.text(), u"Show grid"_s);
        QCOMPARE(show.objectName(), u"SCR-SHELL-06.E13"_s);
        QVERIFY(show.isCheckable() && show.isChecked());
        QVERIFY(on.units().contains(u" · grid "_s));
        show.trigger();
        QVERIFY(!show.isChecked());
        QVERIFY(!on.settings.showsGrid());
        QVERIFY(on.layers().layers.empty());
        QCOMPARE(on.units(), u"in · 1/32"_s);
        QVERIFY(on.project.save(file));
    }
    QFile saved(file);
    QVERIFY(saved.open(QIODevice::ReadOnly));
    QVERIFY(!saved.readAll().toLower().contains("grid"));
    Ground again(folder.path(), u"print3d"_s, false);
    again.look(StandardView::isometric, {0, 0, 0}, 200);
    auto &show = again.grid().showAction();
    QVERIFY(!show.isChecked());
    QVERIFY(again.layers().layers.empty());
    QCOMPARE(again.units(), u"mm · 0.01"_s);
    show.trigger();
    QVERIFY(again.settings.showsGrid());
    QVERIFY(!again.layers().layers.empty());
    QVERIFY(again.units().contains(u" · grid "_s));
}

QTEST_MAIN(ViewportGridTest)
#include "viewport_grid_test.moc"
