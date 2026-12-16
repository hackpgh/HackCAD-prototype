// The view from straight below: its label, the marks of front and back, and the ghosts of what is on the top, without a display
// (R-VIEW-004, R-VIEW-014 TC-2, SCR-SHELL-06.E4 and E5).
#include "../core/eval_fixtures.h"
#include "../core/timing.h"
#include "../render/solids.h"

#include "axis_widget.h"
#include "bottom_view.h"
#include "drawn_fixture.h"
#include "rule_list.h"
#include "sketch_clash_card.h"
#include "theme.h"
#include "view_cube.h"

#include <QAbstractButton>
#include <QDir>
#include <QElapsedTimer>
#include <QImage>
#include <QPainter>

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <initializer_list>
#include <optional>
#include <tuple>
#include <utility>
#include <vector>

namespace {

constexpr double INCH = 25.4;
constexpr double WIDTH = 20 * INCH, DEPTH = 14 * INCH, HEIGHT = 0.75 * INCH;
const Vec3 HOLE{2 * INCH, 2 * INCH, 0};                        // the middle of the hole, on the bottom
const Vec3 SLOT{6 * INCH, 4 * INCH, HEIGHT - 0.375 * INCH};    // the low corner of the slot's floor, which is 8 x 3 in

// The plate of TC-1: a hole of 1 in near the left front corner.
kernel::Shape holed() { return solids::cut(solids::block(0, 0, 0, WIDTH, DEPTH, HEIGHT), solids::cylinder(HOLE.x, HOLE.y, -1, INCH / 2, HEIGHT + 2)); }
// The plate of TC-2: with a slot too, 3/8 in deep from the top.
kernel::Shape slotted() { return solids::cut(holed(), solids::block(SLOT.x, SLOT.y, SLOT.z, 8 * INCH, 3 * INCH, HEIGHT)); }

// What a window shows of the view from below.
struct Below {
    StartWindow &window;
    Viewport &view;

    BottomView &bottom() const { return *view.findChild<BottomView *>(); }
    QWidget *label() const { return window.findChild<QWidget *>(u"SCR-SHELL-06.E4"_s); }
    QWidget *marks() const { return window.findChild<QWidget *>(u"SCR-SHELL-06.E5"_s); }
    QWidget *mark(const QString &text) const {
        for (auto *one : marks()->findChildren<QLabel *>())
            if (one->text() == text)
                return one;
        return nullptr;
    }
    QRect place(const QWidget *widget) const { return {widget->mapTo(&view, QPoint()), widget->size()}; }
    // Draws, and lets the widgets follow.
    QImage draw() const {
        const auto picture = view.offScreen();
        for (int i = 0; i < 3; ++i)
            QApplication::processEvents();
        return picture;
    }
    // Whether all three are there, or none; a half is a failure.
    bool shows() const {
        draw();
        const bool there = label()->isVisible();
        for (const auto *mark : {mark(u"FRONT"_s), mark(u"BACK"_s)})
            if (mark->isVisible() != there)
                qWarning("the label and the marks are not there together");
        return there;
    }
    // Whether the view says that it is the bottom view when it is one, and only then; also in the very next picture.
    bool agrees() const {
        const bool is = BottomView::isFlipped(view.camera());
        return shows() == is && (bottom().ghosts() == nullptr || is);
    }
    bool arrives() const {
        return QTest::qWaitFor([this] { return !view.isMoving(); });
    }
    const render::Ghosts *ghosts() const {
        if (!QTest::qWaitFor([this] { return draw(), bottom().ghosts() != nullptr; }, 20000))
            return nullptr;
        draw(); // with them in it
        return bottom().ghosts();
    }
    double ratio() const { return view.devicePixelRatio(); }
    // How many pixels of a part of the view are not of its background.
    int ink(const QImage &picture, const QRect &part) const {
        const auto ground = viewColours(qApp->palette()).background.rgb();
        int count = 0;
        for (int y = int(part.top() * ratio()); y < int(part.bottom() * ratio()); ++y)
            for (int x = int(part.left() * ratio()); x < int(part.right() * ratio()); ++x)
                count += picture.valid(x, y) && difference(picture.pixel(x, y), ground) > 60;
        return count;
    }
};

// A plate that no command can make yet, seen from below.
struct Plate : Opened {
    Below below{window, view};

