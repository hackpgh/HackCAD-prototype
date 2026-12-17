// The rules of an open sketch: how shapes show their state, the list, the marks and the ways to new rules
// (R-SKT-016 to R-SKT-019, SCR-SKETCH-01.E5, E6, SCR-SKETCH-02, DLG-SKETCH-02).
#include "command_search.h"
#include "drawn_fixture.h"
#include "rule_list.h"
#include "settings.h"
#include "sketch_rule_kinds.h"
#include "theme.h"

#include <QElapsedTimer>
#include <QMenu>
#include <QPushButton>
#include <QTemporaryDir>
#include <QToolButton>

#include <algorithm>
#include <set>

namespace {

const QByteArray SIDES = R"({"id":"line-1","kind":"line","start":[-20,-10],"end":[20,-10]},{"id":"line-2","kind":"line","start":[20,-10],"end":[20,10]},
    {"id":"line-3","kind":"line","start":[20,10],"end":[-20,10]},{"id":"line-4","kind":"line","start":[-20,10],"end":[-20,-10]})";
const QByteArray CORNERS = R"({"id":"j-1","type":"coincident","refs":[{"entity":"line-1","at":"end"},{"entity":"line-2","at":"start"}]},
    {"id":"j-2","type":"coincident","refs":[{"entity":"line-2","at":"end"},{"entity":"line-3","at":"start"}]},
    {"id":"j-3","type":"coincident","refs":[{"entity":"line-3","at":"end"},{"entity":"line-4","at":"start"}]},
    {"id":"j-4","type":"coincident","refs":[{"entity":"line-4","at":"end"},{"entity":"line-1","at":"start"}]})";
const QByteArray LEVEL = R"(,{"id":"h-1","type":"horizontal","refs":[{"entity":"line-1"}]},{"id":"v-2","type":"vertical","refs":[{"entity":"line-2"}]},
    {"id":"h-3","type":"horizontal","refs":[{"entity":"line-3"}]},{"id":"v-4","type":"vertical","refs":[{"entity":"line-4"}]})";
const QByteArray WIDTH = R"(,{"id":"w-1","type":"length","refs":[{"entity":"line-1"}],"value":40})";
const QByteArray HEIGHT = R"(,{"id":"w-2","type":"length","refs":[{"entity":"line-2"}],"value":20})";
const QByteArray OTHER_WIDTH = R"(,{"id":"w-3","type":"length","refs":[{"entity":"line-1"}],"value":55})";
const QByteArray LOCK = R"(,{"id":"k-1","type":"lock","refs":[{"entity":"line-1","at":"start"}],"locked":[-20,-10]})";

struct Ruled : Drawn {
    Ruled() : Drawn({1440, 900}) {} // wide enough for the panel with the list

    SketchRules &all() { return mode().rules(); }
    ShapeState stateOf(const char *id) { return all().stateOf(QLatin1String(id)); }
    QStringList texts() {
        QStringList found;
        for (const auto &row : all().rows())
            found << row.text;
        return found;
    }
    const SketchRow *rowOf(const QString &text) {
        for (const auto &row : all().rows())
            if (row.text == text)
                return &row;
        return nullptr;
    }
    // Draws the view, which also says where the marks are.
    const std::vector<SketchMarks::Mark> &marks() {
        view.offScreen();
        return mode().marks().marks();
    }
    const SketchMarks::Mark *mark(const QString &kind) {
        const auto &there = marks();
        const auto found = std::find_if(there.begin(), there.end(), [&](const auto &one) { return one.sign.rule == kind; });
        return found == there.end() ? nullptr : &*found;
    }
    QStringList markKinds() {
        QStringList found;
        for (const auto &one : marks())
            found << (one.sign.rule.isEmpty() ? one.sign.text : one.sign.rule);
        found.sort();
        return found;
    }

    RuleList *list() { return window.findChild<RuleList *>(); }
    QList<QWidget *> listed() {
        QList<QWidget *> found;
        for (auto *row : list()->findChildren<QWidget *>(u"rule"_s))
            if (row->isVisible())
                found << row;
        return found;
    }
    QStringList headings() {
        QStringList found;
        for (const auto *heading : list()->findChildren<QLabel *>(u"ruleGroup"_s))
            if (heading->isVisible())
                found << heading->text();
        return found;
    }
    QWidget *lineOf(const QString &text) {
        for (auto *row : listed())
            if (row->accessibleName() == text)
                return row;
        return nullptr;
    }
    void pointAt(QWidget *row) {
        QEnterEvent event(QPointF(4, 4), row->mapTo(&window, QPointF(4, 4)), row->mapToGlobal(QPointF(4, 4)));
        QApplication::sendEvent(row, &event);
    }
    QWidget *picker() const {
        for (auto *one : QApplication::topLevelWidgets())
            if (one->objectName() == "DLG-SKETCH-02"_L1 && one->isVisible())
                return one;
        return nullptr;
    }
    void choose(const QString &filter) { window.findChild<QAbstractButton *>(filter)->click(); }
    void rectangle() { openWith(SIDES, CORNERS + LEVEL + WIDTH + HEIGHT + LOCK); }
};

