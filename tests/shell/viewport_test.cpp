// The 3D view without a display: the renderer draws pictures, and input is simulated (R-VIEW-001 to R-VIEW-003).
#include "graphics.h"
#include "left_behind.h"
#include "start_window.h"
#include "theme.h"
#include "view_cube.h"
#include "viewport.h"

#include "../render/meshes.h"

#include <QAction>
#include <QClipboard>
#include <QGuiApplication>
#include <QLabel>
#include <QMenu>
#include <QNativeGestureEvent>
#include <QPointingDevice>
#include <QPushButton>
#include <QTemporaryDir>
#include <QWheelEvent>
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <map>

using render::Item;
using render::Kind;
using render::StandardView;
using render::Vec2;
using render::Vec3;

namespace {

double degrees(const Vec3 &a, const Vec3 &b) { return std::atan2(length(cross(a, b)), dot(a, b)) * 57.29577951308232; }

double apart(const QPointF &a, const Vec2 &b) { return std::hypot(a.x() - b.x, a.y() - b.y); }

// A window with a block from the core in it.
struct Opened {
    Project project;
    Settings settings{};
    StartWindow window{project, settings};
    Viewport &view = window.viewport();

    explicit Opened(const QByteArray &sizes = R"("width":40,"depth":20,"distance":10)", QSize size = {1280, 800}) {
        project.create(QStringLiteral("print3d")); // otherwise the start screen shows
        if (!sizes.isEmpty()) {
            runCommand(project, "create_part", R"({"name":"Block"})");
            runCommand(project, "add_extrude", R"({"part":"part-1",)" + sizes + "}");
        }
        window.resize(size);
        window.show();
    }

