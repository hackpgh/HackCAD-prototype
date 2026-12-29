// The marks of a sketch give way while it is too small on screen to read them (R-SKT-046, SCR-SKETCH-01.E5, E14, S9).
#include "choice_button.h"
#include "drawn_fixture.h"
#include "interface_scale.h"
#include "mark_room.h"
#include "mark_toggle.h"
#include "settings.h"
#include "sketch_marks.h"
#include "sketch_rules.h"
#include "waiting.h"

#include <QFile>
#include <QTemporaryDir>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

namespace {

// A rectangle of 60 x 30 mm from (0, 0): long sides level, short sides upright, and a square corner (R-SKT-046 TC-1).
const QByteArray RECTANGLE = R"({"id":"a","kind":"line","start":[0,0],"end":[60,0]},{"id":"b","kind":"line","start":[60,0],"end":[60,30]},
    {"id":"c","kind":"line","start":[60,30],"end":[0,30]},{"id":"d","kind":"line","start":[0,30],"end":[0,0]})";
const QByteArray LEVEL = R"({"id":"ha","type":"horizontal","refs":[{"entity":"a"}]},{"id":"hc","type":"horizontal","refs":[{"entity":"c"}]},
    {"id":"vb","type":"vertical","refs":[{"entity":"b"}]},{"id":"vd","type":"vertical","refs":[{"entity":"d"}]},
    {"id":"pab","type":"perpendicular","refs":[{"entity":"a"},{"entity":"b"}]})";

// Five rectangles of falling size in a row, 186 mm long, 6 mm apart: 4 corners and 4 sides of each are ruled, 40 rules, and the left sides
// of the first two are measured instead of upright (R-SKT-046 TC-3). They start at x = 0, 66, 112, 148 and 174 mm.
std::pair<QByteArray, QByteArray> busy() {
    QByteArray shapes, rules;
    const double sizes[][2] = {{60, 40}, {40, 26}, {30, 20}, {20, 13}, {12, 8}};
    double x = 0;
    for (int i = 0; i < 5; ++i) {
        const double w = sizes[i][0], h = sizes[i][1];
        const QString corners[] = {u"[%1,0]"_s.arg(x), u"[%1,0]"_s.arg(x + w), u"[%1,%2]"_s.arg(x + w).arg(h), u"[%1,%2]"_s.arg(x).arg(h)};
        for (int side = 0; side < 4; ++side) {
            const auto id = u"s%1-%2"_s.arg(i).arg(side), next = u"s%1-%2"_s.arg(i).arg((side + 1) % 4);
            const QByteArray comma = shapes.isEmpty() ? "" : ",";
            shapes += comma + uR"({"id":"%1","kind":"line","start":%2,"end":%3})"_s.arg(id, corners[side], corners[(side + 1) % 4]).toUtf8();
            rules += comma + uR"({"id":"j%1","type":"coincident","refs":[{"entity":"%1","at":"end"},{"entity":"%2","at":"start"}]})"_s.arg(id, next).toUtf8();
            if (side == 3 && i < 2)
                rules += uR"(,{"id":"l%1","type":"length","refs":[{"entity":"%1"}],"value":%2})"_s.arg(id).arg(h).toUtf8();
            else
                rules += uR"(,{"id":"l%1","type":"%2","refs":[{"entity":"%1"}]})"_s.arg(id, side % 2 ? u"vertical"_s : u"horizontal"_s).toUtf8();
        }
        x += w + 6;
    }
    return {shapes, rules};
}
constexpr double BUSY_LENGTH = 186; // mm, from the left of the first to the right of the last

QStringList sorted(QStringList list) {
    list.sort();
    return list;
}

