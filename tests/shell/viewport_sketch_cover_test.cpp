// In an open sketch only the sketch can be picked, and the face it lies on is tinted (R-SKT-057 TC-1 to TC-3, SCR-SKETCH-01 E20, I23).
#include "plane_sketch_fixture.h"
#include "sketch_project.h"

#include <QAbstractButton>
#include <QMenu>

#include <algorithm>
#include <cmath>
#include <tuple>
#include <vector>

namespace {

constexpr float TINT = 0.12F;

QByteArray lines(double left, double low, double right, double high, int first = 1) {
    const auto line = [&](int number, double x, double y, double toX, double toY) {
        return uR"({"id":"line-%1","kind":"line","start":[%2,%3],"end":[%4,%5]})"_s.arg(first + number).arg(x).arg(y).arg(toX).arg(toY).toUtf8();
    };
    return line(0, left, low, right, low) + ',' + line(1, right, low, right, high) + ',' + line(2, right, high, left, high) + ',' + line(3, left, high, left, low);
}

QStringList names(const QList<SketchItem> &items) {
    QStringList found;
    for (const auto &item : items)
        found << item.entity + item.at;
    found.sort();
    return found;
}

// Part 1 is a box of 100 x 60 x 20 around the origin; part 2, beside it, goes from (70, -20) to (110, 20) and is 10 high.
struct Covered : OnAPlane {
    Covered() {
        box();
        mode().finish(); // the sketch of the box
    }
    void second() {
        QVERIFY(runCommand(project, "create_part", R"({"name":"Part 2"})"));
        add("part-2", {}, lines(70, -20, 110, 20));
        extrude("part-2", 10);
    }
    // Adds a sketch, which is then the last one, and opens none.
    void add(const QByteArray &part, const QByteArray &attachment, const QByteArray &entities, const QByteArray &constraints = {}) {
        ++m_sketches;
        QVERIFY2(runCommand(project, "add_sketch", R"({"part":")" + part + R"(","entities":[)" + entities + R"(],"constraints":[)" + constraints + "]" +
                                                       (attachment.isEmpty() ? "" : R"(,"attachment":)" + attachment) + "}"),
                 qPrintable(project.problem()));
    }
    // Extrudes the first region of the last sketch.
    void extrude(const QByteArray &part, double distance, bool cut = false) {
        const auto sketch = last().toUtf8();
        const auto text = project.query(u"sketch"_s, R"({"sketch":")" + sketch + R"("})");
        const auto region = QJsonDocument::fromJson(text.value_or(QByteArray())).object()["regions"_L1][0]["name"_L1].toString().toUtf8();
        QVERIFY2(runCommand(project, "add_extrude", R"({"part":")" + part + R"(","sketch":")" + sketch + R"(","regions":[")" + region + R"("],)" +
                                                        (cut ? R"("operation":"cut","body":"extrude-1","reverse":true,)" : "") + R"("distance":)" + QByteArray::number(distance) + "}"),
                 qPrintable(project.problem()));
        QVERIFY(rebuilt(project));
        QApplication::processEvents();
    }
    QString last() const { return u"sketch-%1"_s.arg(m_sketches); }
    // Opens a sketch and looks at both parts from above, 5.4 pixels to the millimetre.
    void open(const QString &sketch) {
        mode().open(sketch);
        QVERIFY(mode().sketch());
        lookFromAbove();
    }
    void lookFromAbove() {
        QTRY_VERIFY(!view.isMoving());
        view.setCamera({{30, 0, 20}, 0, 90, view.height() / 5.4, false});
        QApplication::processEvents();
    }
    // Whether a place of the view is in the colour of what a tool would take.
    bool showsAccent(const QPointF &at) {
        const auto picture = view.offScreen();
        return hasColour(picture, at * picture.width() / view.width(), viewColours(view.palette()).accent, 2, 40);
    }
    // A sketch with a rectangle on the top of part 1, with no tool on.
    void onTheFace() {
        add("part-1", TOP_FACE, lines(-30, -15, 10, 15));
        QVERIFY(rebuilt(project));
        lookFromAbove();
        click(seen({30, 20, 20}));
        QCOMPARE(selected().size(), std::size_t(1)); // the face, as a member picks it before the sketch
        open(last());
    }
    bool lights(const QPointF &at) {
        move(at);
        const auto picture = view.offScreen();
        const auto colours = viewColours(view.palette());
        const auto place = at * picture.width() / view.width();
        return view.hovered() || hasColour(picture, place, colours.hoverEdge, 3, 24) || hasColour(picture, place, colours.hoverFace, 0, 6);
    }
};

bool isTint(const render::Layer &layer, const ViewColours &colours) {
    const auto same = [](const render::Colour &a, const QColor &b, float alpha) {
        return std::abs(a.red - b.redF()) < 0.01F && std::abs(a.green - b.greenF()) < 0.01F && std::abs(a.blue - b.blueF()) < 0.01F &&
               std::abs(a.alpha - alpha) < 0.01F;
    };
    return layer.body && same(layer.fill, colours.plane, TINT) && same(layer.line, colours.planeEdge, 1);
}

// The tint among the layers of the picture; -1 when there is none.
int tintOf(const render::View &view, const ViewColours &colours) {
    const auto found = std::find_if(view.layers.begin(), view.layers.end(), [&](const render::Layer &layer) { return isTint(layer, colours); });
    return found == view.layers.end() ? -1 : int(found - view.layers.begin());
}

// The surface of a layer, in square millimetres, and the length of its lines.
double areaOf(const render::Body &body) {
    double all = 0;
    const auto at = [&](std::uint32_t i) { const auto &p = body.vertices[i].position; return Vec3{p[0], p[1], p[2]}; };
    for (std::size_t i = 0; i + 2 < body.triangles.size(); i += 3)
        all += length(cross(at(body.triangles[i + 1]) - at(body.triangles[i]), at(body.triangles[i + 2]) - at(body.triangles[i]))) / 2;
    return all;
}
double linesOf(const render::Body &body) {
    double all = 0;
    for (const auto &piece : body.segments)
        all += length(Vec3{piece.to[0], piece.to[1], piece.to[2]} - Vec3{piece.from[0], piece.from[1], piece.from[2]});
    return all;
}

} // namespace

class ViewportSketchCoverTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void clicksOnTheModelSelectNothing();
    void aBoxTakesTheShapes();
    void theReferenceToolsStillPick();
    void aNewSourceStillPicks();
    void theTint_data();
    void theTint();
    void noTintElsewhere();
    void theTintHasEveryPiece();
    void theTintAtThisStep();
    void theTintStopsAtTheSection();
};

VIEWPORT_INIT_TEST_CASE(ViewportSketchCoverTest)

// TC-1
void ViewportSketchCoverTest::clicksOnTheModelSelectNothing() {
    Covered on;
    on.second();
    on.onTheFace();
    QVERIFY(on.selected().empty());
    const auto step = on.project.undoStep()->name;
    const auto bodies = on.view.scene().bodies().size();
    const auto parts = on.project.parts().size();
    const std::pair<const char *, Vec3> places[] = {
        {"the sketch's face", {30, 20, 20}}, {"a face", {80, -5, 10}}, {"an edge", {95, 20, 10}}, {"a corner", {110, 20, 10}}, {"an edge of the face", {-20, 30, 20}}};
    for (const auto &[name, place] : places) {
        const auto at = on.seen(place);
        QVERIFY2(!on.lights(at), name);
        const auto selectFirst = [&] {
            on.click(on.at(-10, -15));
            QCOMPARE(names(on.mode().picks().items()), QStringList{u"line-1"_s});
        };
        selectFirst();
        on.click(at, Qt::ShiftModifier);
        QVERIFY2(on.selected().empty(), name);
        on.doubleClick(at);
        QVERIFY2(on.selected().empty(), name);
        QVERIFY2(on.mode().picks().items().isEmpty(), name);
        selectFirst();
        on.click(at);
        QVERIFY2(on.selected().empty(), name);
        QVERIFY2(on.mode().picks().items().isEmpty(), name);
        on.press(Qt::Key_Delete);
        QVERIFY2(on.mode().sketch() && on.sketch().entities.size() == 4, name);
    }
    QCOMPARE(on.project.undoStep()->name, step);
    QCOMPARE(on.project.parts().size(), parts);
    QCOMPARE(on.view.scene().bodies().size(), bodies);
    on.press(Qt::Key_L); // V1: a drawing tool
    QVERIFY(!on.mode().tool().isEmpty());
    QVERIFY(!on.lights(on.seen({80, -5, 10})));
    on.click(on.seen({80, -5, 10}));
    QVERIFY(on.selected().empty());
    on.press(Qt::Key_Escape);
    on.press(Qt::Key_Escape);
    on.mode().finish(); // and the model can be picked again
    on.lookFromAbove();
    on.click(on.seen({80, -5, 10}));
    QCOMPARE(on.selected().size(), std::size_t(1));
}