    render::Size size() const { return {double(view.width()), double(view.height())}; }
    QPointF seen(const Vec3 &point) const {
        const auto at = view.camera().project(point, size()).at;
        return {at.x, at.y};
    }
    // Looks at a block of 40 mm in a fixed way, whatever the window did before.
    void look(StandardView from, const Vec3 &centre, double height, bool perspective = true) {
        const auto direction = render::direction(from);
        view.setCamera({centre, direction.azimuth, direction.elevation, height, perspective});
    }
    void mouse(QEvent::Type type, const QPointF &at, Qt::MouseButton button, Qt::MouseButtons buttons, Qt::KeyboardModifiers keys = {}) {
        QMouseEvent event(type, at, view.mapToGlobal(at), button, buttons, keys);
        QApplication::sendEvent(&view, &event);
    }
    void drag(Qt::MouseButton button, const QPointF &from, const QPointF &to, Qt::KeyboardModifiers keys = {}) {
        mouse(QEvent::MouseButtonPress, from, button, button, keys);
        for (int i = 1; i <= 10; ++i)
            mouse(QEvent::MouseMove, from + (to - from) * i / 10, Qt::NoButton, button, keys);
        mouse(QEvent::MouseButtonRelease, to, button, Qt::NoButton, keys);
    }
    void move(const QPointF &at) { mouse(QEvent::MouseMove, at, Qt::NoButton, Qt::NoButton); }
    void click(const QPointF &at, Qt::KeyboardModifiers keys = {}) {
        move(at);
        mouse(QEvent::MouseButtonPress, at, Qt::LeftButton, Qt::LeftButton, keys);
        mouse(QEvent::MouseButtonRelease, at, Qt::LeftButton, Qt::NoButton, keys);
    }
    void doubleClick(const QPointF &at) {
        click(at);
        mouse(QEvent::MouseButtonDblClick, at, Qt::LeftButton, Qt::LeftButton);
        mouse(QEvent::MouseButtonRelease, at, Qt::LeftButton, Qt::NoButton);
    }
    void wheel(const QPointF &at, int steps) {
        QWheelEvent event(at, view.mapToGlobal(at), {}, {0, 120 * steps}, Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
        QApplication::sendEvent(&view, &event);
    }
    void fingers(const QPointF &at, const QPoint &by, Qt::KeyboardModifiers keys = {}) {
        QWheelEvent event(at, view.mapToGlobal(at), by, by * 8, Qt::NoButton, keys, Qt::ScrollUpdate, false);
        QApplication::sendEvent(&view, &event);
    }
    void pinch(const QPointF &at, double by) {
        QNativeGestureEvent event(Qt::ZoomNativeGesture, QPointingDevice::primaryPointingDevice(), 2, at, at, view.mapToGlobal(at), by, {});
        QApplication::sendEvent(&view, &event);
    }
    const std::vector<Item> &selected() { return window.selection().items(); }
};

// How far two colours are apart at most, in one of red, green and blue.
int difference(QRgb a, QRgb b) {
    return std::max({std::abs(qRed(a) - qRed(b)), std::abs(qGreen(a) - qGreen(b)), std::abs(qBlue(a) - qBlue(b))});
}

// The colours of an image that cover more than a part of it, the most frequent first. Rounding may split one into two neighbours.
std::vector<std::pair<int, QRgb>> mainColours(const QImage &image, double part) {
    std::map<QRgb, int> counts;
    for (int y = 0; y < image.height(); ++y)
        for (int x = 0; x < image.width(); ++x)
            ++counts[image.pixel(x, y)];
    std::vector<std::pair<int, QRgb>> all, found;
    for (const auto &[colour, count] : counts)
        all.emplace_back(count, colour);
    std::sort(all.rbegin(), all.rend());
    for (const auto &[count, colour] : all) {
        const auto same = std::find_if(found.begin(), found.end(), [colour = colour](const auto &f) { return difference(f.second, colour) <= 2; });
        if (same == found.end())
            found.emplace_back(count, colour);
        else
            same->first += count;
    }
    std::erase_if(found, [&](const auto &f) { return f.first <= part * image.width() * image.height(); });
    return found;
}

// Whether a pixel within `reach` of a place has about this colour.
bool hasColour(const QImage &image, const QPointF &at, const QColor &colour, int reach = 1, int tolerance = 12) {
    for (int y = int(at.y()) - reach; y <= int(at.y()) + reach; ++y)
        for (int x = int(at.x()) - reach; x <= int(at.x()) + reach; ++x)
            if (image.valid(x, y) && difference(image.pixel(x, y), colour.rgb()) <= tolerance)
                return true;
    return false;
}

// The box around all that is not background.
QRect shape(const QImage &image, const QColor &background) {
    QRect found;
    for (int y = 0; y < image.height(); ++y)
        for (int x = 0; x < image.width(); ++x)
            if (difference(image.pixel(x, y), background.rgb()) > 40)
                found |= QRect(x, y, 1, 1);
    return found;
}

double contrast(const QColor &a, const QColor &b) {
    const auto luminance = [](const QColor &colour) {
        const auto linear = [](double part) { return part <= 0.04045 ? part / 12.92 : std::pow((part + 0.055) / 1.055, 2.4); };
        return 0.2126 * linear(colour.redF()) + 0.7152 * linear(colour.greenF()) + 0.0722 * linear(colour.blueF());
    };
    const auto [dark, light] = std::minmax({luminance(a), luminance(b)});
    return (light + 0.05) / (dark + 0.05);
}

} // namespace

class ViewportTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void init() { useTheme(Theme::Light); }

    void drawsABox();
    void paintsThePicture();
    void drawsChangesInTime();
    void followsTheSize();
    void linesAreAsSharpAsTheScreen();
    void startsAgainWhenTheDeviceIsLost();
    void saysWhenThereAreNoGraphics();

    void standardViews();
    void cubeCorners();
    void orbitPanZoom();
    void trackpad();
    void projection();
    void zoomToFit();
    void emptyProject();
    void fitsUntilTheMemberMoves();

    void litIsPicked();
    void addClearChainBody();
    void dragBoxes();
    void selectionFollowsTheModel();
    void showsHoverAndSelection();
    void coloursCanBeToldApart();
    void manyTriangles();
};

void ViewportTest::initTestCase() {
    const auto missing = missingGraphics();
    if (missing.isEmpty()) {
        render::Renderer renderer;
        QVERIFY(renderer.start({}));
        qInfo() << "Drawing with" << renderer.device()->name.c_str() << (renderer.device()->software ? "(software)" : "");
        return;
    }
    if (graphicsRequired())
        QFAIL(qPrintable(missing));
    QSKIP(qPrintable(missing));
}

