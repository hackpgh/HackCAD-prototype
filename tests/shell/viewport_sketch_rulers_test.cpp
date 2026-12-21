// What the edges of the view say of the grid of an open sketch (R-SKT-055, SCR-SKETCH-01.E17, S14, A5).
#include "plane_sketch_fixture.h"
#include "sketch_rulers.h"
#include "view_corner.h"

#include <QCheckBox>
#include <QColor>
#include <QFontMetricsF>
#include <QGuiApplication>
#include <QImage>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

namespace {

const QChar MINUS(0x2212);

QByteArray unitsOf(const char *units) { return QByteArray(R"({"units":")") + units + R"("})"; }

// The pixel of a picture for the renderer that stands out most from a background, over that background.
double strongest(const render::Image &image, const QColor &background) {
    double most = 1;
    for (std::size_t i = 0; i + 3 < image.pixels.size(); i += 4) {
        const double rest = 1 - image.pixels[i + 3] / 255.0;
        const auto over = [&](int part, int behind) { return std::clamp(int(std::lround(part + behind * rest)), 0, 255); };
        most = std::max(most, contrast(QColor(over(image.pixels[i], background.red()), over(image.pixels[i + 1], background.green()),
                                              over(image.pixels[i + 2], background.blue())),
                                       background));
    }
    return most;
}

struct Ruled : OnAPlane {
    // Looks straight at the plane, so near that a millimetre has some units of the desktop; the middle is a point of the sketch.
    void closeUp(double units, const Vec2 &middle = {}, bool perspective = false) {
        auto camera = view.camera();
        camera.centre = place().at(middle);
        camera.perspective = perspective;
        camera.height = view.height() / (units * interfaceScale());
        view.setCamera(camera);
    }
    // The coordinates of an edge, from its left or upper end; as of a new picture.
    std::vector<RulerLabel> edge(bool isAtBottom) {
        m_drawn = layers();
        std::vector<RulerLabel> found;
        for (const auto &label : mode().rulers().labels())
            if (label.isAtBottom == isAtBottom && !label.isName)
                found.push_back(label);
        return found;
    }
    QString names() {
        m_drawn = layers();
        QStringList found;
        for (const auto &label : mode().rulers().labels())
            if (label.isName)
                found << label.text;
        return found.join(u' ');
    }
    // The step of the grid at this zoom.
    double step() {
        const auto camera = view.camera();
        const auto seen = render::meet(camera.ray({view.pixelSize().width / 2, view.pixelSize().height / 2}, view.pixelSize()), place());
        return render::grid_span(camera, view.pixelSize(), place(), seen.value_or(place().origin), 20 * scale(), gridSteps(project), 1.5).step;
    }
    double scale() const { return view.devicePixelRatio() * interfaceScale(); }

    // What is wrong with the rulers in this picture, but for the lines that they chose (C1, C2, C4); empty when all is well.
    // `along` are the axes of the sketch that run along the bottom and up the left edge.
    QString wrong(const Vec2 &level = {1, 0}, const Vec2 &upright = {0, 1}) {
        const auto drawn = layers();
        const auto &labels = mode().rulers().labels();
        const double unit = scale();
        const auto size = drawn.size;
        for (std::size_t i = 0; i < labels.size(); ++i) {
            const auto &label = labels[i];
            const auto what = u"%1 at the %2 "_s.arg(label.text, label.isAtBottom ? u"bottom"_s : u"left"_s);
            const auto &box = label.box;
            if (box.from.x < 0 || box.from.y < 0 || box.to.x > size.width || box.to.y > size.height)
                return what + u"is not inside the view"_s;
            if (box.from.x < 18 * unit && box.to.y > size.height - 18 * unit)
                return what + u"is in the corner"_s;
            for (std::size_t j = 0; j < i; ++j) {
                const auto &other = labels[j].box;
                if (box.from.x < other.to.x && other.from.x < box.to.x && box.from.y < other.to.y && other.from.y < box.to.y)
                    return what + u"touches "_s + labels[j].text;
            }
            if (label.isName)
                continue;
            auto text = project.show(std::abs(label.value)).text;
            if (label.value < 0)
                text.prepend(MINUS);
            if (label.text != text)
                return what + u"is not "_s + text;
            const auto on = drawn.camera.project(place().at((label.isAtBottom ? level : upright) * label.value), size).at;
            if (std::abs((label.isAtBottom ? on.x : on.y) - label.line) > 0.01)
                return what + u"is not at its line"_s;
            const double middle = label.isAtBottom ? (box.from.x + box.to.x) / 2 : (box.from.y + box.to.y) / 2;
            if (label.value != 0 && std::abs(middle - label.line) > 1)
                return what + u"is beside its line"_s;
        }
        for (const bool isAtBottom : {true, false}) {
            const auto on = drawn.camera.project(place().origin, size).at;
            const double at = isAtBottom ? on.x : on.y;
            const auto isZero = [&](const RulerLabel &label) { return !label.isName && label.isAtBottom == isAtBottom && label.value == 0; };
            if (at >= 0 && at <= (isAtBottom ? size.width : size.height) && std::count_if(labels.begin(), labels.end(), isZero) != 1)
                return u"zero is not found"_s;
            const auto lines = edge(isAtBottom);
            double widest = 0;
            for (const auto &label : lines)
                widest = std::max(widest, label.box.to.x - label.box.from.x);
            for (std::size_t i = 1; i < lines.size(); ++i)
                if (const double between = lines[i].line - lines[i - 1].line; between < 48 * unit - 1e-6 || between < widest + 12 * unit - 1e-6)
                    return u"%1 and %2 are %3 px apart"_s.arg(lines[i - 1].text, lines[i].text).arg(between);
        }
        return {};
    }

    render::View m_drawn; // the picture that was read last
};

const RulerLabel *with(const std::vector<RulerLabel> &labels, const QString &text) {
    const auto found = std::find_if(labels.begin(), labels.end(), [&](const RulerLabel &label) { return label.text == text; });
    return found == labels.end() ? nullptr : &*found;
}

// Goes through zooms and reads the rulers at each; says when lines come back too early or go too late (C3).
struct Zooming {
    Ruled &on;
    double step = 0;
    double between[2] = {0, 0}, widest[2] = {0, 0}; // in millimetres, and in pixels; at the left and at the bottom
    int changes = 0;

    QString to(double units) {
        on.closeUp(units, {3, 2});
        if (const auto wrong = on.wrong(); !wrong.isEmpty())
            return u"%1 units to the mm: "_s.arg(units) + wrong;
        const double grid = on.step(), pixels = units * on.scale(), unit = on.scale();
        for (const int side : {0, 1}) {
            const auto lines = on.edge(side == 1);
            double now = 0, wide = 0;
            for (std::size_t i = 1; i < lines.size(); ++i)
                now = now > 0 ? std::min(now, std::abs(lines[i].value - lines[i - 1].value)) : std::abs(lines[i].value - lines[i - 1].value);
            for (const auto &label : lines)
                wide = std::max(wide, label.box.to.x - label.box.from.x);
            if (now == 0)
                return u"%1 units to the mm: fewer than two labels"_s.arg(units);
            if (grid == step && now < between[side] * 0.999) {
                ++changes;
                if (now * pixels < 56 * unit - 1e-6)
                    return u"%1 units to the mm: lines came back at %2 px"_s.arg(units).arg(now * pixels);
            }
            if (grid == step && now > between[side] * 1.001) {
                ++changes;
                if (between[side] * pixels > std::max(48.0 * unit, widest[side] + 20 * unit))
                    return u"%1 units to the mm: lines went at %2 px"_s.arg(units).arg(between[side] * pixels);
            }
            between[side] = now;
            widest[side] = wide;
        }
        step = grid;
        return {};
    }
};

} // namespace

class ViewportSketchRulersTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void init() {
        useTheme(Theme::Light);
        QApplication::processEvents();
    }
    void valuesOnEachPlane();
    void spacingAtEveryZoom();
    void wideLetters();
    void everyLookAndScale();
    void underTheShapes();
    void followsZoomAndPan();
    void zeroAtTheEnds();
    void turnedViews();
    void fromAnotherOrigin();
    void clearOfTheOption();
};