struct Zoomed : Drawn {
    // Looks straight down at a place of the sketch, so many pixels to the millimetre.
    void zoom(double pixels, Vec2 centre) {
        view.setCamera({sketch().place.at(centre), 0, 90, view.height() / pixels, false});
        mode().marks().layOut();
    }
    std::vector<SketchMarks::Mark> drawn() { return mode().marks().marks(); }
    // The rules whose glyphs are drawn.
    QStringList glyphs() {
        QStringList found;
        for (const auto &mark : drawn())
            if (!mark.isSize && !mark.rule.isEmpty())
                found << mark.rule;
        found.removeDuplicates();
        return sorted(found);
    }
    QStringList sizes() {
        QStringList found;
        for (const auto &mark : drawn())
            if (mark.isSize)
                found << mark.rule;
        return sorted(found);
    }
    HiddenMarks &count() { return *window.findChild<HiddenMarks *>(u"SCR-SKETCH-01.E14"_s); }
    // What the hint bar says once the view was drawn.
    QString counted() {
        if (!drawnAnew(view))
            return u"the view was not drawn"_s;
        return count().isVisible() ? count().text() : QString();
    }
    // Opens the sketch of TC-3 and looks at all of it, about 150 px across.
    void openBusy(const QByteArray &more = {}) {
        const auto [shapes, rules] = busy();
        openWith(shapes, rules + more);
        allInView();
    }
    void allInView() { zoom(150 / BUSY_LENGTH, {BUSY_LENGTH / 2, 20}); }
};

// How far a place is from a box.
double away(const QRectF &box, const QPointF &at) {
    return std::hypot(std::max({box.left() - at.x(), 0.0, at.x() - box.right()}), std::max({box.top() - at.y(), 0.0, at.y() - box.bottom()}));
}

} // namespace

class ViewportMarksZoomTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void cleanup() { setInterfaceScale(100); }
    void glyphsOfShortCurvesGiveWay_data();
    void glyphsOfShortCurvesGiveWay();
    void shortDimensionsGiveWay();
    void noGlyphOverAnother();
    void conflictsAndTheSelectionStay();
    void theCountAndNothingChanges();
    void theCountShortensFirst();
    void theThresholdsAreInOnePlace();
    void aClickFindsTheMarkWhereItIsNow();
};

VIEWPORT_INIT_TEST_CASE(ViewportMarksZoomTest)

void ViewportMarksZoomTest::glyphsOfShortCurvesGiveWay_data() {
    QTest::addColumn<int>("scale");
    QTest::newRow("100 %") << 100;
    QTest::newRow("200 %") << 200;
}

// R-SKT-046 TC-1: the short sides give way below 36 px and come back above 40 px, twice that at 200 %.
void ViewportMarksZoomTest::glyphsOfShortCurvesGiveWay() {
    QFETCH(int, scale);
    setInterfaceScale(scale);
    const double times = scale / 100.0;
    Zoomed on;
    on.openWith(RECTANGLE, LEVEL);
    const QStringList all = sorted({u"ha"_s, u"hc"_s, u"pab"_s, u"vb"_s, u"vd"_s}), longSides = sorted({u"ha"_s, u"hc"_s});
    const auto shortSide = [&](double pixels) {
        on.zoom(pixels * times / 30, {30, 15});
        const auto a = on.at(0, 0), d = on.at(0, 30);
        QVERIFY(std::abs(std::hypot(a.x() - d.x(), a.y() - d.y()) - pixels * times) < 0.01);
    };
    shortSide(50);
    QCOMPARE(on.glyphs(), all);
    shortSide(30); // and the long sides 60 px
    QCOMPARE(on.glyphs(), longSides);
    QCOMPARE(on.mode().marks().hidden(), 3);
    shortSide(38); // coming back: not yet
    QCOMPARE(on.glyphs(), longSides);
    shortSide(42);
    QCOMPARE(on.glyphs(), all);
    QCOMPARE(on.mode().marks().hidden(), 0);
    shortSide(38); // going: not yet
    QCOMPARE(on.glyphs(), all);
    shortSide(35);
    QCOMPARE(on.glyphs(), longSides);
}

