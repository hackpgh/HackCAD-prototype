// Finish symbols, datums and geometric tolerances on a drawing sheet in the window and in its PDF (R-DRW-010, R-DRW-011, SCR-DRAW-01 E4, E7, E8, S3, S6).
#include "../core/marked_plate_commands.h"
#include "drawing_window.h"
#include "face_tool.h"
#include "geometric_panel.h"
#include "pdf_reader.h"
#include "sheet_pdf.h"
#include "sheet_symbols.h"
#include "symbol_properties.h"
#include "value_field.h"

#include <QAbstractButton>
#include <QComboBox>
#include <QJsonArray>
#include <QLabel>
#include <QLineEdit>

class SheetSymbolsTest : public QObject {
    Q_OBJECT
private slots:
    void positionOfABoreToTwoDatums();
    void theFirstDatumIsMadeInThePanel();
    void whatDoesNotFitIsSaid();
    void aClickPutsAFinishSymbol();
    void aLostDatumIsPickedAgain();
    void aFrameIsChangedAndDragged();
    void areInThePdf();
};

namespace {

// Where the front and the top view at 100,80 and 100,150 show the faces of the plate of 60 x 60 x 20 at 1 : 2.
const QPointF UNDERSIDE(95, 75), TOP_FACE(90, 85), LONG_SIDE(95, 135), LEFT_SIDE(85, 145), BORE(105.5, 150), NOWHERE(20, 280);

// Clicks a button of the panel, and waits.
bool push(Drawing &app, const QString &name) {
    auto *button = app.find<QAbstractButton>(name);
    if (!button || !QTest::qWaitFor([button] { return button->isVisible() && button->isEnabled(); }, 1000)) // a layout shows new buttons a moment later
        return false;
    button->click();
    return app.isSettled();
}

void typeValue(Drawing &app, const QString &value) {
    auto *line = app.find<ValueField>(u"geometricValue"_s)->line();
    line->selectAll();
    QTest::keyClicks(line, value);
}

QString labelText(Drawing &app, const QString &name) { return app.find<QLabel>(name)->text(); }

QString letterIn(Drawing &app, int place) {
    auto *list = app.find<QComboBox>(u"geometricDatum-%1"_s.arg(place));
    return list && list->isVisible() ? list->currentData().toString() : QString();
}

QJsonObject symbolOf(Drawing &app, const QString &kind) {
    for (const auto &one : app.paper().symbols())
        if (one.toObject()[u"kind"].toString() == kind)
            return one.toObject();
    return {};
}

QJsonObject frameOf(Drawing &app) { return symbolOf(app, u"geometric_tolerance"_s); }

int countOf(Drawing &app, const QString &kind) {
    int count = 0;
    for (const auto &one : app.paper().symbols())
        count += one.toObject()[u"kind"].toString() == kind ? 1 : 0;
    return count;
}

QRectF rectOf(const QJsonObject &symbol) {
    const auto rect = symbol[u"rect"].toObject();
    return {rect[u"x"].toDouble(), rect[u"y"].toDouble(), rect[u"width"].toDouble(), rect[u"height"].toDouble()};
}

QStringList wordsIn(const QJsonObject &symbol) {
    QStringList words;
    for (const auto &one : symbol[u"texts"].toArray())
        words << one.toObject()[u"text"].toString();
    return words;
}

// Position 0.1 of the bore to the underside and the long side, as TC-2 does it.
bool addPosition(Drawing &app) {
    if (!press(app, u"drawing-tolerance"_s) || !app.click(BORE) || !push(app, u"geometric-position"_s))
        return false;
    typeValue(app, u"0.1"_s);
    return app.click(UNDERSIDE) && app.click(LONG_SIDE) && push(app, u"geometricOk"_s);
}

} // namespace