VIEWPORT_INIT_TEST_CASE(ViewportSketchRulersTest)

// R-SKT-055 TC-1
void ViewportSketchRulersTest::valuesOnEachPlane() {
    const struct {
        const char *units;
        double zoom, step; // units of the desktop to a millimetre, and what that makes the grid
        QString labelled;  // the first line beside the origin that has a label: the second one
    } GRIDS[] = {{"mm", 3, 10, u"20"_s}, {"in_decimals", 1, 25.4, u"5.000"_s}, {"in_fractions", 2.2, 12.7, u"1"_s}};
    Ruled on;
    on.box();
    const struct {
        QByteArray attachment;
        QString names;
    } PLACES[] = {{R"({"plane":"top"})", u"X Y"_s}, {R"({"plane":"front"})", u"X Z"_s}, {R"({"plane":"right"})", u"Y Z"_s}, {TOP_FACE, u"x y"_s}};
    for (const auto &place : PLACES) {
        on.sketchOn(place.attachment);
        for (const auto &grid : GRIDS) {
            QVERIFY(runCommand(on.project, "set_units", unitsOf(grid.units)));
            for (const bool perspective : {false, true}) {
                on.closeUp(grid.zoom, {}, perspective);
                const auto name = u"%1, %2, %3"_s.arg(place.names, QLatin1String(grid.units)).arg(perspective);
                QVERIFY2(std::abs(on.step() - grid.step) < 1e-9, qPrintable(name));
                QVERIFY2(on.wrong().isEmpty(), qPrintable(name + u": "_s + on.wrong()));
                QCOMPARE(on.names(), place.names);
                for (const bool isAtBottom : {true, false}) {
                    const auto labels = on.edge(isAtBottom);
                    const auto *zero = with(labels, on.project.show(0).text), *more = with(labels, grid.labelled), *less = with(labels, MINUS + grid.labelled);
                    QVERIFY2(zero && more && less, qPrintable(name));
                    QVERIFY2(isAtBottom ? zero->line < more->line && less->line < zero->line : more->line < zero->line && zero->line < less->line, qPrintable(name));
                    const double steps = more->value / grid.step; // a whole number of lines, one of those that C2 names
                    QVERIFY2(steps == 2 || std::abs(steps - 5) < 1e-9, qPrintable(name));
                }
            }
        }
    }
    on.mode().finish();
    on.layers();
    QVERIFY(on.mode().rulers().labels().empty());
}

