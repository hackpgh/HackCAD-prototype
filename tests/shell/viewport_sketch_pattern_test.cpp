// The sketch pattern in the view and under Properties: the tool, the numbers, the direction, the circle and Break link
// (R-SKT-014 C2 C3 C4 C7 C8, SCR-SKETCH-01, SCR-SKETCH-02 E10).
#include "dimension_fixture.h"
#include "sketch_helpers.h"

#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QJsonArray>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>

#include <algorithm>
#include <cmath>

class ViewportSketchPatternTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void theCountComesFromAParameter();
    void theShapesAreClickedFirst();
    void aGridAndAPickedDirection();
    void aCircleAroundAPickedPoint();
    void oneLinkIsBroken();
    void aCopyIsNotPulled();
};

VIEWPORT_INIT_TEST_CASE(ViewportSketchPatternTest)

namespace {

bool centred(const QJsonObject &circle, Vec2 at) { return apart(point(circle["center"_L1]), at) < 1e-6; }

struct Patterned : Measuring {
    Patterned() : Measuring({1600, 1000}) {}

    QWidget *section() { return window.findChild<QWidget *>(u"SCR-SKETCH-02.E10"_s); }
    bool shown() { return section() && section()->isVisible(); }
    template <typename T> T *part(const char *name) { return section()->findChild<T *>(QLatin1StringView(name)); }
    QLineEdit *field(const char *name) { return part<ValueField>(name)->line(); }
    void enter(const char *name, const QString &text) {
        auto *line = field(name);
        QVERIFY2(line->isVisible(), name);
        line->setFocus();
        line->selectAll();
        QTest::keyClicks(line, text);
        QTest::keyClick(line, Qt::Key_Return);
    }
    // Takes an entry of a list as a click on it would.
    void choose(const char *name, int entry) {
        auto *box = part<QComboBox>(name);
        QVERIFY2(box && box->isVisible(), name);
        box->setCurrentIndex(entry);
        emit box->activated(entry);
    }
    QString message() {
        const auto *label = part<QLabel>("patternMessage");
        return label->isVisible() ? label->text() : QString();
    }
    QStringList labels() {
        QStringList found;
        for (const auto &value : sketch().patterns)
            found << value["label"_L1].toString();
        return found;
    }
    int circles() { return int(shapes(u"circle"_s).size()); }
    bool hasCircleAt(double x, double y) {
        const auto all = shapes(u"circle"_s);
        return std::any_of(all.begin(), all.end(), [&](const QJsonObject &one) { return centred(one, {x, y}); });
    }
    // A circle around a place, held by nothing.
    void circle(double x, double y, double radius) {
        const auto args = u"{\"feature\":\"%1\",\"shape\":\"circle\",\"points\":[[%2,%3],[%4,%3]]}"_s.arg(sketch().id).arg(x).arg(y).arg(x + radius);
        QVERIFY2(runCommand(project, "draw_shape", args.toUtf8()), qPrintable(project.problem()));
    }
    // A hole of 6 mm around a place, selected.
    void hole(double x, double y) {
        circle(x, y, 3);
        pick(x + 3, y);
        QCOMPARE(mode().picks().items().size(), 1);
    }
    void select(const QStringList &ids) { window.findChild<SketchHelpers *>()->picks.selectAll(ids); }
    QMenu *contextMenu(double x, double y) {
        rightClick(at(x, y));
        for (auto *open : view.findChildren<QMenu *>(u"sketchMenu"_s))
            if (open->isVisible())
                return open;
        return nullptr;
    }
    void undo() { window.findChild<QAction *>(u"editUndo"_s)->trigger(); }
};

} // namespace

// R-SKT-014 TC-4: C7
void ViewportSketchPatternTest::theCountComesFromAParameter() {
    Patterned on;
    QVERIFY(runCommand(on.project, "add_parameter", R"({"name":"vents","formula":"5","kind":"number"})"));
    on.openWith(R"({"id":"line-1","kind":"line","start":[-3,0],"end":[-3,20]},{"id":"line-2","kind":"line","start":[3,0],"end":[3,20]},)"
                R"({"id":"arc-3","kind":"arc","center":[0,20],"radius":3,"startAngle":0,"endAngle":3.141592653589793},)"
                R"({"id":"arc-4","kind":"arc","center":[0,0],"radius":3,"startAngle":3.141592653589793,"endAngle":6.283185307179586})");
    const auto one = on.shapes(u"arc"_s).size();
    QCOMPARE(one, 2);
    QStringList slot;
    for (const auto &kind : {u"line"_s, u"arc"_s})
        for (const auto &shape : on.shapes(kind))
            slot << shape["id"_L1].toString();
    on.select(slot);
    QVERIFY(on.tool(u"pattern"_s)->isEnabled());
    on.tool(u"pattern"_s)->trigger();
    QCOMPARE(on.labels(), QStringList{u"× 3"_s});
    QVERIFY2(on.shown(), "the numbers of the pattern are under Properties");

    on.enter("pattern_count", u"=vents"_s);
    QCOMPARE(on.message(), QString());
    QCOMPARE(on.labels(), QStringList{u"× 5"_s});
    QCOMPARE(on.shapes(u"arc"_s).size(), 5 * one);
    QVERIFY(runCommand(on.project, "edit_parameter", R"({"parameter":"parameter-1","formula":"7"})"));
    QCOMPARE(on.labels(), QStringList{u"× 7"_s});
    QCOMPARE(on.shapes(u"arc"_s).size(), 7 * one);
    QVERIFY(on.part<QLabel>("patternTitle")->text().contains(u"× 7"_s));

    on.undo();
    QCOMPARE(on.shapes(u"arc"_s).size(), 5 * one);
}