// R-VIEW-001 TC-1, the part without a window; viewport_window_test has the rest.
void ViewportTest::drawsABox() {
    Opened opened;
    auto &view = opened.view;
    QCOMPARE(view.scene().bodies().size(), 1);
    const auto image = view.offScreen();
    QCOMPARE(image.size(), QSize(int(view.pixelSize().width), int(view.pixelSize().height)));
    const auto colours = viewColours(view.palette());
    const auto main = mainColours(image, 0.01);
    QCOMPARE(main.size(), 4); // the ground and three faces
    QCOMPARE(QColor(main[0].second), colours.background);
    for (std::size_t i = 1; i < 4; ++i)
        for (std::size_t k = 0; k < i; ++k)
            QVERIFY2(difference(main[i].second, main[k].second) >= 10, qPrintable(QColor(main[i].second).name()));

    // Nine of the twelve edges can be seen: all but the three at the corner farthest from the eye.
    int seen = 0;
    const auto &body = *view.scene().find("extrude-1");
    QCOMPARE(body.edges.size(), 13); // and number 0
    for (const auto &segment : body.segments) {
        const Vec3 from{segment.from[0], segment.from[1], segment.from[2]}, to{segment.to[0], segment.to[1], segment.to[2]};
        bool all = true;
        for (const double part : {0.2, 0.4, 0.6, 0.8})
            all = all && hasColour(image, opened.seen(from + (to - from) * part) * view.devicePixelRatio(), colours.edge, 1, 60);
        seen += all;
    }
    QCOMPARE(seen, 9);
    QVERIFY(view.renderer().mistakes().empty());
}

// R-VIEW-001 TC-4
void ViewportTest::paintsThePicture() {
    Opened opened;
    auto &view = opened.view;
    QVERIFY(!view.drawsIntoWindow());
    const auto shown = view.grab().toImage().convertToFormat(QImage::Format_RGB32);
    const auto picture = view.offScreen().convertToFormat(QImage::Format_RGB32);
    QCOMPARE(shown.size(), picture.size());
    const QRect left(0, 0, shown.width() * 3 / 4, shown.height()); // the cube and the button are to the right
    QCOMPARE(shown.copy(left), picture.copy(left));
}

// R-VIEW-001 TC-2, first part
void ViewportTest::drawsChangesInTime() {
    Opened opened;
    auto &view = opened.view;
    QVERIFY(QTest::qWaitForWindowExposed(&opened.window));
    QSignalSpy drawn(&view, &Viewport::drawn);
    const auto before = shape(view.offScreen(), viewColours(view.palette()).background);
    opened.look(StandardView::front, {20, 10, 10}, 100);
    QTest::qWait(50);
    const double low = opened.seen({0, 0, 10}).y(), high = opened.seen({0, 0, 20}).y();
    drawn.clear();
    QElapsedTimer timer;
    timer.start();
    QVERIFY(runCommand(opened.project, "edit_extrude", R"({"feature":"extrude-1","distance":20})"));
    while (drawn.isEmpty() && timer.elapsed() < 5000)
        QCoreApplication::processEvents();
    const auto took = timer.elapsed();
    qInfo() << "The new shape was drawn" << took << "ms after the command";
    QVERIFY2(took <= 100, qPrintable(QString::number(took)));
    const auto now = shape(view.offScreen(), viewColours(view.palette()).background);
    QVERIFY(before != now);
    QVERIFY(low - high > 50);
    QVERIFY(std::abs(now.top() - high) <= 2);
}

// R-VIEW-001 TC-2, second part. With the registration shell.viewport_test_at_200_percent also the third.
void ViewportTest::followsTheSize() {
    Opened opened("");
    auto &view = opened.view;
    const auto disc = meshes::block(-20, -20, 0, 40, 40, 10, 20, 32); // rounded until it is a cylinder
    const auto mesh = disc.view();
    view.setBody(QStringLiteral("disc"), &mesh);
    for (const QSize size : {QSize(1280, 800), QSize(1920, 1080), QSize(800, 900)}) {
        opened.window.resize(size);
        QCoreApplication::processEvents();
        QCOMPARE(opened.window.size(), size);
        opened.look(StandardView::top, {}, 60, false);
        const auto image = view.capture();
        QCOMPARE(image.size(), QSize(int(std::lround(view.width() * view.devicePixelRatio())), int(std::lround(view.height() * view.devicePixelRatio()))));
        const auto round = shape(image, viewColours(view.palette()).background);
        QVERIFY(round.height() > image.height() / 2);
        QVERIFY2(std::abs(round.width() - round.height()) <= 1, qPrintable(QStringLiteral("%1 x %2").arg(round.width()).arg(round.height())));
    }
}