// R-SKT-046 TC-2: a size whose measured span is below 24 px gives way with its lines, and comes back above 28 px.
void ViewportMarksZoomTest::shortDimensionsGiveWay() {
    Zoomed on;
    on.openWith(R"({"id":"line-1","kind":"line","start":[0,0],"end":[100,0]},{"id":"circle-1","kind":"circle","center":[50,30],"radius":5})",
                R"({"id":"w","type":"length","refs":[{"entity":"line-1"}],"value":100},
                   {"id":"r","type":"diameter","refs":[{"entity":"circle-1"}],"value":10})");
    const QStringList both = sorted({u"w"_s, u"r"_s});
    on.zoom(4, {50, 15});
    QCOMPARE(on.sizes(), both);
    on.zoom(2, {50, 15}); // the line 200 px, the circle 20 px across
    QCOMPARE(on.sizes(), QStringList{u"w"_s});
    QCOMPARE(on.mode().marks().sizes().size(), std::size_t(1)); // its lines and arrows too
    QVERIFY(!on.glyphs().contains(u"r"_s));
    QCOMPARE(on.mode().marks().hidden(), 1);
    on.zoom(2.6, {50, 15}); // 26 px: not yet back
    QCOMPARE(on.sizes(), QStringList{u"w"_s});
    on.zoom(3, {50, 15}); // 30 px
    QCOMPARE(on.sizes(), both);
    QCOMPARE(on.mode().marks().sizes().size(), std::size_t(2));
}

// R-SKT-046 TC-3, and V1: from 5 px/mm, where the shortest side is 40 px, out to about 150 px across, no glyph over another or over a size, each near its place.
void ViewportMarksZoomTest::noGlyphOverAnother() {
    Zoomed on;
    on.openBusy();
    QCOMPARE(on.constraints().size(), 40);
    const auto before = on.constraints();
    const double reach = scaled(markRoom::REACH * 18.0);
    std::vector<int> counts;
    for (const double pixels : {5.0, 4.0, 3.0, 2.0, 1.5, 1.2, 1.0, 150 / BUSY_LENGTH}) {
        on.zoom(pixels, {BUSY_LENGTH / 2, 20});
        const auto marks = on.drawn();
        int glyphs = 0;
        for (std::size_t i = 0; i < marks.size(); ++i) {
            if (marks[i].isSize)
                continue;
            ++glyphs;
            QVERIFY2(away(marks[i].box, marks[i].sign.at) <= reach + 1e-6, qPrintable(u"%1 at %2 px/mm"_s.arg(marks[i].rule).arg(pixels)));
            for (std::size_t j = 0; j < marks.size(); ++j)
                QVERIFY2(i == j || !marks[i].box.intersects(marks[j].box),
                         qPrintable(u"%1 over %2 at %3 px/mm"_s.arg(marks[i].rule, marks[j].rule).arg(pixels)));
        }
        counts.push_back(glyphs);
        QCOMPARE(glyphs + int(on.sizes().size()) + on.mode().marks().hidden(), 40);
    }
    QCOMPARE(counts.front(), 38); // all, where the shortest side is 40 px
    QVERIFY(counts.back() < counts.front());
    for (const double pixels : {1.0, 2.0, 4.0, 5.0}) // and in again
        on.zoom(pixels, {BUSY_LENGTH / 2, 20});
    QCOMPARE(int(on.glyphs().size()), counts.front());
    QCOMPARE(on.constraints(), before);
}

// R-SKT-046 TC-4: the glyphs of conflicts, of the selection and of what the pointer rests on stay; the filter goes first.
void ViewportMarksZoomTest::conflictsAndTheSelectionStay() {
    Zoomed on;
    on.openBusy(R"(,{"id":"fight","type":"parallel","refs":[{"entity":"s4-0"},{"entity":"s4-1"}]})");
    QCOMPARE(on.state(), u"conflict"_s);
    QStringList wrong;
    for (const auto &row : on.mode().rules().rows())
        if (on.mode().rules().isWrong(row))
            wrong << row.id();
    QVERIFY(wrong.contains(u"fight"_s));
    const auto has = [&](const QString &rule) { return on.glyphs().contains(rule); };
    const auto hasWrong = [&] { return std::all_of(wrong.begin(), wrong.end(), has); };
    QVERIFY(hasWrong());
    QVERIFY(!has(u"ls2-0"_s)); // the bottom of the third, 30 mm long: 24 px
    on.pick(127, 0);
    QVERIFY(on.mode().picks().selected().contains(u"s2-0"_s));
    on.mode().marks().layOut();
    QVERIFY(hasWrong());
    QVERIFY(has(u"ls2-0"_s) && has(u"js2-0"_s) && has(u"js2-3"_s));
    QVERIFY(!has(u"ls3-0"_s)); // the bottom of the fourth, 20 mm long
    on.move(on.at(158, 0));
    on.mode().marks().layOut();
    QVERIFY(hasWrong());
    QVERIFY(has(u"ls2-0"_s) && has(u"ls3-0"_s) && has(u"js3-0"_s));
    on.settings.setMarkFilter(MarkFilter::Dimensions);
    on.mode().marks().layOut();
    QStringList glyphs = on.glyphs();
    for (const auto &rule : on.sizes())
        glyphs.removeAll(rule);
    QCOMPARE(glyphs, sorted(wrong));
    // What the filter leaves out is not counted: of the two sizes, each is drawn or counted.
    QCOMPARE(int(on.sizes().size()) + on.mode().marks().hidden(), 2);
}