// R-DRW-011 TC-2: C1, C4
void SheetSymbolsTest::positionOfABoreToTwoDatums() {
    Drawing app(marked::plate_with_bore());
    QVERIFY(app.isMade);
    QVERIFY(press(app, u"drawing-tolerance"_s));
    QVERIFY(app.find<QAction>(u"drawing-tolerance"_s)->isChecked());
    QVERIFY(app.click(BORE));
    QVERIFY(push(app, u"geometric-position"_s));
    QVERIFY(!labelText(app, u"geometricMeaning"_s).isEmpty());
    QCOMPARE(app.find<QComboBox>(u"geometricDatum-1"_s)->accessibleName(), u"First datum"_s);
    QCOMPARE(app.find<QComboBox>(u"geometricDatum-2"_s)->accessibleName(), u"Second datum"_s);
    QCOMPARE(app.find<QComboBox>(u"geometricDatum-3"_s)->accessibleName(), u"Third datum"_s);
    QVERIFY(!app.find<QAbstractButton>(u"geometricOk"_s)->isEnabled()); // no value and no datum yet
    typeValue(app, u"0.1"_s);
    QVERIFY(app.click(UNDERSIDE));
    QCOMPARE(letterIn(app, 1), u"A"_s);
    QVERIFY(app.click(LONG_SIDE));
    QCOMPARE(letterIn(app, 2), u"B"_s);
    QCOMPARE(countOf(app, u"datum"_s), 2);
    QVERIFY(push(app, u"geometricOk"_s));
    const auto frame = frameOf(app);
    QCOMPARE(wordsIn(frame), (QStringList{u"⌀0.1"_s, u"A"_s, u"B"_s}));
    QCOMPARE(frame[u"characteristic"].toString(), u"position"_s);
    QVERIFY(inkIn(app.paper(), rectOf(frame)) > 100);
    QCOMPARE(app.paper().chosenSymbol(), frame); // so that its properties show it
    QVERIFY(!drawingOf(app).faceTool()->isOn());
}

// FL-DRAW-03 N7, N11: there is no datum yet
void SheetSymbolsTest::theFirstDatumIsMadeInThePanel() {
    Drawing app(marked::plate_with_bore());
    QVERIFY(app.isMade);
    QVERIFY(press(app, u"drawing-tolerance"_s));
    QVERIFY(app.click(UNDERSIDE));
    QVERIFY(push(app, u"geometricAsDatum"_s));
    QCOMPARE(symbolOf(app, u"datum"_s)[u"text"].toString(), u"Datum A"_s);
    QVERIFY(drawingOf(app).faceTool()->isOn()); // the next click is the face that is measured from it
    QVERIFY(app.click(TOP_FACE));
    QVERIFY(push(app, u"geometric-parallelism"_s));
    typeValue(app, u"0.05*2"_s);
    QVERIFY(app.click(UNDERSIDE)); // has its letter already
    QCOMPARE(letterIn(app, 1), u"A"_s);
    QVERIFY(push(app, u"geometricOk"_s));
    QCOMPARE(wordsIn(frameOf(app)), (QStringList{u"0.1"_s, u"A"_s}));
    QCOMPARE(countOf(app, u"datum"_s), 1);
}