QStringList keys(const QByteArray &text) { return QString::fromLatin1(text).split(u' ', Qt::SkipEmptyParts); }

} // namespace

class ViewportRulesTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void blueBecomesBlack();
    void aFreedEdgeIsBlueAgain();
    void aClashAndAProjectedEdge();
    void statesAreReadable_data();
    void statesAreReadable();
    void theListFollowsTheSelection();
    void aRuleGoesAndComesBack();
    void theListHasKeysToo();
    void anEmptyListSaysHowToGoOn();
    void oneMarkPerRule();
    void threeFilters();
    void aHiddenMarkStaysHidden();
    void aMarkIsAWayToItsRule();
    void theFilterBelongsToTheMember();
    void theBestGuessComesFirst();
    void nothingFits();
    void shiftAndALetter();
    void everyKeyGivesItsRule();
    void theMenuSaysWhatToSelect();
    void aRuleThatFightsWaits();
    void theSearchFindsThem();
    void manyShapesStayQuick();
};

VIEWPORT_INIT_TEST_CASE(ViewportRulesTest)

// R-SKT-016 TC-1
void ViewportRulesTest::blueBecomesBlack() {
    Ruled on;
    on.press(Qt::Key_R);
    on.pick(-20, -10);
    on.move(on.at(15, 8));
    QVERIFY(on.all().rows().isEmpty()); // nothing is there until the shape is
    on.type(u"40"_s);
    on.press(Qt::Key_Tab);
    on.type(u"20"_s);
    on.press(Qt::Key_Return);
    on.press(Qt::Key_Escape);
    QCOMPARE(on.shapes(u"line"_s).size(), 4);
    const auto states = [&] {
        QList<ShapeState> found;
        for (const auto &line : on.shapes(u"line"_s))
            found << on.all().stateOf(line["id"_L1].toString());
        return found;
    };
    QCOMPARE(states(), QList<ShapeState>(4, ShapeState::Free));
    const auto handles = [&](ShapeState state) {
        const auto all = handlesOf(on.sketch(), [&](const QString &id) { return on.all().stateOf(id); });
        return !all.empty() && std::all_of(all.begin(), all.end(), [state](const auto &one) { return one.state == state; });
    };
    QVERIFY(handles(ShapeState::Free));
    int edits = 0;
    QObject::connect(&on.project, &Project::changed, &on.window, [&] { ++edits; });
    on.pick(-20, -10); // a corner
    on.press(Qt::Key_K, Qt::ShiftModifier);
    QCOMPARE(edits, 1);
    QVERIFY(on.rules().contains(u"lock"_s));
    QCOMPARE(states(), QList<ShapeState>(4, ShapeState::Defined)); // with no frame in between
    QVERIFY(handles(ShapeState::Defined));
    const auto colours = viewColours(on.view.palette());
    const auto picture = on.view.offScreen();
    const double ratio = double(picture.width()) / on.view.width();
    QVERIFY(hasColour(picture, on.at(-8, 10) * ratio, colours.sketchDefined, 3, 60));
}

// R-SKT-016 TC-2
void ViewportRulesTest::aFreedEdgeIsBlueAgain() {
    Ruled on;
    on.rectangle();
    for (const auto *id : {"line-1", "line-2", "line-3", "line-4"})
        QCOMPARE(on.stateOf(id), ShapeState::Defined);
    const auto height = std::find_if(on.all().rows().begin(), on.all().rows().end(), [](const auto &row) { return row.id() == u"w-2"; });
    QVERIFY(height != on.all().rows().end());
    on.all().remove(SketchRow(*height));
    QCOMPARE(on.stateOf("line-3"), ShapeState::Free);
    QCOMPARE(on.stateOf("line-1"), ShapeState::Defined);
}

// R-SKT-016 TC-3 and TC-5
void ViewportRulesTest::aClashAndAProjectedEdge() {
    Ruled on;
    on.openWith(SIDES + R"(,{"id":"line-5","kind":"line","start":[-20,30],"end":[20,30],"reference":true},
                             {"id":"line-6","kind":"line","start":[-40,-30],"end":[40,-30],"construction":true})",
                CORNERS + LEVEL + WIDTH + HEIGHT + OTHER_WIDTH);
    QCOMPARE(on.state(), u"conflict"_s);
    QCOMPARE(on.stateOf("line-5"), ShapeState::Projected);
    QCOMPARE(on.stateOf("line-6"), ShapeState::Free);
    QCOMPARE(on.stateOf("line-1"), ShapeState::Conflict);
    QVERIFY2(on.hint().contains(u"ottom edge is 40 mm long · "_s) && on.hint().contains(u"55 mm"_s) && on.hint().contains(u"Remove one"_s),
             qPrintable(on.hint())); // which rules fight, and what to do
    int wrong = 0, sizes = 0;
    for (const auto &one : on.marks()) {
        if (one.sign.rule == u"warning")
            ++wrong;
        else if (one.rule == u"w-1" || one.rule == u"w-3") {
            ++sizes;
            QCOMPARE(one.sign.tone, SketchSign::Tone::wrong);
            QVERIFY(!one.sign.text.isEmpty());
        } else if (one.rule == u"w-2") {
            QCOMPARE(one.sign.tone, SketchSign::Tone::plain);
        }
    }
    QCOMPARE(sizes, 2);
    QVERIFY(wrong >= 1);
    QVERIFY(on.mark(u"link"_s));
    // A gap in the construction line and in the projected one, and none in an edge.
    const auto picture = on.view.offScreen();
    const double ratio = double(picture.width()) / on.view.width();
    const auto colours = viewColours(on.view.palette());
    const auto gaps = [&](double fromX, double toX, double y, const QColor &colour) {
        int changes = 0;
        bool was = true;
        for (double x = on.at(fromX, y).x() * ratio; x < on.at(toX, y).x() * ratio; ++x) {
            const bool is = hasColour(picture, {x, on.at(0, y).y() * ratio}, colour, 1, 90);
            changes += is != was;
            was = is;
        }
        return changes;
    };
    QVERIFY(gaps(5, 35, -30, colours.sketchFree) > 4);
    QVERIFY(gaps(5, 18, 30, colours.sketchFree) > 2);
    QVERIFY(gaps(5, 18, 10, colours.sketchConflict) <= 2);
}