// TC-1 and C2
void ViewportSketchCoverTest::aBoxTakesTheShapes() {
    Covered on;
    on.second();
    on.onTheFace();
    const QStringList all{u"line-1"_s, u"line-2"_s, u"line-3"_s, u"line-4"_s};
    const auto box = [&](const Vec3 &from, const Vec3 &to) {
        on.drag(Qt::LeftButton, on.seen(from), on.seen(to), Qt::ShiftModifier);
        QVERIFY(on.selected().empty());
    };
    box({-40, -28, 20}, {116, 28, 20}); // round the rectangle and part 2
    QCOMPARE(names(on.mode().picks().items()), all);
    box({70, -25, 20}, {116, 25, 20}); // round part 2 alone
    QCOMPARE(names(on.mode().picks().items()), QStringList());
    box({0, -25, 20}, {40, 25, 20}); // to the right: what is in it as a whole
    QCOMPARE(names(on.mode().picks().items()), QStringList{u"line-2"_s});
    box({40, 25, 20}, {0, -25, 20}); // to the left: also what it crosses
    QCOMPARE(names(on.mode().picks().items()), (QStringList{u"line-1"_s, u"line-2"_s, u"line-3"_s}));
    box({-5, 3, 20}, {-20, -3, 20}); // in the middle of the rectangle, on none of its lines
    QCOMPARE(names(on.mode().picks().items()), QStringList());
    on.press(Qt::Key_L); // while a tool is on nothing is selected
    box({-40, -28, 20}, {116, 28, 20});
    QCOMPARE(names(on.mode().picks().items()), QStringList());
}

// TC-2
void ViewportSketchCoverTest::theReferenceToolsStillPick() {
    Covered on;
    on.second();
    on.onTheFace();
    const auto edge = on.seen({95, 20, 10}), face = on.seen({80, -5, 10});
    QVERIFY(!on.lights(edge));
    on.tool(u"project"_s)->trigger();
    const auto shown = [&](const QPointF &at, const QPointF &where) {
        on.move(at);
        return on.showsAccent(where);
    };
    const auto opposite = on.seen({110, 5, 10});
    QVERIFY(!shown(edge, opposite));
    QVERIFY(shown(edge, edge));
    QVERIFY(shown(face, opposite));
    on.click(edge);
    QCOMPARE(linksOf(on.sketch()).size(), 1);
    on.click(face);
    QCOMPARE(linksOf(on.sketch()).size(), 4);
    QVERIFY(on.selected().empty());
    on.press(Qt::Key_Escape);
    QVERIFY(on.mode().tool().isEmpty() && on.mode().sketch());
    on.project.undo();
    on.project.undo();
    QVERIFY(linksOf(on.sketch()).isEmpty());
    QVERIFY(!on.lights(edge));
    on.click(edge);
    QVERIFY(on.selected().empty());
    QVERIFY(linksOf(on.sketch()).isEmpty());
}

// TC-2: an edge of part 2 is projected, and that part deleted
void ViewportSketchCoverTest::aNewSourceStillPicks() {
    Covered on;
    on.second();
    on.onTheFace();
    on.tool(u"project"_s)->trigger();
    on.click(on.seen({95, 20, 10}));
    on.press(Qt::Key_Escape);
    QCOMPARE(linksOf(on.sketch()).size(), 1);
    QVERIFY(runCommand(on.project, "delete_part", R"({"part":"part-2"})"));
    QVERIFY(rebuilt(on.project));
    QVERIFY(linksOf(on.sketch()).first().isLost);
    const auto at = on.seen({95, 20, 20});
    on.move(at);
    on.mouse(QEvent::MouseButtonPress, at, Qt::RightButton, Qt::RightButton);
    on.mouse(QEvent::MouseButtonRelease, at, Qt::RightButton, Qt::NoButton);
    auto *menu = on.view.findChild<QMenu *>(u"sketchMenu"_s);
    QVERIFY(menu && menu->findChild<QAction *>(u"pickSource"_s));
    menu->findChild<QAction *>(u"pickSource"_s)->trigger();
    menu->close();
    const auto edge = on.seen({35, 30, 20});
    on.move(edge);
    QVERIFY(on.showsAccent(edge));
    on.click(edge);
    QVERIFY(!linksOf(on.sketch()).first().isLost);
    QVERIFY(on.mode().tool().isEmpty());
    QVERIFY(!on.lights(on.seen({30, 20, 20})));
    on.click(on.seen({30, 20, 20}));
    QVERIFY(on.selected().empty());
}

