// A hovered rule stands out from the rest of the sketch: what it ties is drawn wide over a halo, its points as dots, and the
// rest dimmed (R-SKT-050, SCR-SKETCH-01.S11, SCR-SKETCH-02.E3).
#include "drawn_fixture.h"
#include "rule_list.h"
#include "sketch_glyphs.h"
#include "theme.h"

#include <QColor>
#include <QEnterEvent>
#include <QEvent>
#include <QImage>
#include <QLineF>
#include <QPalette>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <tuple>
#include <vector>

namespace {

// A 100 by 60 rectangle and a circle, fully defined but for the circle's position; the top and bottom edges are parallel.
const QByteArray BOX = R"({"id":"line-1","kind":"line","start":[-50,-30],"end":[50,-30]},{"id":"line-2","kind":"line","start":[50,-30],"end":[50,30]},
    {"id":"line-3","kind":"line","start":[50,30],"end":[-50,30]},{"id":"line-4","kind":"line","start":[-50,30],"end":[-50,-30]},
    {"id":"circle-5","kind":"circle","center":[0,0],"radius":10})";
const QByteArray HELD = R"({"id":"j-1","type":"coincident","refs":[{"entity":"line-1","at":"end"},{"entity":"line-2","at":"start"}]},
    {"id":"j-2","type":"coincident","refs":[{"entity":"line-2","at":"end"},{"entity":"line-3","at":"start"}]},
    {"id":"j-3","type":"coincident","refs":[{"entity":"line-3","at":"end"},{"entity":"line-4","at":"start"}]},
    {"id":"j-4","type":"coincident","refs":[{"entity":"line-4","at":"end"},{"entity":"line-1","at":"start"}]},
    {"id":"h-1","type":"horizontal","refs":[{"entity":"line-1"}]},{"id":"v-2","type":"vertical","refs":[{"entity":"line-2"}]},
    {"id":"v-4","type":"vertical","refs":[{"entity":"line-4"}]},{"id":"p-1","type":"parallel","refs":[{"entity":"line-3"},{"entity":"line-1"}]},
    {"id":"w-1","type":"length","refs":[{"entity":"line-1"}],"value":100},{"id":"w-2","type":"length","refs":[{"entity":"line-2"}],"value":60},
    {"id":"k-1","type":"lock","refs":[{"entity":"line-1","at":"start"}],"locked":[-50,-30]},
    {"id":"r-1","type":"radius","refs":[{"entity":"circle-5"}],"value":10})";
const QByteArray FIGHT = R"(,{"id":"r-2","type":"radius","refs":[{"entity":"circle-5"}],"value":12})";

constexpr float DIM = 0.35F;

bool alike(double a, double b) { return std::abs(a - b) < 1e-3; }
bool sameInk(const render::Colour &ink, const QColor &colour, float alpha) {
    return alike(ink.red, colour.redF()) && alike(ink.green, colour.greenF()) && alike(ink.blue, colour.blueF()) && alike(ink.alpha, alpha);
}
// What tells a layer apart, without its body.
using Look = std::tuple<double, float, float, float, float, float>;
std::vector<Look> looks(const render::View &view) {
    std::vector<Look> all;
    for (const auto &layer : view.layers)
        all.emplace_back(layer.width, layer.line.red, layer.line.green, layer.line.blue, layer.line.alpha, layer.fill.alpha);
    return all;
}

struct Hovered : Drawn {
    Hovered() : Drawn({1440, 900}) {} // wide enough for the panel with the list