void ViewportRulesTest::statesAreReadable_data() {
    QTest::addColumn<Theme>("theme");
    QTest::newRow("light") << Theme::Light;
    QTest::newRow("dark") << Theme::Dark;
    QTest::newRow("high contrast") << Theme::HighContrast;
}

// R-SKT-016 TC-4
void ViewportRulesTest::statesAreReadable() {
    QFETCH(const Theme, theme);
    const auto colours = viewColours(themePalette(theme));
    for (const auto &colour : {colours.sketchFree, colours.sketchDefined, colours.sketchConflict})
        QVERIFY2(contrast(colour, colours.background) >= 3, qPrintable(colour.name() + u" on "_s + colours.background.name()));
}

// R-SKT-017 TC-2, SCR-SKETCH-02.E2, E3, I1
void ViewportRulesTest::theListFollowsTheSelection() {
    Ruled on;
    on.openWith(SIDES + R"(,{"id":"circle-5","kind":"circle","center":[50,0],"radius":8},
                            {"id":"arc-6","kind":"arc","center":[50,0],"radius":14,"startAngle":0,"endAngle":2})",
                CORNERS + LEVEL + R"(,{"id":"o-1","type":"concentric","refs":[{"entity":"circle-5"},{"entity":"arc-6"}]})");
    QVERIFY2(on.headings().size() > 2, qPrintable(on.headings().join(u'|') + u'\n' + on.texts().join(u'|')));
    QCOMPARE(on.list()->findChild<QLabel *>(u"SCR-SKETCH-02.E1"_s)->text(), u"Constraints (%1)"_s.arg(on.all().rows().size()));
    on.pick(42, 0); // the circle
    QCOMPARE(on.mode().picks().selected(), QSet<QString>{u"circle-5"_s});
    QCOMPARE(on.headings(), QStringList{u"Circle 1"_s});
    QCOMPARE(on.listed().size(), 1);
    auto *row = on.listed().first();
    QVERIFY2(row->accessibleName().contains(u"Circle 1"_s), qPrintable(row->accessibleName()));
    QVERIFY(!on.all().isLit(u"arc-6"_s));
    on.pointAt(row);
    QVERIFY(on.all().isLit(u"circle-5"_s));
    QVERIFY(on.all().isLit(u"arc-6"_s));
    QVERIFY(!on.all().isLit(u"line-1"_s));
    on.pick(0, 40); // beside everything
    QVERIFY(on.mode().picks().selected().isEmpty());
    QVERIFY2(on.headings().size() > 2, qPrintable(on.headings().join(u'|') + u'\n' + on.texts().join(u'|')));
}

// R-SKT-017 TC-3, SCR-SKETCH-02.I2
void ViewportRulesTest::aRuleGoesAndComesBack() {
    Ruled on;
    on.rectangle();
    const auto text = u"Top edge is horizontal"_s;
    auto *row = on.lineOf(text);
    QVERIFY2(row, qPrintable(on.texts().join(u'\n')));
    const auto before = on.all().rows().size();
    QTest::mouseClick(row->findChild<QAbstractButton *>(u"removeRule"_s), Qt::LeftButton);
    QVERIFY(!on.lineOf(text));
    QCOMPARE(on.all().rows().size(), before - 1);
    QCOMPARE(on.stateOf("line-3"), ShapeState::Free);
    on.project.undo();
    QVERIFY(on.lineOf(text));
    QCOMPARE(on.all().rows().size(), before);
    QCOMPARE(on.stateOf("line-3"), ShapeState::Defined);
}