    explicit Plate(const kernel::Shape &shape = holed(), QSize size = {1280, 800}) : Opened("", size) {
        show(shape);
        fromBelow();
    }
    void show(const kernel::Shape &shape) {
        const auto mesh = solids::mesh(shape);
        const auto given = mesh.view();
        view.setBody(u"plate"_s, &given);
    }
    void fromBelow(double height = 500, bool perspective = false) { look(StandardView::bottom, {WIDTH / 2, DEPTH / 2, HEIGHT / 2}, height, perspective); }
};

// The runs of inked and bare pixels along a level line of the picture, in units of the view.
std::vector<std::pair<bool, double>> runs(const QImage &picture, double y, double from, double to, double ratio, QRgb bare) {
    std::vector<std::pair<bool, double>> found;
    for (int x = int(from * ratio); x < int(to * ratio); ++x) {
        int most = 0; // the line may lie between two rows
        for (int row = int(y * ratio) - 1; row <= int(y * ratio) + 1; ++row)
            most = std::max(most, difference(picture.pixel(x, row), bare));
        const bool inked = most > 30;
        if (found.empty() || found.back().first != inked)
            found.emplace_back(inked, 0);
        found.back().second += 1 / ratio;
    }
    return found;
}

double meanInk(const std::vector<std::pair<bool, double>> &found) {
    double sum = 0;
    int count = 0;
    for (std::size_t i = 1; i + 1 < found.size(); ++i) // the ends are cut
        if (found[i].first) {
            sum += found[i].second;
            ++count;
        }
    return count ? sum / count : 0;
}

// The colour furthest from the bare one near a line.
QColor strongest(const QImage &picture, double y, double from, double to, double ratio, QRgb bare) {
    QRgb found = bare;
    for (int x = int(from * ratio); x < int(to * ratio); ++x)
        for (int row = int(y * ratio) - 1; row <= int(y * ratio) + 1; ++row)
            if (difference(picture.pixel(x, row), bare) > difference(found, bare))
                found = picture.pixel(x, row);
    return QColor(found);
}

const std::array<std::pair<Theme, const char *>, 3> THEMES{{{Theme::Light, "light"}, {Theme::Dark, "dark"}, {Theme::HighContrast, "contrast"}}};

} // namespace

class ViewportBottomTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void init() { useTheme(Theme::Light); }

    void labelAndMarksOnlyFromBelow();
    void everyWayInAndOut();
    void theWidgetTiltsItAway();
    void withinOneDegree();
    void anotherProject();
    void markedWhereTheFrontIs();
    void ghostsOfWhatIsOnTheTop();
    void ghostsAreNotPicked();
    void ghostsAreToldApart();
    void sketchOnTheBottom();
    void neverAnOutdatedGhost();
    void ghostsWaitForARebuild();
    void coversNoControl();
    void besideTheCard();
    void theWindowGoesOn();
    void closedWhileItLooks();
    void pictures();
};

VIEWPORT_INIT_TEST_CASE(ViewportBottomTest)

// TC-1 of R-VIEW-004, C1, C2, C3 and C6.
void ViewportBottomTest::labelAndMarksOnlyFromBelow() {
    Plate on;
    const auto &below = on.below;
    on.view.setCamera({{WIDTH / 2, DEPTH / 2, 0}, 20, -40, 700, false});
    QVERIFY(!below.shows());
    auto &cube = *on.view.findChild<ViewCube *>(u"SCR-SHELL-06.E1"_s);
    const auto face = cube.placeOf(render::direction(StandardView::bottom));
    QVERIFY(face);
    on.click(cube.mapTo(&on.view, *face));
    QVERIFY(below.arrives());
    QVERIFY(below.shows());
    QCOMPARE(qobject_cast<QLabel *>(below.label())->text(), u"Bottom (flipped on X)"_s);
    QCOMPARE(below.label()->accessibleName(), u"Bottom (flipped on X)"_s);

    // Left stays left, the front is above.
    const auto hole = on.seen(HOLE), middle = on.seen({WIDTH / 2, DEPTH / 2, 0});
    QVERIFY(hole.x() < middle.x() && hole.y() < middle.y());
    const auto picture = below.draw();
    QVERIFY(hasColour(picture, hole * below.ratio(), viewColours(qApp->palette()).background)); // it goes through
    QVERIFY(below.place(below.mark(u"FRONT"_s)).center().y() < on.seen({0, 0, 0}).y() + 1);
    QVERIFY(below.place(below.mark(u"BACK"_s)).center().y() > on.seen({0, DEPTH, 0}).y() - 1);
    // The picture has them, where the widgets say.
    const auto label = below.place(below.label()), front = below.place(below.mark(u"FRONT"_s)), back = below.place(below.mark(u"BACK"_s));
    for (const auto &place : {label, front, back})
        QVERIFY(below.ink(picture, place) > 20);

    // Five degrees of an orbit, and the next picture is without them.
    auto camera = on.view.camera();
    camera.elevation += 5;
    on.view.setCamera(camera);
    const auto away = on.view.offScreen();
    QCOMPARE(below.ink(away, label), 0);
    QVERIFY(!below.shows());
    QVERIFY(!below.marks()->isVisible());
    on.fromBelow();
    QVERIFY(below.shows());
    on.drag(Qt::MiddleButton, {400, 400}, {400, 420});
    QVERIFY(!(BottomView::isFlipped(on.view.camera())));
    QVERIFY(!below.shows());
}