// R-SKT-046 TC-5: the hint bar counts what gave way, and nothing of the project changes.
void ViewportMarksZoomTest::theCountAndNothingChanges() {
    QTemporaryDir folder;
    const auto path = folder.filePath(u"busy.hackcad"_s), again = folder.filePath(u"again.hackcad"_s);
    Zoomed on;
    on.openBusy();
    const auto *row = on.mode().rules().row(u"ls0-0"_s);
    QVERIFY(row);
    on.mode().rules().hide(*row, true);
    on.zoom(5, {BUSY_LENGTH / 2, 20});
    QVERIFY2(on.project.save(path), qPrintable(on.project.problem()));
    const auto rules = on.constraints();
    QCOMPARE(on.counted(), QString());
    on.allInView();
    const int hidden = on.mode().marks().hidden();
    QVERIFY(hidden > 1);
    QCOMPARE(on.counted(), u"%1 marks hidden at this zoom"_s.arg(hidden));
    QCOMPARE(on.count().toolTip(), u"Zoom in to see them, or select a shape to see its marks"_s);
    QCOMPARE(on.count().shownWords(), on.count().text()); // a 1280 px window has room for the words
    on.count().resize(on.count().minimumSizeHint()); // a crowded hint bar has room for the short form, and the tooltip says the rest
    QCOMPARE(on.count().shownWords(), u"%1 hidden"_s.arg(hidden));
    QCOMPARE(on.count().toolTip(), u"%1 marks hidden at this zoom. Zoom in to see them, or select a shape to see its marks"_s.arg(hidden));
    on.count().updateGeometry();
    settleLayout();
    QCOMPARE(on.count().accessibleName(), on.count().text());
    const auto *filter = on.window.findChild<QWidget *>(u"SCR-SKETCH-01.E6"_s); // the count stands before the mark filter
    QVERIFY(filter);
    QVERIFY(on.count().mapTo(&on.window, QPoint()).x() + on.count().width() <= filter->mapTo(&on.window, QPoint()).x());
    on.zoom(5, {BUSY_LENGTH / 2, 20});
    QCOMPARE(on.counted(), QString());
    QVERIFY2(on.project.save(again), qPrintable(on.project.problem()));
    QFile a(path), b(again);
    QVERIFY(a.open(QIODevice::ReadOnly) && b.open(QIODevice::ReadOnly));
    QCOMPARE(b.readAll(), a.readAll());
    QCOMPARE(on.constraints(), rules);
    QVERIFY(on.mode().rules().row(u"ls0-0"_s)->hidden);
    QCOMPARE(on.settings.markFilter(), MarkFilter::All);
    // One mark: a single rule on a line of 5 mm, 20 px.
    QVERIFY(runCommand(on.project, "add_sketch", R"({"part":"part-1","entities":[{"id":"tiny","kind":"line","start":[0,0],"end":[5,0]}],
        "constraints":[{"id":"flat","type":"horizontal","refs":[{"entity":"tiny"}]}]})"));
    on.mode().open(u"sketch-3"_s);
    on.straight();
    on.mode().marks().layOut();
    QCOMPARE(on.counted(), u"1 mark hidden at this zoom"_s);
}

