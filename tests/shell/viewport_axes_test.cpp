// The axis widget in the corner of the 3D view and the free rotation with it, without a display (R-VIEW-014).
#include "viewport_fixture.h"
#include "axis_widget.h"
#include "theme.h"

#include <QAbstractButton>
#include <QAccessible>
#include <QElapsedTimer>

using namespace Qt::StringLiterals;

namespace {

constexpr int LIMIT = 300; // milliseconds for a jump to a view; a busy computer gets some more, as in viewport_camera_test

// A block of 100 mm, seen from the front, with the axis widget in the corner.
struct Axes : Opened {
    AxisWidget *axes = window.findChild<AxisWidget *>(u"SCR-SHELL-06.E7"_s);
    QWidget *cube = window.findChild<QWidget *>(u"SCR-SHELL-06.E1"_s);
    QAbstractButton *swap = window.findChild<QAbstractButton *>(u"SCR-SHELL-06.E8"_s);

    explicit Axes(bool shown = true) : Opened(R"("width":100,"depth":100,"distance":100)") {
        if (shown && swap)
            swap->click();
        front();
    }
    bool found() const { return axes && cube && swap; }
    void front(bool perspective = true) { look(StandardView::front, {50, 50, 50}, 300, perspective); }
    QPointF middle() const { return axes->mapTo(&view, QPointF(AxisWidget::SIDE / 2.0, AxisWidget::SIDE / 2.0)); }
    QPointF rim(double degrees) const { // counter-clockwise from the right
        const double angle = degrees / 57.29577951308232;
        return middle() + QPointF(std::cos(angle), -std::sin(angle)) * AxisWidget::RADIUS;
    }
    QPointF ball(StandardView of) const { return axes->mapTo(&view, axes->placeOf(of)); }
    void press(const QPointF &at) { mouse(QEvent::MouseButtonPress, at, Qt::LeftButton, Qt::LeftButton); }
    void pull(const QPointF &at) { mouse(QEvent::MouseMove, at, Qt::NoButton, Qt::LeftButton); }
    void release(const QPointF &at) { mouse(QEvent::MouseButtonRelease, at, Qt::LeftButton, Qt::NoButton); }
    // Any orientation that is not upright.
    void tilt() {
        front();
        drag(Qt::LeftButton, middle() + QPointF(10, 8), middle() + QPointF(60, -35));
        drag(Qt::LeftButton, rim(200), rim(230));
    }
    bool isUpright() const { // a vertical edge of the block is vertical in the picture
        auto flat = view.camera();
        flat.perspective = false;
        const auto low = flat.project({100, 0, 0}, size()).at, high = flat.project({100, 0, 100}, size()).at;
        return flat.is_upright() && std::abs(low.x - high.x) < 0.01 && high.y <= low.y;
    }
};

bool isSame(const render::Camera &a, const render::Camera &b) {
    return length(a.centre - b.centre) < 1e-9 && a.azimuth == b.azimuth && a.elevation == b.elevation && a.tilt == b.tilt && a.height == b.height;
}

QByteArray numbers(const render::Camera &camera) {
    return u"azimuth %1, elevation %2, tilt %3, centre %4, %5, %6"_s.arg(camera.azimuth).arg(camera.elevation).arg(camera.tilt)
        .arg(camera.centre.x).arg(camera.centre.y).arg(camera.centre.z).toUtf8();
}

} // namespace

class ViewportAxesTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void init() { useTheme(Theme::Light); }

    void cubeOrAxesByTheMember();
    void axesAsTheCameraSeesThem();
    void ballsAndButtonHaveNamesAndKeys();
    void freeRotation();
    void theOtherOrbitsStandItUpFirst_data();
    void theOtherOrbitsStandItUpFirst();
    void anOrbitGoesOnWhileItStandsUp();
    void whatElseMovesKeepsTheTilt();
    void ballsTurnToTheirViews();
    void aShakingHandStillClicks();
    void pressesBelongToTheWidget();
    void readableInBothThemes();
};