// C2 and C4: the tool without a selection, and a count that can't be
void ViewportSketchPatternTest::theShapesAreClickedFirst() {
    Patterned on;
    on.circle(0, 0, 3);
    on.select({});
    on.tool(u"pattern"_s)->trigger();
    QCOMPARE(on.mode().tool(), u"pattern"_s);
    QVERIFY(!on.shown());
    on.press(Qt::Key_Return);
    QCOMPARE(on.circles(), 1);
    on.pick(3, 0);
    QVERIFY2(on.window.findChild<SketchHelpers *>()->pattern.hint().contains(u"Enter"_s), "how to go on");
    on.press(Qt::Key_Return);
    QCOMPARE(on.circles(), 3);
    QVERIFY(on.hasCircleAt(0, 0) && on.hasCircleAt(10, 0) && on.hasCircleAt(20, 0)); // 1.5 × 6, rounded up
    QVERIFY(on.shown());

    on.enter("pattern_spacing", u"12"_s);
    QVERIFY(on.hasCircleAt(24, 0));
    on.enter("pattern_count", u"0"_s);
    QCOMPARE(on.circles(), 3);
    QVERIFY(on.part<ValueField>("pattern_count")->isEdited());
    on.enter("pattern_count", u"1"_s);
    QCOMPARE(on.circles(), 1);
    QCOMPARE(on.labels(), QStringList{u"× 1"_s});
}

// C2: the second direction, and the direction of a line
void ViewportSketchPatternTest::aGridAndAPickedDirection() {
    Patterned on;
    on.have("line", "[-40,-20],[-40,-60]", "");
    on.hole(0, 0);
    on.tool(u"pattern"_s)->trigger();
    QVERIFY(on.shown());
    on.part<QCheckBox>("patternTwo")->click();
    on.enter("pattern_count2", u"4"_s);
    on.enter("pattern_spacing2", u"15"_s);
    QCOMPARE(on.circles(), 12);
    QVERIFY(on.hasCircleAt(20, 45));
    on.part<QCheckBox>("patternTwo")->click();
    QCOMPARE(on.circles(), 3);

    auto *way = on.part<QComboBox>("patternWay");
    on.choose("patternWay", way->count() - 1);
    QCOMPARE(on.mode().tool(), u"pattern_line"_s);
    on.pick(-40, -40);
    QCOMPARE(on.mode().tool(), QString());
    QVERIFY2(on.hasCircleAt(0, -20), "down, as the line was drawn");
    QVERIFY(on.shown());
    on.choose("patternWay", 0);
    QVERIFY(on.hasCircleAt(20, 0));
}

// C3: a circle; its centre is the origin, where the shape lies on it another point is asked for
void ViewportSketchPatternTest::aCircleAroundAPickedPoint() {
    Patterned on;
    on.circle(30, 0, 10);
    on.hole(0, 0);
    on.tool(u"pattern"_s)->trigger();
    on.choose("patternKind", 1);
    QCOMPARE(on.mode().tool(), u"pattern_centre"_s);
    on.pick(30, 0);
    QCOMPARE(on.mode().tool(), QString());
    QCOMPARE(on.labels(), QStringList{u"× 3"_s});
    QVERIFY2(on.hasCircleAt(45, 30 * std::sqrt(3) / 2), "120° around the middle of the large circle");
    on.enter("pattern_count", u"4"_s);
    QVERIFY(on.hasCircleAt(60, 0) && on.hasCircleAt(30, 30) && on.hasCircleAt(30, -30));
    on.enter("pattern_total", u"90"_s);
    QVERIFY2(on.hasCircleAt(30, -30) && !on.hasCircleAt(60, 0), "the last one is at the end of the angle");
}

// C8 in the menu of a copy, and all of them in the panel
void ViewportSketchPatternTest::oneLinkIsBroken() {
    Patterned on;
    on.hole(0, 10);
    on.tool(u"pattern"_s)->trigger();
    auto *menu = on.contextMenu(3, 10);
    QVERIFY(menu);
    QVERIFY2(!menu->findChild<QAction *>(u"breakPatternLink"_s), "the original has no link");
    menu->close();
    menu = on.contextMenu(13, 10);
    QVERIFY(menu);
    auto *end = menu->findChild<QAction *>(u"breakPatternLink"_s);
    QVERIFY(end);
    QVERIFY(!menu->findChild<QAction *>(u"lockPosition"_s)->isEnabled());
    end->trigger();
    menu->close();
    QCOMPARE(on.circles(), 3);
    on.select({});
    on.pull(0, 10, 0, 30);
    QVERIFY(on.hasCircleAt(10, 10));   // on its own
    QVERIFY(!on.hasCircleAt(20, 10)); // still a copy
    on.undo();

    on.pick(23, 10);
    QVERIFY2(on.shown(), "a copy shows its pattern");
    on.part<QPushButton>("patternRemove")->click();
    QCOMPARE(on.circles(), 2);
    QVERIFY(!on.shown());
    on.undo();
    on.pick(23, 10);
    on.part<QPushButton>("patternBreakAll")->click();
    QCOMPARE(on.circles(), 3);
    QVERIFY(on.sketch().patterns.isEmpty());
}

// C5: a copy goes where its original goes
void ViewportSketchPatternTest::aCopyIsNotPulled() {
    Patterned on;
    on.hole(0, 10);
    on.tool(u"pattern"_s)->trigger();
    on.select({});
    on.pull(13, 10, 13, 30);
    QVERIFY(on.hasCircleAt(10, 10));
    on.select({});
    on.pull(0, 10, 0, 30);
    QVERIFY(on.hasCircleAt(0, 30) && on.hasCircleAt(10, 30) && on.hasCircleAt(20, 30));
}

QTEST_MAIN(ViewportSketchPatternTest)
#include "viewport_sketch_pattern_test.moc"