// SCR-SKETCH-02.A1: a row is reached, and removed, without a mouse.
void ViewportRulesTest::theListHasKeysToo() {
    Ruled on;
    on.rectangle();
    auto *row = on.listed().first();
    const auto text = row->accessibleName();
    row->setFocus();
    QVERIFY(row->hasFocus());
    QTest::keyClick(row, Qt::Key_Down);
    auto *next = on.window.focusWidget();
    QVERIFY(next != row && on.listed().contains(next));
    QTest::keyClick(next, Qt::Key_Up);
    QVERIFY(row->hasFocus());
    const auto before = on.all().rows().size();
    QTest::keyClick(row, Qt::Key_Delete);
    QCOMPARE(on.all().rows().size(), before - 1);
    QVERIFY(!on.texts().contains(text) || on.texts().count(text) < int(before));
    QTRY_VERIFY(on.listed().contains(on.window.focusWidget())); // so that the next one can go too
    for (const auto *button : on.listed().first()->findChildren<QAbstractButton *>())
        QVERIFY(!button->accessibleName().isEmpty());
}

// SCR-SKETCH-02.S1, S2
void ViewportRulesTest::anEmptyListSaysHowToGoOn() {
    Ruled on;
    auto *none = on.list()->findChild<QLabel *>(u"noRules"_s);
    QVERIFY(none->isVisible());
    QVERIFY2(none->text().startsWith(u"No rules yet"_s), qPrintable(none->text()));
    on.openWith(R"({"id":"line-1","kind":"line","start":[-40,0],"end":[40,3]})");
    on.pick(20, 2.2);
    none = on.list()->findChild<QLabel *>(u"noRules"_s);
    QVERIFY2(none->text().startsWith(u"Nothing holds this yet"_s), qPrintable(none->text()));
    auto *show = on.list()->findChild<QPushButton *>(u"showFitting"_s);
    QVERIFY(show->isVisible());
    show->click();
    QVERIFY(on.picker());
    QTest::keyClick(on.picker(), Qt::Key_Escape);
    QTRY_VERIFY(!on.picker());
    QVERIFY(on.mode().sketch());
    QCOMPARE(on.mode().picks().selected().size(), 1);
}

// R-SKT-018 TC-1
void ViewportRulesTest::oneMarkPerRule() {
    Ruled on;
    on.openWith(
        R"({"id":"a1","kind":"line","start":[-100,60],"end":[-80,60]},{"id":"a2","kind":"line","start":[-80,60],"end":[-80,40]},
           {"id":"b1","kind":"line","start":[-60,40],"end":[-50,60]},{"id":"b2","kind":"line","start":[-50,40],"end":[-40,60]},
           {"id":"c1","kind":"line","start":[-30,40],"end":[-20,50]},{"id":"c2","kind":"line","start":[-10,40],"end":[-20,50]},
           {"id":"d1","kind":"line","start":[0,40],"end":[20,40]},{"id":"d2","kind":"circle","center":[10,50],"radius":10},
           {"id":"e1","kind":"circle","center":[40,50],"radius":5},{"id":"e2","kind":"circle","center":[60,50],"radius":5},
           {"id":"f1","kind":"circle","center":[80,50],"radius":4},{"id":"f2","kind":"circle","center":[100,50],"radius":4},
           {"id":"g0","kind":"line","start":[-90,-60],"end":[-90,-20]},{"id":"g1","kind":"point","position":[-100,-40]},{"id":"g2","kind":"point","position":[-80,-40]},
           {"id":"h1","kind":"line","start":[-60,-40],"end":[-40,-30]},{"id":"h2","kind":"point","position":[-50,-35]},
           {"id":"i1","kind":"circle","center":[-10,-40],"radius":5},{"id":"i2","kind":"circle","center":[-10,-40],"radius":10},
           {"id":"k1","kind":"line","start":[10,-40],"end":[20,-35]},{"id":"k2","kind":"line","start":[30,-30],"end":[40,-25]},
           {"id":"l1","kind":"circle","center":[70,-40],"radius":10},{"id":"l2","kind":"point","position":[80,-40]},
           {"id":"m1","kind":"point","position":[100,-40]})",
        R"({"id":"r1","type":"coincident","refs":[{"entity":"a1","at":"end"},{"entity":"a2","at":"start"}]},
           {"id":"r2","type":"horizontal","refs":[{"entity":"a1"}]},{"id":"r3","type":"vertical","refs":[{"entity":"a2"}]},
           {"id":"r4","type":"parallel","refs":[{"entity":"b1"},{"entity":"b2"}]},
           {"id":"r5","type":"perpendicular","refs":[{"entity":"c1"},{"entity":"c2"}]},
           {"id":"r6","type":"tangent","refs":[{"entity":"d1"},{"entity":"d2"}]},
           {"id":"r7","type":"equal","refs":[{"entity":"e1"},{"entity":"e2"}]},{"id":"r8","type":"equal","refs":[{"entity":"f1"},{"entity":"f2"}]},
           {"id":"r9","type":"symmetric","refs":[{"entity":"g1"},{"entity":"g2"},{"entity":"g0"}]},
           {"id":"r10","type":"midpoint","refs":[{"entity":"h2"},{"entity":"h1"}]},
           {"id":"r11","type":"concentric","refs":[{"entity":"i1"},{"entity":"i2"}]},
           {"id":"r12","type":"collinear","refs":[{"entity":"k1"},{"entity":"k2"}]},
           {"id":"r13","type":"on","refs":[{"entity":"l2"},{"entity":"l1"}]},
           {"id":"r14","type":"lock","refs":[{"entity":"m1"}],"locked":[100,-40]})");
    std::set<QString> kinds, letters;
    for (const auto &one : on.marks()) {
        kinds.insert(one.sign.rule);
        if (one.sign.rule == u"equal")
            letters.insert(one.sign.text);
        else
            QVERIFY(one.sign.text.isEmpty());
        QVERIFY(!one.box.isEmpty());
        QVERIFY(one.box.width() < 40 && one.box.height() < 40);
        QCOMPARE(one.sign.tone, SketchSign::Tone::plain);
    }
    const std::set<QString> wanted{u"coincident"_s, u"horizontal"_s, u"vertical"_s, u"parallel"_s, u"perpendicular"_s, u"tangent"_s, u"equal"_s,
                                   u"symmetric"_s,  u"midpoint"_s,   u"concentric"_s, u"collinear"_s,  u"on"_s,      u"lock"_s};
    QStringList missing;
    for (const auto &kind : wanted)
        if (!kinds.contains(kind))
            missing << kind;
    QVERIFY2(missing.isEmpty() && kinds.size() == wanted.size(), qPrintable(missing.join(u' ') + u" of "_s + QStringList(kinds.begin(), kinds.end()).join(u' ')));
    QCOMPARE(letters, (std::set<QString>{u"A"_s, u"B"_s}));
    const auto nearby = [&](const char *kind, double x, double y) { return QLineF(on.mark(QLatin1String(kind))->box.center(), on.at(x, y)).length() < 30; };
    QVERIFY(nearby("horizontal", -90, 60));
    QVERIFY(nearby("vertical", -80, 50));
    QVERIFY(nearby("coincident", -80, 60));
    QVERIFY(nearby("concentric", -10, -40));
    QVERIFY(nearby("lock", 100, -40));
}