VIEWPORT_INIT_TEST_CASE(ViewportAxesTest)

// TC-1
void ViewportAxesTest::cubeOrAxesByTheMember() {
    Axes on(false);
    QVERIFY(on.found());
    QVERIFY(on.cube->isVisible() && !on.axes->isVisible());
    QCOMPARE(on.swap->accessibleName(), u"Show axes"_s);
    const auto place = on.swap->geometry();
    QTest::mouseClick(on.swap, Qt::LeftButton);
    QVERIFY(!on.cube->isVisible() && on.axes->isVisible());
    QCOMPARE(on.swap->accessibleName(), u"Show view cube"_s);
    QCOMPARE(on.swap->geometry().topRight(), place.topRight()); // it stays under the pointer
    QCOMPARE(on.settings.cornerWidget(), CornerWidget::Axes);
    QCOMPARE(on.settings.profile().value(u"cornerWidget"_s, QString()).toString(), u"axes"_s);

    on.project.create(u"woodworking"_s);
    QVERIFY(on.axes->isVisible() && !on.cube->isVisible());
    Project project;
    StartWindow second(project, on.settings); // and after a new start
    QCOMPARE(second.viewport().corner().shown(), CornerWidget::Axes);

    QTest::mouseClick(on.swap, Qt::LeftButton);
    QVERIFY(on.cube->isVisible() && !on.axes->isVisible());
    QCOMPARE(second.viewport().corner().shown(), CornerWidget::Cube);
    QCOMPARE(on.settings.cornerWidget(), CornerWidget::Cube);
}

// TC-1, C3: places and colours; a pixel beside the letter of a ball has the colour of the ball.
void ViewportAxesTest::axesAsTheCameraSeesThem() {
    Axes on;
    QVERIFY(on.found());
    const auto colours = viewColours(on.view.palette());
    const QPointF middle(AxisWidget::SIDE / 2.0, AxisWidget::SIDE / 2.0);
    const auto seen = [&](StandardView view) { return on.axes->placeOf(view) - middle; };
    const auto picture = [&] { return on.axes->grab().toImage().convertToFormat(QImage::Format_RGB32); };
    QVERIFY(std::abs(seen(StandardView::top).x()) < 0.01 && seen(StandardView::top).y() < -20);
    QVERIFY(std::abs(seen(StandardView::right).y()) < 0.01 && seen(StandardView::right).x() > 20);
    QVERIFY(std::hypot(seen(StandardView::back).x(), seen(StandardView::back).y()) < 0.01);
    QCOMPARE(on.axes->ballAt(middle), StandardView::front); // the near end is over the far one
    auto image = picture();
    const double scale = image.width() / double(AxisWidget::SIDE);
    const auto at = [&](const QPointF &place) { return image.pixelColor((place * scale).toPoint()); };
    QVERIFY(difference(at(middle).rgb(), colours.axes[1].pale.rgb()) < 12);
    const auto isBall = [&](StandardView view, const QColor &colour) {
        return difference(at(on.axes->placeOf(view) + QPointF(-6, 0)).rgb(), colour.rgb()) < 12;
    };
    QVERIFY(isBall(StandardView::right, colours.axes[0].strong) && isBall(StandardView::top, colours.axes[2].strong));
    QVERIFY(difference(at(on.axes->placeOf(StandardView::left)).rgb(), colours.axes[0].pale.rgb()) < 12);
    QVERIFY(!on.axes->ballAt(on.axes->placeOf(StandardView::left) - QPointF(7.5, 0))); // smaller than a positive one
    QCOMPARE(on.axes->ballAt(on.axes->placeOf(StandardView::right) - QPointF(7.5, 0)), StandardView::right);

    on.look(StandardView::isometric, {50, 50, 50}, 300);
    image = picture();
    QVERIFY(seen(StandardView::right).x() > 10 && seen(StandardView::back).x() > 10 && seen(StandardView::top).y() < -10);
    QVERIFY(isBall(StandardView::back, colours.axes[1].strong));

    // With a tilt the axes go where the same directions go in the picture.
    on.tilt();
    auto flat = on.view.camera();
    flat.perspective = false;
    const auto centre = flat.project({}, on.size()).at;
    const std::pair<StandardView, Vec3> ends[] = {{StandardView::right, {1, 0, 0}}, {StandardView::back, {0, 1, 0}}, {StandardView::top, {0, 0, 1}}};
    for (const auto &[view, outward] : ends) {
        const auto wanted = (flat.project(outward * 100, on.size()).at - centre) * (1 / 100.0);
        const double pixels = on.size().height / flat.height;
        QVERIFY2(std::abs(seen(view).x() / 28 - wanted.x / pixels) < 0.01 && std::abs(seen(view).y() / 28 - wanted.y / pixels) < 0.01,
                 numbers(on.view.camera()));
    }
}

