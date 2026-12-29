// Hole tables, callouts and threads on a drawing sheet in the window and in its PDF (R-DRW-008, R-DRW-009, SCR-DRAW-01 E4, E6, I7, A1).
#include "../core/hole_parts.h"
#include "drawing_window.h"
#include "pdf_reader.h"
#include "sheet_holes.h"
#include "sheet_import.h"
#include "sheet_pdf.h"

#include <QAction>
#include <QJsonArray>
#include <QJsonObject>

#include <algorithm>

class SheetHolesTest : public QObject {
    Q_OBJECT
private slots:
    void noHolesFaceThisView();
    void aClickListsTheHolesOfAView();
    void theChosenViewGetsItAtOnce();
    void rowsAndHolesLightUpTogether();
    void tabReadsTheRows();
    void isDraggedLikeAView();
    void isRemovedWithDelete();
    void measuredFromAnotherCorner();
    void isInThePdfWithItsSymbols();
};

namespace {

const QPointF TOP(100, 150), FRONT(100, 80);

// Presses Hole table and clicks a view; whether the sheet has a table then.
bool addTable(Drawing &app, QPointF view = TOP) {
    return press(app, u"drawing-hole-table"_s) && app.click(view) && !app.paper().holeTables().isEmpty();
}

QJsonObject tableOf(Drawing &app) { return app.paper().holeTables().first().toObject(); }

QRectF rectIn(const QJsonObject &from) {
    const auto rect = from[u"rect"].toObject();
    return {rect[u"x"].toDouble(), rect[u"y"].toDouble(), rect[u"width"].toDouble(), rect[u"height"].toDouble()};
}

QJsonObject rowNamed(Drawing &app, const QString &tag) {
    for (const auto &row : tableOf(app)[u"rows"].toArray())
        if (row.toObject()[u"tag"].toString() == tag)
            return row.toObject();
    return {};
}

QStringList places(Drawing &app) {
    QStringList all;
    for (const auto &row : tableOf(app)[u"rows"].toArray())
        all << row.toObject()[u"tag"].toString() + u' ' + row.toObject()[u"x"].toString() + u' ' + row.toObject()[u"y"].toString();
    return all;
}

void pointAt(Drawing &app, QPointF at) { QTest::mouseMove(&app.paper(), app.paper().screenAt(at).toPoint()); }

QJsonObject sheetState(Drawing &app) { return QJsonDocument::fromJson(app.project.query(u"sheet"_s, R"({"sheet":"sheet-1"})").value_or(QByteArray())).object(); }

} // namespace

// R-DRW-008 TC-3: C7
void SheetHolesTest::noHolesFaceThisView() {
    Drawing app({commands::part("Block"), commands::extrude("part-1", 60, 40, 20)});
    QVERIFY(app.isMade);
    app.paper().select(u"front"_s);
    const auto before = sheetState(app);
    QVERIFY(!before.isEmpty());
    QVERIFY(press(app, u"drawing-hole-table"_s));
    QCOMPARE(app.hint(), u"No holes face this view"_s);
    QCOMPARE(sheetState(app), before);
    QVERIFY(app.holes().isOn()); // another view may have some
    QVERIFY(app.click(FRONT));
    QCOMPARE(app.hint(), u"No holes face this view"_s);
    QCOMPARE(sheetState(app), before);
    drawingOf(app).escape();
    QVERIFY(!app.holes().isOn());
}

// R-DRW-008 C1, C2, C3, C4; SCR-DRAW-01 E4, E6
void SheetHolesTest::aClickListsTheHolesOfAView() {
    Drawing app(drawings::known_plate());
    QVERIFY(app.isMade);
    QVERIFY(press(app, u"drawing-hole-table"_s));
    QVERIFY(app.find<QAction>(u"drawing-hole-table"_s)->isChecked());
    QCOMPARE(app.hint(), u"Click the view whose holes to list"_s);
    QVERIFY(app.click({30, 30}));
    QCOMPARE(app.hint(), u"Click on a view of the part"_s);
    QVERIFY(app.click(TOP));
    QVERIFY(!app.holes().isOn());
    QCOMPARE(app.paper().holeTables().size(), 1);
    QCOMPARE(app.paper().selectedTable().table, tableOf(app)[u"id"].toString()); // chosen, so that its hint says what it can do
    QVERIFY2(app.hint().startsWith(u"Drag the table"_s), qPrintable(app.hint()));
    QCOMPARE(places(app), (QStringList{u"A1 10 10"_s, u"A2 10 50"_s, u"A3 90 10"_s, u"A4 90 50"_s, u"B1 40 30"_s, u"B2 60 30"_s}));
    QVERIFY(inkIn(app.paper(), rectIn(tableOf(app))) > 200);
    for (const auto &row : tableOf(app)[u"rows"].toArray())
        QVERIFY2(inkIn(app.paper(), rectIn(row.toObject())) > 0, qPrintable(row.toObject()[u"tag"].toString()));
    // One table for a view, which is said.
    QVERIFY(press(app, u"drawing-hole-table"_s));
    QVERIFY(app.click(TOP));
    QCOMPARE(app.hint(), u"This view has a hole table already"_s);
    QCOMPARE(app.paper().holeTables().size(), 1);
}