// C6, and "every way into and out of the view".
void ViewportBottomTest::everyWayInAndOut() {
    Plate on;
    const auto &below = on.below;
    const auto key = [&](Qt::Key which) { QTest::keyClick(&on.view, which); };
    QVERIFY(QTest::qWaitForWindowActive(&on.window));
    const auto action = [&](const QString &name) {
        for (auto *one : on.view.viewActions())
            if (one->objectName() == name)
                return one;
        return static_cast<QAction *>(nullptr);
    };
    auto *swap = on.window.findChild<QAbstractButton *>(u"SCR-SHELL-06.E8"_s);
    auto *axes = on.window.findChild<AxisWidget *>(u"SCR-SHELL-06.E7"_s);
    QVERIFY(action(u"viewBottom"_s) && swap && axes);

    const std::vector<std::pair<const char *, std::function<void()>>> in{
        {"key", [&] { key(Qt::Key_6); }},
        {"menu", [&] { action(u"viewBottom"_s)->trigger(); }},
        {"a place that it comes back to", [&] { on.view.goTo({{{WIDTH / 2, DEPTH / 2, 0}, 0, -90, 400, true}, false}); }},
        {"ball", [&] {
             swap->click();
             on.look(StandardView::front, {WIDTH / 2, DEPTH / 2, 0}, 500);
             on.click(axes->mapTo(&on.view, axes->placeOf(StandardView::bottom)));
         }},
    };
    const std::vector<std::pair<const char *, std::function<void()>>> out{
        {"key", [&] { key(Qt::Key_1); }},
        {"top", [&] { key(Qt::Key_5); }},
        {"menu", [&] { on.view.turnTo(StandardView::right); }},
        {"drag", [&] { on.drag(Qt::MiddleButton, {300, 300}, {330, 320}); }},
        {"place", [&] { on.view.setPlace({{{0, 0, 0}, 45, 30, 400, true}, false}); }},
    };
    for (const auto &[how, go] : in) {
        on.view.turnTo(StandardView::isometric);
        QVERIFY(below.arrives());
        QVERIFY2(!below.shows(), how);
        go();
        QVERIFY(below.agrees()); // also on the way
        QVERIFY(below.arrives());
        QVERIFY2(below.shows(), how);
    }
    for (const auto &[how, go] : out) {
        on.view.turnTo(StandardView::bottom);
        QVERIFY(below.arrives());
        QVERIFY(below.shows());
        go();
        QVERIFY(below.agrees());
        QVERIFY(below.arrives());
        QVERIFY2(!below.shows(), how);
    }
    // What stays in the view keeps it: fit, zoom, shifting, and the projection.
    on.view.turnTo(StandardView::bottom);
    QVERIFY(below.arrives());
    on.view.zoomToFit();
    QVERIFY(below.arrives());
    QVERIFY(below.shows());
    on.wheel({300, 300}, 2);
    QVERIFY(below.arrives());
    QVERIFY(below.shows());
    for (const bool perspective : {true, false}) {
        on.view.setPerspective(perspective);
        QVERIFY(below.arrives());
        QVERIFY(below.shows());
    }
    // Nothing in the view is nothing from below.
    on.view.setBody(u"plate"_s, nullptr);
    QVERIFY(!below.shows());
}

