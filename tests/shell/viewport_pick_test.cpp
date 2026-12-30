// The 3D view without a display, picking: lit item, add and clear, drag boxes, the selection following the model (R-VIEW-003).
#include "viewport_fixture.h"
#include "../render/seams.h"
#include "interface_scale.h"
#include "left_behind.h"
#include "theme.h"
#include "view_cube.h"

#include <QAction>
#include <QClipboard>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QTemporaryDir>

class ViewportPickTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void init() {
        setInterfaceScale(100);
        useTheme(Theme::Light);
    }
    void cleanupTestCase() { setInterfaceScale(100); }

    void litIsPicked();
    void betweenTwoTriangles();
    void addClearChainBody();
    void dragBoxes();
    void atEveryScale_data();
    void atEveryScale();
    void selectionFollowsTheModel();
};

VIEWPORT_INIT_TEST_CASE(ViewportPickTest)

// R-VIEW-003 TC-1
void ViewportPickTest::litIsPicked() {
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

// R-VIEW-003 TC-5, on a plain box and on one with six holes from the top to the bottom.
void ViewportPickTest::betweenTwoTriangles() {
    Opened opened(R"("width":40,"depth":40,"distance":40)");
    auto &view = opened.view;
    const auto pointAtAll = [&](StandardView from, bool perspective, const Vec3 &outwards) {
        opened.look(from, {20, 20, 20}, 60, perspective);
        const auto &body = *view.scene().find("extrude-1");
        quint32 face = 1; // the faces are counted from 1
        while (face < body.faces.size()) {
            const auto &normal = body.vertices[body.triangles[body.faces[face].first]].normal;
            if (dot({normal[0], normal[1], normal[2]}, outwards) > 0.999)
                break;
            ++face;
        }
        QVERIFY(face < body.faces.size());
        const auto height = [&](const auto &p) { return dot({p[0], p[1], p[2]}, outwards); };
        const double here = height(body.vertices[body.triangles[body.faces[face].first]].position);
        int points = 0;
        for (const auto &[low, high] : seams::of(body, body.faces[face]).sides) {
            for (int i = 0; i <= 10; ++i) {
                const QPointF at = opened.seen(low + (high - low) * (0.25 + 0.05 * i));
                const auto isNear = [&](const auto &s) { // an edge of the face within reach would be taken before it
                    if (std::abs(height(s.from) - here) > 1e-3 || std::abs(height(s.to) - here) > 1e-3)
                        return false;
                    const QPointF p = opened.seen({s.from[0], s.from[1], s.from[2]}), q = opened.seen({s.to[0], s.to[1], s.to[2]}) - p;
                    const double size = std::max(QPointF::dotProduct(q, q), 1e-12);
                    const QPointF off = at - p - q * std::clamp(QPointF::dotProduct(at - p, q) / size, 0.0, 1.0);
                    return std::hypot(off.x(), off.y()) < 7;
                };
                if (std::ranges::any_of(body.segments, isNear))
                    continue;
                ++points;
                opened.move(at);
                const Item expected{"extrude-1", Kind::face, face};
                QVERIFY(view.hovered());
                QCOMPARE(*view.hovered(), expected);
                opened.click(at);
                QCOMPARE(opened.selected(), std::vector<Item>{expected});
            }
        }
        QVERIFY(points >= 11);
    };
    const auto pointAtEachView = [&] {
        for (const auto &[from, outwards] : {std::pair{StandardView::front, Vec3{0, -1, 0}}, {StandardView::top, Vec3{0, 0, 1}}, {StandardView::right, Vec3{1, 0, 0}}}) {
            pointAtAll(from, false, outwards);
            if (QTest::currentTestFailed())
                return;
        }
        pointAtAll(StandardView::isometric, true, {0, 0, 1});
    };
    pointAtEachView();
    if (QTest::currentTestFailed())
        return;
    QVERIFY(runCommand(opened.project, "add_hole", R"({"part":"part-1","kind":"simple","size":"custom","diameter":4,"through":true,"face":{"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"},"positions":[{"x":10,"y":10},{"x":20,"y":10},{"x":30,"y":10},{"x":10,"y":30},{"x":20,"y":30},{"x":30,"y":30}]})"));
    QVERIFY(opened.project.waitForRebuild());
    pointAtEachView();
}

// R-VIEW-003 TC-2
void ViewportPickTest::addClearChainBody() {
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
void ViewportPickTest::dragBoxes() {
    Opened opened("");
    auto &view = opened.view;
    const auto one = meshes::block(0, 0, 0, 40, 40, 40), other = meshes::block(60, 0, 0, 40, 40, 40);
    const auto left = one.view(), right = other.view();
    view.setBody(QStringLiteral("left"), &left);
    view.setBody(QStringLiteral("right"), &right);
    opened.look(StandardView::front, {50, 20, 20}, 100);
    const QPointF from = opened.seen({-5, 0, 50}), to = opened.seen({80, 0, -5});
    const Item a{"left", Kind::body, 0}, b{"right", Kind::body, 0};
    opened.drag(Qt::LeftButton, from, to, Qt::ShiftModifier);
    QCOMPARE(opened.selected(), std::vector<Item>{a});
    opened.drag(Qt::LeftButton, to, from, Qt::ShiftModifier);
    QCOMPARE(opened.selected(), (std::vector<Item>{a, b}));
    opened.drag(Qt::LeftButton, from, to, Qt::ShiftModifier); // a box replaces the selection
    QCOMPARE(opened.selected(), std::vector<Item>{a});
    opened.drag(Qt::LeftButton, to, from, Qt::ShiftModifier);
    const auto camera = view.camera();
    opened.mouse(QEvent::MouseButtonPress, from, Qt::LeftButton, Qt::LeftButton); // without Shift: no box, the view turns
    opened.mouse(QEvent::MouseMove, to, Qt::NoButton, Qt::LeftButton);
    QVERIFY(!hasColour(view.offScreen(), {(from.x() + to.x()) / 2, from.y()}, viewColours(view.palette()).accent));
    opened.mouse(QEvent::MouseButtonRelease, to, Qt::LeftButton, Qt::NoButton);
    QVERIFY(view.camera().azimuth != camera.azimuth);
    QCOMPARE(opened.selected(), (std::vector<Item>{a, b}));
    opened.look(StandardView::front, {50, 20, 20}, 100);
    opened.window.selection().set({a}); // as the tree will
    const auto colours = viewColours(view.palette());
    QVERIFY(hasColour(view.offScreen(), opened.seen({20, 0, 40}), colours.accent));
    QVERIFY(!hasColour(view.offScreen(), opened.seen({80, 0, 40}), colours.accent));

    // The box's outline has its full colour wherever the pointer is, also between two pixels.
    for (const double part : {0.0, 0.25, 0.5, 0.75}) {
        const QPointF start(200 + part, 150 + part), end(500 + part, 400 + part);
        opened.mouse(QEvent::MouseButtonPress, start, Qt::LeftButton, Qt::LeftButton, Qt::ShiftModifier);
        opened.mouse(QEvent::MouseMove, end, Qt::NoButton, Qt::LeftButton, Qt::ShiftModifier);
        const auto image = view.offScreen();
        const double scale = view.devicePixelRatio();
        for (const QPointF &middle : {QPointF(350, start.y()), QPointF(350, end.y()), QPointF(start.x(), 160), QPointF(end.x(), 160)})
            QVERIFY2(hasColour(image, middle * scale, colours.accent), qPrintable(QString::number(part)));
        QTest::keyClick(&view, Qt::Key_Escape);
        opened.mouse(QEvent::MouseButtonRelease, end, Qt::LeftButton, Qt::NoButton);
    }

    // The box itself, and Esc in the middle of it.
    opened.mouse(QEvent::MouseButtonPress, from, Qt::LeftButton, Qt::LeftButton, Qt::ShiftModifier);
    opened.mouse(QEvent::MouseMove, to, Qt::NoButton, Qt::LeftButton, Qt::ShiftModifier);
    QVERIFY(hasColour(view.offScreen(), {(from.x() + to.x()) / 2, from.y()}, colours.accent));
    QTest::keyClick(&view, Qt::Key_Escape);
    opened.mouse(QEvent::MouseButtonRelease, to, Qt::LeftButton, Qt::NoButton);
    QCOMPARE(opened.selected(), std::vector<Item>{a});
}

void ViewportPickTest::atEveryScale_data() {
    QTest::addColumn<int>("percent");
    for (int percent = SMALLEST_SCALE; percent <= LARGEST_SCALE; percent += SCALE_STEP)
        QTest::addRow("%d percent", percent) << percent;
}

// R-APP-026 C1: what the pointer is on stays what is lit, and only the reach beside a line grows with the interface.
void ViewportPickTest::atEveryScale() {
    QFETCH(const int, percent);
    Opened opened("");
    auto &view = opened.view;
    const auto one = meshes::block(0, 0, 0, 40, 40, 40), other = meshes::block(60, 0, 0, 40, 40, 40);
    const auto left = one.view(), right = other.view();
    view.setBody(QStringLiteral("left"), &left);
    view.setBody(QStringLiteral("right"), &right);
    setInterfaceScale(percent); // with the window open
    QCoreApplication::processEvents();
    opened.look(StandardView::front, {50, 20, 20}, 160, false);

    // Across an upright edge and beyond its reach, on both sides.
    const QPointF edge = opened.seen({0, 0, 20});
    const double reach = 6 * interfaceScale();
    for (const double side : {-1.0, 1.0}) {
        opened.move(edge + QPointF(side * (reach - 0.1), 0));
        QVERIFY(view.hovered());
        QCOMPARE(view.hovered()->kind, Kind::edge);
        opened.move(edge + QPointF(side * (reach + 0.1), 0));
        QCOMPARE(bool(view.hovered()), side > 0);
        QVERIFY(!view.hovered() || view.hovered()->kind == Kind::face);
    }
    const QPointF middle = opened.seen({20, 0, 20});
    opened.click(middle);
    QCOMPARE(opened.selected().size(), 1);
    QCOMPARE(opened.selected().front().body, std::string("left"));

    // A hand may shake as far as the system says, however large the interface is.
    const int still = QApplication::startDragDistance();
    opened.drag(Qt::LeftButton, middle, middle + QPointF(still - 1, 0));
    QCOMPARE(opened.selected().front().kind, Kind::face);
    const Item a{"left", Kind::body, 0}, b{"right", Kind::body, 0};
    const QPointF from = opened.seen({-5, 0, 45}), to = opened.seen({80, 0, -5});
    opened.drag(Qt::LeftButton, from, to, Qt::ShiftModifier);
    QCOMPARE(opened.selected(), std::vector<Item>{a});
    opened.drag(Qt::LeftButton, to, from, Qt::ShiftModifier);
    QCOMPARE(opened.selected(), (std::vector<Item>{a, b}));

    // What is drawn is where it is picked, and a thicker line still has its full colour.
    const auto colours = viewColours(view.palette());
    const double pixels = view.devicePixelRatio();
    const auto image = view.offScreen();
    QCOMPARE(image.size(), view.size() * pixels);
    QVERIFY(hasColour(image, opened.seen({0, 0, 20}) * pixels, colours.accent));
    int thick = 0;
    for (int x = int(edge.x() * pixels) - 20; x <= int(edge.x() * pixels) + 20; ++x)
        thick += difference(image.pixel(x, int(edge.y() * pixels)), colours.accent.rgb()) < 40;
    QVERIFY2(thick >= int(interfaceScale()) && thick <= 5 * interfaceScale(), qPrintable(QString::number(thick)));

    // A pan takes the model as far as the pointer goes.
    const QPointF place = opened.seen({20, 0, 20});
    opened.drag(Qt::MiddleButton, place, place + QPointF(90, -40), Qt::ShiftModifier);
    const auto after = opened.seen({20, 0, 20}) - place - QPointF(90, -40);
    QVERIFY(std::hypot(after.x(), after.y()) < 1);
}

// R-VIEW-003 TC-4
void ViewportPickTest::selectionFollowsTheModel() {
    Opened opened;
    const std::vector<Item> face{{"extrude-1", Kind::face, 3}};
    opened.window.selection().set(face);
    QVERIFY(runCommand(opened.project, "edit_extrude", R"({"feature":"extrude-1","distance":20})"));
    QCOMPARE(opened.selected(), face);
    QVERIFY(runCommand(opened.project, "delete_part", R"({"part":"part-1"})"));
    QVERIFY(opened.view.scene().bodies().empty());
    QVERIFY(opened.selected().empty());
    opened.project.undo();
    QVERIFY(opened.project.waitForRebuild());
    QCOMPARE(opened.view.scene().bodies().size(), 1);

    // Another document uses the same IDs.
    QTemporaryDir folder;
    QVERIFY(opened.project.save(folder.filePath(QStringLiteral("one.hackcad"))));
    QVERIFY(runCommand(opened.project, "add_extrude", R"({"part":"part-1","width":4,"depth":2,"distance":1})"));
    QCOMPARE(opened.view.scene().bodies().size(), 2);
    opened.window.selection().set(face);
    QVERIFY(opened.project.open(folder.filePath(QStringLiteral("one.hackcad"))));
    QVERIFY(opened.view.scene().bodies().empty()); // the bodies of the other one go at once
    QVERIFY(opened.project.waitForRebuild());
    QCOMPARE(opened.view.scene().bodies().size(), 1);
    QVERIFY(opened.selected().empty());
}


QTEST_MAIN(ViewportPickTest)
#include "viewport_pick_test.moc"
