// Dimensions on a drawing sheet (R-DRW-004, R-DRW-005, SCR-DRAW-01): the tool Dimension with the mouse, the import, and a dimension
// that is chosen, dragged, removed, opened and given another edge.
#include "../core/drawing_parts.h"
#include "dimension_tool.h"
#include "drawing_window.h"
#include "model.h"
#include "sheet_import.h"
#include "waiting.h"

#include <QAbstractButton>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>

class SheetDimensionsTest : public QObject {
    Q_OBJECT
private slots:
    void picksMeasureTheModel();
    void anIsometricViewTakesNone();
    void twoCornersAndEscape();
    void aLabelIsDraggedAndRemoved();
    void tabSaysTheDimensions();
    void anotherEdgeForALostOne();
    void importIsOneStep();
    void aSizeOpensInTheModel();
};

namespace {

// The window with a part and its sheet: top and front views, and an isometric one, at a scale; the middle of the top view is at 100, 150.
struct Drawing : AppWindow {
    explicit Drawing(const std::vector<std::string> &commands, double scale = 0.5, const QString &type = u"print3d"_s) : AppWindow({}, type) {
        isMade = true;
        for (const auto &command : commands) {
            const auto one = QJsonDocument::fromJson(QByteArray::fromStdString(command)).object();
            isMade = isMade && runCommand(project, one[u"type"].toString().toLatin1().constData(), QJsonDocument(one[u"args"].toObject()).toJson());
        }
        isMade = isMade && rebuilt(project) &&
                 runCommand(project, "add_sheet",
                            R"({"parts":["part-1"],"size":"A4","projection":"third","layout":"plain","scale":)" + QByteArray::number(scale) +
                                R"(,"views":[{"kind":"front","x":100,"y":80},{"kind":"top","x":100,"y":150},{"kind":"iso","x":220,"y":150}],)"
                                R"("date":"2026-12-24"})");
        window.frame().setWorkspace(WorkspaceFrame::Drawing);
        isMade = isMade && hasRead(page());
    }

    DrawingPage &page() { return pageOf(*this); }
    SheetPaper &paper() { return page().paper(); }
    DimensionTool &tool() { return *drawingOf(*this).dimensionTool(); }
    QString hint() { return drawingOf(*this).hint().value_or(QString()); }

    // Waits until the sheet is read, and the tool knows its edges and what is picked.
    bool isSettled() {
        return QTest::qWaitFor([this] { return !page().isReading() && (!tool().isOn() || tool().isReady()); }, 20000);
    }
    bool startTool() {
        QTest::keyClick(&paper(), Qt::Key_D);
        return tool().isOn() && isSettled();
    }
    // Clicks a point of the paper, and waits.
    bool click(QPointF at) {
        QTest::mouseMove(&paper(), paper().screenAt(at).toPoint());
        QTest::mouseClick(&paper(), Qt::LeftButton, {}, paper().screenAt(at).toPoint());
        return isSettled();
    }
    QJsonObject last() { return paper().dimensions().isEmpty() ? QJsonObject() : paper().dimensions().last().toObject(); }
    QString label() { return last()[u"text"].toString(); }
    QPointF labelMiddle() {
        const auto rect = last()[u"rect"].toObject();
        return {rect[u"x"].toDouble() + rect[u"width"].toDouble() / 2, rect[u"y"].toDouble() + rect[u"height"].toDouble() / 2};
    }
    bool isMade = false;
};

} // namespace

// R-DRW-004 TC-1
void SheetDimensionsTest::picksMeasureTheModel() {
    Drawing app(drawings::plate_with_slope());
    QVERIFY(app.isMade);
    QVERIFY(app.startTool());
    const QPointF base(100, 140), hole(100 + 7.5 + 2, 150 - 2.5), fillet(115 - 2.5 + 2.5 * M_SQRT1_2, 160 - 2.5 + 2.5 * M_SQRT1_2);
    const auto place = [&](const QList<QPointF> &picks, QPointF label) {
        for (const auto &pick : picks)
            if (!app.click(pick))
                return u"not ready"_s;
        return app.click(label) ? app.label() : u"not placed"_s;
    };
    QCOMPARE(place({base}, {100, 128}), u"60"_s);
    QCOMPARE(place({hole}, {130, 140}), u"Ø8"_s);
    QCOMPARE(place({fillet}, {128, 168}), u"R5"_s);
    QCOMPARE(place({{85, 145}, {115, 146}}, {100, 172}), u"60"_s);
    QCOMPARE(place({{85 + 17.32 / 2, 155}, base}, {75, 141.5}), u"30°"_s);
    QCOMPARE(app.paper().dimensions().size(), 5);
    QVERIFY(app.tool().isOn()); // for the next one
}

// R-DRW-004 TC-4
void SheetDimensionsTest::anIsometricViewTakesNone() {
    Drawing app(drawings::plate_with_hole());
    QVERIFY(app.isMade);
    QVERIFY(app.startTool());
    QVERIFY(app.click(app.paper().boxOf(u"iso"_s).center()));
    QCOMPARE(app.hint(), u"Dimension a flat view instead"_s);
    QVERIFY(app.click({20, 190}));
    QVERIFY(app.paper().dimensions().isEmpty());
}