// The end of TC-2 of R-VIEW-014, C8: key 6, then a slight drag on the widget, or a turn of its ring.
void ViewportBottomTest::theWidgetTiltsItAway() {
    Plate on;
    const auto &below = on.below;
    QVERIFY(QTest::qWaitForWindowActive(&on.window));
    on.window.findChild<QAbstractButton *>(u"SCR-SHELL-06.E8"_s)->click();
    auto *axes = on.window.findChild<AxisWidget *>(u"SCR-SHELL-06.E7"_s);
    const auto middle = axes->mapTo(&on.view, QPointF(axes->width() / 2.0, axes->height() / 2.0));
    const double ring = AxisWidget::RADIUS * axes->width() / AxisWidget::SIDE;
    const auto rim = [&](double degrees) {
        return middle + QPointF(std::cos(degrees / 57.29577951308232), -std::sin(degrees / 57.29577951308232)) * ring;
    };
    const auto back = [&] {
        QTest::keyClick(&on.view, Qt::Key_6);
        return below.arrives() && below.shows();
    };
    const auto press = [&](const QPointF &at) { on.mouse(QEvent::MouseButtonPress, at, Qt::LeftButton, Qt::LeftButton); };
    const auto pull = [&](const QPointF &at) { on.mouse(QEvent::MouseMove, at, Qt::NoButton, Qt::LeftButton); };
    const auto release = [&](const QPointF &at) { on.mouse(QEvent::MouseButtonRelease, at, Qt::LeftButton, Qt::NoButton); };
    on.look(StandardView::front, {WIDTH / 2, DEPTH / 2, 0}, 500);
    QVERIFY(!below.shows());

    const QPointF from = middle + QPointF(10, 8);
    for (const auto &way : {QPointF(1, 0), QPointF(0, 1), QPointF(-1, -1)}) {
        QVERIFY(back());
        press(from);
        bool left = false;
        for (int i = 1; i <= 12 && !left; ++i) { // while the button is still down
            pull(from + way * i);
            QVERIFY(below.agrees());
            left = !BottomView::isFlipped(on.view.camera());
        }
        QVERIFY(left);
        QVERIFY(!below.label()->isVisible());
        release(from + way * 12);
        QVERIFY(below.agrees());
    }
    QVERIFY(back()); // rolled about the view direction: still from straight below, but the front is no longer at the top
    press(rim(200));
    for (int i = 1; i <= 10; ++i) {
        pull(rim(200 + i));
        QVERIFY(below.agrees());
    }
    release(rim(210));
    QVERIFY(!below.shows());
    QVERIFY(back());
}

void ViewportBottomTest::withinOneDegree() {
    render::Camera camera{{0, 0, 0}, 0, -90, 100, false};
    QVERIFY(BottomView::isFlipped(camera));
    for (const auto &[azimuth, elevation, is] : std::initializer_list<std::tuple<double, double, bool>>{
             {0, -89.1, true}, {0, -88.9, false}, {0.9, -90, true}, {-0.9, -90, true}, {1.1, -90, false}, {359.5, -90, true}, {360, -90, true},
             {90, -90, false}, {180, -90, false}, {0, 90, false}, {0, 0, false}}) {
        camera.azimuth = azimuth;
        camera.elevation = elevation;
        QCOMPARE(BottomView::isFlipped(camera), is);
    }
}

void ViewportBottomTest::anotherProject() {
    Opened on(R"("width":80,"depth":50,"distance":20)");
    const Below below{on.window, on.view};
    on.view.turnTo(StandardView::bottom);
    QVERIFY(below.arrives());
    QVERIFY(below.shows());
    QVERIFY(below.ghosts());
    on.project.create(u"print3d"_s);
    QVERIFY(below.agrees() || on.view.scene().bodies().empty());
    QVERIFY(!below.shows()); // it has nothing in it
    runCommand(on.project, "create_part", R"({"name":"Other"})");
    runCommand(on.project, "add_extrude", R"({"part":"part-1","width":30,"depth":60,"distance":5})");
    QVERIFY(below.arrives());
    QVERIFY(below.agrees());
}

// C3: above the part and below it, or inside, or at the border when the edge is out of sight.
void ViewportBottomTest::markedWhereTheFrontIs() {
    Plate on;
    const auto &below = on.below;
    for (const double height : {1500.0, 700.0, 500.0, 360.0, 200.0, 60.0})
        for (const bool perspective : {false, true}) {
            on.fromBelow(height, perspective);
            QVERIFY2(below.shows(), qPrintable(QString::number(height)));
            const auto front = below.place(below.mark(u"FRONT"_s)), back = below.place(below.mark(u"BACK"_s));
            QVERIFY(on.view.rect().contains(front) && on.view.rect().contains(back));
            QVERIFY2(front.bottom() < back.top(), qPrintable(QString::number(height)));
        }
    on.look(StandardView::bottom, {5000, 0, 0}, 500, false); // nothing of it is in the picture
    below.draw();
    QVERIFY(below.label()->isVisible() && !below.marks()->isVisible());
}