// R-SKT-018 TC-2
void ViewportRulesTest::threeFilters() {
    Ruled on;
    on.openWith(SIDES, CORNERS + LEVEL + WIDTH + HEIGHT + OTHER_WIDTH);
    const auto count = [&](const auto &fits) {
        const auto &there = on.marks();
        return std::count_if(there.begin(), there.end(), fits);
    };
    const auto level = [](const auto &one) { return one.sign.rule == u"horizontal" || one.sign.rule == u"vertical"; };
    const auto plainLevel = [&](const auto &one) { return level(one) && one.sign.tone != SketchSign::Tone::wrong; };
    const auto size = [](const auto &one) { return one.rule.startsWith(u'w') && one.sign.rule != u"warning"; };
    QCOMPARE(count(level), 4);
    QCOMPARE(count(size), 3);
    on.choose(u"showDimensions"_s);
    QCOMPARE(on.settings.markFilter(), MarkFilter::Dimensions);
    QCOMPARE(count(plainLevel), 0);
    QCOMPARE(count(size), 3);
    on.choose(u"showNoMarks"_s);
    QVERIFY(count(size) == 2);
    for (const auto &one : on.marks())
        QCOMPARE(one.sign.tone, SketchSign::Tone::wrong);
    QCOMPARE(on.all().rows().size(), on.mode().rules().rows().size());
    QVERIFY(on.listed().size() >= 11); // the list has them all the same
    on.choose(u"showAllMarks"_s);
    QCOMPARE(count(level), 4);
}

// R-SKT-018 TC-3
void ViewportRulesTest::aHiddenMarkStaysHidden() {
    QTemporaryDir folder;
    const auto path = folder.filePath(u"plate.hackcad"_s);
    Ruled on;
    on.openWith(SIDES, CORNERS + LEVEL);
    const auto text = u"Top edge is horizontal"_s;
    const auto rule = on.rowOf(text)->id();
    const auto isMarked = [&] {
        const auto &there = on.marks();
        return std::any_of(there.begin(), there.end(), [&](const auto &one) { return one.rule == rule; });
    };
    QVERIFY(isMarked());
    QTest::mouseClick(on.lineOf(text)->findChild<QAbstractButton *>(u"hideMark"_s), Qt::LeftButton);
    QVERIFY(!isMarked());
    QVERIFY(on.lineOf(text));
    on.pull(8, 10, 8, 18);
    const auto top = entityOf(on.sketch().entities, u"line-3"_s);
    QVERIFY(std::abs(point(top["start"_L1]).y - 18) < 1);
    QVERIFY(std::abs(point(top["start"_L1]).y - point(top["end"_L1]).y) < 1e-6);
    QVERIFY2(on.project.save(path), qPrintable(on.project.problem()));
    QVERIFY2(on.project.open(path), qPrintable(on.project.problem()));
    on.mode().open(u"sketch-2"_s);
    QVERIFY(on.rowOf(text) && on.rowOf(text)->hidden);
    QVERIFY(!isMarked());
    QTest::mouseClick(on.lineOf(text)->findChild<QAbstractButton *>(u"hideMark"_s), Qt::LeftButton);
    QVERIFY(isMarked());
}