// TC-1, C9
void ViewportAxesTest::ballsAndButtonHaveNamesAndKeys() {
    Axes on;
    QVERIFY(on.found());
    QVERIFY(QTest::qWaitForWindowActive(&on.window));
    on.view.setFocus();
    QStringList names;
    for (int i = 0; i < 7; ++i) {
        QTest::keyClick(on.window.focusWidget(), Qt::Key_Tab);
        auto *spoken = QAccessible::queryAccessibleInterface(on.window.focusWidget());
        QVERIFY(spoken);
        QCOMPARE(spoken->role(), QAccessible::Button);
        names << spoken->text(QAccessible::Name);
    }
    QCOMPARE(names, (QStringList{u"X: Right view"_s, u"−X: Left view"_s, u"Y: Back view"_s, u"−Y: Front view"_s, u"Z: Top view"_s,
                                 u"−Z: Bottom view"_s, u"Show view cube"_s}));
    on.view.setFocus();
    QTest::qWait(1);
    const auto without = on.axes->grab().toImage();
    QTest::keyClick(on.window.focusWidget(), Qt::Key_Tab);
    QTest::qWait(1);
    QVERIFY(on.axes->grab().toImage() != without); // the focus is seen
    QTest::keyClick(on.window.focusWidget(), Qt::Key_Space);
    QTRY_VERIFY(!on.view.isMoving());
    QVERIFY(degrees(on.view.camera().back(), {1, 0, 0}) < 0.01);

    QTest::mouseClick(on.swap, Qt::LeftButton);
    QVERIFY(on.view.window()->focusWidget() != on.swap); // a click leaves the keys
    on.view.setFocus();
    QTest::keyClick(on.window.focusWidget(), Qt::Key_Tab); // with the cube, no hidden ball is in the way
    QCOMPARE(on.window.focusWidget(), on.swap);
    QCOMPARE(QAccessible::queryAccessibleInterface(on.swap)->text(QAccessible::Name), u"Show axes"_s);
}