// TC-2 of R-VIEW-004, the part about the picture: C4.
void ViewportBottomTest::ghostsOfWhatIsOnTheTop() {
    Plate on(slotted());
    const auto *ghosts = on.below.ghosts();
    QVERIFY(ghosts);
    QVERIFY(!ghosts->pockets.empty());
    QVERIFY(ghosts->outlines.empty()); // the hole goes through, and nothing stands on the top
    Vec3 low{1e9, 1e9, 1e9}, high{-1e9, -1e9, -1e9};
    for (const auto &line : ghosts->pockets)
        for (const auto &p : line) {
            low = {std::min(low.x, p.x), std::min(low.y, p.y), std::min(low.z, p.z)};
            high = {std::max(high.x, p.x), std::max(high.y, p.y), std::max(high.z, p.z)};
        }
    QVERIFY(length(low - SLOT) < 0.01);
    QVERIFY(std::abs(high.x - SLOT.x - 8 * INCH) < 0.01 && std::abs(high.y - SLOT.y - 3 * INCH) < 0.01);

    on.show(solids::join(holed(), solids::block(SLOT.x, SLOT.y, HEIGHT, 50, 50, 10)));
    ghosts = on.below.ghosts();
    QVERIFY(ghosts && !ghosts->outlines.empty() && ghosts->pockets.empty());
    on.view.turnTo(StandardView::top);
    QVERIFY(on.below.arrives());
    on.below.draw();
    QVERIFY(!on.below.bottom().ghosts()); // C6
}

void ViewportBottomTest::ghostsAreNotPicked() {
    Plate on(slotted());
    QVERIFY(on.below.ghosts());
    for (const auto &at : {SLOT, SLOT + Vec3{4 * INCH, 0, 0}, SLOT + Vec3{0, INCH, 0}}) {
        on.move(on.seen(at));
        QVERIFY(on.view.hovered());
        QCOMPARE(on.view.hovered()->kind, Kind::face);
        on.click(on.seen(at));
        QCOMPARE(on.selected().size(), std::size_t(1));
        QCOMPARE(on.selected().front().kind, Kind::face);
        on.window.selection().clear();
    }
    // Nor do the texts take clicks.
    QVERIFY(on.below.label()->testAttribute(Qt::WA_TransparentForMouseEvents) && on.below.marks()->testAttribute(Qt::WA_TransparentForMouseEvents));
    on.fromBelow(300);
    on.below.draw();
    const auto front = on.below.place(on.below.mark(u"FRONT"_s));
    on.click(QPointF(front.center()));
    QCOMPARE(on.selected().size(), std::size_t(1));
}

// Dashes and dots differ from edges and from each other without colour, in every theme, and what is below them still shows.
void ViewportBottomTest::ghostsAreToldApart() {
    Plate on(solids::join(slotted(), solids::block(SLOT.x, 9 * INCH, HEIGHT, 8 * INCH, 3 * INCH, 10)));
    QVERIFY(on.below.ghosts());
    for (const auto &[theme, name] : THEMES) {
        useTheme(theme);
        for (int i = 0; i < 3; ++i)
            QApplication::processEvents();
        const auto picture = on.below.draw();
        const double ratio = on.below.ratio();
        const auto bare = picture.pixel((on.seen({15 * INCH, 2 * INCH, 0}) * ratio).toPoint());
        const double from = on.seen({SLOT.x, 0, 0}).x() + 4, to = on.seen({SLOT.x + 8 * INCH, 0, 0}).x() - 4;
        const double pocket = on.seen({0, SLOT.y, 0}).y(), outline = on.seen({0, 9 * INCH, 0}).y(), edge = on.seen({0, 0, 0}).y();
        const auto dashed = runs(picture, pocket, from, to, ratio, bare), dotted = runs(picture, outline, from, to, ratio, bare),
                   plain = runs(picture, edge, from, to, ratio, bare);
        const auto seen = u"%1: dashes %2 of %3, dots %4 of %5"_s.arg(QLatin1StringView(name)).arg(dashed.size()).arg(meanInk(dashed)).arg(dotted.size()).arg(meanInk(dotted));
        QCOMPARE(plain.size(), std::size_t(1)); // an edge has no gaps
        QVERIFY2(dashed.size() > 20 && dotted.size() > dashed.size(), qPrintable(seen));
        QVERIFY2(meanInk(dashed) > meanInk(dotted) * 1.5, qPrintable(seen));
        const double dash = contrast(strongest(picture, pocket, from, to, ratio, bare), QColor(bare)),
                     dot = contrast(strongest(picture, outline, from, to, ratio, bare), QColor(bare)),
                     full = contrast(strongest(picture, edge, from, to, ratio, bare), QColor(bare));
        qInfo().noquote() << seen << "contrast" << dash << dot << "and of an edge" << full;
        QVERIFY2(dash >= 3 && dot >= 2, qPrintable(seen));
        QVERIFY(dot < full);
    }
}