// R-SKT-018 TC-4
void ViewportRulesTest::aMarkIsAWayToItsRule() {
    Ruled on;
    on.openWith(R"({"id":"line-1","kind":"line","start":[-40,0],"end":[40,10]},{"id":"line-2","kind":"line","start":[-40,20],"end":[40,30]})",
                R"({"id":"p-1","type":"parallel","refs":[{"entity":"line-1"},{"entity":"line-2"}]})");
    const auto *mark = on.mark(u"parallel"_s);
    QVERIFY(mark);
    const auto at = mark->box.center();
    on.move(at);
    QVERIFY(on.all().isLit(u"line-1"_s) && on.all().isLit(u"line-2"_s));
    on.click(at);
    QCOMPARE(on.all().chosen(), u"p-1"_s);
    QVERIFY(on.mode().picks().selected().isEmpty());
    QVERIFY(on.hint().contains(u"Delete"_s));
    on.move(on.at(0, -40));
    QVERIFY(on.all().isLit(u"line-1"_s)); // it is still the chosen one
    on.press(Qt::Key_Delete);
    QVERIFY(on.all().rows().isEmpty());
    QVERIFY(!on.mark(u"parallel"_s));
    QCOMPARE(on.shapes(u"line"_s).size(), 2);
    on.project.undo();
    QCOMPARE(on.all().rows().size(), 1);

    // Esc lets go of the rule before it ends the sketch.
    on.click(on.mark(u"parallel"_s)->box.center());
    on.press(Qt::Key_Escape);
    QVERIFY(on.mode().sketch());
    QVERIFY(on.all().chosen().isEmpty());
    on.press(Qt::Key_Escape);
    QVERIFY(!on.mode().sketch());
}

// R-SKT-018 TC-5
void ViewportRulesTest::theFilterBelongsToTheMember() {
    QTemporaryDir ana, ben;
    {
        Settings settings(ana.filePath(u"settings.ini"_s));
        QCOMPARE(settings.markFilter(), MarkFilter::All);
        settings.setMarkFilter(MarkFilter::None);
    }
    QCOMPARE(Settings(ana.filePath(u"settings.ini"_s)).markFilter(), MarkFilter::None);
    QCOMPARE(Settings(ben.filePath(u"settings.ini"_s)).markFilter(), MarkFilter::All);
    Ruled on;
    on.rectangle();
    const auto step = on.project.undoStep();
    on.settings.setMarkFilter(MarkFilter::None);
    QVERIFY(on.marks().empty());
    QVERIFY(step && on.project.undoStep() && on.project.undoStep()->name == step->name); // the project has not changed
    on.settings.setMarkFilter(MarkFilter::All);
    QVERIFY(!on.marks().empty());
}

// R-SKT-019 TC-3, DLG-SKETCH-02.I1
void ViewportRulesTest::theBestGuessComesFirst() {
    Ruled on;
    const double slant = 88 / 57.29577951308232;
    on.openWith(QStringLiteral(R"({"id":"line-1","kind":"line","start":[0,0],"end":[40,3]},{"id":"line-2","kind":"line","start":[-10,5],"end":[%1,%2]})")
                    .arg(-10 + 30 * std::cos(slant + std::atan2(3, 40)))
                    .arg(5 + 30 * std::sin(slant + std::atan2(3, 40)))
                    .toUtf8());
    on.pick(20, 1.5);
    const auto second = entityOf(on.sketch().entities, u"line-2"_s);
    const auto middle = (point(second["start"_L1]) + point(second["end"_L1])) * 0.5;
    on.pick(middle.x, middle.y, Qt::ShiftModifier);
    QCOMPARE(on.mode().picks().selected().size(), 2);
    on.press(Qt::Key_Space);
    auto *picker = on.picker();
    QVERIFY(picker);
    const auto rows = picker->findChildren<QPushButton *>();
    QVERIFY(rows.size() > 3);
    QCOMPARE(rows[0]->objectName(), u"rule-perpendicular"_s);
    QCOMPARE(rows[0]->accessibleName(),
             u"Perpendicular, %1, Keeps them at 90°"_s.arg(QKeySequence(u"Shift+L"_s).toString(QKeySequence::NativeText)));
    QCOMPARE(on.mode().picks().selected().size(), 2);
    QTest::keyClick(QApplication::focusWidget() ? QApplication::focusWidget() : picker, Qt::Key_Return);
    QTRY_VERIFY(!on.picker());
    QCOMPARE(on.rules(), QStringList{u"perpendicular"_s});
    const double angle = slope(entityOf(on.sketch().entities, u"line-2"_s)) - slope(entityOf(on.sketch().entities, u"line-1"_s));
    QVERIFY2(std::abs(std::abs(angle) - 90) < 1e-6, qPrintable(QString::number(angle)));
    QVERIFY(on.mode().sketch());
}