void ViewportTest::linesAreAsSharpAsTheScreen() {
    Opened opened;
    auto &view = opened.view;
    opened.look(StandardView::front, {20, 0, 5}, 40, false);
    const auto image = view.offScreen();
    const double scale = view.devicePixelRatio();
    const auto edge = opened.seen({0, 0, 5}) * scale;
    int dark = 0;
    for (int x = int(edge.x()) - 10; x <= int(edge.x()) + 10; ++x)
        dark += QColor(image.pixel(x, int(edge.y()))).lightness() < 130;
    QVERIFY2(dark >= scale && dark <= 2 * scale, qPrintable(QString::number(dark))); // a line of 1.3 units
}

// R-VIEW-001 TC-3, first run
void ViewportTest::startsAgainWhenTheDeviceIsLost() {
    Opened opened;
    auto &view = opened.view;
    QVERIFY(QTest::qWaitForWindowExposed(&opened.window));
    opened.look(StandardView::right, {20, 10, 5}, 70);
    const auto camera = view.camera();
    const auto before = view.offScreen();
    QVERIFY(opened.project.saveState().unsaved);
    const auto step = opened.project.undoStep()->name;

    QSignalSpy drawn(&view, &Viewport::drawn);
    QElapsedTimer timer;
    timer.start();
    view.renderer().lose_device();
    QTRY_VERIFY_WITH_TIMEOUT(drawn.count() > 0, 2000); // nobody has to move the pointer for that
    qInfo() << "Drawn again after" << timer.elapsed() << "ms";
    QCOMPARE(view.renderer().starts(), 2);
    QCOMPARE(view.camera(), camera);
    QCOMPARE(view.offScreen(), before);
    QCOMPARE(opened.project.undoStep()->name, step);
    QVERIFY(opened.project.saveState().unsaved);
}

// R-VIEW-001 TC-3, second run. The shortcut for saving comes with the start screen; what it will call works here.
void ViewportTest::saysWhenThereAreNoGraphics() {
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("No 3D view")));
    Project project;
    Selection selection;
    QVERIFY(runCommand(project, "create_part", R"({"name":"Block"})"));
    Viewport view(project, selection, nullptr, Viewport::Without::Graphics);
    view.resize(800, 600);
    view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&view));
    const auto *title = view.findChild<QLabel *>(QStringLiteral("graphicsTitle"));
    const auto *reason = view.findChild<QLabel *>(QStringLiteral("graphicsReason"));
    QVERIFY(title && title->isVisible());
    QCOMPARE(title->text(), QStringLiteral("HackCAD can't use this computer's graphics"));
    QVERIFY(reason->text().startsWith(QStringLiteral("No graphics device")));
    auto *copy = view.findChild<QPushButton *>(QStringLiteral("graphicsCopy"));
    QCOMPARE(copy->text(), QStringLiteral("Copy details"));
    copy->click();
    QVERIFY(QGuiApplication::clipboard()->text().startsWith(reason->text()));
    QVERIFY(!view.findChild<QPushButton *>(QStringLiteral("SCR-SHELL-06.E2"))->isVisible());

    QVERIFY(runCommand(project, "add_extrude", R"({"part":"part-1","width":40,"depth":20,"distance":10})"));
    QTest::mouseMove(&view, {400, 300});
    QTest::keyClick(&view, Qt::Key_Escape);
    QTemporaryDir folder;
    QVERIFY(project.save(folder.filePath(QStringLiteral("saved.hackcad"))));
    QVERIFY(!project.saveState().unsaved);
    project.undo();
    QVERIFY(view.grab().toImage().size() == view.size() * view.devicePixelRatio());
}