void ViewportSketchCoverTest::theTint_data() {
    QTest::addColumn<Theme>("theme");
    QTest::newRow("light") << Theme::Light;
    QTest::newRow("dark") << Theme::Dark;
    QTest::newRow("high contrast") << Theme::HighContrast;
}

// TC-3
void ViewportSketchCoverTest::theTint() {
    QFETCH(const Theme, theme);
    QApplication::setPalette(themePalette(theme));
    {
        Covered on;
        on.add("part-1", {}, R"({"id":"circle-1","kind":"circle","center":[0,22],"radius":4})");
        const auto other = on.last();
        // A closed rectangle, and a line that is asked to have two lengths.
        const auto shapes = lines(-30, -15, 10, 15) + R"(,{"id":"line-5","kind":"line","start":[20,-10],"end":[40,-10]})";
        const QByteArray clash = R"({"id":"w-1","type":"length","refs":[{"entity":"line-5"}],"value":20},{"id":"w-2","type":"length","refs":[{"entity":"line-5"}],"value":25})";
        on.add("part-1", {}, shapes, clash);
        const auto plane = on.last();
        on.add("part-1", TOP_FACE, shapes, clash);
        const auto face = on.last();
        for (const auto &sketch : {plane, face})
            QVERIFY2(runCommand(on.project, "show_overlay", uR"({"feature":"%1","sketch":"%2"})"_s.arg(sketch, other).toUtf8()), qPrintable(on.project.problem()));
        QVERIFY(rebuilt(on.project));
        const auto colours = viewColours(on.view.palette());
        // The layers of the sketch by their colours, without the tint.
        const auto look = [&](const render::View &view) {
            std::vector<std::tuple<float, float, float, float, float, float, float, float, double>> all;
            for (const auto &layer : view.layers)
                if (!isTint(layer, colours))
                    all.emplace_back(layer.fill.red, layer.fill.green, layer.fill.blue, layer.fill.alpha, layer.line.red, layer.line.green,
                                     layer.line.blue, layer.line.alpha, layer.width);
            return all;
        };
        on.open(plane);
        QCOMPARE(on.mode().rules().stateOf(u"line-5"_s), ShapeState::Conflict);
        const auto onPlane = on.layers();
        QCOMPARE(tintOf(onPlane, colours), -1);
        on.mode().finish();
        on.open(face);
        QCOMPARE(on.mode().rules().stateOf(u"line-5"_s), ShapeState::Conflict);
        const auto onFace = on.layers();
        QCOMPARE(tintOf(onFace, colours), 0); // under the grid, the axes, the regions and the shapes
        QVERIFY(!onFace.layers[0].over);
        QCOMPARE(onFace.layers[0].width, 1.0);
        QVERIFY(std::abs(areaOf(*onFace.layers[0].body) - 6000) < 1);
        QVERIFY(std::abs(linesOf(*onFace.layers[0].body) - 320) < 0.1);
        QVERIFY(look(onFace) == look(onPlane));
        // The grid stays visible on the tinted face.
        const auto picture = on.view.offScreen();
        const auto between = on.seen({42.5, 22.5, 20}) * picture.width() / on.view.width();
        const int ground = picture.pixelColor(between.toPoint()).lightness();
        QVERIFY2(std::abs(ground - colours.grid.lightness()) >= 24, qPrintable(u"face %1, grid %2"_s.arg(ground).arg(colours.grid.lightness())));

        // With the bodies hidden, or while another face is picked, there is none.
        on.settings.setShowsBodiesInSketch(false);
        QTRY_VERIFY(!on.view.showsBodies());
        QCOMPARE(tintOf(on.layers(), colours), -1);
        on.settings.setShowsBodiesInSketch(true);
        QTRY_VERIFY(on.view.showsBodies());
        QCOMPARE(tintOf(on.layers(), colours), 0);
        on.mode().pickFace(); // which picks from the model
        QCOMPARE(tintOf(on.layers(), colours), -1);
        on.press(Qt::Key_Escape);
        QCOMPARE(tintOf(on.layers(), colours), 0);
        on.mode().finish();
        render::View closed; // without the closed sketches, which show their planes in the same colours
        on.mode().draw(closed, colours);
        QCOMPARE(tintOf(closed, colours), -1);
    }
    QApplication::setPalette(themePalette(Theme::Light));
}