// DLG-SKETCH-02.S2
void ViewportRulesTest::nothingFits() {
    Ruled on;
    on.openWith(SIDES + R"(,{"id":"circle-1","kind":"circle","center":[0,0],"radius":5})", CORNERS + LEVEL);
    on.pick(20, -10);
    on.pick(20, 10, Qt::ShiftModifier);
    on.pick(5, 0, Qt::ShiftModifier);
    QCOMPARE(on.mode().picks().items().size(), 3);
    on.press(Qt::Key_Space);
    auto *picker = on.picker();
    QVERIFY(picker);
    const auto *none = picker->findChild<QLabel *>(u"nothingFits"_s);
    QVERIFY(none);
    QCOMPARE(none->text(), u"Nothing fits these items\nSelect two lines, or a point and a line"_s);
    QTest::keyClick(picker, Qt::Key_Escape);
    QTRY_VERIFY(!on.picker());
    QVERIFY(on.mode().sketch());
}

// R-SKT-019 TC-4
void ViewportRulesTest::shiftAndALetter() {
    Ruled on;
    on.openWith(R"({"id":"circle-1","kind":"circle","center":[-30,0],"radius":8},{"id":"circle-2","kind":"circle","center":[20,0],"radius":11},
                   {"id":"line-3","kind":"line","start":[-40,30],"end":[40,30]})");
    on.pick(-38, 0);
    on.pick(9, 0, Qt::ShiftModifier);
    on.press(Qt::Key_E, Qt::ShiftModifier);
    const auto radius = [&](const QString &id) { return entityOf(on.sketch().entities, id)["radius"_L1].toDouble(); };
    QVERIFY(std::abs(radius(u"circle-1"_s) - radius(u"circle-2"_s)) < 1e-6);
    QCOMPARE(on.rules(), QStringList{u"equal"_s});

    on.press(Qt::Key_Escape);
    on.pick(-30 - radius(u"circle-1"_s), 0);
    on.pick(0, 30, Qt::ShiftModifier);
    QCOMPARE(on.mode().picks().selected().size(), 2);
    const auto before = on.sketch().entities;
    on.press(Qt::Key_O, Qt::ShiftModifier);
    QCOMPARE(on.hint(), u"Concentric needs 2 arcs or circles"_s);
    QCOMPARE(on.sketch().entities, before);
    QCOMPARE(on.rules(), QStringList{u"equal"_s});
    QVERIFY(on.mode().tool().isEmpty()); // O alone would be Offset
}

// R-SKT-019 C5: every key reaches its rule, also those that mean something else in the model (Shift+M is Measure there).
void ViewportRulesTest::everyKeyGivesItsRule() {
    Ruled on;
    const std::map<QString, Qt::Key> wanted{{u"coincident"_s, Qt::Key_C}, {u"horizontal"_s, Qt::Key_H},    {u"vertical"_s, Qt::Key_V}, {u"parallel"_s, Qt::Key_P},
                                            {u"perpendicular"_s, Qt::Key_L}, {u"tangent"_s, Qt::Key_T},    {u"equal"_s, Qt::Key_E},    {u"symmetric"_s, Qt::Key_S},
                                            {u"midpoint"_s, Qt::Key_M},  {u"concentric"_s, Qt::Key_O},    {u"lock"_s, Qt::Key_K}};
    QStringList without;
    for (const auto &kind : ruleKinds()) {
        const auto found = wanted.find(kind.id);
        if (found == wanted.end()) {
            if (kind.key.isEmpty())
                without << kind.id;
            continue;
        }
        on.press(found->second, Qt::ShiftModifier);
        if (kind.id == u"lock") { // with nothing selected it is for the whole sketch, which is empty here
            QCOMPARE(on.hint(), u"Everything is held in place already"_s);
            continue;
        }
        QVERIFY2(on.hint().startsWith(kind.name + u" needs "_s), qPrintable(kind.id + u": "_s + on.hint()));
        QVERIFY(on.mode().tool().isEmpty());
    }
    without.sort();
    QCOMPARE(without, (QStringList{u"collinear"_s, u"on"_s}));
    on.press(Qt::Key_X, Qt::ShiftModifier);
    QVERIFY2(on.hint().startsWith(u"Construction needs"_s), qPrintable(on.hint()));
}

// R-SKT-019 TC-5, DLG-SKETCH-02.E2
void ViewportRulesTest::theMenuSaysWhatToSelect() {
    Ruled on;
    on.openWith(R"({"id":"line-1","kind":"line","start":[-40,0],"end":[40,10]})");
    on.pick(-40, 0);
    QCOMPARE(on.mode().picks().items().size(), 1);
    auto *constrain = on.tool(u"constrain"_s);
    QVERIFY(constrain->isEnabled());
    auto *menu = constrain->menu();
    QVERIFY(menu);
    emit menu->aboutToShow();
    const auto entry = [&](const char *rule) { return menu->findChild<QAction *>(u"constrain-"_s + QLatin1String(rule)); };
    QVERIFY(entry("parallel") && !entry("parallel")->isEnabled());
    QCOMPARE(entry("parallel")->toolTip(), u"Select 2 lines"_s);
    QVERIFY(menu->toolTipsVisible());
    QVERIFY(entry("lock") && entry("lock")->isEnabled());
    entry("lock")->trigger();
    QCOMPARE(on.rules(), QStringList{u"lock"_s});
}

