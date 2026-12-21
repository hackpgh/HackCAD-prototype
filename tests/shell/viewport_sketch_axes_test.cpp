// The axes stay in the view while a sketch is open, and no plane does (R-SKT-054, SCR-SKETCH-01.E3, E19, S10).
#include "drawn_fixture.h"
#include "ground_grid.h"
#include "interface_scale.h"
#include "sketch_axes.h"
#include "sketch_in_place.h"
#include "theme.h"
#include "waiting.h"

#include <QColor>
#include <QImage>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace {

const QByteArray RECTANGLE = R"({"id":"line-1","kind":"line","start":[-50,-30],"end":[50,-30]},{"id":"line-2","kind":"line","start":[50,-30],"end":[50,30]},
    {"id":"line-3","kind":"line","start":[50,30],"end":[-50,30]},{"id":"line-4","kind":"line","start":[-50,30],"end":[-50,-30]})";
const QByteArray TOP_FACE = R"({"face":{"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"}})";
constexpr std::size_t RED = 0, GREEN = 1, BLUE = 2;

bool alike(double a, double b) { return std::abs(a - b) < 1e-3; }
Vec3 vec(const float *at) { return {at[0], at[1], at[2]}; }

// Whether a layer has a surface that is seen; one of lines only leaves its fill at the opaque default.
bool fills(const render::Layer &layer) { return layer.fill.alpha > 0 && !layer.body->triangles.empty(); }

// One line of an axis as the view gets it.
struct Seen {
    std::size_t layer, colour;
    Vec3 from, to;
    // Whether it lies on the line through a point in a direction.
    bool isOn(const Vec3 &through, const Vec3 &along) const {
        return length(cross(from - through, along)) < 1e-3 && length(cross(to - through, along)) < 1e-3;
    }
};

struct Axes : Drawn {
    Axes() : Drawn({1440, 900}) { settings.setShowsGrid(true); }

    // Opens another sketch on a plane or a face, with a rectangle of 100 x 60 around its origin, and looks straight at it.
    void sketchOn(const QByteArray &attachment, const QByteArray &entities = RECTANGLE) {
        QVERIFY2(runCommand(project, "add_sketch", R"({"part":"part-1","constraints":[],"attachment":)" + attachment + R"(,"entities":[)" + entities + "]}"),
                 qPrintable(project.problem()));
        mode().open(u"sketch-%1"_s.arg(++m_sketches));
        QVERIFY(mode().sketch());
        QTRY_VERIFY(dot(view.camera().back(), place().normal) > 1 - 1e-9); // the view takes a moment to turn
        QApplication::processEvents();
    }
    // A box of 100 x 60 x 20 on the Top plane, from the rectangle of a sketch of its own.
    void box() {
        sketchOn(R"({"plane":"top"})");
        const auto text = project.query(u"sketch"_s, asked());
        const auto region = QJsonDocument::fromJson(text.value_or(QByteArray())).object()["regions"_L1][0]["name"_L1].toString();
        QVERIFY2(runCommand(project, "add_extrude",
                            R"({"part":"part-1","sketch":"sketch-2","regions":[")" + region.toUtf8() + R"("],"distance":20})"),
                 qPrintable(project.problem()));
        QVERIFY(rebuilt(project));
        QTRY_VERIFY(!view.scene().bodies().empty());
    }
    const render::Plane &place() { return mode().sketch()->place; }