void SheetDimensionsTest::twoCornersAndEscape() {
    Drawing app(drawings::plate_with_hole());
    QVERIFY(app.isMade);
    auto *button = app.find<QAbstractButton>(u"drawing-dimension"_s);
    QVERIFY(app.startTool());
    QVERIFY(app.click({85, 140}));
    QVERIFY(app.click({60, 180})); // one corner alone is placed nowhere
    QVERIFY(app.paper().dimensions().isEmpty());
    QVERIFY(app.click({115, 160}));
    QVERIFY(app.click({100, 175}));
    QCOMPARE(app.label(), u"60"_s);

    QVERIFY(app.click({85, 140}));
    auto &mode = drawingOf(app);
    QVERIFY(mode.wantsEscape());
    mode.escape(); // the pick
    QVERIFY(app.tool().isOn());
    mode.escape(); // the tool
    QVERIFY(!app.tool().isOn());
    QVERIFY(!button || !button->isChecked());
    app.project.undo();
    QTRY_VERIFY_WITH_TIMEOUT(!app.page().isReading() && app.paper().dimensions().isEmpty(), 20000);
}

void SheetDimensionsTest::aLabelIsDraggedAndRemoved() {
    Drawing app(drawings::plate_with_hole());
    QVERIFY(app.isMade);
    QVERIFY(app.startTool() && app.click({100, 140}) && app.click({100, 128}));
    app.tool().stop();
    const auto was = app.labelMiddle();
    drag(app.paper(), was, was + QPointF(0, -8));
    QVERIFY(app.isSettled());
    QVERIFY(qAbs(app.labelMiddle().y() - (was.y() - 8)) < 0.6);
    QCOMPARE(app.label(), u"60"_s);
    QCOMPARE(app.paper().selectedDimension(), app.last()[u"id"].toString());

    QTest::keyClick(&app.paper(), Qt::Key_Delete);
    QVERIFY(app.isSettled());
    QVERIFY(app.paper().dimensions().isEmpty());
    app.paper().select(u"iso"_s);
    QTest::keyClick(&app.paper(), Qt::Key_Delete); // a view goes the same way
    QVERIFY(app.isSettled());
    QCOMPARE(app.paper().kinds(), QStringList({u"front"_s, u"top"_s}));
}

// SCR-DRAW-01 A1
void SheetDimensionsTest::tabSaysTheDimensions() {
    auto part = drawings::plate_with_hole();
    part[1] = commands::extrude("part-1", 88.9, 40, 10);
    part.pop_back();
    Drawing app(part, 0.5, u"woodworking"_s);
    QVERIFY(app.isMade);
    QVERIFY(app.startTool() && app.click({100, 140}) && app.click({100, 128}));
    QCOMPARE(app.paper().dimensions().size(), 1);
    app.tool().stop();
    app.paper().setFocus();
    QStringList said;
    for (int i = 0; i < 4; ++i) {
        QTest::keyClick(&app.paper(), Qt::Key_Tab);
        said << app.paper().said();
    }
    QVERIFY2(said.contains(u"Dimension, 3 1/2 inches, width, top view"_s), qPrintable(said.join(u" | "_s)));
}

// R-DRW-004 C4, SCR-DRAW-01 S3
void SheetDimensionsTest::anotherEdgeForALostOne() {
    Drawing app(drawings::plate_with_hole());
    QVERIFY(app.isMade);
    QVERIFY(app.startTool() && app.click({102, 150}) && app.click({125, 165}));
    QCOMPARE(app.label(), u"Ø8"_s);
    app.tool().stop();
    QVERIFY(runCommand(app.project, "suppress_steps", R"({"features":["hole-1"],"suppressed":true})"));
    QTRY_VERIFY_WITH_TIMEOUT(!app.page().isReading() && app.last()[u"state"].toString() == u"lost"_s, 20000);
    app.paper().selectDimension(app.last()[u"id"].toString());
    auto &mode = drawingOf(app);
    QCOMPARE(app.hint(), u"The edge this measured is gone"_s);
    QCOMPARE(mode.choices(), QStringList({u"Pick another edge"_s, u"Remove"_s}));

    mode.choose(0);
    QVERIFY(app.isSettled());
    QVERIFY(app.click({100, 140}));
    QTRY_COMPARE_WITH_TIMEOUT(app.label(), u"60"_s, 20000);
    QCOMPARE(app.last()[u"state"].toString(), u"ok"_s);
    QVERIFY(!app.tool().isOn());
    QVERIFY(mode.choices().isEmpty());
}

// R-DRW-005 C7, SCR-DRAW-01 I6
void SheetDimensionsTest::importIsOneStep() {
    Drawing app(drawings::plate_with_hole());
    QVERIFY(app.isMade);
    auto &import = *drawingOf(app).sheetImport();
    const auto run = [&] {
        import.start();
        return QTest::qWaitFor([&] { return !import.isRunning() && !app.page().isReading(); }, 20000);
    };
    QVERIFY(run());
    const auto placed = app.paper().dimensions().size();
    QVERIFY2(placed >= 4, qPrintable(app.hint()));
    QVERIFY(run()); // again: nothing new
    QCOMPARE(app.paper().dimensions().size(), placed);
    app.project.undo();
    QTRY_VERIFY_WITH_TIMEOUT(!app.page().isReading() && app.paper().dimensions().isEmpty(), 20000);
}

// SCR-DRAW-01 I4
void SheetDimensionsTest::aSizeOpensInTheModel() {
    Drawing app(drawings::plate_with_hole());
    QVERIFY(app.isMade);
    auto &import = *drawingOf(app).sheetImport();
    import.start();
    QVERIFY(QTest::qWaitFor([&] { return !import.isRunning() && !app.page().isReading(); }, 20000));
    QVERIFY(!app.last().isEmpty());
    QTest::mouseDClick(&app.paper(), Qt::LeftButton, {}, app.paper().screenAt(app.labelMiddle()).toPoint());
    QTRY_COMPARE(app.window.frame().workspace(), WorkspaceFrame::Model);
}

QTEST_MAIN(SheetDimensionsTest)
#include "sheet_dimensions_test.moc"
