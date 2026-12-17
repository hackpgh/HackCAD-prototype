// How sizes are drafted (R-SKT-032) and the Guided and Standard styles of their labels (R-SKT-033, SCR-SKETCH-04 E4 to E6).
#include "dimension_fixture.h"
#include "dimension_lines.h"
#include "interface_scale.h"
#include "mark_toggle.h"
#include "model.h"
#include "settings.h"
#include "sketch_glyphs.h"
#include "sketch_marks.h"
#include "sketch_rules.h"
#include "theme.h"
#include "uses_popup.h"
#include "value_form.h"

#include <QAbstractButton>
#include <QColor>
#include <QElapsedTimer>
#include <QLabel>
#include <QSignalSpy>
#include <QStringList>
#include <QTemporaryDir>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>
#include <vector>

class DimensionStylesTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void cleanup() { setInterfaceScale(100); }
    void aGroupIsSizedOnce();
    void onlyTheLabelsChange();
    void theStyleBelongsToTheMember();
    void aGroupLightsUpTogether();
    void aDrawingIsAlwaysStandard();
    void tiersAndExtensionLines();
    void theTextStaysLevel();
    void radiusDiameterAndAngle();
    void aCaseWithTwentySizes();
    void aDraggedLabelAndItsLooks();
};

VIEWPORT_INIT_TEST_CASE(DimensionStylesTest)

