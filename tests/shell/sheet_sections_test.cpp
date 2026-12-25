// Sections and details on a drawing sheet (R-DRW-006, R-DRW-007, SCR-DRAW-01 I5, S5): the tools with the mouse, how they are drawn,
// and the hint about hidden depths.
#include "../core/drawing_parts.h"
#include "drawing_window.h"
#include "sheet_dimensions.h"

#include <QAction>
#include <QComboBox>
#include <QImage>
#include <QJsonArray>
#include <QJsonObject>

class SheetSectionsTest : public QObject {
    Q_OBJECT
private slots:
    void threeClicksMakeASection();
    void aPointHoldsOnToAHole();
    void aDetailIsTwiceAsLarge();
    void whatCannotBeCutIsSaid();
    void escapeTakesBackAPoint();
    void toolsTakeTurns();
    void hiddenDepthsAreSaidOnce();
};

namespace {

using Tool = SectionTool;

// A block of 60 x 40 x 10 with a pocket of 8 that is 4 deep, 10 left of its middle; on the sheet its middle is at 95, 150.
std::vector<std::string> plate_with_pocket() {
    return {commands::part("Plate"), commands::extrude("part-1", 60, 40, 10),
            commands::make("add_hole", R"({"part":"part-1","kind":"simple","size":"custom","diameter":8,"depth":4,"face":)"
                                       R"({"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"},"positions":[{"x":20,"y":20}]})")};
}

QJsonObject viewIn(Drawing &app, const QString &kind) {
    for (const auto &view : app.paper().sheet()[u"views"].toArray())
        if (view.toObject()[u"kind"].toString() == kind)
            return view.toObject();
    return {};
}

bool press(Drawing &app, const QString &tool) {
    auto *found = app.find<QAction>(tool);
    if (!found || !found->isEnabled())
        return false;
    found->trigger();
    return app.isSettled();
}

// How many pixels of the paper differ from white within a box in mm.
int inkIn(SheetPaper &paper, const QRectF &box) {
    const auto picture = paper.grab().toImage();
    const double k = picture.devicePixelRatio();
    const QRectF place(paper.screenAt({box.left(), box.bottom()}) * k, paper.screenAt({box.right(), box.top()}) * k);
    int ink = 0;
    for (int y = static_cast<int>(place.top()); y < place.bottom(); ++y)
        for (int x = static_cast<int>(place.left()); x < place.right(); ++x)
            ink += qGray(picture.pixel(x, y)) < 200 ? 1 : 0;
    return ink;
}

} // namespace

// R-DRW-006 C1, C2, C3; SCR-DRAW-01 I5, S5
void SheetSectionsTest::threeClicksMakeASection() {
    Drawing app(drawings::plate_with_hole());
    QVERIFY(app.isMade);
    QVERIFY(press(app, u"drawing-section"_s));
    QVERIFY(app.sections().isOn() && app.sections().kind() == Tool::Section);
    QCOMPARE(app.hint(), u"Click where the cut begins, beside or on a view"_s);
    QVERIFY(app.click({78, 150})); // left of the view
    QCOMPARE(app.hint(), u"Click a second point across the view"_s);
    QVERIFY(app.click({122, 150.6})); // nearly level
    QCOMPARE(app.sections().points().last(), QPointF(app.sections().points().last().x(), app.sections().points().first().y()));
    const auto before = app.paper().kinds();
    QTest::mouseMove(&app.paper(), app.paper().screenAt({100, 120}).toPoint());
    QVERIFY(inkIn(app.paper(), {76, 151, 5, 9}) > 0); // the arrow points up, away from where the section goes
    QTest::mouseMove(&app.paper(), app.paper().screenAt({100, 185}).toPoint());
    QCOMPARE(inkIn(app.paper(), {76, 151, 5, 9}), 0);
    QVERIFY(app.click({100, 115}));
    QCOMPARE(app.paper().kinds(), before + QStringList{u"section-A"_s});
    QVERIFY(!app.sections().isOn());
    QCOMPARE(app.paper().selected(), u"section-A"_s);
    QCOMPARE(drawingOf(app).name().value_or(QString()), u"Section A-A"_s);
    const auto section = viewIn(app, u"section-A"_s);
    QCOMPARE(section[u"x"].toDouble(), 100.0); // in line with the top view
    QCOMPARE(section[u"cuts"].toArray().size(), 1);
    // The plate is cut right and left of the hole: hatched there, empty in the hole.
    app.paper().select({});
    QVERIFY(inkIn(app.paper(), {86, 113, 11, 4}) > 20);
    QCOMPARE(inkIn(app.paper(), {98.6, 113, 1.1, 4}), 0);
    const auto cutting = viewIn(app, u"top"_s)[u"cuttings"].toArray().first().toObject();
    QCOMPARE(cutting[u"letter"].toString(), u"A"_s);
    app.project.undo();
    QTRY_VERIFY_WITH_TIMEOUT(!app.page().isReading() && app.paper().kinds() == before, 20000);
}