    // The picture of the view as the layers of the sketch, the sketches in place and the ground grid make it.
    render::View layers() {
        render::View drawn;
        drawn.camera = view.camera();
        drawn.size = view.pixelSize();
        drawn.scale = view.devicePixelRatio() * interfaceScale();
        drawn.origin_planes = view.scene().bodies().empty();
        const auto colours = viewColours(view.palette());
        mode().draw(drawn, colours);
        view.findChild<GroundGrid *>()->draw(drawn, colours);
        window.findChild<SketchInPlace *>()->draw(drawn, colours);
        return drawn;
    }
    // Which axis colour a layer has at 70 %; 3 for none.
    std::size_t axisColour(const render::Layer &layer) {
        const auto colours = viewColours(view.palette());
        for (std::size_t i = 0; i < 3; ++i) {
            const auto &one = colours.axes[i].strong;
            if (alike(layer.line.red, one.redF()) && alike(layer.line.green, one.greenF()) && alike(layer.line.blue, one.blueF()) &&
                alike(layer.line.alpha, 0.7))
                return i;
        }
        return 3;
    }
    std::vector<Seen> axes(const render::View &drawn) {
        std::vector<Seen> found;
        for (std::size_t i = 0; i < drawn.layers.size(); ++i)
            if (const auto colour = axisColour(drawn.layers[i]); colour < 3)
                for (const auto &piece : drawn.layers[i].body->segments)
                    found.push_back({i, colour, vec(piece.from), vec(piece.to)});
        return found;
    }
    // What is wrong with the lines, their look, their order and what else is there (C1 to C4); empty when all is well.
    struct Wanted {
        std::size_t colour;
        Vec3 through, along;
    };
    QString wrong(const std::vector<Wanted> &wanted, double width = 1.5) {
        const auto drawn = layers();
        const auto lines = axes(drawn);
        if (lines.size() != wanted.size()) // none twice, and no other
            return u"%1 lines and not %2"_s.arg(lines.size()).arg(wanted.size());
        const auto colours = viewColours(view.palette());
        for (const auto &one : wanted) {
            const auto line = std::find_if(lines.begin(), lines.end(), [&](const Seen &seen) { return seen.colour == one.colour && seen.isOn(one.through, one.along); });
            const auto name = u"the line of colour %1 along %2, %3, %4 "_s.arg(one.colour).arg(one.along.x).arg(one.along.y).arg(one.along.z);
            if (line == lines.end())
                return name + u"is missing"_s;
            const auto &layer = drawn.layers[line->layer];
            if (!alike(layer.width * interfaceScale(), width) || !layer.over)
                return name + u"is %1 wide"_s.arg(layer.width);
            // Both ends are outside the picture.
            for (const auto &end : {line->from, line->to}) {
                const auto at = drawn.camera.project(end, drawn.size).at;
                if (at.x > 0 && at.x < drawn.size.width && at.y > 0 && at.y < drawn.size.height)
                    return name + u"ends in the view"_s;
            }
            for (std::size_t i = 0; i < drawn.layers.size(); ++i) {
                const auto &other = drawn.layers[i];
                const bool isGrid = alike(other.width, 1) && alike(other.line.red, colours.grid.redF()), isFill = fills(other);
                const bool isShape = alike(other.width, 2) || alike(other.width, 8);
                if ((isGrid || isFill) && i > line->layer)
                    return name + u"is under the grid or a region"_s;
                if (isShape && i < line->layer)
                    return name + u"is over a shape"_s;
            }
        }
        if (drawn.origin_planes)
            return u"the origin planes are there"_s;
        if (std::count_if(drawn.layers.begin(), drawn.layers.end(), fills) != 1)
            return u"another surface than the region is there"_s;
        return {};
    }
    // Whether a picture has more of one of red, green and blue at a place than beside it, against the other two.
    bool tinted(const QImage &picture, const Vec3 &at, std::size_t colour) {
        const auto place = seen(at) * view.devicePixelRatio();
        const int reach = int(std::ceil(2 * view.devicePixelRatio()));
        const auto tint = [&](int x, int y) {
            const auto pixel = picture.pixelColor(x, y);
            const int parts[] = {pixel.red(), pixel.green(), pixel.blue()};
            return parts[colour] - std::max(parts[(colour + 1) % 3], parts[(colour + 2) % 3]);
        };
        const int column = int(place.x()), row = int(place.y());
        int most = -255;
        for (int y = row - reach; y <= row + reach; ++y)
            for (int x = column - reach; x <= column + reach; ++x)
                most = std::max(most, tint(x, y));
        return most > tint(column + 3 * reach, row + 3 * reach) + 12;
    }

private:
    int m_sketches = 1;
};