// R-VIEW-002 TC-1
void ViewportTest::standardViews() {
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

void ViewportTest::cubeCorners() {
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
void ViewportTest::orbitPanZoom() {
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

void ViewportTest::trackpad() {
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
void ViewportTest::projection() {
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
void ViewportTest::zoomToFit() {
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

void ViewportTest::emptyProject() {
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
void ViewportTest::fitsUntilTheMemberMoves() {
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

// R-VIEW-003 TC-1
void ViewportTest::litIsPicked() {
    Opened opened(R"("width":40,"depth":40,"distance":40)");
    auto &view = opened.view;
    // An edge of 40 mm is sqrt(2/3) of that long in the isometric view; that makes it 300 pixels.
    opened.look(StandardView::isometric, {20, 20, 20}, 40 * std::sqrt(2.0 / 3) * view.height() / 300, false);
    const auto a = opened.seen({40, 0, 0}), b = opened.seen({40, 0, 40});
    QVERIFY(std::abs(std::hypot(a.x() - b.x(), a.y() - b.y()) - 300) < 1);

    const auto &body = *view.scene().find("extrude-1");
    const auto to_edge = [&](const QPointF &at) { // the distance to the nearest of the nine edges that can be seen
        double nearest = 1e9;
        for (const auto &s : body.segments) {
            const Vec3 from{s.from[0], s.from[1], s.from[2]}, to{s.to[0], s.to[1], s.to[2]};
            if (from == Vec3{0, 40, 0} || to == Vec3{0, 40, 0})
                continue;
            const QPointF p = opened.seen(from), q = opened.seen(to) - p, r = at - p;
            const double t = std::clamp(QPointF::dotProduct(r, q) / QPointF::dotProduct(q, q), 0.0, 1.0);
            nearest = std::min(nearest, std::hypot((r - q * t).x(), (r - q * t).y()));
        }
        return nearest;
    };
    const auto centre = opened.seen({20, 20, 20});
    int counts[3] = {};
    double longest = 0;
    for (int i = 0; i < 20; ++i) {
        for (int k = 0; k < 10; ++k) {
            const QPointF at = centre + QPointF((i - 9.5) * 28, (k - 4.5) * 62);
            QElapsedTimer timer;
            timer.start();
            opened.move(at);
            longest = std::max(longest, double(timer.nsecsElapsed()) / 1e6);
            const auto lit = view.hovered();
            opened.click(at);
            QCOMPARE(view.hovered(), lit);
            QCOMPARE(opened.selected(), lit ? std::vector<Item>{*lit} : std::vector<Item>());
            const double distance = to_edge(at);
            if (distance < 5.99)
                QVERIFY(lit && lit->kind != Kind::face);
            if (distance > 6.01)
                QVERIFY(!lit || lit->kind == Kind::face);
            if (lit)
                ++counts[int(lit->kind)];
        }
    }
    QVERIFY(counts[int(Kind::face)] > 50);
    QVERIFY(counts[int(Kind::edge)] > 5);
    qInfo() << "The longest search took" << longest << "ms";
    QVERIFY(longest < 50);
}

// R-VIEW-003 TC-2
void ViewportTest::addClearChainBody() {
    Opened opened("");
    auto &view = opened.view;
    const auto block = meshes::block(0, 0, 0, 40, 30, 20, 5); // no command rounds edges yet
    const auto mesh = block.view();
    view.setBody(QStringLiteral("block"), &mesh);
    opened.look(StandardView::isometric, {20, 15, 10}, 60);
    const QPointF top = opened.seen({20, 15, 20}), front = opened.seen({20, 0, 10});

    opened.click(top);
    opened.click(front, Qt::ShiftModifier);
    QCOMPARE(opened.selected(), (std::vector<Item>{{"block", Kind::face, 2}, {"block", Kind::face, 3}}));
    opened.click(top, Qt::ShiftModifier);
    QCOMPARE(opened.selected(), (std::vector<Item>{{"block", Kind::face, 3}}));
    opened.click({20, 20}, Qt::ShiftModifier); // beside everything, but adding
    QCOMPARE(opened.selected().size(), 1);
    opened.click({20, 20});
    QVERIFY(opened.selected().empty());

    opened.doubleClick(opened.seen({20, 0, 20}));
    QCOMPARE(opened.selected().size(), 8);
    for (const auto &item : opened.selected()) {
        QCOMPARE(item.kind, Kind::edge);
        QVERIFY(item.number >= 9 && item.number <= 16);
    }
    opened.doubleClick(front);
    QCOMPARE(opened.selected(), (std::vector<Item>{{"block", Kind::body, 0}}));
    QTest::keyClick(&view, Qt::Key_Escape);
    QVERIFY(opened.selected().empty());
}

// R-VIEW-003 TC-3. The step with the tree is WorkspacesTest::theTreeSelects().
void ViewportTest::dragBoxes() {
    Opened opened("");
    auto &view = opened.view;
    const auto one = meshes::block(0, 0, 0, 40, 40, 40), other = meshes::block(60, 0, 0, 40, 40, 40);
    const auto left = one.view(), right = other.view();
    view.setBody(QStringLiteral("left"), &left);
    view.setBody(QStringLiteral("right"), &right);
    opened.look(StandardView::front, {50, 20, 20}, 100);
    const QPointF from = opened.seen({-5, 0, 50}), to = opened.seen({80, 0, -5});
    const Item a{"left", Kind::body, 0}, b{"right", Kind::body, 0};
    opened.drag(Qt::LeftButton, from, to);
    QCOMPARE(opened.selected(), std::vector<Item>{a});
    opened.drag(Qt::LeftButton, to, from);
    QCOMPARE(opened.selected(), (std::vector<Item>{a, b}));
    opened.drag(Qt::LeftButton, from, to, Qt::ShiftModifier); // takes the left one out again
    QCOMPARE(opened.selected(), std::vector<Item>{b});
    opened.window.selection().set({a}); // as the tree will
    const auto colours = viewColours(view.palette());
    QVERIFY(hasColour(view.offScreen(), opened.seen({20, 0, 40}), colours.accent));
    QVERIFY(!hasColour(view.offScreen(), opened.seen({80, 0, 40}), colours.accent));

    // The box's outline has its full colour wherever the pointer is, also between two pixels.
    for (const double part : {0.0, 0.25, 0.5, 0.75}) {
        const QPointF start(200 + part, 150 + part), end(500 + part, 400 + part);
        opened.mouse(QEvent::MouseButtonPress, start, Qt::LeftButton, Qt::LeftButton);
        opened.mouse(QEvent::MouseMove, end, Qt::NoButton, Qt::LeftButton);
        const auto image = view.offScreen();
        const double scale = view.devicePixelRatio();
        for (const QPointF &middle : {QPointF(350, start.y()), QPointF(350, end.y()), QPointF(start.x(), 160), QPointF(end.x(), 160)})
            QVERIFY2(hasColour(image, middle * scale, colours.accent), qPrintable(QString::number(part)));
        QTest::keyClick(&view, Qt::Key_Escape);
        opened.mouse(QEvent::MouseButtonRelease, end, Qt::LeftButton, Qt::NoButton);
    }

    // The box itself, and Esc in the middle of it.
    opened.mouse(QEvent::MouseButtonPress, from, Qt::LeftButton, Qt::LeftButton);
    opened.mouse(QEvent::MouseMove, to, Qt::NoButton, Qt::LeftButton);
    QVERIFY(hasColour(view.offScreen(), {(from.x() + to.x()) / 2, from.y()}, colours.accent));
    QTest::keyClick(&view, Qt::Key_Escape);
    opened.mouse(QEvent::MouseButtonRelease, to, Qt::LeftButton, Qt::NoButton);
    QCOMPARE(opened.selected(), std::vector<Item>{a});
}

// R-VIEW-003 TC-4
void ViewportTest::selectionFollowsTheModel() {
    Opened opened;
    const std::vector<Item> face{{"extrude-1", Kind::face, 3}};
    opened.window.selection().set(face);
    QVERIFY(runCommand(opened.project, "edit_extrude", R"({"feature":"extrude-1","distance":20})"));
    QCOMPARE(opened.selected(), face);
    QVERIFY(runCommand(opened.project, "delete_part", R"({"part":"part-1"})"));
    QVERIFY(opened.view.scene().bodies().empty());
    QVERIFY(opened.selected().empty());
    opened.project.undo();
    QCOMPARE(opened.view.scene().bodies().size(), 1);

    // Another document uses the same IDs.
    QTemporaryDir folder;
    QVERIFY(opened.project.save(folder.filePath(QStringLiteral("one.hackcad"))));
    QVERIFY(runCommand(opened.project, "add_extrude", R"({"part":"part-1","width":4,"depth":2,"distance":1})"));
    QCOMPARE(opened.view.scene().bodies().size(), 2);
    opened.window.selection().set(face);
    QVERIFY(opened.project.open(folder.filePath(QStringLiteral("one.hackcad"))));
    QCOMPARE(opened.view.scene().bodies().size(), 1);
    QVERIFY(opened.selected().empty());
}

// SCR-SHELL-06.I5, UXR-SHELL-002.C2: colour and outline both change.
void ViewportTest::showsHoverAndSelection() {
    for (const auto theme : {Theme::Light, Theme::Dark}) {
        useTheme(theme);
        Opened opened(R"("width":40,"depth":40,"distance":40)");
        auto &view = opened.view;
        opened.look(StandardView::front, {20, 0, 20}, 80, false);
        const auto colours = viewColours(view.palette());
        const auto middle = opened.seen({20, 0, 20}), side = opened.seen({0, 0, 20});
        const auto width = [&](const QImage &image, const QColor &colour) {
            int found = 0;
            for (int x = int(side.x()) - 8; x <= int(side.x()) + 8; ++x)
                found += difference(image.pixel(x, int(side.y())), colour.rgb()) < 40;
            return found;
        };
        const auto plain = view.offScreen();
        opened.move(middle);
        QCOMPARE(view.hovered(), (Item{"extrude-1", Kind::face, view.hovered()->number}));
        const auto lit = view.offScreen();
        opened.click(middle);
        const auto selected = view.offScreen();
        const auto face = [&](const QImage &image) { return QColor(image.pixel(middle.toPoint())); };
        QVERIFY(difference(face(plain).rgb(), face(lit).rgb()) > 12);
        QVERIFY(difference(face(lit).rgb(), face(selected).rgb()) > 30);
        QVERIFY(width(lit, colours.hoverEdge) >= 1);
        QVERIFY(width(selected, colours.accent) > width(lit, colours.hoverEdge));

        opened.click(side);
        QCOMPARE(opened.selected().front().kind, Kind::edge);
        QVERIFY(hasColour(view.offScreen(), side, colours.accent));
        const auto corner = opened.seen({0, 0, 40});
        opened.click(corner);
        QCOMPARE(opened.selected().front().kind, Kind::vertex);
        QVERIFY(hasColour(view.offScreen(), corner, colours.accent));
    }
}

// UXR-SHELL-002.C3 and V1
void ViewportTest::coloursCanBeToldApart() {
    for (const auto theme : {Theme::Light, Theme::Dark}) {
        const auto colours = viewColours(themePalette(theme));
        const auto check = [&](const char *what, const QColor &a, const QColor &b, double least) {
            QVERIFY2(contrast(a, b) >= least, qPrintable(QStringLiteral("%1 in theme %2: %3").arg(QLatin1String(what)).arg(int(theme)).arg(contrast(a, b))));
        };
        check("edge on the ground", colours.edge, colours.background, 3);
        check("edge on a face", colours.edge, colours.face, 3);
        check("lit outline", colours.hoverEdge, colours.background, 3);
        check("selected outline", colours.accent, colours.background, 3);
        check("letters of the cube", colours.cubeText, colours.cube, 4.5);
        check("letters of the cube's front", colours.cubeText, colours.cubeCurrent, 4.5);
        check("edge of the cube", colours.cubeEdge, colours.background, 3);
        check("lit and selected outline", colours.hoverEdge, colours.accent, 1.2);
    }
}

// Times for R-APP-024 and A-REND-1.K2; the limits are far above them, because these computers are shared and may have no GPU.
void ViewportTest::manyTriangles() {
    Opened opened("", {1920, 1080});
    auto &view = opened.view;
    const auto ball = meshes::ball(50, 354);
    const auto mesh = ball.view();
    QElapsedTimer timer;
    timer.start();
    view.setBody(QStringLiteral("ball"), &mesh);
    QVERIFY(!view.offScreen().isNull());
    const auto first = timer.elapsed();
    constexpr int PICTURES = 20;
    timer.restart();
    for (int i = 0; i < PICTURES; ++i) {
        auto camera = view.camera();
        camera.orbit({}, 5, 1);
        view.setCamera(camera);
        QVERIFY(!view.offScreen().isNull());
    }
    qInfo() << mesh.triangle_count << "triangles at 1920 x 1080: first picture after" << first << "ms, the next every"
            << double(timer.elapsed()) / PICTURES << "ms, fetching it included";
    QVERIFY(view.renderer().mistakes().empty());
}

QTEST_MAIN(ViewportTest)
#include "viewport_test.moc"