// TC-2 of R-VIEW-004, C5: a sketch on the bottom face has no hold on a ghost, but on what is projected.
void ViewportBottomTest::sketchOnTheBottom() {
    Drawn on;
    const Below below{on.window, on.view};
    on.mode().finish();
    QVERIFY(runCommand(on.project, "add_extrude", R"({"part":"part-1","width":100,"depth":80,"distance":10})"));
    QVERIFY(runCommand(on.project, "add_extrude", R"({"part":"part-1","width":37.3,"depth":23.7,"distance":20})")); // it stands on the top
    const auto look = [&](StandardView from) { on.look(from, {50, 40, 0}, on.view.height() / 4.0, false); };
    look(StandardView::bottom);
    QVERIFY(below.shows());
    on.window.selection().clear();
    on.click(on.seen({70, 60, 0}));
    QCOMPARE(int(on.selected().size()), 1);
    on.press(Qt::Key_S);
    QVERIFY(on.mode().sketch());
    QVERIFY(below.arrives());
    QVERIFY(below.agrees());
    look(StandardView::bottom);
    QVERIFY(below.shows()); // a sketch does not take them away
    const auto *ghosts = below.ghosts();
    QVERIFY(ghosts && !ghosts->outlines.empty());

    const Vec3 corner{37.3, 23.7, 0};
    // A line that begins beside the corner of the ghost, nearer than anything snaps, and where its start came to lie in the model.
    const auto start = [&](const QPointF &beside) {
        const auto before = on.shapes(u"line"_s).size();
        on.press(Qt::Key_L);
        on.click(on.seen(corner) + beside);
        on.click(on.seen({80, 60, 0}));
        on.press(Qt::Key_Escape);
        on.press(Qt::Key_Escape);
        const auto lines = on.shapes(u"line"_s);
        if (lines.size() != before + 1)
            return Vec3{-1e9, 0, 0};
        return on.mode().sketch()->place.at(point(lines.last()["start"_L1]));
    };
    const QPointF beside(3, 2);
    const auto free = start(beside);
    const double off = length(free - corner);
    QVERIFY2(off > 0.5 && off < 3, qPrintable(QString::number(off)));
    on.project.undo();

    // Its edge is projected from above, where it can be seen; then it holds, also from below.
    look(StandardView::top);
    QVERIFY(below.agrees());
    on.tool(u"project"_s)->trigger();
    on.click(on.seen({18, 23.7, 20}));
    QCOMPARE(on.shapes(u"line"_s).size(), 1);
    on.press(Qt::Key_Escape);
    look(StandardView::bottom);
    QVERIFY(below.shows());
    const auto held = start(beside);
    QVERIFY2(length(held - corner) < 0.01, qPrintable(QString::number(length(held - corner))));
}

void ViewportBottomTest::neverAnOutdatedGhost() {
    Plate on(slotted());
    QVERIFY(on.below.ghosts());
    const auto with = on.below.draw();
    on.show(solids::block(0, 0, 0, WIDTH, DEPTH, HEIGHT));
    QVERIFY(!on.below.bottom().ghosts()); // at once
    const auto y = on.seen(SLOT).y(), from = on.seen(SLOT).x() + 4, to = from + 100;
    const double ratio = on.below.ratio();
    const auto bare = with.pixel((on.seen({15 * INCH, 2 * INCH, 0}) * ratio).toPoint());
    QVERIFY(runs(with, y, from, to, ratio, bare).size() > 10);
    QCOMPARE(runs(on.view.offScreen(), y, from, to, ratio, bare).size(), std::size_t(1));
    // Changed again and again while it looks: what is found belongs to the last.
    for (int i = 0; i < 10; ++i) {
        on.show(solids::cut(holed(), solids::block(SLOT.x + i, SLOT.y, SLOT.z, 100, 50, HEIGHT)));
        on.view.offScreen();
        if (i % 3 == 0)
            QApplication::processEvents();
    }
    const auto *ghosts = on.below.ghosts();
    QVERIFY(ghosts && !ghosts->pockets.empty());
    double least = 1e9;
    for (const auto &line : ghosts->pockets)
        for (const auto &p : line)
            least = std::min(least, p.x);
    QVERIFY(std::abs(least - SLOT.x - 9) < 0.01);
}