// R-SKT-055 TC-2: 100 % is 4 units to the millimetre here.
void ViewportSketchRulersTest::spacingAtEveryZoom() {
    Ruled on;
    on.sketchOn(R"({"plane":"top"})");
    for (const char *units : {"in_fractions", "in_decimals", "mm"}) {
        QVERIFY(runCommand(on.project, "set_units", unitsOf(units)));
        Zooming zooming{.on = on};
        for (double zoom = 0.2; zoom < 16; zoom *= 1.25)
            QCOMPARE(zooming.to(zoom), QString());
        for (double zoom = 16; zoom > 0.2; zoom /= 1.01)
            QCOMPARE(zooming.to(zoom), QString());
        const int out = zooming.changes;
        QVERIFY(out > 0);
        for (double zoom = 0.2; zoom < 16; zoom *= 1.01)
            QCOMPARE(zooming.to(zoom), QString());
        QVERIFY(zooming.changes > out);
    }
    // A step in and one out again, wherever the lines just changed: they stay.
    QVERIFY(runCommand(on.project, "set_units", unitsOf("mm")));
    Zooming zooming{.on = on};
    int tried = 0;
    for (double zoom = 4.9; zoom > 0.5; zoom /= 1.01) {
        const double step = zooming.step, before = zooming.between[1];
        QCOMPARE(zooming.to(zoom), QString());
        if (step != zooming.step || before == zooming.between[1])
            continue;
        ++tried;
        const double now = zooming.between[1];
        for (int i = 0; i < 3; ++i) {
            QCOMPARE(zooming.to(zoom * 1.01), QString());
            QCOMPARE(zooming.between[1], now);
            QCOMPARE(zooming.to(zoom), QString());
            QCOMPARE(zooming.between[1], now);
        }
    }
    QVERIFY(tried > 0);
}