// SCR-SKETCH-01 E14 and E6: in a narrowing window the count says "14 hidden" before the buttons of the mark filter say "All", "Dimensions"
// and "None"; every button keeps room for the words it shows, and compact, its tooltip begins with its words, which screen readers hear.
void ViewportMarksZoomTest::theCountShortensFirst() {
    Zoomed on;
    on.openBusy();
    on.allInView();
    QVERIFY(on.mode().marks().hidden() > 1);
    QTRY_VERIFY_WITH_TIMEOUT(!on.counted().isEmpty(), 2000); // once the view was drawn, later on a busy runner
    const auto *filter = on.window.findChild<MarkToggle *>(u"SCR-SKETCH-01.E6"_s);
    QVERIFY(filter);
    const auto buttons = filter->findChildren<ChoiceButton *>();
    QCOMPARE(buttons.size(), 3);
    auto *dimensions = filter->findChild<ChoiceButton *>(u"showDimensions"_s);
    QVERIFY(dimensions);
    const int widest = on.window.width();
    for (const int scale : {100, 200}) {
        setInterfaceScale(scale);
        bool full = false, compact = false;
        for (int width = widest; width >= on.window.minimumSizeHint().width(); width -= 10) {
            on.window.resize(width, on.window.height());
            settleLayout();
            if (filter->isCompact())
                QVERIFY2(on.count().shownWords() != on.count().text(), qPrintable(u"%1 px at %2 %"_s.arg(width).arg(scale)));
            for (const auto *button : buttons) {
                // Down to the smallest supported window; below it the side panels leave the view less than the bar needs at its smallest.
                QVERIFY2(width < 1280 || button->width() >= button->sizeHint().width(), qPrintable(u"%1 at %2 px, %3 %"_s.arg(button->objectName()).arg(width).arg(scale)));
                QCOMPARE(button->shownText(), filter->isCompact() ? button->text().mid(5, 1).toUpper() + button->text().mid(6) : button->text());
                QCOMPARE(button->accessibleName(), button->text());
            }
            full = full || !filter->isCompact();
            compact = compact || filter->isCompact();
            if (filter->isCompact() && width < widest - 300)
                break;
        }
        QVERIFY2(full && compact, qPrintable(u"at %1 %"_s.arg(scale)));
        QCOMPARE(dimensions->shownText(), u"Dimensions"_s);
        QCOMPARE(dimensions->toolTip(), u"Show dimensions: shows only the sizes. The other rules still hold."_s);
        on.window.resize(widest, on.window.height());
        settleLayout();
        QVERIFY(!filter->isCompact());
        QCOMPARE(dimensions->toolTip(), u"Shows only the sizes. The other rules still hold."_s);
    }
}

// The thresholds are named in one place, where the developer may tune them.
void ViewportMarksZoomTest::theThresholdsAreInOnePlace() {
    QCOMPARE(markRoom::GLYPH_GOES, 36.0);
    QCOMPARE(markRoom::GLYPH_COMES, 40.0);
    QCOMPARE(markRoom::SIZE_GOES, 24.0);
    QCOMPARE(markRoom::SIZE_COMES, 28.0);
    QCOMPARE(markRoom::REACH, 2.0);
}

// A click that comes after the camera moved, before the view is drawn again, finds a label where it is now, not where it was drawn (#270).
void ViewportMarksZoomTest::aClickFindsTheMarkWhereItIsNow() {
    Zoomed on;
    on.openWith(R"({"id":"line-1","kind":"line","start":[0,0],"end":[100,0]})", R"({"id":"w","type":"length","refs":[{"entity":"line-1"}],"value":100})");
    on.zoom(4, {50, 15});
    const auto drawn = on.drawn();
    const auto label = std::find_if(drawn.begin(), drawn.end(), [](const SketchMarks::Mark &mark) { return mark.isSize && mark.rule == u"w"_s; });
    QVERIFY(label != drawn.end());
    const auto was = label->box.center();
    auto &marks = on.mode().marks();
    QVERIFY(marks.covers(was));
    on.view.setCamera({on.sketch().place.at({80, 15}), 0, 90, on.view.height() / 4.0, false}); // 30 mm to the right: the label is 120 px further left
    const QPointF moved(120, 0);
    QVERIFY(!marks.covers(was));
    QVERIFY(marks.covers(was - moved));
    const auto *found = marks.find(was - moved);
    QVERIFY(found);
    QCOMPARE(found->rule, u"w"_s);
}

QTEST_MAIN(ViewportMarksZoomTest)
#include "viewport_marks_zoom_test.moc"