// C7: a datum plane is no face, nor a face that is gone
void ViewportSketchCoverTest::noTintElsewhere() {
    Covered on;
    const auto colours = viewColours(on.view.palette());
    QVERIFY2(runCommand(on.project, "add_sketch", R"({"part":"part-1","constraints":[],"entities":[)" + RECTANGLE + R"(],"attachment":{"plane":"top","offset":20}})"),
             qPrintable(on.project.problem()));
    on.open(u"sketch-3"_s); // in the plane of the face, but not on it
    QCOMPARE(tintOf(on.layers(), colours), -1);
    on.mode().finish();
    QVERIFY(runCommand(on.project, "add_sketch", R"({"part":"part-1","constraints":[],"entities":[)" + RECTANGLE + R"(],"attachment":)" + TOP_FACE + "}"));
    on.open(u"sketch-4"_s);
    QCOMPARE(tintOf(on.layers(), colours), 0);
    QVERIFY2(runCommand(on.project, "delete_feature", R"({"feature":"extrude-1"})"), qPrintable(on.project.problem()));
    QVERIFY(rebuilt(on.project));
    QVERIFY(on.mode().sketch() && on.sketch().lostFace);
    QCOMPARE(tintOf(on.layers(), colours), -1);
    on.project.undo();
    QVERIFY(rebuilt(on.project));
    QTRY_COMPARE(tintOf(on.layers(), colours), 0);
}

// C6: a groove that a later step cuts leaves the face in two pieces, and both are tinted
void ViewportSketchCoverTest::theTintHasEveryPiece() {
    Covered on;
    const auto colours = viewColours(on.view.palette());
    on.add("part-1", TOP_FACE, lines(-30, -15, 10, 15));
    const auto sketch = on.last();
    on.add("part-1", TOP_FACE, lines(20, -40, 30, 40));
    on.extrude("part-1", 5, true);
    on.open(sketch);
    QTRY_VERIFY(tintOf(on.layers(), colours) == 0);
    const auto drawn = on.layers();
    QVERIFY2(std::abs(areaOf(*drawn.layers[0].body) - 90 * 60) < 1, qPrintable(QString::number(areaOf(*drawn.layers[0].body))));
    QVERIFY(std::abs(linesOf(*drawn.layers[0].body) - (2 * (70 + 60) + 2 * (20 + 60))) < 0.1);
}

// C6: At this step shows the part before the step that the sketch is used by, and the tint is of the face as it is there
void ViewportSketchCoverTest::theTintAtThisStep() {
    Covered on;
    const auto colours = viewColours(on.view.palette());
    on.add("part-1", TOP_FACE, lines(-30, -15, 10, 15));
    on.extrude("part-1", 5, true);
    on.open(on.last());
    const auto area = [&] {
        const auto drawn = on.layers();
        return tintOf(drawn, colours) == 0 ? std::round(areaOf(*drawn.layers[0].body)) : 0;
    };
    QTRY_COMPARE(area(), 6000.0 - 40 * 30);
    on.window.findChild<QAbstractButton *>(u"atThisStep"_s)->click();
    QTRY_COMPARE(area(), 6000.0);
    on.window.findChild<QAbstractButton *>(u"finalResult"_s)->click();
    QTRY_COMPARE(area(), 6000.0 - 40 * 30);
}

// The section view takes a part of the body away, and the tint with it
void ViewportSketchCoverTest::theTintStopsAtTheSection() {
    Covered on;
    const auto colours = viewColours(on.view.palette());
    on.onTheFace();
    on.view.setCut(render::Cut{{1, 0, 0}, 20});
    QVERIFY(on.view.cut());
    const auto drawn = on.layers();
    QCOMPARE(tintOf(drawn, colours), 0);
    QVERIFY2(std::abs(areaOf(*drawn.layers[0].body) - 70 * 60) < 1, qPrintable(QString::number(areaOf(*drawn.layers[0].body))));
}

QTEST_MAIN(ViewportSketchCoverTest)
#include "viewport_sketch_cover_test.moc"