// Other systems have wider fonts, and so do members (C2).
void ViewportSketchRulersTest::wideLetters() {
    const auto usual = QGuiApplication::font();
    auto wide = usual;
    wide.setLetterSpacing(QFont::PercentageSpacing, 180);
    Ruled on;
    on.sketchOn(R"({"plane":"front"})");
    QVERIFY(runCommand(on.project, "set_units", unitsOf("in_fractions")));
    QGuiApplication::setFont(wide);
    Zooming zooming{.on = on};
    QString wrong;
    double widest = 0;
    for (double zoom = 0.2; zoom < 16 && wrong.isEmpty(); zoom *= 1.03) {
        wrong = zooming.to(zoom);
        widest = std::max(widest, zooming.widest[1] / on.scale());
    }
    QGuiApplication::setFont(usual);
    QCOMPARE(wrong, QString());
    QVERIFY(widest > 40); // so wide that 48 px alone would not do
}

// R-SKT-055 TC-3, C4 and C7
void ViewportSketchRulersTest::everyLookAndScale() {
    for (const auto theme : {Theme::Light, Theme::Dark, Theme::HighContrast}) {
        useTheme(theme);
        QApplication::processEvents();
        Ruled on;
        on.box();
        for (const int scale : {100, 125, 150, 200}) {
            on.setScale(scale);
            on.mode().open(u"sketch-2"_s);
            on.closeUp(3, {10, 5});
            const auto name = u"theme %1 at %2 %"_s.arg(int(theme)).arg(scale);
            QVERIFY2(on.wrong().isEmpty(), qPrintable(name + u": "_s + on.wrong()));
            const auto background = viewColours(on.view.palette()).background;
            QCOMPARE(background, viewColours(themePalette(theme)).background);
            const auto drawn = on.layers();
            const auto labels = on.mode().rulers().labels();
            auto font = QGuiApplication::font();
            font.setPixelSize(qRound(11 * on.scale()));
            for (const auto &label : labels) {
                font.setBold(label.isName);
                QVERIFY2(std::abs(label.box.to.y - label.box.from.y - QFontMetricsF(font).height()) <= 1, qPrintable(name + label.text));
                QVERIFY2(label.box.to.x - label.box.from.x >= QFontMetricsF(font).horizontalAdvance(label.text), qPrintable(name + label.text));
            }
            std::size_t pictures = 0;
            for (const auto &label : drawn.labels)
                if (label.under != render::ON_TOP) {
                    ++pictures;
                    QVERIFY2(strongest(*label.image, background) >= 4.5, qPrintable(name));
                }
            QCOMPARE(pictures, labels.size() * 2 - 2); // each with its tick, but for the names

            // The same while the bodies are hidden.
            on.settings.setShowsBodiesInSketch(false);
            on.layers();
            const auto hidden = on.mode().rulers().labels();
            on.settings.setShowsBodiesInSketch(true);
            QCOMPARE(hidden.size(), labels.size());
            for (std::size_t i = 0; i < hidden.size(); ++i)
                QCOMPARE(hidden[i].text, labels[i].text);
        }
        on.setScale(100);
    }
}