// TC-2, C4 and C5
void ViewportAxesTest::freeRotation() {
    Axes on;
    QVERIFY(on.found());
    const auto before = on.view.camera();
    on.drag(Qt::LeftButton, on.rim(-90), on.rim(90)); // straight up across the widget
    const auto &camera = on.view.camera();
    QVERIFY2(degrees(camera.back(), {0, 1, 0}) < 1, numbers(camera));
    QVERIFY2(degrees(camera.up(), {0, 0, -1}) < 1, numbers(camera)); // the top faces the bottom of the screen
    QVERIFY(length(camera.centre - before.centre) < 1e-6);
    QVERIFY(!camera.is_upright());
    QVERIFY(on.seen({50, 50, 100}).y() > on.seen({50, 50, 0}).y());

    const Vec3 direction = camera.back();
    on.front();
    on.drag(Qt::LeftButton, on.rim(45), on.rim(45)); // a click on the ring does nothing
    QVERIFY(isSame(camera, before));
    on.press(on.rim(45));
    for (int i = 1; i <= 30; ++i)
        on.pull(on.rim(45 + 3 * i));
    on.release(on.rim(135));
    QVERIFY2(degrees(camera.back(), before.back()) < 2, numbers(camera));
    QVERIFY2(degrees(camera.up(), before.right()) < 5, numbers(camera)); // a quarter round
    QVERIFY(degrees(direction, camera.back()) > 90);

    // No jump on the way over the poles, beyond the widget and back.
    on.front();
    on.press(on.middle() + QPointF(9, 9));
    auto last = camera;
    for (int i = 1; i <= 150; ++i) {
        on.pull(on.middle() + QPointF(9 + i * 0.3, 9 + i * 2));
        const double step = std::max({degrees(last.right(), camera.right()), degrees(last.up(), camera.up()), degrees(last.back(), camera.back())});
        QVERIFY2(step < (i <= 3 ? 20 : 6), numbers(camera));
        last = camera;
    }
    on.release(on.middle());
    QVERIFY(on.selected().empty());
}

// TC-2, C7
void ViewportAxesTest::theOtherOrbitsStandItUpFirst_data() {
    QTest::addColumn<int>("how");
    QTest::newRow("middle button") << 0;
    QTest::newRow("left button") << 1; // a plain drag orbits (SCR-SHELL-06.I16)
    QTest::newRow("button Orbit") << 2;
    QTest::newRow("Alt and wheel") << 3;
    QTest::newRow("Alt and two fingers") << 4;
}
void ViewportAxesTest::theOtherOrbitsStandItUpFirst() {
    QFETCH(int, how);
    Axes on;
    QVERIFY(on.found());
    on.tilt();
    const auto tilted = on.view.camera();
    QVERIFY2(std::abs(tilted.tilt) > 5 && std::abs(tilted.elevation) < 80, numbers(tilted));
    const auto at = on.seen({50, 50, 50});
    const double orbit = how == 3 ? 15 : how == 4 ? 0.4 : how == 0 ? 0.4 : 4; // degrees, at most
    if (how == 2)
        on.window.findChild<QAbstractButton *>(u"SCR-SHELL-06.E10"_s)->click();
    QElapsedTimer clock;
    clock.start();
    if (how == 0)
        on.drag(Qt::MiddleButton, at, at + QPointF(1, 0));
    else if (how == 1)
        on.drag(Qt::LeftButton, at, at + QPointF(10, 0));
    else if (how == 2)
        on.drag(Qt::LeftButton, at, at + QPointF(10, 0));
    else if (how == 3)
        on.wheel(at, 1, Qt::AltModifier);
    else
        on.fingers(at, {1, 0}, Qt::AltModifier);
    QVERIFY(on.view.isMoving()); // in steps, not at once
    QVERIFY(!on.view.camera().is_upright());
    QTRY_VERIFY_WITH_TIMEOUT(!on.view.isMoving(), LIMIT * 10);
    qInfo() << "upright after" << clock.elapsed() << "ms";
    QVERIFY2(on.isUpright(), numbers(on.view.camera()));
    QVERIFY2(degrees(on.view.camera().back(), tilted.back()) < orbit + 0.1, numbers(on.view.camera()));
    QVERIFY(degrees(on.view.camera().back(), tilted.back()) > 0.1 * orbit);
}