const Vec3 X{1, 0, 0}, Y{0, 1, 0}, Z{0, 0, 1};

} // namespace

class ViewportSketchAxesTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void theThreePlanes();
    void onAFace();
    void noPlaneBodiesHiddenAndScaled();
    void besideTheOrigin();
    void fromEverySide();
    void everyTheme();
    void nothingWithoutASketch();
};

VIEWPORT_INIT_TEST_CASE(ViewportSketchAxesTest)

// R-SKT-054 TC-1
void ViewportSketchAxesTest::theThreePlanes() {
    Axes on;
    on.sketchOn(R"({"plane":"top"})");
    QCOMPARE(on.wrong({{RED, {}, X}, {GREEN, {}, Y}}), QString());
    on.sketchOn(R"({"plane":"front"})");
    QCOMPARE(on.wrong({{RED, {}, X}, {BLUE, {}, Z}}), QString());
    on.sketchOn(R"({"plane":"right"})");
    QCOMPARE(on.wrong({{GREEN, {}, Y}, {BLUE, {}, Z}}), QString());
}

// R-SKT-054 TC-2: 20 mm over the Top plane, no line of the project's origin lies in the plane.
void ViewportSketchAxesTest::onAFace() {
    Axes on;
    on.box();
    on.sketchOn(TOP_FACE);
    const auto origin = on.place().origin;
    QVERIFY(length(origin - Vec3{0, 0, 20}) < 1e-6);
    QCOMPARE(on.wrong({{RED, origin, on.place().x}, {GREEN, origin, on.place().y()}}), QString());
}

// R-SKT-054 TC-3
void ViewportSketchAxesTest::noPlaneBodiesHiddenAndScaled() {
    for (const int scale : {100, 200}) {
        Axes on;
        on.settings.setScale(scale);
        followAppearance(on.settings);
        QTRY_COMPARE(interfaceScale(), scale / 100.0);
        on.box();
        on.sketchOn(R"({"plane":"front"})");
        on.window.selection().set({{"sketch-2", Kind::body, 0}}); // not even one that is selected
        const std::vector<Axes::Wanted> wanted{{RED, {}, X}, {BLUE, {}, Z}};
        const double width = 1.5 * scale / 100;
        QVERIFY(on.view.showsBodies());
        QCOMPARE(on.wrong(wanted, width), QString());
        on.settings.setShowsBodiesInSketch(false);
        QVERIFY(!on.view.showsBodies());
        QCOMPARE(on.wrong(wanted, width), QString());
        for (const auto &tool : {u"project"_s, u"project-from-part"_s}) { // which show the bodies while they are on
            auto *action = tool == u"project" ? on.tool(tool) : on.bar().findChild<QAction *>(tool);
            QVERIFY(action);
            action->trigger();
            QVERIFY(on.view.showsBodies());
            QCOMPARE(on.wrong(wanted, width), QString());
            on.press(Qt::Key_Escape);
        }
        on.settings.setShowsBodiesInSketch(true);
        QVERIFY(on.view.showsBodies());
        QCOMPARE(on.wrong(wanted, width), QString());
        on.settings.setScale(100);
        followAppearance(on.settings);
        QTRY_COMPARE(interfaceScale(), 1.0);
    }
}