namespace {

const double PI = std::numbers::pi;

QByteArray arc(const char *id, double x, double y, double radius, double start, double end) {
    const auto number = [](double value) { return QByteArray::number(value, 'g', 17); };
    return QByteArray(R"({"id":")") + id + R"(","kind":"arc","center":[)" + number(x) + "," + number(y) + R"(],"radius":)" + number(radius) +
           R"(,"startAngle":)" + number(start) + R"(,"endAngle":)" + number(end) + "}";
}

// A box 200 by 80 mm with round corners: arc-5 bottom left, arc-6 bottom right, arc-7 top right, arc-8 top left.
QByteArray roundedBox(double top, double bottom) {
    return line("line-1", -100 + bottom, -20, 100 - bottom, -20) + "," + line("line-2", 100, -20 + bottom, 100, 60 - top) + "," +
           line("line-3", 100 - top, 60, -100 + top, 60) + "," + line("line-4", -100, 60 - top, -100, -20 + bottom) + "," +
           arc("arc-5", -100 + bottom, -20 + bottom, bottom, PI, 1.5 * PI) + "," + arc("arc-6", 100 - bottom, -20 + bottom, bottom, 1.5 * PI, 2 * PI) + "," +
           arc("arc-7", 100 - top, 60 - top, top, 0, PI / 2) + "," + arc("arc-8", -100 + top, 60 - top, top, PI / 2, PI);
}

// The box with the top corners equal (A), one of them given by the parameter r_corner, and the bottom ones equal (B), one R8.
void haveBox(Measuring &on) {
    QVERIFY(add(on.project, "r_corner", "12 mm"));
    on.openWith(roundedBox(12, 8), rule("e-1", "equal", of("arc-7") + "," + of("arc-8")) + "," + rule("e-2", "equal", of("arc-6") + "," + of("arc-5")) + "," +
                                       rule("r-1", "radius", of("arc-6"), R"(,"value":8)"));
    QVERIFY2(runCommand(on.project, "add_rule", R"({"feature":"sketch-2","type":"radius","items":[{"entity":"arc-7"}],"value":"r_corner"})"),
             qPrintable(on.project.problem()));
}

QAbstractButton *styleButton(Drawn &on, const QString &name) {
    auto *button = on.window.findChild<QAbstractButton *>(name);
    return button && button->isVisible() ? button : nullptr;
}

QStringList sorted(QStringList texts) {
    texts.sort();
    return texts;
}

// How many pixels of the view a length in the sketch is.
double inPixels(Measuring &on, double length) { return length / on.mode().marks().sight().pixel({0, 0}); }

// Whether the letter of a group stands at the middle of an arc.
bool isLetterAt(Measuring &on, const render::Vec2 &centre) {
    const auto place = on.mode().marks().sight().seen(centre);
    const auto &marks = on.marks();
    return std::any_of(marks.begin(), marks.end(), [&](const auto &mark) { return mark.sign.rule == u"group"_s && QLineF(mark.box.center(), place).length() < 2; });
}

// The four corners equal, one rule for each two as the Equal tool makes them: one set.
const QByteArray FOUR_EQUAL = rule("e-1", "equal", of("arc-5") + "," + of("arc-6")) + "," + rule("e-2", "equal", of("arc-6") + "," + of("arc-7")) + "," +
                              rule("e-3", "equal", of("arc-7") + "," + of("arc-8"));

QStringList uses(Drawn &on) {
    QStringList texts;
    for (const auto *label : on.view.findChild<UsesPopup *>()->findChildren<QLabel *>())
        if (label->isVisible())
            texts << label->text();
    return texts;
}

} // namespace

// R-SKT-033 TC-1, R-SKT-032 C8
void DimensionStylesTest::aGroupIsSizedOnce() {
    Measuring on;
    haveBox(on);
    auto &marks = on.mode().marks();
    QCOMPARE(marks.style(), DimensionStyle::Guided);
    const auto guided = marks.labels(DimensionStyle::Guided);
    for (const auto &text : {u"r_corner = R12 mm"_s, u"A"_s, u"= A"_s, u"R8"_s, u"B"_s, u"= B"_s})
        QVERIFY2(guided.count(text) == 1, qPrintable(text + u" in " + guided.join(u" | "_s)));
    // The letter of a group stands in the middle of the corner whose size is given.
    QVERIFY(isLetterAt(on, {88, 48}));
    QVERIFY(isLetterAt(on, {92, -12}));
    QCOMPARE(sorted(marks.labels(DimensionStyle::Standard)), (QStringList{u"2X R12"_s, u"2X R8"_s}));
    QCOMPARE(marks.style(), DimensionStyle::Guided); // asking changes nothing
    QVERIFY(on.saying(u"r_corner = R12 mm"_s).isSize);
}

// R-SKT-033 TC-2, C3 and C4
void DimensionStylesTest::onlyTheLabelsChange() {
    Measuring on;
    haveBox(on);
    on.have("rectangle", "[-40,0],[40,40]", "80,40");
    const auto seen = [&] {
        on.marks();
        std::vector<std::pair<QPointF, QPointF>> places;
        const auto sight = on.mode().marks().sight();
        for (const auto &size : on.mode().marks().sizes())
            places.emplace_back(sight.seen(size.shape.from), sight.seen(size.line));
        return places;
    };
    const auto before = seen();
    const auto shapes = on.sketch().entities;
    const QSignalSpy changed(&on.project, &Project::changed);
    auto *standard = styleButton(on, u"standardSizes"_s);
    QVERIFY(standard && styleButton(on, u"guidedSizes"_s));
    QVERIFY(standard->height() <= scaled(28)); // small, beside the switch of the marks
    QCOMPARE(on.window.findChild<StyleToggle *>()->objectName(), u"SCR-SKETCH-04.E6"_s);
    QTest::mouseClick(standard, Qt::LeftButton);
    QCOMPARE(on.settings.dimensionStyle(), DimensionStyle::Standard);
    QCOMPARE(on.mode().marks().style(), DimensionStyle::Standard);
    QVERIFY(on.saying(u"2X R12"_s).isSize);
    const auto after = seen();
    QCOMPARE(after.size(), before.size());
    for (std::size_t i = 0; i < before.size(); ++i) // every line stays where it was (C3)
        QVERIFY(QLineF(before[i].first, after[i].first).length() < 0.5 && QLineF(before[i].second, after[i].second).length() < 0.5);
    QCOMPARE(on.sketch().entities, shapes);
    QCOMPARE(changed.count(), 0); // nothing in the project
    // A sketch opened afterwards has it too.
    on.mode().finish();
    QVERIFY(!styleButton(on, u"standardSizes"_s)); // only while a sketch is open
    on.openWith(line("line-9", -30, 0, 30, 0), rule("w-9", "length", of("line-9"), R"(,"value":60)"));
    QCOMPARE(on.mode().marks().style(), DimensionStyle::Standard);
    QVERIFY(styleButton(on, u"standardSizes"_s)->isChecked());
}

// R-SKT-033 TC-3
void DimensionStylesTest::theStyleBelongsToTheMember() {
    QTemporaryDir ana, ben, cleo;
    {
        Settings settings(ana.filePath(u"settings.ini"_s));
        QCOMPARE(settings.dimensionStyle(), DimensionStyle::Guided); // follows Guided mode while nobody chose
        settings.setDimensionStyle(DimensionStyle::Standard);
    }
    {
        Settings settings(cleo.filePath(u"settings.ini"_s));
        settings.setGuided(false);
        QCOMPARE(settings.dimensionStyle(), DimensionStyle::Standard);
        settings.setDimensionStyle(DimensionStyle::Guided); // once chosen it stays
        settings.setGuided(false);
        QCOMPARE(settings.dimensionStyle(), DimensionStyle::Guided);
    }
    QCOMPARE(Settings(ana.filePath(u"settings.ini"_s)).dimensionStyle(), DimensionStyle::Standard);
    QCOMPARE(Settings(ben.filePath(u"settings.ini"_s)).dimensionStyle(), DimensionStyle::Guided);
    QCOMPARE(Settings(cleo.filePath(u"settings.ini"_s)).dimensionStyle(), DimensionStyle::Guided);
}

// R-SKT-033 TC-4, UXR-SKETCH-005
void DimensionStylesTest::aGroupLightsUpTogether() {
    Measuring on;
    QVERIFY(add(on.project, "r_side", "8 mm"));
    on.openWith(roundedBox(8, 8), FOUR_EQUAL);
    QVERIFY2(runCommand(on.project, "add_rule", R"({"feature":"sketch-2","type":"radius","items":[{"entity":"arc-6"}],"value":"r_side"})"),
             qPrintable(on.project.problem()));
    std::vector<QPointF> tags;
    for (const auto &mark : on.marks())
        if (mark.sign.rule == u"equal"_s)
            tags.push_back(mark.box.center());
    QCOMPARE(tags.size(), 3u);
    QVERIFY(isLetterAt(on, {92, -12}));
    QElapsedTimer timer;
    timer.start();
    on.move(tags.front());
    const auto &lit = on.marks();
    qInfo() << "Lit and drawn within" << timer.elapsed() << "ms";
    const auto isLit = [](const SketchMarks::Mark &mark) {
        return mark.sign.tone == SketchSign::Tone::lit && (mark.sign.rule == u"equal"_s || mark.isSize || mark.sign.rule == u"group"_s);
    };
    QCOMPARE(std::count_if(lit.begin(), lit.end(), isLit), 5); // three tags, the letter and the size
    on.move(on.at(0, 20));
    QTest::mouseClick(styleButton(on, u"standardSizes"_s), Qt::LeftButton);
    const auto size = on.saying(u"4X R8"_s);
    QVERIFY(size.isSize);
    for (const auto &mark : on.marks())
        QVERIFY(mark.sign.rule != u"equal"_s && mark.sign.rule != u"group"_s);
    on.move(size.box.center());
    QTRY_VERIFY(on.view.findChild<UsesPopup *>()->isVisible());
    const auto said = uses(on).join(u'\n');
    QVERIFY2(said.contains(u"r_side = R8 mm"_s), qPrintable(said));
}

// R-SKT-033 TC-5, C9
void DimensionStylesTest::aDrawingIsAlwaysStandard() {
    Measuring on;
    haveBox(on);
    QCOMPARE(on.mode().marks().style(), DimensionStyle::Guided);
    QCOMPARE(sorted(on.mode().marks().drawingLabels()), (QStringList{u"2X R12"_s, u"2X R8"_s}));
    QVERIFY(on.saying(u"r_corner = R12 mm"_s).isSize);
}

// R-SKT-032 TC-1: C1 to C3
void DimensionStylesTest::tiersAndExtensionLines() {
    Measuring on;
    on.openWith(line("line-1", -60, 0, 0, 0) + "," + line("line-2", 0, 0, 60, 0) + "," + line("line-3", -90, 30, -82, 30),
                rule("w-1", "length", of("line-1"), R"(,"value":60)") + "," + rule("w-2", "length", of("line-2"), R"(,"value":60)") + "," +
                    rule("h-1", "horizontal_distance", of("line-1", "start") + "," + of("line-2", "end"), R"(,"value":120)") + "," +
                    rule("w-3", "length", of("line-3"), R"(,"value":8)"));
    on.marks();
    const auto &marks = on.mode().marks();
    const auto sight = marks.sight();
    QList<long> tiers;
    for (const auto &size : marks.sizes()) {
        const auto pieces = piecesOf(size.shape, size.line, sight);
        if (size.shape.text == u"8"_s) { // 32 px: the arrows stand outside and point inwards
            QCOMPARE(pieces.arrows.size(), 2u);
            for (const auto &[tip, one, other] : pieces.arrows)
                QVERIFY(tip.x < -86 ? (one.x + other.x) / 2 < tip.x : (one.x + other.x) / 2 > tip.x);
            continue;
        }
        tiers << std::lround(inPixels(on, std::abs(size.line.y)));
        // Each extension line begins 3 px from its point and ends 6 px beyond the dimension line.
        for (const auto &point : {size.shape.from, size.shape.to}) {
            const auto found = std::find_if(pieces.lines.begin(), pieces.lines.end(), [&](const auto &one) {
                return one.size() == 2 && std::abs(one[0].x - point.x) < 1e-6 && std::abs(one[1].x - point.x) < 1e-6;
            });
            QVERIFY2(found != pieces.lines.end(), qPrintable(size.shape.text));
            QCOMPARE(std::lround(inPixels(on, std::abs((*found)[0].y - point.y))), 3L);
            QCOMPARE(std::lround(inPixels(on, std::abs((*found)[1].y - size.line.y))), 6L);
        }
    }
    std::sort(tiers.begin(), tiers.end());
    QCOMPARE(tiers, (QList<long>{28, 28, 50}));
}

// R-SKT-032 TC-2: C4
void DimensionStylesTest::theTextStaysLevel() {
    Measuring on;
    on.openWith(line("line-1", -60, 0, 0, 0) + "," + line("line-2", 40, -10, 40, 40) + "," +
                    line("line-3", -60, 40, -60 + 40 * std::cos(30 * TURN), 40 + 40 * std::sin(30 * TURN)),
                rule("w-1", "length", of("line-1"), R"(,"value":60)") + "," + rule("w-2", "length", of("line-2"), R"(,"value":50)") + "," +
                    rule("w-3", "length", of("line-3"), R"(,"value":40)"));
    on.marks();
    const auto &marks = on.mode().marks();
    QCOMPARE(marks.sizes().size(), 3u);
    for (const auto &size : marks.sizes()) {
        const auto mark = on.saying(size.shape.text);
        const auto line = marks.sight().seen(size.line), label = marks.sight().seen(size.at);
        QVERIFY2(QLineF(mark.box.center(), label).length() < 1, qPrintable(size.shape.text));
        QVERIFY(mark.box.width() > mark.box.height()); // level
        if (size.shape.text == u"50"_s) { // upright: beside its line, on the far side
            QVERIFY2(std::abs(std::abs(label.x() - line.x()) - (mark.box.width() / 2 + 4)) < 1.5, qPrintable(u"%1 %2"_s.arg(label.x() - line.x()).arg(mark.box.width())));
            QVERIFY(!mark.box.contains(line));
            QVERIFY(label.x() > on.at(40, 0).x());
        } else {
            QVERIFY2(QLineF(line, label).length() < 0.5, qPrintable(size.shape.text)); // the line goes through it, where it breaks
        }
    }
}

// R-SKT-032 TC-3: C5 and C6
void DimensionStylesTest::radiusDiameterAndAngle() {
    Measuring on;
    on.openWith(arc("arc-1", -50, 0, 20, 0, PI / 2) + "," + circle("circle-2", 40, 10, 15) + "," + line("line-3", -40, -40, 0, -40) + "," +
                    line("line-4", -40, -40, -40 + 30 * std::cos(60 * TURN), -40 + 30 * std::sin(60 * TURN)),
                rule("r-1", "radius", of("arc-1"), R"(,"value":20)") + "," + rule("d-1", "diameter", of("circle-2"), R"(,"value":30)") + "," +
                    rule("j-1", "coincident", of("line-3", "start") + "," + of("line-4", "start")) + "," +
                    rule("a-1", "angle", of("line-3") + "," + of("line-4"), R"(,"value":1.0471975511965976)"));
    on.marks();
    const auto &marks = on.mode().marks();
    const auto sight = marks.sight();
    int seen = 0;
    for (const auto &size : marks.sizes()) {
        const auto pieces = piecesOf(size.shape, size.line, sight);
        const auto box = on.saying(size.shape.text).box;
        if (size.shape.form == DimensionShape::Form::Radius) {
            ++seen;
            // Dashed lines from the centre to where the arc ends, and the label outside the arc.
            QCOMPARE(pieces.dashes.size(), 2u);
            for (const auto &dash : pieces.dashes) {
                QVERIFY(std::abs(dash.front().x + 50) < 1e-6 && std::abs(dash.front().y) < 1e-6);
                QVERIFY(std::abs(std::hypot(dash.back().x + 50, dash.back().y) - 20) < 1e-6);
            }
            QVERIFY(std::hypot(size.at.x + 50, size.at.y) > 20);
            QVERIFY(pieces.lines.size() >= 2); // the mark of the centre and the leader
        } else if (size.shape.form == DimensionShape::Form::Diameter) {
            ++seen;
            const auto centre = sight.seen({40, 10});
            bool isThrough = false; // the leader goes through the centre
            for (const auto &points : pieces.lines)
                for (std::size_t i = 1; i < points.size(); ++i) {
                    const auto a = sight.seen(points[i - 1]), b = sight.seen(points[i]);
                    isThrough = isThrough || std::abs(QLineF(a, b).length() - QLineF(a, centre).length() - QLineF(centre, b).length()) < 0.5;
                }
            QVERIFY(isThrough);
        } else if (size.shape.form == DimensionShape::Form::Angle) {
            ++seen;
            const auto way = size.at - render::Vec2{-40, -40}; // within the corner, and clear of both lines
            const double angle = std::atan2(way.y, way.x) / TURN;
            QVERIFY2(angle > 0 && angle < 60, qPrintable(QString::number(angle)));
            for (int i = 0; i <= 30; ++i) {
                QVERIFY(!box.contains(on.at(-40 + i, -40)));
                QVERIFY(!box.contains(on.at(-40 + i * std::cos(60 * TURN), -40 + i * std::sin(60 * TURN))));
            }
        }
    }
    QCOMPARE(seen, 3);
}

// R-SKT-032 TC-4: C7 and C8, at three zooms
void DimensionStylesTest::aCaseWithTwentySizes() {
    // A handheld case: the outline with four R12 corners, a screen, four buttons, a port and two screw holes.
    const QByteArray shapes = roundedBox(12, 12) + "," + line("line-9", -60, 0, 60, 0) + "," + line("line-10", 60, 0, 60, 45) + "," +
                              line("line-11", 60, 45, -60, 45) + "," + line("line-12", -60, 45, -60, 0) + "," + circle("circle-13", -80, 30, 6) + "," +
                              circle("circle-14", -80, 10, 6) + "," + circle("circle-15", 80, 30, 6) + "," + circle("circle-16", 80, 10, 6) + "," +
                              line("line-17", -15, -20, 15, -20) + "," + circle("circle-18", -85, -8, 2) + "," + circle("circle-19", 85, -8, 2);
    const QByteArray rules =
        FOUR_EQUAL + "," + rule("r-1", "radius", of("arc-7"), R"(,"value":12)") +
        "," + rule("w-1", "length", of("line-1"), R"(,"value":176)") + "," + rule("w-2", "length", of("line-2"), R"(,"value":56)") + "," +
        rule("w-3", "length", of("line-9"), R"(,"value":120)") + "," + rule("w-4", "length", of("line-10"), R"(,"value":45)") + "," +
        rule("w-5", "length", of("line-17"), R"(,"value":30)") + "," +
        rule("h-1", "horizontal_distance", of("line-4", "start") + "," + of("line-9", "start"), R"(,"value":40)") + "," +
        rule("v-1", "vertical_distance", of("line-1", "start") + "," + of("line-9", "start"), R"(,"value":20)") + "," +
        rule("d-1", "diameter", of("circle-13"), R"(,"value":12)") + "," + rule("d-2", "diameter", of("circle-14"), R"(,"value":12)") + "," +
        rule("d-3", "diameter", of("circle-15"), R"(,"value":12)") + "," + rule("d-4", "diameter", of("circle-16"), R"(,"value":12)") + "," +
        rule("d-5", "diameter", of("circle-18"), R"(,"value":4)") + "," + rule("d-6", "diameter", of("circle-19"), R"(,"value":4)") + "," +
        rule("h-2", "horizontal_distance", of("circle-13", "center") + "," + of("circle-15", "center"), R"(,"value":160)") + "," +
        rule("v-2", "vertical_distance", of("circle-14", "center") + "," + of("circle-13", "center"), R"(,"value":20)") + "," +
        rule("h-3", "horizontal_distance", of("circle-18", "center") + "," + of("circle-19", "center"), R"(,"value":170)") + "," +
        rule("v-3", "vertical_distance", of("line-11", "start") + "," + of("line-3", "start"), R"(,"value":15)") + "," +
        rule("w-6", "length", of("line-11"), R"(,"value":120)") + "," + rule("w-7", "length", of("line-12"), R"(,"value":45)");
    for (const double zoom : {0.5, 1.0, 4.0}) {
        Measuring on({1440, 900});
        on.openWith(shapes, rules);
        QCOMPARE(on.dimensions(), 20);
        QCOMPARE(on.shape(u"line-3"_s)["start"_L1].toArray(), (QJsonArray{88, 60})); // the rules hold as drawn
        on.view.setCamera({{0, 20, 0}, 0, 90, on.view.height() / (2.5 * zoom), false});
        std::vector<QRectF> boxes;
        int round = 0;
        for (const auto &mark : on.marks())
            if (mark.isSize) {
                boxes.push_back(mark.box);
                round += mark.sign.text.contains(u"R12"_s) ? 1 : 0;
            }
        QCOMPARE(round, 1); // the four corners are sized once
        int overlaps = 0, onOutline = 0;
        for (std::size_t i = 0; i < boxes.size(); ++i)
            for (std::size_t k = i + 1; k < boxes.size(); ++k)
                overlaps += boxes[i].intersects(boxes[k]) ? 1 : 0;
        for (const auto &box : boxes) // a label may touch a line, but not lie over it
            for (int i = 0; i <= 176; ++i)
                onOutline += box.adjusted(1, 1, -1, -1).contains(on.at(-88 + i, -20)) || box.adjusted(1, 1, -1, -1).contains(on.at(-88 + i, 60)) ? 1 : 0;
        qInfo() << "At" << zoom << "x:" << boxes.size() << "labels," << overlaps << "overlapping," << onOutline << "points of the outline under a label";
        QCOMPARE(overlaps, 0);
        QCOMPARE(onOutline, 0);
    }
}

// R-SKT-032 TC-5: C9 and C10
void DimensionStylesTest::aDraggedLabelAndItsLooks() {
    QTemporaryDir folder;
    const auto path = folder.filePath(u"case.hcad"_s);
    QPointF kept;
    {
        Measuring on;
        on.openWith(line("line-1", -40, 0, 40, 0), rule("w-1", "length", of("line-1"), R"(,"value":80)"));
        const auto from = on.saying(u"80"_s).box.center();
        on.drag(Qt::LeftButton, from, from + QPointF(0, 20));
        kept = on.saying(u"80"_s).box.center();
        QVERIFY(QLineF(kept, from + QPointF(0, 20)).length() < 2);
        on.mode().finish();
        QVERIFY(on.project.save(path));
    }
    Measuring on;
    QVERIFY(on.project.open(path));
    on.mode().open(u"sketch-2"_s);
    on.straight();
    QVERIFY(QLineF(on.saying(u"80"_s).box.center(), kept).length() < 2);
    // The lines are 1 px wide in the colour of a defined shape, a little lighter.
    render::View view;
    const auto colours = viewColours(on.view.palette());
    on.mode().marks().draw(view, colours);
    QVERIFY(!view.layers.empty());
    for (const auto &layer : view.layers)
        QCOMPARE(layer.width, 1.0);
    // In the Standard style the text has no pill, only a halo.
    QTest::mouseClick(styleButton(on, u"standardSizes"_s), Qt::LeftButton);
    const auto mark = on.saying(u"80"_s);
    QVERIFY(mark.sign.drafted);
    render::View signs;
    addSigns(signs, {mark.sign}, 1.0);
    const auto &image = *signs.labels.at(0).image;
    const auto at = [&](std::uint32_t x, std::uint32_t y) {
        const auto *rgba = &image.pixels[(y * image.width + x) * 4];
        return QColor(rgba[0], rgba[1], rgba[2], rgba[3]);
    };
    QCOMPARE(at(0, image.height / 2).alpha(), 0);
    bool isHalo = false, isInk = false;
    for (std::uint32_t y = 0; y < image.height; ++y)
        for (std::uint32_t x = 0; x < image.width; ++x) {
            const auto one = at(x, y);
            isHalo = isHalo || (one.alpha() == 255 && one.lightness() > 240);
            isInk = isInk || (one.alpha() == 255 && one.lightness() < 80);
        }
    QVERIFY(isHalo && isInk);
}

QTEST_MAIN(DimensionStylesTest)
#include "dimension_styles_test.moc"