// The drag that stood the model up goes on from the first pixel, and what is grabbed comes to lie under the pointer again.
void ViewportAxesTest::anOrbitGoesOnWhileItStandsUp() {
    Axes on;
    QVERIFY(on.found());
    on.tilt();
    auto expected = on.view.camera();
    const auto at = on.seen({50, 50, 50});
    const auto grabbed = on.view.scene().surface(expected, on.size(), {at.x(), at.y()});
    QVERIFY(grabbed);
    expected.make_upright(*grabbed);
    expected.orbit(*grabbed, -40 * 0.4, 20 * 0.4);
    on.drag(Qt::MiddleButton, at, at + QPointF(40, 20));
    QTRY_VERIFY(!on.view.isMoving());
    const auto &camera = on.view.camera();
    QVERIFY2(on.isUpright(), numbers(camera));
    QVERIFY2(degrees(camera.back(), expected.back()) < 0.01, numbers(camera));
    QVERIFY2(apart(at, camera.project(*grabbed, on.size()).at) < 0.1, numbers(camera));

    // What comes in between arrives at the upright view first.
    for (const bool zoom : {true, false}) {
        on.tilt();
        on.drag(Qt::MiddleButton, at, at + QPointF(1, 0));
        QVERIFY(on.view.isMoving());
        if (zoom)
            on.wheel(at, 1);
        else
            on.drag(Qt::LeftButton, on.middle() + QPointF(10, 8), on.middle() + QPointF(10, 8)); // a click beside the balls
        QTRY_VERIFY(!on.view.isMoving());
        QVERIFY2(on.isUpright(), numbers(on.view.camera()));
    }
}

void ViewportAxesTest::whatElseMovesKeepsTheTilt() {
    Axes on;
    QVERIFY(on.found());
    on.tilt();
    const auto tilted = on.view.camera();
    const auto at = on.seen({50, 50, 50});
    on.wheel(at, 1);
    on.pinch(at, 0.1);
    on.drag(Qt::MiddleButton, at, at + QPointF(30, 10), Qt::ShiftModifier);
    QVERIFY(apart(at + QPointF(30, 10), on.view.camera().project({50, 50, 50}, on.size()).at) < 30);
    on.view.setPerspective(false);
    on.view.zoomToFit();
    QTRY_VERIFY(!on.view.isMoving());
    QCOMPARE(on.view.camera().tilt, tilted.tilt);
    QCOMPARE(on.view.camera().azimuth, tilted.azimuth);
    on.swap->click(); // the cube shows the tilt too, and a click on it ends it
    QCOMPARE(on.view.camera().tilt, tilted.tilt);
    on.view.turnTo(StandardView::isometric);
    QTRY_VERIFY(!on.view.isMoving());
    QVERIFY(on.isUpright());
}

// TC-3
void ViewportAxesTest::ballsTurnToTheirViews() {
    Axes on;
    QVERIFY(on.found());
    QVERIFY(QTest::qWaitForWindowActive(&on.window));
    const struct {
        StandardView view;
        Vec3 back;
        Qt::Key key;
    } balls[] = {{StandardView::right, {1, 0, 0}, Qt::Key_3}, {StandardView::left, {-1, 0, 0}, Qt::Key_7}, {StandardView::front, {0, -1, 0}, Qt::Key_1},
                 {StandardView::back, {0, 1, 0}, Qt::Key_5},  {StandardView::top, {0, 0, 1}, Qt::Key_2},   {StandardView::bottom, {0, 0, -1}, Qt::Key_6}};
    for (const auto &[view, back, key] : balls) {
        on.tilt();
        const auto tilted = on.view.camera();
        on.view.setFocus();
        QTest::keyClick(&on.view, key);
        QTRY_VERIFY(!on.view.isMoving());
        const auto by_key = on.view.camera();

        on.view.setCamera(tilted);
        QCOMPARE(on.axes->ballAt(on.axes->placeOf(view)), view); // not under another one
        QElapsedTimer clock;
        clock.start();
        on.click(on.ball(view));
        QVERIFY(on.view.isMoving());
        QTRY_VERIFY_WITH_TIMEOUT(!on.view.isMoving(), LIMIT * 10);
        qInfo() << "there after" << clock.elapsed() << "ms";
        QVERIFY2(degrees(on.view.camera().back(), back) < 0.01, numbers(on.view.camera()));
        QVERIFY(on.view.camera().is_upright());
        QVERIFY2(isSame(on.view.camera(), by_key), numbers(on.view.camera()));
    }
}