// R-DRW-011 C2, C5
void SheetSymbolsTest::whatDoesNotFitIsSaid() {
    Drawing app(marked::plate_with_bore());
    QVERIFY(app.isMade);
    QVERIFY(press(app, u"drawing-tolerance"_s));
    QVERIFY(app.click(NOWHERE));
    QVERIFY2(app.hint().startsWith(u"No face here"_s), qPrintable(app.hint()));
    QVERIFY(app.click(UNDERSIDE));
    QVERIFY(push(app, u"geometric-circularity"_s));
    QCOMPARE(labelText(app, u"geometricProblem"_s), u"Circularity is for round faces · Try Flatness for a flat one"_s);
    QVERIFY(!app.find<QAbstractButton>(u"geometricOk"_s)->isEnabled());
    QVERIFY(push(app, u"geometric-flatness"_s));
    typeValue(app, u"0"_s);
    push(app, u"geometricOk"_s);
    QCOMPARE(labelText(app, u"geometricProblem"_s), u"The value must be more than 0"_s);
    QCOMPARE(countOf(app, u"geometric_tolerance"_s), 0);
    typeValue(app, u"0.05"_s);
    QVERIFY(push(app, u"geometricOk"_s));
    QCOMPARE(wordsIn(frameOf(app)), QStringList{u"0.05"_s});
    // Cancel leaves the tool, and so does Escape after it let the face go.
    QVERIFY(press(app, u"drawing-tolerance"_s));
    QVERIFY(app.click(BORE));
    drawingOf(app).escape();
    QVERIFY(drawingOf(app).faceTool()->isOn() && !drawingOf(app).faceTool()->face());
    drawingOf(app).escape();
    QVERIFY(!drawingOf(app).faceTool()->isOn());
}

// R-DRW-010 C4, C5; R-MACH-006 C1; SCR-DRAW-01 E4, E7
void SheetSymbolsTest::aClickPutsAFinishSymbol() {
    Drawing app(marked::plate_with_bore());
    QVERIFY(app.isMade);
    QVERIFY(press(app, u"drawing-finish"_s));
    QVERIFY(push(app, u"sheetFinish-1.6"_s));
    QVERIFY(app.click(TOP_FACE));
    QVERIFY(app.click(BORE)); // the tool stays on
    QCOMPARE(countOf(app, u"finish"_s), 2);
    QCOMPARE(symbolOf(app, u"finish"_s)[u"finish"].toDouble(), 1.6);
    QVERIFY(inkIn(app.paper(), rectOf(symbolOf(app, u"finish"_s))) > 20);
    drawingOf(app).escape();
    QVERIFY(!drawingOf(app).faceTool()->isOn());

    // A chosen symbol changes its face in its properties, and goes with Delete.
    QVERIFY(app.click(rectOf(symbolOf(app, u"finish"_s)).center()));
    const auto chosen = app.paper().chosenSymbol();
    QCOMPARE(chosen[u"text"].toString(), u"Ra 1.6"_s);
    QVERIFY(push(app, u"sheetFinish-6.3"_s));
    QCOMPARE(app.paper().chosenSymbol()[u"text"].toString(), u"Ra 6.3"_s);
    QCOMPARE(countOf(app, u"finish"_s), 2);
    QTest::keyClick(&app.paper(), Qt::Key_Delete);
    QVERIFY(app.isSettled());
    QCOMPARE(countOf(app, u"finish"_s), 1);
    app.project.undo();
    QVERIFY(rebuilt(app.project) && app.isSettled());
    QCOMPARE(countOf(app, u"finish"_s), 2);

    // A face that no view shows from the side is not passed over in silence.
    QVERIFY(runCommand(app.project, "remove_view", R"({"sheet":"sheet-1","view":"front"})") && app.isSettled());
    QVERIFY(press(app, u"drawing-finish"_s));
    QCOMPARE(countOf(app, u"finish"_s), 1);
    QVERIFY2(app.hint().contains(u"1 marked face has no symbol"_s), qPrintable(app.hint()));
}