// R-DRW-006 C5: a point that was put on the hole stays in its middle.
void SheetSectionsTest::aPointHoldsOnToAHole() {
    Drawing app(drawings::plate_with_hole());
    QVERIFY(app.isMade);
    app.sections().start(Tool::Section);
    QVERIFY(app.isSettled());
    const double beside = 4 / app.paper().factor();
    QVERIFY(app.click({100 + beside, 150 + beside}));
    QCOMPARE(app.sections().points().first(), QPointF(100, 150));
    QVERIFY(app.click({122, 150}) && app.click({100, 115}));
    QVERIFY(app.paper().kinds().contains(u"section-A"_s));
    QVERIFY(runCommand(app.project, "edit_hole", R"({"feature":"hole-1","positions":[{"x":30,"y":30}]})") && rebuilt(app.project));
    QVERIFY(QTest::qWaitFor([&] {
        const auto line = viewIn(app, u"top"_s)[u"cuttings"].toArray().first().toObject()[u"numbers"].toArray();
        return !app.page().isReading() && line.size() == 4 && std::abs(line[1].toDouble() - 150) > 1; // it leans now, through the hole
    }, 20000));
}

// R-DRW-006 C4
void SheetSectionsTest::aDetailIsTwiceAsLarge() {
    Drawing app(drawings::plate_with_hole(), 0.4);
    QVERIFY(app.isMade);
    QVERIFY(press(app, u"drawing-detail"_s));
    QCOMPARE(app.hint(), u"Click the middle of what to show larger"_s);
    QVERIFY(app.click({100, 150}) && app.click({104, 150}) && app.click({180, 90}));
    QCOMPARE(app.paper().selected(), u"detail-A"_s);
    const auto detail = viewIn(app, u"detail-A"_s);
    QCOMPARE(detail[u"scale"].toDouble(), 0.8);
    QCOMPARE(detail[u"title"].toString(), u"Detail A, "_s + detail[u"scaleText"].toString());
    const auto *scale = app.find<QComboBox>(u"viewScale"_s);
    QVERIFY(scale);
    QCOMPARE(scale->currentText(), detail[u"scaleText"].toString()); // also one that is not in the list
}

// R-DRW-006 C6
void SheetSectionsTest::whatCannotBeCutIsSaid() {
    Drawing app(drawings::plate_with_hole());
    QVERIFY(app.isMade);
    const auto before = app.paper().kinds();
    app.sections().start(Tool::Section);
    QVERIFY(app.isSettled());
    QVERIFY(app.click(app.paper().boxOf(u"iso"_s).center()));
    QCOMPARE(app.hint(), u"Take a section from a flat view instead"_s);
    QVERIFY(app.click({30, 190}));
    QCOMPARE(app.hint(), u"Click on a view of the part"_s);
    QVERIFY(app.click({80, 163}) && app.click({120, 163}) && app.click({100, 115})); // above the plate
    QCOMPARE(app.hint(), u"The line does not cross the part"_s);
    QCOMPARE(app.paper().kinds(), before);
    QVERIFY(app.sections().isOn()); // for another line
}

// SCR-DRAW-01 I8
void SheetSectionsTest::escapeTakesBackAPoint() {
    Drawing app(drawings::plate_with_hole());
    QVERIFY(app.isMade);
    app.sections().start(Tool::Section);
    QVERIFY(app.isSettled() && app.click({80, 150}) && app.click({120, 150}));
    auto &mode = drawingOf(app);
    mode.escape();
    QCOMPARE(app.sections().points().size(), 1);
    mode.escape();
    QVERIFY(app.sections().isOn());
    mode.escape();
    QVERIFY(!app.sections().isOn());
    QVERIFY(!mode.wantsEscape());
}

void SheetSectionsTest::toolsTakeTurns() {
    Drawing app(drawings::plate_with_hole());
    QVERIFY(app.isMade);
    QVERIFY(press(app, u"drawing-section"_s));
    QVERIFY(press(app, u"drawing-detail"_s));
    QVERIFY(app.sections().isOn() && app.sections().kind() == Tool::Detail);
    QVERIFY(app.startTool()); // D
    QVERIFY(!app.sections().isOn());
    QVERIFY(press(app, u"drawing-section"_s));
    QVERIFY(!app.tool().isOn());
    QVERIFY(press(app, u"drawing-section"_s)); // the same again ends it
    QVERIFY(!app.sections().isOn());
}

// R-DRW-007 TC-2
void SheetSectionsTest::hiddenDepthsAreSaidOnce() {
    Drawing app(plate_with_pocket());
    QVERIFY(app.isMade);
    auto &mode = drawingOf(app);
    const auto HINT = u"This part has hidden depths"_s;
    QCOMPARE(app.hint(), HINT);
    QCOMPARE(mode.choices().value(0), u"Add a section"_s);
    QVERIFY(mode.hintIsNeeded());
    mode.choose(1); // not on this sheet
    QVERIFY(app.isSettled());
    QVERIFY(app.hint() != HINT);
    QVERIFY(runCommand(app.project, "edit_extrude", R"({"feature":"extrude-1","distance":12})") && rebuilt(app.project));
    QVERIFY(app.isSettled());
    QVERIFY(app.hint() != HINT);
    QVERIFY(mode.choices().isEmpty());

    Drawing second(plate_with_pocket());
    QVERIFY(second.isMade);
    QCOMPARE(second.hint(), HINT);
    drawingOf(second).choose(0);
    QVERIFY(second.isSettled());
    QVERIFY(second.sections().isOn() && second.sections().kind() == Tool::Section);
    const auto line = second.sections().points();
    QCOMPARE(line.size(), 2);
    QVERIFY(distanceToLine(line[0], line[1], {95, 150}) < 0.01); // through the middle of the pocket
    QVERIFY(second.click({100, 115}));
    QVERIFY(second.paper().kinds().contains(u"section-A"_s));
    second.paper().select({});
    QVERIFY(second.hint() != HINT); // its depth is shown now
}

QTEST_MAIN(SheetSectionsTest)
#include "sheet_sections_test.moc"