void ViewportAxesTest::aShakingHandStillClicks() {
    Axes on;
    QVERIFY(on.found());
    on.look(StandardView::isometric, {50, 50, 50}, 300);
    const auto before = on.view.camera();
    const auto ball = on.ball(StandardView::right);
    on.press(ball);
    for (const auto &shake : {QPointF(2, 1), QPointF(-1, 2), QPointF(-2, -2)}) {
        on.pull(ball + shake);
        QVERIFY(isSame(on.view.camera(), before));
    }
    on.release(ball + QPointF(-2, -2));
    QTRY_VERIFY(!on.view.isMoving());
    QVERIFY(degrees(on.view.camera().back(), {1, 0, 0}) < 0.01);

    on.look(StandardView::isometric, {50, 50, 50}, 300);
    const auto again = on.ball(StandardView::right);
    on.drag(Qt::LeftButton, again, again + QPointF(0, -20)); // farther, it is a drag
    QVERIFY(!on.view.isMoving());
    QVERIFY(degrees(on.view.camera().back(), {1, 0, 0}) > 5);
    QVERIFY(degrees(on.view.camera().back(), before.back()) > 30);
}

// No press on it selects, pans or begins a box, also while Pan is on; a press beside it does.
void ViewportAxesTest::pressesBelongToTheWidget() {
    Axes on;
    QVERIFY(on.found());
    on.click(on.seen({50, 0, 50}));
    const auto selected = on.selected();
    QCOMPARE(selected.size(), 1U);
    const auto before = on.view.camera();
    const auto beside = on.middle() + QPointF(14, 14);
    on.click(beside);
    on.doubleClick(beside);
    QVERIFY(isSame(on.view.camera(), before));
    QCOMPARE(on.selected(), selected);
    auto *pan = on.window.findChild<QAbstractButton *>(u"SCR-SHELL-06.E9"_s);
    pan->click();
    on.drag(Qt::LeftButton, beside, beside + QPointF(-20, 5));
    QVERIFY(length(on.view.camera().centre - before.centre) < 1e-9);
    QVERIFY(degrees(on.view.camera().back(), before.back()) > 10);
    QVERIFY(pan->isChecked());
    pan->click();
    on.front();
    on.click(on.middle() + QPointF(41, 41)); // outside the ring
    QVERIFY(on.selected().empty());

    // It lights up under the pointer, and nothing of the model does.
    const auto dark = on.axes->grab().toImage();
    on.move(beside);
    QVERIFY(on.axes->grab().toImage() != dark);
    QVERIFY(!on.view.hovered());
    on.move({20, 20});
    QCOMPARE(on.axes->grab().toImage(), dark);
}

void ViewportAxesTest::readableInBothThemes() {
    for (const auto theme : {Theme::Light, Theme::Dark}) {
        const auto colours = viewColours(themePalette(theme));
        for (std::size_t i = 0; i < 3; ++i) {
            const auto about = u"theme %1, axis %2"_s.arg(int(theme)).arg(i);
            QVERIFY2(contrast(colours.axisLetter, colours.axes[i].strong) >= 4.5, qPrintable(about));
            QVERIFY2(contrast(colours.background, colours.axes[i].strong) >= 3, qPrintable(about));
            QVERIFY2(contrast(colours.cube, colours.axes[i].strong) >= 2.5, qPrintable(about)); // the inside of the ring
            QVERIFY2(contrast(colours.axes[i].pale, colours.axes[i].strong) >= 1.8, qPrintable(about));
        }
    }
}

QTEST_MAIN(ViewportAxesTest)
#include "viewport_axes_test.moc"