// R-HIST-002: while the core computes, the model that is shown keeps its own ghosts, and the new one gets new ones.
void ViewportBottomTest::ghostsWaitForARebuild() {
    Opened on(R"("width":100,"depth":80,"distance":10.5)");
    QVERIFY(runCommand(on.project, "add_extrude", R"({"part":"part-1","width":40,"depth":30,"distance":20.5})"));
    const Below below{on.window, on.view};
    on.look(StandardView::bottom, {50, 40, 0}, 200, false);
    const auto reach = [&] {
        double most = 0;
        if (const auto *ghosts = below.bottom().ghosts())
            for (const auto &line : ghosts->outlines)
                for (const auto &p : line)
                    most = std::max(most, p.x);
        return most;
    };
    QVERIFY(below.ghosts());
    QVERIFY(std::abs(reach() - 40) < 0.01);
    evals::Gate gate;
    const evals::Probed probe([&gate](const eval::Step &step) -> std::optional<kernel::Failure> {
        gate.pass(step.values.at("width"));
        return {};
    });
    const auto atTheEnd = qScopeGuard([&gate] { gate.open(); });
    gate.open(50);
    QVERIFY(sendCommand(on.project, "edit_extrude", R"({"feature":"extrude-2","width":60.25})"));
    QVERIFY(gate.came(60.25));
    QVERIFY(below.shows());
    QVERIFY(std::abs(reach() - 40) < 0.01);
    gate.open();
    QVERIFY(on.project.waitForRebuild());
    QVERIFY(!below.bottom().ghosts() || std::abs(reach() - 60.25) < 0.01);
    QVERIFY(below.ghosts());
    QVERIFY(std::abs(reach() - 60.25) < 0.01);
}

// Neither the cube or the widget, its buttons and the modes, nor the hint line and the banner, at any size of window and letters.
void ViewportBottomTest::coversNoControl() {
    Opened on(R"("width":508,"depth":355.6,"distance":19)", {1000, 640});
    const Below below{on.window, on.view};
    const auto free = [&](const QString &when) {
        below.draw();
        QVERIFY2(below.label()->isVisible(), qPrintable(when));
        const auto label = below.place(below.label()), front = below.place(below.mark(u"FRONT"_s)), back = below.place(below.mark(u"BACK"_s));
        const auto corner = QRect(on.view.corner().mapTo(&on.view, QPoint()), on.view.corner().size());
        for (const auto &text : {label, front, back}) {
            QVERIFY2(on.view.rect().contains(text), qPrintable(when));
            QVERIFY2(!text.intersects(corner), qPrintable(when));
            for (const auto *button : on.view.findChildren<QAbstractButton *>())
                if (button->isVisible())
                    QVERIFY2(!text.intersects(QRect(button->mapTo(&on.view, QPoint()), button->size())), qPrintable(when));
        }
        QVERIFY2(!label.intersects(front) && !label.intersects(back) && !front.intersects(back), qPrintable(when));
        QVERIFY2(label.width() * label.height() < on.view.width() * on.view.height() / 12, qPrintable(when)); // quiet
        for (const auto &name : {u"hint"_s, u"SCR-MODEL-01.E5"_s}) // both lie beside the view, and not over it
            if (const auto *other = on.window.findChild<QWidget *>(name); other && other->isVisible())
                QVERIFY2(!QRect(other->mapTo(&on.window, QPoint()), other->size()).intersects(QRect(on.view.mapTo(&on.window, label.topLeft()), label.size())),
                         qPrintable(when));
    };
    for (const bool fails : {false, true}) {
        if (fails) // the banner of a step that failed, which makes the view lower
            QVERIFY(runCommand(on.project, "add_parameter", R"({"name":"h","formula":"19 mm"})") &&
                    runCommand(on.project, "edit_extrude", R"({"feature":"extrude-1","distance":"h"})") &&
                    runCommand(on.project, "edit_parameter", R"({"parameter":"parameter-1","formula":"-5 mm"})"));
        for (const int scale : {100, 150}) {
            on.settings.setScale(scale);
            for (int width = 640; width <= 1400; width += 190) {
                on.window.resize(width, width * 5 / 8);
                for (int i = 0; i < 3; ++i)
                    QApplication::processEvents();
                for (const double height : {1100.0, 500.0, 250.0}) {
                    on.look(StandardView::bottom, {254, 178, 0}, height, false);
                    free(u"%1 % in %2 x %3, %4 mm%5"_s.arg(scale).arg(on.view.width()).arg(on.view.height()).arg(height).arg(fails ? u" with a banner"_s : QString()));
                    if (QTest::currentTestFailed())
                        return;
                }
            }
        }
        on.settings.setScale(100);
    }
}

void ViewportBottomTest::besideTheCard() {
    Drawn on(QSize(1100, 720));
    const Below below{on.window, on.view};
    QVERIFY(runCommand(on.project, "add_extrude", R"({"part":"part-1","width":60,"depth":40,"distance":5})"));
    on.openWith(R"({"id":"line-1","kind":"line","start":[0,0],"end":[60,0]})", R"({"id":"w-1","type":"length","refs":[{"entity":"line-1"}],"value":60})");
    on.mode().rules().add(u"length"_s, {{u"line-1"_s, {}}}, 50); // the card asks what to do
    auto *card = on.view.findChild<SketchClashCard *>();
    for (const Vec3 &centre : {Vec3{30, 20, 0}, Vec3{30, 60, 0}, Vec3{30, -30, 0}, Vec3{0, 0, 0}})
        for (const double height : {80.0, 180.0}) {
            on.look(StandardView::bottom, centre, height, false);
            below.draw();
            below.draw(); // the card finds its place after the picture
            QVERIFY(card && card->isVisible());
            for (const auto *text : {below.label(), below.mark(u"FRONT"_s), below.mark(u"BACK"_s)})
                if (text->isVisible())
                    QVERIFY(!below.place(text).intersects(card->geometry()));
            QVERIFY(below.label()->isVisible());
        }
}

