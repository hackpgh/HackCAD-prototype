// The Used by strip of an open sketch (R-HIST-014 TC-1 to TC-3, SCR-MODEL-04 E4, E5, S2, S3, S6). The specification's Shell is not
// built yet: a Pattern takes its place in TC-1, and in TC-2 a pocket cut by the sketch, which touches nothing once the sketch is narrow.
#include "pattern_mode.h"
#include "pattern_panel.h"
#include "sketch_mode.h"
#include "sketch_part.h"
#include "used_by.h"
#include "value_field.h"
#include "viewport_fixture.h"
#include "waiting.h"
#include "workspace_frame.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QToolButton>

#include <algorithm>
#include <cmath>

using namespace Qt::StringLiterals;

class ViewportUsedByTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void theStripListsTheStepsBuiltOnTheSketch();
    void aChangeThatBreaksAStepIsKept();
    void chipsThatDoNotFitAreBehindMore();
};

VIEWPORT_INIT_TEST_CASE(ViewportUsedByTest)

namespace {

QByteArray number(double value) { return QByteArray::number(value, 'g', 17); }

// The four lines of a rectangle from (x, y), `width` along x and `height` along y.
QByteArray rectangle(double x, double y, double width, double height) {
    const QByteArray corners[] = {"[" + number(x) + "," + number(y) + "]", "[" + number(x + width) + "," + number(y) + "]",
                                  "[" + number(x + width) + "," + number(y + height) + "]", "[" + number(x) + "," + number(y + height) + "]"};
    QByteArray all;
    for (int i = 0; i < 4; ++i)
        all += QByteArray(i ? "," : "") + R"({"id":"line-)" + QByteArray::number(i + 1) + R"(","kind":"line","start":)" + corners[i] +
               R"(,"end":)" + corners[(i + 1) % 4] + "}";
    return all;
}

// A block of 40 x 40 x 20 mm, Extrude 1, at the origin.
struct Strip : Opened {
    Strip() : Opened(R"("width":40,"depth":40,"distance":20)") {
        if (!QTest::qWaitForWindowActive(&window))
            qWarning("the window did not become active");
    }
    void sketch(const QByteArray &entities, const QByteArray &constraints = {}) {
        QVERIFY2(runCommand(project, "add_sketch", R"({"part":"part-1","entities":[)" + entities + R"(],"constraints":[)" + constraints + "]}"),
                 qPrintable(project.problem()));
    }
    // An extrude of the first region of a sketch; a cut when `cut`.
    void extrude(const char *sketch, double distance, bool cut = false) {
        const auto text = project.query(u"sketch"_s, R"({"sketch":")" + QByteArray(sketch) + "\"}");
        const auto regions = QJsonDocument::fromJson(text.value_or(QByteArray())).object()["regions"_L1].toArray();
        QVERIFY(!regions.isEmpty());
        QVERIFY2(runCommand(project, "add_extrude", R"({"part":"part-1","sketch":")" + QByteArray(sketch) + R"(","regions":[")" +
                                                        regions[0]["name"_L1].toString().toUtf8() + R"("],)" +
                                                        (cut ? R"("operation":"cut",)" : "") + R"("distance":)" + number(distance) + "}"),
                 qPrintable(project.problem()));
    }
    SketchMode &sketchMode() { return window.findChild<WorkspaceFrame *>()->modes().find<SketchPart>()->mode(); }
    UsedByStrip &strip() { return *window.findChild<UsedByStrip *>(); }
    QStringList names() {
        QStringList all;
        for (const auto *chip : strip().chips())
            all << chip->accessibleName();
        return all;
    }
    UsedByChip *chip(const QString &step) {
        const auto &chips = strip().chips();
        const auto found = std::ranges::find(chips, step, &UsedByChip::step);
        return found == chips.end() ? nullptr : *found;
    }
    QString sketchOpen() { return sketchMode().sketch() ? sketchMode().sketch()->id : QString(); }
};

} // namespace