    SketchRules &all() { return mode().rules(); }
    void box(const QByteArray &more = {}) { openWith(BOX, HELD + more); }
    QString parallel() { return all().row(u"p-1"_s)->text; }
    QWidget *rowOf(const QString &text) {
        for (auto *row : window.findChild<RuleList *>()->findChildren<QWidget *>(u"rule"_s))
            if (row->isVisible() && row->accessibleName().startsWith(text))
                return row;
        return nullptr;
    }
    void enter(QWidget *row) {
        QEnterEvent event(QPointF(4, 4), row->mapTo(&window, QPointF(4, 4)), row->mapToGlobal(QPointF(4, 4)));
        QApplication::sendEvent(row, &event);
    }
    void leave(QWidget *row) {
        QEvent event(QEvent::Leave);
        QApplication::sendEvent(row, &event);
    }
    // What the sketch and its marks add to a picture of the view as it is now.
    render::View layers() {
        render::View drawn;
        drawn.camera = view.camera();
        drawn.size = view.pixelSize();
        drawn.scale = view.devicePixelRatio();
        const auto colours = viewColours(view.palette());
        mode().draw(drawn, colours);
        mode().marks().draw(drawn, colours);
        return drawn;
    }
    const std::vector<SketchMarks::Mark> &marks() {
        view.offScreen();
        return mode().marks().marks();
    }
    const SketchMarks::Mark *markOf(const QString &rule) {
        const auto &there = marks();
        const auto found = std::find_if(there.begin(), there.end(), [&](const auto &one) { return one.rule == rule; });
        return found == there.end() ? nullptr : &*found;
    }
    // How the parallel rule's lines and points are drawn (C1, C2); what else is dimmed (C3).
    void standsOut() {
        const auto drawn = layers();
        const auto colours = viewColours(view.palette());
        const auto find = [&](double width, const QColor &colour, float alpha) {
            return std::find_if(drawn.layers.begin(), drawn.layers.end(),
                                [&](const render::Layer &layer) { return alike(layer.width, width) && sameInk(layer.line, colour, alpha); });
        };
        const auto halo = find(12, colours.hoverEdge, DIM), line = find(4, colours.hoverEdge, 1);
        QVERIFY(halo != drawn.layers.end() && line != drawn.layers.end());
        QVERIFY(halo < line && halo->body == line->body);
        QCOMPARE(line->body->edges.size(), std::size_t(1 + 2)); // the top and the bottom edge; edge 0 is none
        const auto ring = find(12, colours.background, 1), dot = find(9, colours.hoverEdge, 1);
        QVERIFY(ring != drawn.layers.end() && dot != drawn.layers.end());
        QVERIFY(ring < dot && ring->body == dot->body);
        QCOMPARE(dot->body->edges.size(), std::size_t(1 + 4)); // a dot at each end
        int shapes = 0;
        for (const auto &layer : drawn.layers) {
            if (alike(layer.width, 2) && (sameInk(layer.line, colours.sketchDefined, DIM) || sameInk(layer.line, colours.sketchFree, DIM)))
                ++shapes; // the rectangle, and the circle
            QVERIFY(!(alike(layer.width, 2) && (sameInk(layer.line, colours.sketchDefined, 1) || sameInk(layer.line, colours.sketchFree, 1))));
            QVERIFY(!sameInk(layer.line, colours.sketchDefined, 0.7F)); // the size lines are dimmed too
        }
        QCOMPARE(shapes, 2);
        for (const auto &mark : marks())
            QCOMPARE(mark.sign.faded, mark.rule != u"p-1" && mark.sign.tone == SketchSign::Tone::plain);
        QVERIFY(drawn.layers.size() <= render::LAYERS);
    }
};

// The mean grey of a picture in a band 16 pixels wide along a line in the sketch, in millimetres: a wider line or a halo counts.
double greyAlong(Hovered &on, const QImage &picture, QPointF from, QPointF to) {
    const double ratio = double(picture.width()) / on.view.width();
    const auto start = on.at(from.x(), from.y()) * ratio, end = on.at(to.x(), to.y()) * ratio;
    const auto way = (end - start) / QLineF(start, end).length();
    const QPointF across(-way.y(), way.x());
    double sum = 0;
    int count = 0;
    constexpr int STEPS = 40;
    for (int i = 0; i <= STEPS; ++i)
        for (double off = -8 * ratio; off <= 8 * ratio; ++off, ++count) {
            const auto at = start + (end - start) * (double(i) / STEPS) + across * off;
            const auto colour = QColor(picture.pixel(int(at.x()), int(at.y())));
            sum += 0.299 * colour.redF() + 0.587 * colour.greenF() + 0.114 * colour.blueF();
        }
    return sum / count;
}
// How far apart in grey the top edge and the left one are.
double apart(Hovered &on) {
    const auto picture = on.view.offScreen().convertToFormat(QImage::Format_RGB32);
    return std::abs(greyAlong(on, picture, {-40, 30}, {-20, 30}) - greyAlong(on, picture, {-50, -20}, {-50, -5}));
}

} // namespace

class ViewportRuleHoverTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void aRowLightsItsShapes();
    void aGlyphLightsItsRow();
    void everyThemeAndGrey();
};

VIEWPORT_INIT_TEST_CASE(ViewportRuleHoverTest)

// R-SKT-050 TC-1
void ViewportRuleHoverTest::aRowLightsItsShapes() {
    Hovered on;
    on.box();
    QVERIFY2(on.parallel().contains(u"parallel"_s), qPrintable(on.parallel()));
    const auto before = looks(on.layers());
    auto *row = on.rowOf(on.parallel());
    QVERIFY(row);
    on.enter(row);
    QTest::qWait(60);
    on.standsOut();
    QVERIFY(on.all().chosen().isEmpty());
    on.leave(row);
    QTest::qWait(60);
    QCOMPARE(looks(on.layers()), before); // as it was
    for (const auto &mark : on.marks())
        QVERIFY(!mark.sign.faded);
}

// R-SKT-050 TC-2, SCR-SKETCH-01.S11, SCR-SKETCH-02.E3
void ViewportRuleHoverTest::aGlyphLightsItsRow() {
    Hovered on;
    on.box();
    const auto *mark = on.markOf(u"p-1"_s);
    QVERIFY(mark);
    on.move(mark->box.center());
    on.standsOut();
    QCOMPARE(on.markOf(u"p-1"_s)->sign.tone, SketchSign::Tone::lit);
    auto *row = on.rowOf(on.parallel());
    QVERIFY(row);
    QCOMPARE(row->backgroundRole(), QPalette::AlternateBase);
    QVERIFY(on.all().chosen().isEmpty()); // only hovered
    on.move(on.at(0, -80));
    QCOMPARE(row->backgroundRole(), QPalette::Base);
}

// R-SKT-050 TC-3
void ViewportRuleHoverTest::everyThemeAndGrey() {
    for (const auto theme : {Theme::Light, Theme::Dark, Theme::HighContrast}) {
        useTheme(theme);
        QApplication::processEvents();
        Hovered on;
        on.box(FIGHT);
        const auto colours = viewColours(on.view.palette());
        QVERIFY2(contrast(colours.hoverEdge, colours.background) >= 3, qPrintable(colours.hoverEdge.name() + u" on "_s + colours.background.name()));
        QCOMPARE(on.all().stateOf(u"circle-5"_s), ShapeState::Conflict);
        const double plain = apart(on);
        on.enter(on.rowOf(on.parallel()));
        const auto drawn = on.layers();
        QVERIFY(std::any_of(drawn.layers.begin(), drawn.layers.end(),
                            [&](const render::Layer &layer) { return alike(layer.width, 2) && sameInk(layer.line, colours.sketchConflict, 1); }));
        for (const auto &mark : on.marks())
            if (mark.rule == u"r-1" || mark.rule == u"r-2") {
                QCOMPARE(mark.sign.tone, SketchSign::Tone::wrong);
                QVERIFY(!mark.sign.faded);
            }
        const double lit = apart(on);
        QVERIFY2(lit >= 2 * plain && lit > 0.05, qPrintable(u"theme %1: %2 against %3"_s.arg(int(theme)).arg(lit).arg(plain)));
    }
    useTheme(Theme::Light);
}

QTEST_MAIN(ViewportRuleHoverTest)
#include "viewport_rule_hover_test.moc"