// A hundred pockets: the thread of the window only starts the search and draws what it has found.
void ViewportBottomTest::theWindowGoesOn() {
    auto shape = solids::block(0, 0, 0, 500, 500, 20);
    for (int i = 0; i < 10; ++i)
        for (int k = 0; k < 10; ++k)
            shape = solids::cut(shape, solids::cylinder(30 + 48 * i, 30 + 48 * k, 10, 12, 20));
    Opened on("");
    const Below below{on.window, on.view};
    const auto mesh = solids::mesh(shape);
    const auto given = mesh.view();
    on.view.setBody(u"plate"_s, &given);
    const auto median = [&] {
        std::vector<double> times;
        for (int i = 0; i < 15; ++i) {
            auto camera = on.view.camera();
            camera.height *= 1.01;
            on.view.setCamera(camera);
            render::View picture;
            picture.camera = camera;
            picture.size = on.view.pixelSize();
            picture.scale = on.view.devicePixelRatio();
            QElapsedTimer clock;
            clock.start();
            below.bottom().draw(picture, viewColours(qApp->palette()));
            times.push_back(double(clock.nsecsElapsed()) / 1e6);
            if (picture.labels.size() != 3)
                qWarning("not all texts are drawn");
        }
        std::sort(times.begin(), times.end());
        return times[times.size() / 2];
    };
    on.look(StandardView::bottom, {250, 250, 0}, 600, false);
    on.view.offScreen();
    const double searching = median();
    QVERIFY(below.ghosts());
    const double there = median();
    qInfo() << "the layer takes" << searching << "ms while it looks for ghosts and" << there << "ms with them";
    if (timing::SLOW_BUILD.empty() && !timing::SIMULATOR)
        QVERIFY(std::max(searching, there) < 4);
}

void ViewportBottomTest::closedWhileItLooks() {
    for (int i = 0; i < 5; ++i) {
        Plate on(slotted());
        on.view.offScreen();
    }
}

// Only for people, in the folder that HACKCAD_BOTTOM_PICTURES names.
void ViewportBottomTest::pictures() {
    const QDir folder(qEnvironmentVariable("HACKCAD_BOTTOM_PICTURES"));
    if (!qEnvironmentVariableIsSet("HACKCAD_BOTTOM_PICTURES"))
        QSKIP("HACKCAD_BOTTOM_PICTURES names no folder");
    QVERIFY(folder.mkpath(u"."_s));
    const auto scale = qRound(qGuiApp->devicePixelRatio() * 100);
    Plate on(solids::join(slotted(), solids::block(SLOT.x, 9 * INCH, HEIGHT, 8 * INCH, 3 * INCH, 10)), scale > 100 ? QSize(1000, 640) : QSize(1280, 800));
    for (const auto &[theme, name] : THEMES) {
        useTheme(theme);
        QImage both; // the view from below, beside the one from above
        for (const auto from : {StandardView::bottom, StandardView::top}) {
            on.look(from, {WIDTH / 2, DEPTH / 2, 0}, 520, true);
            if (from == StandardView::bottom)
                QVERIFY(on.below.ghosts());
            on.below.draw();
            on.below.draw(); // some controls take the new colours a moment later
            QApplication::processEvents();
            const auto picture = on.window.grab().toImage();
            if (both.isNull()) {
                both = QImage(picture.width() * 2, picture.height(), QImage::Format_RGB32);
                both.setDevicePixelRatio(picture.devicePixelRatio());
            }
            QPainter(&both).drawImage(QPointF(from == StandardView::bottom ? 0 : on.window.width(), 0), picture);
            QVERIFY(picture.save(folder.filePath(
                u"%1 %2 %3.png"_s.arg(from == StandardView::bottom ? u"bottom"_s : u"top"_s, QLatin1StringView(name)).arg(scale))));
        }
        QVERIFY(both.save(folder.filePath(u"bottom beside top %1 %2.png"_s.arg(QLatin1StringView(name)).arg(scale))));
    }
}

QTEST_MAIN(ViewportBottomTest)
#include "viewport_bottom_test.moc"