// TC-1: the strip of Sketch 1 reads Extrude 2, Fillet 1, Pattern 1 and not Extrude 3 of Sketch 2; the chip of the pattern opens it, and
// after OK Sketch 1 is open again and the pattern has changed (C1, C2).
void ViewportUsedByTest::theStripListsTheStepsBuiltOnTheSketch() {
    Strip on;
    on.sketch(rectangle(100, 0, 6, 6)); // sketch-1
    on.extrude("sketch-1", 10);         // extrude-2
    QVERIFY(rebuilt(on.project));
    const auto picked = on.project.query(u"edge_pick"_s, R"({"body":"extrude-2","edge":1,"chain":false})");
    const auto edge = QJsonDocument::fromJson(picked.value_or(QByteArray())).object()["edges"_L1][0].toObject();
    QVERIFY(!edge.isEmpty());
    QVERIFY(runCommand(on.project, "add_fillet", R"({"part":"part-1","groups":[{"letter":"A","edges":[)" +
                                                     QJsonDocument(edge).toJson(QJsonDocument::Compact) + R"(]}],"sizeA":1})"));
    QVERIFY(runCommand(on.project, "add_pattern", R"({"part":"part-1","body":"extrude-2","items":"body","kind":"linear",)"
                                                  R"("direction1":[0,1,0],"count1":2,"spacing1":20})"));
    on.sketch(rectangle(200, 0, 6, 6)); // sketch-2
    on.extrude("sketch-2", 10);         // extrude-3
    QVERIFY(rebuilt(on.project));
    QVERIFY(!on.strip().isVisible());

    on.sketchMode().open(u"sketch-1"_s);
    QTRY_VERIFY(on.strip().isVisible());
    QCOMPARE(on.strip().steps(), (QStringList{u"extrude-2"_s, u"fillet-1"_s, u"pattern-1"_s}));
    QCOMPARE(on.names(), (QStringList{u"Extrude 2"_s, u"Fillet 1"_s, u"Pattern 1"_s}));
    QCOMPARE(on.strip().shown(), 3);
    QVERIFY(on.strip().more().isHidden());

    on.chip(u"pattern-1"_s)->click();
    auto &patterns = *on.window.findChild<PatternMode *>();
    QTRY_VERIFY(patterns.isOn());
    QVERIFY(on.sketchOpen().isEmpty()); // the sketch makes way for the panel
    QCOMPARE(patterns.panel().count(1).formula(), u"2"_s);
    patterns.panel().count(1).setFormula(u"3"_s);
    on.window.findChild<QPushButton *>(u"patternOk"_s)->click();
    QTRY_VERIFY(!patterns.isOn());
    QTRY_COMPARE(on.sketchOpen(), u"sketch-1"_s); // and opens again
    QVERIFY(on.strip().isVisible());
    QVERIFY(rebuilt(on.project));
    const auto text = on.project.query(u"step_settings"_s, R"({"feature":"pattern-1"})");
    QCOMPARE(QJsonDocument::fromJson(text.value_or(QByteArray())).object()["settings"_L1]["count1"_L1].toDouble(), 3.0);

    on.sketchMode().finish();
    QTRY_VERIFY(!on.strip().isVisible());
}