// C6: over the grid and the model, under the shapes, and nothing for the pointer.
void ViewportSketchRulersTest::underTheShapes() {
    Ruled on;
    on.closeUp(4, {-20, -10}); // the labels are away from the axes
    const auto before = on.edge(true);
    const auto label = std::find_if(before.begin(), before.end(), [](const RulerLabel &each) { return each.value <= -20; });
    QVERIFY(label != before.end());
    const double ratio = on.view.devicePixelRatio();
    const QPointF middle((label->box.from.x + label->box.to.x) / 2 / ratio, (label->box.from.y + label->box.to.y) / 2 / ratio);
    const auto there = on.place().from(on.view.camera().unproject({middle.x(), middle.y()}, on.place().origin, on.size()));
    const auto camera = on.view.camera();
    on.openWith(u"{\"id\":\"line-1\",\"kind\":\"line\",\"start\":[%1,%2],\"end\":[%3,%2]}"_s.arg(there.x - 30).arg(there.y).arg(there.x + 30).toUtf8());
    on.view.setCamera(camera);
    QVERIFY(with(on.edge(true), label->text));
    const auto free = viewColours(on.view.palette()).sketchFree;
    const auto pixel = on.view.offScreen().pixelColor(int(middle.x() * ratio), int(middle.y() * ratio));
    QVERIFY2(difference(pixel.rgb(), free.rgb()) < 40, qPrintable(pixel.name())); // the line runs over the label

    const auto drawn = on.layers();
    const auto colours = viewColours(on.view.palette());
    for (const auto &each : drawn.labels) {
        if (each.under == render::ON_TOP)
            continue;
        for (std::size_t i = 0; i < drawn.layers.size(); ++i) {
            const auto &layer = drawn.layers[i];
            const bool isShape = layer.over && std::abs(layer.line.blue - colours.sketchFree.blueF()) < 1e-3 && std::abs(layer.width - 2) < 1e-3;
            const bool isGrid = !layer.over;
            QVERIFY(!isShape || i >= each.under);
            QVERIFY(!isGrid || i < each.under);
        }
    }
    // No widget is there, and the line under the label is what a click takes.
    QVERIFY(!on.view.childAt(middle.toPoint()));
    QVERIFY(on.mode().picks().items().isEmpty());
    on.click(middle);
    QVERIFY(!on.mode().picks().items().isEmpty());
}

// C6: the picture that follows a turn of the wheel or a drag has them in their new places.
void ViewportSketchRulersTest::followsZoomAndPan() {
    Ruled on;
    on.sketchOn(R"({"plane":"top"})");
    on.closeUp(4);
    const auto lines = [&] {
        std::vector<double> found;
        for (const auto &label : on.edge(true))
            found.push_back(label.line);
        return found;
    };
    const auto ink = [&](double line) { // at the lower edge of the picture, where the tick is
        const auto picture = on.view.offScreen();
        const auto background = viewColours(on.view.palette()).background;
        double most = 1;
        for (int x = int(line) - 1; x <= int(line) + 1; ++x)
            most = std::max(most, contrast(picture.pixelColor(x, picture.height() - 2), background));
        return most;
    };
    auto was = lines();
    for (const int steps : {1, 2, -4, 1}) {
        on.wheel(on.seen(on.place().at({7, 4})), steps);
        QVERIFY2(on.wrong().isEmpty(), qPrintable(on.wrong()));
        QVERIFY(lines() != was);
        was = lines();
        QVERIFY(ink(was[was.size() / 2]) > 4.5);
    }
    on.drag(Qt::MiddleButton, {400, 300}, {473, 341}, Qt::ShiftModifier);
    QVERIFY2(on.wrong().isEmpty(), qPrintable(on.wrong()));
    QVERIFY(lines() != was);
    was = lines();
    QVERIFY(ink(was[was.size() / 2]) > 4.5);
}

// C2: zero is found also where its line is at the very end of an edge.
void ViewportSketchRulersTest::zeroAtTheEnds() {
    Ruled on;
    on.sketchOn(R"({"plane":"top"})");
    QVERIFY(runCommand(on.project, "set_units", unitsOf("in_fractions")));
    const double wide = on.view.width() / 4.0, high = on.view.height() / 4.0; // millimetres in the view at 4 units each
    for (const double x : {-0.499, -0.49, -0.47, 0.0, 0.47, 0.48, 0.49, 0.499})
        for (const double y : {-0.499, -0.49, -0.47, 0.0, 0.47, 0.48, 0.49, 0.499}) {
            on.closeUp(4, {x * wide, y * high});
            QVERIFY2(on.wrong().isEmpty(), qPrintable(u"%1, %2: "_s.arg(x).arg(y) + on.wrong()));
        }
    on.closeUp(4, {3 * wide, 0}); // and it is not made up where it is out of sight
    QVERIFY(!with(on.edge(true), u"0"_s));
    QVERIFY(with(on.edge(false), u"0"_s));
}