void SheetHolesTest::theChosenViewGetsItAtOnce() {
    Drawing app(drawings::known_plate());
    QVERIFY(app.isMade);
    app.paper().select(u"front"_s);
    QVERIFY(press(app, u"drawing-hole-table"_s));
    QVERIFY(!app.holes().isOn());
    QCOMPARE(app.paper().holeTables().size(), 1);
    QCOMPARE(tableOf(app)[u"rows"].toArray().size(), 1);
    QVERIFY(drawingOf(app).name().value_or(QString()).startsWith(u"Hole table"_s));
}

// SCR-DRAW-01 I7
void SheetHolesTest::rowsAndHolesLightUpTogether() {
    Drawing app(drawings::known_plate());
    QVERIFY(app.isMade && addTable(app));
    app.paper().select({});
    settleLayout(); // the hint bar offers other buttons now and may be higher, which leaves the paper less room (#368)
    const auto row = rowNamed(app, u"B1"_s);
    const auto circle = row[u"circle"].toArray();
    const QPointF middle(circle[0].toDouble(), circle[1].toDouble());
    const auto plain = app.paper().grab().toImage();
    const auto line = row[u"row"].toObject();
    pointAt(app, {line[u"x"].toDouble() + line[u"width"].toDouble() / 2, line[u"y"].toDouble() + line[u"height"].toDouble() / 2});
    QCOMPARE(app.paper().lit().hole, row[u"hole"].toString());
    const auto fromRow = app.paper().grab().toImage();
    QVERIFY(fromRow != plain);
    pointAt(app, {150, 40});
    QCOMPARE(app.paper().lit().hole, QString());
    QCOMPARE(app.paper().grab().toImage(), plain);
    pointAt(app, middle);
    QCOMPARE(app.paper().lit().hole, row[u"hole"].toString());
    QCOMPARE(app.paper().grab().toImage(), fromRow); // the same two are lit, whichever is pointed at
}

// SCR-DRAW-01 A1, E7
void SheetHolesTest::tabReadsTheRows() {
    Drawing app(drawings::known_plate());
    QVERIFY(app.isMade && addTable(app));
    QVERIFY(windowHasKeys(app.window));
    app.paper().setFocus();
    QTest::keyClick(&app.paper(), Qt::Key_Tab);
    QCOMPARE(app.paper().selectedTable().hole, rowNamed(app, u"A1"_s)[u"hole"].toString());
    QVERIFY2(app.paper().said().contains(u"A1"_s) && app.paper().said().contains(u"M5×0.8"_s), qPrintable(app.paper().said()));
    QCOMPARE(drawingOf(app).properties().value_or(QString()), app.paper().said());
    QTest::keyClick(&app.paper(), Qt::Key_Tab);
    QVERIFY2(app.paper().said().contains(u"A2"_s), qPrintable(app.paper().said()));
    QTest::keyClick(&app.paper(), Qt::Key_Backtab);
    QVERIFY(app.paper().said().contains(u"A1"_s));
    QTest::keyClick(&app.paper(), Qt::Key_Backtab);
    QCOMPARE(app.paper().selectedTable().hole, QString());
    QVERIFY2(app.paper().said().contains(u"6 holes"_s), qPrintable(app.paper().said()));
}

// SCR-DRAW-01 E6
void SheetHolesTest::isDraggedLikeAView() {
    Drawing app(drawings::known_plate());
    QVERIFY(app.isMade && addTable(app));
    const auto before = rectIn(tableOf(app));
    const auto tag = rectIn(rowNamed(app, u"A1"_s));
    const QPointF from(before.left() + 5, before.top() + 5), by(-6, 9);
    drag(app.paper(), from, from + by);
    QVERIFY(app.isSettled());
    const auto after = rectIn(tableOf(app));
    QVERIFY2(std::abs(after.x() - before.x() + 6) < 0.5 && std::abs(after.y() - before.y() - 9) < 0.5,
             qPrintable(QStringLiteral("%1 %2").arg(after.x() - before.x()).arg(after.y() - before.y())));
    QCOMPARE(rectIn(rowNamed(app, u"A1"_s)), tag); // stays by its hole
    app.project.undo();
    QVERIFY(app.isSettled());
    QCOMPARE(rectIn(tableOf(app)), before);
}