// TC-2: a sketch of 40 x 30 mm whose corner is held cuts a pocket into the block; typed 6 mm wide it no longer reaches the block. The
// change is kept, the chip turns while the model is built, then is red with the reason; undo brings 40 mm and a plain chip (C3, C4, C5).
void ViewportUsedByTest::aChangeThatBreaksAStepIsKept() {
    Strip on;
    const QByteArray held = R"({"id":"j-1","type":"coincident","refs":[{"entity":"line-1","at":"end"},{"entity":"line-2","at":"start"}]},)"
                            R"({"id":"j-2","type":"coincident","refs":[{"entity":"line-2","at":"end"},{"entity":"line-3","at":"start"}]},)"
                            R"({"id":"j-3","type":"coincident","refs":[{"entity":"line-3","at":"end"},{"entity":"line-4","at":"start"}]},)"
                            R"({"id":"j-4","type":"coincident","refs":[{"entity":"line-4","at":"end"},{"entity":"line-1","at":"start"}]},)"
                            R"({"id":"h-1","type":"horizontal","refs":[{"entity":"line-1"}]},{"id":"h-2","type":"horizontal","refs":[{"entity":"line-3"}]},)"
                            R"({"id":"v-1","type":"vertical","refs":[{"entity":"line-2"}]},{"id":"v-2","type":"vertical","refs":[{"entity":"line-4"}]},)"
                            R"({"id":"k-1","type":"lock","refs":[{"entity":"line-1","at":"start"}],"locked":[-34,5]},)"
                            R"({"id":"w-1","type":"length","refs":[{"entity":"line-1"}],"value":40},)"
                            R"({"id":"w-2","type":"length","refs":[{"entity":"line-2"}],"value":30})";
    on.sketch(rectangle(-34, 5, 40, 30), held); // sketch-1, 6 mm of it under the block
    on.extrude("sketch-1", 5, true);           // extrude-2, a pocket up into the bottom
    QVERIFY(rebuilt(on.project));
    on.sketchMode().open(u"sketch-1"_s);
    QTRY_VERIFY(on.strip().isVisible());
    QCOMPARE(on.strip().steps(), QStringList{u"extrude-2"_s});
    auto *chip = on.chip(u"extrude-2"_s);
    QCOMPARE(chip->state(), UsedByChip::State::Built);

    bool turned = false; // the strip hears rebuildMoved first, so the chip has its state when this looks
    connect(&on.project, &Project::rebuildMoved, chip, [&] { turned = turned || chip->isBusy(); });
    QVERIFY2(runCommand(on.project, "change_rule", R"({"feature":"sketch-1","rule":"w-1","value":6})"), qPrintable(on.project.problem()));
    QVERIFY(rebuilt(on.project));
    QVERIFY(turned); // C5
    QTRY_VERIFY(!chip->isBusy());
    QCOMPARE(on.sketchOpen(), u"sketch-1"_s); // the change is kept (C4)
    const auto drawn = on.project.query(u"sketch"_s, R"({"sketch":"sketch-1"})");
    const auto lines = QJsonDocument::fromJson(drawn.value_or(QByteArray())).object()["entities"_L1].toArray();
    QVERIFY(!lines.isEmpty());
    QCOMPARE(std::abs(lines[0]["end"_L1][0].toDouble() - lines[0]["start"_L1][0].toDouble()), 6.0);
    QTRY_COMPARE(chip->state(), UsedByChip::State::Failed);
    QVERIFY(chip->text().startsWith(u"⚠"_s));
    QVERIFY(!on.window.findChild<QLabel *>(u"usedByReason"_s)->text().isEmpty());

    on.project.undo();
    QVERIFY(rebuilt(on.project));
    QTRY_COMPARE(chip->state(), UsedByChip::State::Built);
    QVERIFY(on.window.findChild<QLabel *>(u"usedByReason"_s)->text().isEmpty());
}

// TC-3: a sketch that 20 steps are built on, in a window 1280 px wide: the chips shown and "+n" make 20, and its list has the rest in the
// order of the history (C6).
void ViewportUsedByTest::chipsThatDoNotFitAreBehindMore() {
    Strip on;
    on.sketch(rectangle(100, 0, 6, 6)); // sketch-1
    for (int i = 0; i < 20; ++i)
        on.extrude("sketch-1", 5 + i); // extrude-2 to extrude-21
    QVERIFY(rebuilt(on.project));
    on.window.resize(1280, 800);
    on.sketchMode().open(u"sketch-1"_s);
    QTRY_VERIFY(on.strip().isVisible());
    QCOMPARE(on.strip().chips().size(), 20);
    QTRY_VERIFY(on.strip().more().isVisible());
    const auto hidden = on.strip().more().menu()->actions();
    QVERIFY(on.strip().shown() > 0);
    QCOMPARE(on.strip().shown() + hidden.size(), 20);
    QCOMPARE(on.strip().more().text(), u"+%1"_s.arg(hidden.size()));
    QStringList all = on.names().mid(0, on.strip().shown());
    for (const auto *action : hidden)
        all << action->text();
    QStringList expected;
    for (int i = 2; i <= 21; ++i)
        expected << u"Extrude %1"_s.arg(i);
    QCOMPARE(all, expected);
}

QTEST_MAIN(ViewportUsedByTest)
#include "viewport_used_by_test.moc"