// UXR-SKETCH-004: what cannot be kept is not added, and what it fights is named and shown.
void ViewportRulesTest::aRuleThatFightsWaits() {
    Ruled on;
    on.openWith(SIDES, CORNERS + LEVEL);
    const auto before = on.sketch().entities;
    const auto rules = on.rules();
    on.pick(8, 10); // the top edge
    on.press(Qt::Key_V, Qt::ShiftModifier);
    QVERIFY2(on.hint().contains(u"top edge is horizontal"_s, Qt::CaseInsensitive), qPrintable(on.hint()));
    QVERIFY2(on.hint().startsWith(u"Remove one of the rules in red"_s), qPrintable(on.hint())); // with the card, see viewport_clash_test
    QCOMPARE(on.sketch().entities, before);
    QCOMPARE(on.rules(), rules);
    QCOMPARE(on.stateOf("line-3"), ShapeState::Conflict);
    QVERIFY(on.mark(u"warning"_s));
    on.press(Qt::Key_Escape);
    QCOMPARE(on.stateOf("line-3"), ShapeState::Free);
    QVERIFY(!on.mark(u"warning"_s));

    // One that the sketch keeps to already is no undo step.
    const auto step = on.project.undoStep()->name;
    on.pick(8, 10);
    on.pick(8, -10, Qt::ShiftModifier);
    on.press(Qt::Key_P, Qt::ShiftModifier);
    QVERIFY2(on.hint().contains(u"already"_s), qPrintable(on.hint()));
    QCOMPARE(on.rules(), rules);
    QCOMPARE(on.project.undoStep()->name, step);
}

// UXR-SKETCH-002.C4
void ViewportRulesTest::theSearchFindsThem() {
    Ruled on;
    on.openWith(R"({"id":"line-1","kind":"line","start":[-40,0],"end":[40,3]})");
    on.pick(20, 2.2);
    const auto found = on.bar().searchEntries(true);
    QStringList ids;
    for (const auto &entry : found) {
        ids << entry.id;
        QVERIFY(entry.reason.isEmpty());
    }
    for (const auto &id : keys("sketch-line sketch-circle sketch-trim constrain-horizontal constrain-on constrain-lock"))
        QVERIFY2(ids.contains(id), qPrintable(id));
    on.bar().use(u"constrain-horizontal"_s);
    QCOMPARE(on.rules(), QStringList{u"horizontal"_s});
    for (const auto &entry : on.bar().searchEntries(false))
        QCOMPARE(entry.reason, u"Open a sketch first"_s);
}

// 200 shapes with a few hundred rules: what follows the pointer is not felt, and a change is there at once.
void ViewportRulesTest::manyShapesStayQuick() {
    Ruled on;
    QByteArray shapes, rules;
    for (int i = 0; i < 50; ++i) {
        const double x = (i % 10) * 24 - 120, y = (i / 10) * 18 - 45;
        const auto corner = [&](double dx, double dy) { return u"[%1,%2]"_s.arg(x + dx).arg(y + dy); };
        const QString points[] = {corner(0, 0), corner(16, 0), corner(16, 10), corner(0, 10)};
        for (int side = 0; side < 4; ++side) {
            const auto id = u"s%1-%2"_s.arg(i).arg(side), next = u"s%1-%2"_s.arg(i).arg((side + 1) % 4);
            const QByteArray comma = shapes.isEmpty() ? "" : ",";
            shapes += comma + uR"({"id":"%1","kind":"line","start":%2,"end":%3})"_s.arg(id, points[side], points[(side + 1) % 4]).toUtf8();
            rules += comma + uR"({"id":"j%1","type":"coincident","refs":[{"entity":"%1","at":"end"},{"entity":"%2","at":"start"}]},
                {"id":"l%1","type":"%3","refs":[{"entity":"%1"}]})"_s.arg(id, next, side % 2 ? u"vertical"_s : u"horizontal"_s).toUtf8();
        }
    }
    on.openWith(shapes, rules);
    QCOMPARE(on.all().rows().size(), 400);
    on.marks();
    QElapsedTimer clock;
    clock.start();
    for (int i = 0; i < 20; ++i)
        on.move(on.at(-100 + i * 8, i));
    const auto pointer = clock.elapsed() / 20.0;
    clock.restart();
    on.marks();
    const auto frame = clock.elapsed();
    clock.restart();
    on.pick(-112, -45);
    const auto picking = clock.elapsed();
    clock.restart();
    on.all().remove(SketchRow(*on.all().row(u"ls0-0"_s)));
    const auto change = clock.elapsed();
    qInfo() << "a move" << pointer << "ms, a picture" << frame << "ms, a click" << picking << "ms, a change" << change << "ms";
    QCOMPARE(on.all().rows().size(), 399);
    QVERIFY(pointer < 50); // far above what is measured, as the computer may be busy
    QVERIFY(picking < 500);
    QVERIFY(change < 2000);
}

QTEST_MAIN(ViewportRulesTest)
#include "viewport_rules_test.moc"