void SheetHolesTest::isRemovedWithDelete() {
    Drawing app(drawings::known_plate());
    QVERIFY(app.isMade && addTable(app));
    const auto views = app.paper().kinds();
    QTest::keyClick(&app.paper(), Qt::Key_Delete);
    QVERIFY(app.isSettled());
    QVERIFY(app.paper().holeTables().isEmpty());
    QCOMPARE(app.paper().kinds(), views);
}

// R-DRW-008 C3
void SheetHolesTest::measuredFromAnotherCorner() {
    Drawing app(drawings::known_plate());
    QVERIFY(app.isMade && addTable(app));
    QCOMPARE(drawingOf(app).choices(), QStringList{u"Measure from another point"_s});
    drawingOf(app).choose(0);
    QVERIFY(app.holes().isForOrigin() && app.isSettled());
    QVERIFY(!app.find<QAction>(u"drawing-hole-table"_s)->isChecked());
    QVERIFY(app.click({110, 155})); // on the face, near nothing
    QVERIFY2(app.hint().startsWith(u"Click a corner"_s), qPrintable(app.hint()));
    QVERIFY(app.click(TOP + QPointF(25, 15))); // the upper right corner, 50 x 30 on paper
    QVERIFY(!app.holes().isOn());
    QVERIFY2(places(app).contains(u"A4 -10 -10"_s), qPrintable(places(app).join(u", ")));
    QCOMPARE(tableOf(app)[u"origin"].toObject()[u"x"].toDouble(), 125.0);
    QVERIFY(inkIn(app.paper(), QRectF(124, 164, 2, 2)) > 0);
    QCOMPARE(drawingOf(app).choices().size(), 2);
    drawingOf(app).choose(1); // back to the lower left corner
    QVERIFY(app.isSettled());
    QVERIFY(places(app).contains(u"A1 10 10"_s));
    // The rim of a hole gives its middle.
    drawingOf(app).choose(0);
    QVERIFY(app.isSettled());
    const auto circle = rowNamed(app, u"B1"_s)[u"circle"].toArray();
    QVERIFY(app.click({circle[0].toDouble() + circle[2].toDouble(), circle[1].toDouble()}));
    QVERIFY2(places(app).contains(u"B1 0 0"_s), qPrintable(places(app).join(u", ") + app.hint()));
}

// R-DRW-008 C1; R-DRW-009 C2, C4; R-XCH-009
void SheetHolesTest::isInThePdfWithItsSymbols() {
    using namespace drawings;
    Drawing app(plate({hole("tapped", R"("M5")", R"("depth":7)", {{10, 10}, {90, 10}}),
                       hole("counterbore", R"("custom","diameter":6.6,"head":11,"headDepth":6)", THROUGH, {{40, 30}}),
                       hole("countersink", R"("custom","diameter":4,"head":8,"sinkAngle":90)", THROUGH, {{70, 40}})}));
    QVERIFY(app.isMade && addTable(app));
    drawingOf(app).sheetImport()->start();
    QVERIFY(QTest::qWaitFor([&] { return !drawingOf(app).sheetImport()->isRunning() && !app.page().isReading(); }, 20000));
    const pdf::File file(sheetsToPdf({sheetState(app)}, u"Plate"_s));
    QCOMPARE(file.problems, QStringList());
    QCOMPARE(file.pages.size(), 1);
    const auto words = file.pages.first().words.join(u'\n');
    for (const auto &word : {u"Hole"_s, u"Size"_s, u"Depth"_s, u"A1"_s, u"THRU"_s, u"M5×0.8"_s, u"0,0"_s, u"⌀"_s, u"↧"_s, u"⌴"_s, u"⌵"_s})
        QVERIFY2(words.contains(word), qPrintable(word + u" is not in "_s + words));
    const auto [used, embedded] = file.fonts();
    QVERIFY(used >= 1);
    QCOMPARE(embedded, used);
    const auto threads = app.paper().sheet()[u"views"].toArray();
    QVERIFY(std::any_of(threads.begin(), threads.end(), [](const auto &view) { return !view.toObject()[u"threads"].toArray().isEmpty(); }));
}

QTEST_MAIN(SheetHolesTest)
#include "sheet_holes_test.moc"