// C1: a label is on the lines of its own direction from any side; on none while the lines do not stand on the edges.
void ViewportSketchRulersTest::turnedViews() {
    Ruled on;
    on.sketchOn(R"({"plane":"top"})");
    const double height = on.view.height() / 4.0;
    on.view.setCamera({{}, 90, 90, height, false}); // Y is level
    QCOMPARE(on.names(), u"Y X"_s);
    QCOMPARE(on.wrong({0, 1}, {1, 0}), QString());
    on.view.setCamera({{}, 0, -90, height, false}); // from below
    QCOMPARE(on.names(), u"X Y"_s);
    QCOMPARE(on.wrong(), QString());
    for (const auto &[azimuth, elevation] : {std::pair{0.0, 80.0}, std::pair{30.0, 90.0}, std::pair{45.0, 35.0}, std::pair{0.0, 0.0}}) {
        on.view.setCamera({{}, azimuth, elevation, height, false});
        QCOMPARE(on.names(), QString());
        QVERIFY(on.mode().rulers().labels().empty());
    }
    on.view.setCamera({{}, 0, 90, height, false});
    QCOMPARE(on.names(), u"X Y"_s);
}

// The coordinates count from the origin that is given (for R-SKT-056).
void ViewportSketchRulersTest::fromAnotherOrigin() {
    Ruled on;
    on.sketchOn(R"({"plane":"top"})");
    on.closeUp(3);
    render::View drawn;
    drawn.camera = on.view.camera();
    drawn.size = on.view.pixelSize();
    drawn.scale = on.scale();
    SketchRulers rulers;
    rulers.draw(drawn, viewColours(on.view.palette()), on.project, on.place(), 10, {30, 20});
    const auto zero = drawn.camera.project(on.place().at({30, 20}), drawn.size).at;
    for (const auto &label : rulers.labels())
        if (label.text == u"0"_s)
            QVERIFY(std::abs(label.line - (label.isAtBottom ? zero.x : zero.y)) < 0.01);
    QCOMPARE(std::count_if(rulers.labels().begin(), rulers.labels().end(), [](const RulerLabel &label) { return label.text == u"0"_s; }), 2);
}

// The checkbox of the tools that draw (E12) and the view cube cover no label.
void ViewportSketchRulersTest::clearOfTheOption() {
    Ruled on;
    on.sketchOn(R"({"plane":"top"})");
    on.press(Qt::Key_R);
    const auto options = on.view.findChildren<QCheckBox *>();
    QCOMPARE(std::count_if(options.begin(), options.end(), [](const QCheckBox *option) { return option->isVisible(); }), 1);
    for (const int scale : {100, 150}) {
        on.setScale(scale);
        on.closeUp(4);
        on.layers();
        const double ratio = on.view.devicePixelRatio();
        const auto labels = on.mode().rulers().labels();
        QVERIFY(!labels.empty());
        for (const auto &label : labels) {
            const QRectF box(QPointF(label.box.from.x, label.box.from.y) / ratio, QPointF(label.box.to.x, label.box.to.y) / ratio);
            for (const auto *option : options)
                QVERIFY2(!option->isVisible() || !box.intersects(option->geometry()), qPrintable(label.text));
            QVERIFY2(!box.intersects(on.view.findChild<ViewCorner *>()->geometry()), qPrintable(label.text));
        }
    }
    on.setScale(100);
}

QTEST_MAIN(ViewportSketchRulersTest)
#include "viewport_sketch_rulers_test.moc"