// C2, C3: a plane that has lines of the project's origin away from the axes of the sketch, as a face in the Front plane does.
void ViewportSketchAxesTest::besideTheOrigin() {
    const auto names = [](const render::Plane &place) {
        QStringList found;
        for (const auto &axis : axesOf(place))
            found << (axis.kind == SketchAxis::Kind::x ? u"x"_s : axis.kind == SketchAxis::Kind::y ? u"y"_s : u"project"_s) + u" XYZ"_s.at(1 + int(axis.colour));
        return found.join(u", "_s);
    };
    const Vec3 toFront{0, -1, 0};
    QCOMPARE(names({{}, X, toFront}), u"xX, yZ"_s);
    QCOMPARE(names({{30, 0, 10}, X, toFront}), u"xX, yY, projectX, projectZ"_s);
    QCOMPARE(names({{30, 0, 0}, X, toFront}), u"xX, yY, projectZ"_s); // one of both is on its line
    QCOMPARE(names({{30, 5, 10}, X, toFront}), u"xX, yY"_s);          // a plane beside the origin
    QCOMPARE(names({{0, 5e-7, 0}, X, toFront}), u"xX, yZ"_s);         // within 1e-6 mm
    QCOMPARE(names({{0, 5e-6, 0}, X, toFront}), u"xX, yY"_s);
    QCOMPARE(names({{}, -X, Z}), u"xX, yY"_s); // the other way round it is still the X line
    QCOMPARE(names({{}, Y, Z}), u"xY, yX"_s);
    const double half = std::sqrt(0.5);
    QCOMPARE(names({{}, {half, half, 0}, Z}), u"xX, yY, projectX, projectY"_s); // turned in the plane
    QCOMPARE(names({{}, X, {0, half, half}}), u"xX, yY"_s);                     // tilted about X
}

// C1: across the whole view wherever it is seen from, near and far, with and without perspective.
void ViewportSketchAxesTest::fromEverySide() {
    Axes on;
    on.sketchOn(R"({"plane":"top"})");
    for (const bool perspective : {false, true})
        for (const double height : {5.0, 200.0, 20000.0})
            for (const auto &centre : {Vec3{0, 0, 0}, Vec3{0.3 * height, 0.2 * height, 0}})
                for (const double azimuth : {0.0, 40.0, 200.0}) {
                    on.view.setCamera({centre, azimuth, 50, height, perspective});
                    QVERIFY2(on.wrong({{RED, {}, X}, {GREEN, {}, Y}}).isEmpty(),
                             qPrintable(u"%1 · %2 mm high from %3°, %4"_s.arg(on.wrong({{RED, {}, X}, {GREEN, {}, Y}})).arg(height).arg(azimuth).arg(perspective)));
                }
}

// They can be seen in the picture in every theme, over the bodies too.
void ViewportSketchAxesTest::everyTheme() {
    for (const auto theme : {Theme::Light, Theme::Dark, Theme::HighContrast}) {
        useTheme(theme);
        QApplication::processEvents();
        Axes on;
        on.box();
        on.sketchOn(R"({"plane":"front"})");
        QCOMPARE(on.wrong({{RED, {}, X}, {BLUE, {}, Z}}), QString());
        on.look(StandardView::front, {}, 200, false);
        const auto picture = on.view.offScreen();
        const auto name = u"theme %1"_s.arg(int(theme));
        for (const double at : {-73.0, -23.0, 23.0, 73.0}) {
            QVERIFY2(on.tinted(picture, X * at, RED), qPrintable(name));
            QVERIFY2(on.tinted(picture, Z * at, BLUE), qPrintable(name));
        }
        QVERIFY2(!on.tinted(picture, {73, 0, 73}, RED) && !on.tinted(picture, {73, 0, 73}, BLUE), qPrintable(name));
    }
    useTheme(Theme::Light);
}

// C4 is about an open sketch: without one the planes and the ground grid are there as before.
void ViewportSketchAxesTest::nothingWithoutASketch() {
    Axes on;
    on.sketchOn(R"({"plane":"top"})");
    QVERIFY(!on.layers().origin_planes);
    on.mode().finish();
    QVERIFY(!on.mode().sketch());
    const auto drawn = on.layers();
    QVERIFY(drawn.origin_planes);
    QVERIFY(on.axes(drawn).empty());
    on.mode().open(u"sketch-2"_s);
    QVERIFY(!on.layers().origin_planes);
    on.mode().pickFace(); // another place for the sketch is asked for: there the planes are what can be clicked
    QVERIFY(on.layers().origin_planes);
    on.mode().escape();
    QVERIFY(!on.layers().origin_planes);
}

QTEST_MAIN(ViewportSketchAxesTest)
#include "viewport_sketch_axes_test.moc"