// R-DRW-011 C6; SCR-DRAW-01 S3, S6
void SheetSymbolsTest::aLostDatumIsPickedAgain() {
    Drawing app(marked::plate_with_bore());
    QVERIFY(app.isMade && addPosition(app));
    app.paper().selectSymbol(SheetPaper::symbolKey(symbolOf(app, u"datum"_s)));
    const auto gone = app.paper().chosenSymbol()[u"text"].toString().right(1);
    QTest::keyClick(&app.paper(), Qt::Key_Delete);
    QVERIFY(app.isSettled());
    QVERIFY(!isRight(frameOf(app)));
    QCOMPARE(symbolMessage(frameOf(app)), u"Datum %1 is gone"_s.arg(gone));

    app.paper().selectSymbol(SheetPaper::symbolKey(frameOf(app)));
    QVERIFY(app.isSettled());
    QCOMPARE(drawingOf(app).choices().first(), u"Pick a face for datum %1"_s.arg(gone));
    drawingOf(app).choose(0);
    QVERIFY(app.isSettled());
    QVERIFY(app.click(LEFT_SIDE));
    QVERIFY2(isRight(frameOf(app)), qPrintable(symbolMessage(frameOf(app))));
    QCOMPARE(wordsIn(frameOf(app)), (QStringList{u"⌀0.1"_s, u"A"_s, u"B"_s}));
    QVERIFY(!drawingOf(app).faceTool()->isOn());
    QCOMPARE(app.paper().chosenSymbol(), frameOf(app));
    QVERIFY(drawingOf(app).choices().isEmpty());
}

void SheetSymbolsTest::aFrameIsChangedAndDragged() {
    Drawing app(marked::plate_with_bore());
    QVERIFY(app.isMade && addPosition(app));
    typeValue(app, u"0.2"_s);
    QVERIFY(push(app, u"geometricOk"_s));
    QCOMPARE(wordsIn(frameOf(app)).first(), u"⌀0.2"_s);
    const auto before = rectOf(frameOf(app));
    drag(app.paper(), before.center(), before.center() + QPointF(25, 12));
    QVERIFY(app.isSettled());
    const auto after = rectOf(frameOf(app));
    QVERIFY2(QLineF(after.center(), before.center() + QPointF(25, 12)).length() < 0.6, qPrintable(u"%1 %2"_s.arg(after.center().x()).arg(after.center().y())));
    QTest::keyClick(&app.paper(), Qt::Key_Delete);
    QVERIFY(app.isSettled());
    QCOMPARE(countOf(app, u"geometric_tolerance"_s), 0);
    QCOMPARE(countOf(app, u"datum"_s), 2);
}

// R-DRW-010 C2, C4; R-DRW-011 C4, C6
void SheetSymbolsTest::areInThePdf() {
    Drawing app(marked::plate_with_bore());
    QVERIFY(app.isMade && addPosition(app));
    QVERIFY(press(app, u"drawing-finish"_s) && app.click(TOP_FACE));
    const auto wordsOfPdf = [&] {
        const auto sheet = QJsonDocument::fromJson(app.project.query(u"sheet"_s, R"({"sheet":"sheet-1","exported":true})").value_or(QByteArray())).object();
        const pdf::File file(sheetsToPdf({sheet}, u"Plate"_s));
        return file.problems.isEmpty() && file.pages.size() == 1 ? file.pages.first().words : QStringList();
    };
    const auto words = wordsOfPdf();
    for (const auto &word : {u"⌀0.1"_s, u"A"_s, u"B"_s, u"3.2"_s, u"Geometric tolerances and datums: ASME Y14.5-2018"_s, u"Finish symbols: ISO 1302:2002, Ra in µm"_s})
        QVERIFY2(words.join(u'\n').contains(word), qPrintable(word + u" is not in "_s + words.join(u'|')));
    QVERIFY(runCommand(app.project, "remove_datum", QJsonDocument(QJsonObject{{u"mark"_s, symbolOf(app, u"datum"_s)[u"id"]}}).toJson()));
    QVERIFY(app.isSettled());
    QVERIFY(!wordsOfPdf().join(u'\n').contains(u"⌀0.1"_s)); // not before it is repaired
    drawingOf(app).showDimension(u"sheet-1"_s, frameOf(app)[u"id"].toString()); // as "1 tolerance needs a look" of the PDF options does
    QVERIFY(app.isSettled());
    QCOMPARE(app.paper().chosenSymbol(), frameOf(app));
}

QTEST_MAIN(SheetSymbolsTest)
#include "sheet_symbols_test.moc"
