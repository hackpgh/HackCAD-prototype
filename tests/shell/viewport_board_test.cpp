// A circuit board that is drawn in the app, in the window: its outline and parts (R-ELEC-008 TC-3), its rules (R-ELEC-009 TC-3), the
// design check and the traces (R-ELEC-010 TC-3), and the parts without a height (R-ELEC-011 TC-3); DLG-ELEC-01, SCR-ELEC-02, UXR-ELEC-003.
#include "add_board_dialog.h"
#include "app_window.h"
#include "board_mode.h"
#include "body_processes.h"
#include "board_paper.h"
#include "cam_bar.h"
#include "cam_mode.h"
#include "graphics.h"
#include "job_panel.h"
#include "joinery_table.h"
#include "library_rail.h"
#include "model_tree.h"
#include "process_chips.h"
#include "step_edit.h"
#include "tool_register.h"
#include "viewport.h"
#include "viewport_fixture.h"
#include "waiting.h"

#include <QAbstractButton>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QImage>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <cmath>

namespace {

using namespace Qt::StringLiterals;
using joinery_table::run;

struct Bench {
    QTemporaryDir folder;
    AppWindow app{{}, u"electronics"_s};
    Project &project = app.project;
    StartWindow &window = app.window;

    Bench() {
        app.settings.setProfileFolder(folder.path());
        rail().readLibrary();
        [this] { QVERIFY(QTest::qWaitFor([this] { return !rail().isReading() && rail().parts(); }, 20000)); }();
        [this] { QVERIFY(windowHasKeys(window)); }();
    }
    LibraryRail &rail() const { return *window.findChild<LibraryRail *>(); }
    BoardMode &mode() const { return *window.findChild<BoardMode *>(); }
    BoardPaper &paper() const { return mode().page().paper(); }
    BoardPanel &panel() const { return mode().panel(); }
    bool ready() const {
        settleLayout();
        const bool read = project.waitForRebuild() && QTest::qWaitFor([this] { return !mode().isReading(); }, 30000);
        settleLayout();
        return read;
    }
    bool make(const QString &type, const QJsonObject &args) const { return run(project, type, args); }
    bool change(const QString &type, QJsonObject args) const {
        args[u"layout"_s] = u"layout-1"_s;
        return run(project, type, args);
    }
    bool place(const QString &part, double x, double y) const { return change(u"place_on_board"_s, {{u"part"_s, part}, {u"x"_s, x}, {u"y"_s, y}}); }
    bool placeNew(const QString &library, double x, double y) const {
        return change(u"place_on_board"_s, {{u"library"_s, library}, {u"x"_s, x}, {u"y"_s, y}});
    }
    bool open() const {
        window.tools().start(u"place_part"_s);
        window.tools().endActive();
        return mode().isShown() && ready();
    }
    template <typename Widget> Widget *in(const QString &name) const { return panel().findChild<Widget *>(name); }
    void click(const QString &button) const {
        auto *found = mode().page().findChild<QAbstractButton *>(button);
        if (!found)
            found = in<QAbstractButton>(button);
        QVERIFY2(found, qPrintable(button));
        QTest::mouseClick(found, Qt::LeftButton);
        settleLayout();
    }
    void type(const QString &field, const QString &text, Qt::Key end = Qt::Key_Tab) const {
        auto *line = in<QLineEdit>(field);
        QVERIFY2(line, qPrintable(field));
        line->setFocus();
        line->selectAll();
        QTest::keyClicks(line, text);
        QTest::keyClick(line, end);
        settleLayout();
    }
    QPoint at(double x, double y) const { return paper().toWidget({x, y}).toPoint(); }
    void clickAt(double x, double y, Qt::MouseButton button = Qt::LeftButton) const {
        QTest::mouseMove(&paper(), at(x, y));
        QTest::mouseClick(&paper(), button, {}, at(x, y));
        [this] { QVERIFY(ready()); }();
    }
    // Drags, and stays with the button down when `lets` is false.
    void drag(const QPointF &from, const QPointF &to, bool lets = true) const {
        QTest::mousePress(&paper(), Qt::LeftButton, {}, at(from.x(), from.y()));
        QTest::mouseMove(&paper(), at((from.x() + to.x()) / 2, (from.y() + to.y()) / 2));
        QTest::mouseMove(&paper(), at(to.x(), to.y()));
        [this] { QVERIFY(ready()); }();
        if (lets)
            letGo(to);
    }
    void letGo(const QPointF &to) const {
        QTest::mouseRelease(&paper(), Qt::LeftButton, {}, at(to.x(), to.y()));
        [this] { QVERIFY(ready()); }();
    }
    QString said() const { return mode().page().said(); }
    QString checked() const { return in<QLabel>(u"checkResult"_s)->text(); }
    QJsonObject part(const QString &id) const { return paper().part(id); }
    int boards() const {
        const auto text = project.query(u"netlist"_s, "{}");
        return static_cast<int>(QJsonDocument::fromJson(text.value_or("{}")).object()[u"layouts"].toArray().size());
    }
    // How often a line of the board changes to a colour and back: many times when it is drawn dashed.
    int dashes(const QPointF &from, const QPointF &to, const QColor &colour) const {
        const auto image = paper().grab().toImage();
        const auto start = paper().toWidget(from) * image.devicePixelRatio(), end = paper().toWidget(to) * image.devicePixelRatio();
        const int steps = static_cast<int>(QLineF(start, end).length());
        const QPointF across(-(end - start).y() / std::max(1, steps), (end - start).x() / std::max(1, steps));
        const int reach = static_cast<int>(std::ceil(4 * image.devicePixelRatio()));
        int turns = 0;
        bool was = false;
        for (int step = 0; step <= steps; ++step) {
            const auto pixel = start + (end - start) * step / std::max(1, steps);
            bool is = false;
            for (int beside = -reach; beside <= reach; ++beside)
                if (const auto spot = (pixel + across * beside / 2).toPoint(); image.valid(spot)) {
                    const auto found = image.pixelColor(spot);
                    is = is || std::abs(found.red() - colour.red()) + std::abs(found.green() - colour.green()) + std::abs(found.blue() - colour.blue()) < 40;
                }
            turns += is && !was ? 1 : 0;
            was = is;
        }
        return turns;
    }
};

// Four resistors on 60 x 40 mm: two connections are open, and the trace of net C passes 0.2 mm from the pad R1.2.
bool faultyBoard(const Bench &bench) {
    const QJsonArray pins{QJsonObject{{u"number"_s, u"1"_s}}, QJsonObject{{u"number"_s, u"2"_s}}};
    bool made = bench.make(u"add_layout"_s, {{u"type"_s, u"milled"_s}, {u"width"_s, 60}, {u"height"_s, 40}});
    for (int i = 0; i < 4; ++i)
        made = made && bench.make(u"add_electronic_part"_s, {{u"library"_s, u"resistor"_s}, {u"prefix"_s, u"R"_s}, {u"value"_s, u"220 Ω"_s}, {u"pins"_s, pins}});
    const auto net = [&bench](const QString &name, const QStringList &of) {
        return bench.make(u"add_net"_s, {{u"name"_s, name}, {u"role"_s, u"signal"_s}, {u"pins"_s, QJsonArray::fromStringList(of)}});
    };
    return made && net(u"A"_s, {u"R1.2"_s, u"R2.2"_s}) && net(u"B"_s, {u"R1.1"_s, u"R2.1"_s}) && net(u"C"_s, {u"R3.1"_s, u"R4.1"_s}) &&
           bench.place(u"R1"_s, -0.48, 0) && bench.place(u"R2"_s, -0.48, -15) && bench.place(u"R3"_s, 15, -10) && bench.place(u"R4"_s, 15, 10) &&
           bench.change(u"add_trace"_s, {{u"layer"_s, u"bottom"_s},
                                          {u"points"_s, QJsonArray{QJsonArray{9.92, -10}, QJsonArray{6, -10}, QJsonArray{6, 10}, QJsonArray{9.92, 10}}},
                                          {u"width"_s, 0.6}});
}

// How high a body is in the view, in mm.
double heightOf(const Viewport &view, const QString &id) {
    const auto *body = view.bodies().find(id.toStdString());
    if (!body)
        return 0;
    const auto bounds = body->bounds;
    return bounds.high.z - bounds.low.z;
}

} // namespace

class ViewportBoardTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void drawTheHandheldBoard();
    void theRulesOnScreen();
    void checkAndEdit();
    void bendsLocksAndRoutes();
    void missingHeight();
    void refusalsOfferAFix();
    void drawATrace();
    void theToolsAndThePage();
    void holesAndAreas();
    void aJobForTheBoard();
};

VIEWPORT_INIT_TEST_CASE(ViewportBoardTest)

// TC-3 of R-ELEC-008.
void ViewportBoardTest::drawTheHandheldBoard() {
    const Bench bench;
    bench.window.tools().start(u"board"_s);
    auto *dialog = bench.mode().dialog();
    QVERIFY(dialog);
    QTest::mouseClick(dialog->findChild<QAbstractButton *>(u"boardDraw"_s), Qt::LeftButton);
    QTest::mouseClick(dialog->findChild<QAbstractButton *>(u"DLG-ELEC-01.E2"_s), Qt::LeftButton);
    QVERIFY(bench.ready());
    QVERIFY(bench.mode().isShown());
    QVERIFY(windowHasKeys(bench.window));

    // The size is typed while the rectangle is dragged.
    QTest::mousePress(&bench.paper(), Qt::LeftButton, {}, bench.at(0, 0));
    QTest::mouseMove(&bench.paper(), bench.at(20, 10));
    QTest::mouseMove(&bench.paper(), bench.at(40, 20));
    QCOMPARE(bench.in<QLineEdit>(u"boardWidth"_s)->text(), u"80"_s);
    QTest::keyClick(&bench.paper(), Qt::Key_2);
    auto *width = bench.in<QLineEdit>(u"boardWidth"_s);
    QCOMPARE(QApplication::focusWidget(), width);
    QTest::keyClicks(width, u"20"_s);
    QTest::keyClick(width, Qt::Key_Tab);
    auto *height = bench.in<QLineEdit>(u"boardHeight"_s);
    QCOMPARE(QApplication::focusWidget(), height);
    QTest::keyClicks(height, u"88"_s);
    QTest::keyClick(height, Qt::Key_Tab);
    auto *corner = bench.in<QLineEdit>(u"boardCorner"_s);
    QCOMPARE(QApplication::focusWidget(), corner);
    QTest::keyClicks(corner, u"22"_s);
    QTest::mouseRelease(&bench.paper(), Qt::LeftButton, {}, bench.at(40, 20));
    bench.click(u"boardOk"_s);
    QVERIFY(bench.ready());
    QVERIFY(bench.window.tools().active().isEmpty());
    QCOMPARE(bench.boards(), 1);
    QCOMPARE(bench.paper().board()[u"width"].toDouble(), 220.0);
    QCOMPARE(bench.paper().board()[u"height"].toDouble(), 88.0);
    QCOMPARE(bench.paper().board()[u"corner"].toDouble(), 22.0);
    QCOMPARE(bench.project.bodies().size(), 1);
    QCOMPARE(bench.project.parts().last().name, u"Board"_s);
    const auto *chip = bench.window.findChild<ProcessChip *>(u"processChip"_s);
    QVERIFY(chip);
    QCOMPARE(chip->text(), u"CNC"_s);

    // Select meets the height of Start.
    QVERIFY(bench.placeNew(u"tactile-button"_s, -30, 10) && bench.placeNew(u"tactile-button"_s, 0, 10) && bench.placeNew(u"raspberry-pi-zero-2-w"_s, 60, 0));
    QVERIFY(bench.ready());
    bench.paper().fit();
    const QPointF start(0, 10);
    QVERIFY(bench.change(u"place_on_board"_s, {{u"part"_s, u"S1"_s}, {u"x"_s, -30}, {u"y"_s, 14}}));
    QVERIFY(bench.ready());
    const double pixel = std::abs(bench.paper().toBoard({1, 0}).x() - bench.paper().toBoard({0, 0}).x());
    QVERIFY(pixel < 0.5);
    const auto from = bench.at(-30, 14);
    const auto close = bench.at(-30, start.y() + 0.3);
    QTest::mousePress(&bench.paper(), Qt::LeftButton, {}, from);
    QTest::mouseMove(&bench.paper(), (from + close) / 2);
    QTest::mouseMove(&bench.paper(), close);
    QVERIFY(bench.ready());
    const auto guides = bench.paper().preview()[u"guides"].toArray();
    QVERIFY(!guides.isEmpty());
    QVERIFY(bench.dashes({-105, 10}, {40, 10}, QColor(0xb0, 0x20, 0x90)) > 5);
    QTest::mouseRelease(&bench.paper(), Qt::LeftButton, {}, close);
    QVERIFY(bench.ready());
    QCOMPARE(bench.part(u"S1"_s)[u"y"].toDouble(), start.y());

    // The Pi goes to the other side.
    const auto designator = bench.paper().board()[u"parts"].toArray().last()[u"part"].toString();
    bench.clickAt(60, 0);
    QCOMPARE(bench.paper().selected(), designator);
    QCOMPARE(bench.in<QComboBox>(u"partSide"_s)->currentText(), u"Top"_s);
    QTest::keyClick(&bench.paper(), Qt::Key_F);
    QVERIFY(bench.ready());
    QCOMPARE(bench.in<QComboBox>(u"partSide"_s)->currentText(), u"Bottom"_s);
    QCOMPARE(bench.part(designator)[u"side"].toString(), u"bottom"_s);
    bench.paper().select({});
    const auto outline = bench.part(designator)[u"outline"].toArray();
    double left = 1e9, low = 1e9, high = -1e9;
    for (const auto &point : outline) {
        left = std::min(left, point[0].toDouble());
        low = std::min(low, point[1].toDouble());
        high = std::max(high, point[1].toDouble());
    }
    QVERIFY2(bench.dashes({left, low + 4}, {left, high - 4}, QColor(0x4a, 0x50, 0x58)) > 3,
             qPrintable(QString::number(bench.dashes({left, low + 4}, {left, high - 4}, QColor(0x4a, 0x50, 0x58)))));
}

// TC-3 of R-ELEC-009.
void ViewportBoardTest::theRulesOnScreen() {
    const Bench bench;
    QVERIFY(bench.make(u"add_layout"_s, {{u"type"_s, u"milled"_s}, {u"width"_s, 220}, {u"height"_s, 88}, {u"corner"_s, 22}}));
    QVERIFY(bench.open());
    const auto *from = bench.in<QLabel>(u"ruleFrom"_s);
    QCOMPARE(from->text(), u"Not checked against a bit"_s);
    bench.click(u"ruleChoose"_s);
    bench.in<QDoubleSpinBox>(u"bitAngle"_s)->setValue(30);
    bench.type(u"bitTip"_s, u"0.1"_s);
    bench.type(u"bitDepth"_s, u"0.1"_s);
    bench.click(u"bitUse"_s);
    QVERIFY(bench.ready());
    QCOMPARE(bench.in<QLineEdit>(u"ruleWidth"_s)->text(), u"0.6"_s);
    QCOMPARE(bench.in<QLineEdit>(u"ruleClearance"_s)->text(), u"0.4"_s);
    QCOMPARE(from->text(), u"From the 30° V-bit at 0.1 mm"_s);
    bench.type(u"ruleClearance"_s, u"0.3"_s);
    QVERIFY(bench.ready());
    QCOMPARE(bench.in<QLineEdit>(u"ruleClearance"_s)->text(), u"0.4"_s);
    QVERIFY2(bench.said().contains(u"0.4 mm"_s) && !bench.said().contains(u"below_bit_minimum"_s), qPrintable(bench.said()));
    QCOMPARE(bench.mode().page().findChild<QAbstractButton *>(u"boardFix1"_s)->text(), u"Use 0.4 mm"_s);
}

// TC-3 of R-ELEC-010.
void ViewportBoardTest::checkAndEdit() {
    const Bench bench;
    QVERIFY(faultyBoard(bench));
    QVERIFY(bench.open());
    bench.click(u"boardCheck"_s);
    QVERIFY(bench.ready());
    QCOMPARE(bench.checked(), u"1 error · 2 unrouted"_s);
    auto *rows = bench.in<QListWidget>(u"checkFindings"_s);
    QCOMPARE(rows->count(), 3);
    QVERIFY2(rows->item(0)->text().contains(u"0.2 mm"_s) && rows->item(0)->text().contains(u"0.4 mm"_s), qPrintable(rows->item(0)->text()));
    QTest::mouseClick(rows->viewport(), Qt::LeftButton, {}, rows->visualItemRect(rows->item(0)).center());
    settleLayout();
    const auto middle = bench.paper().toBoard(QPointF(bench.paper().rect().center()));
    QVERIFY2(QLineF(middle, {5.6, 0}).length() < 0.5, qPrintable(u"%1 %2"_s.arg(middle.x()).arg(middle.y())));
    QCOMPARE(bench.paper().selected(), u"trace-1"_s);
    QVERIFY(bench.said().contains(u"A"_s) && bench.said().contains(u"C"_s));

    bench.paper().fit();
    bench.drag({6, 5}, {7, 5});
    bench.window.tools().start(u"design_check"_s);
    QVERIFY(bench.window.tools().active().isEmpty());
    QVERIFY(bench.ready());
    QCOMPARE(bench.paper().trace(u"trace-1"_s)[u"points"][1][0].toDouble(), 7.0);
    QCOMPARE(bench.checked(), u"0 errors · 2 unrouted"_s);
    bench.project.undo();
    QVERIFY(bench.ready());
    QCOMPARE(bench.checked(), u"1 error · 2 unrouted"_s);
}

// R-ELEC-010 C2 and C8: each edit is one step to undo.
void ViewportBoardTest::bendsLocksAndRoutes() {
    const Bench bench;
    QVERIFY(faultyBoard(bench));
    QVERIFY(bench.open());
    const auto trace = [&bench] { return bench.paper().trace(u"trace-1"_s); };
    QVERIFY(trace()[u"locked"].toBool());
    QTest::mouseDClick(&bench.paper(), Qt::LeftButton, {}, bench.at(6, 5));
    QTest::mouseRelease(&bench.paper(), Qt::LeftButton, {}, bench.at(6, 5));
    QVERIFY(bench.ready());
    QCOMPARE(trace()[u"points"].toArray().size(), 5);
    bench.project.undo();
    QVERIFY(bench.ready());
    QCOMPARE(trace()[u"points"].toArray().size(), 4);

    bench.clickAt(6, 5);
    QCOMPARE(bench.in<QLabel>(u"traceNet"_s)->text(), u"Trace · C"_s);
    bench.click(u"traceLock"_s);
    QVERIFY(bench.ready());
    QVERIFY(!trace()[u"locked"].toBool());
    bench.type(u"traceWidth"_s, u"0.8"_s);
    QVERIFY(bench.ready());
    QCOMPARE(trace()[u"width"].toDouble(), 0.8);

    bench.clickAt(6, 5, Qt::RightButton);
    auto *menu = bench.mode().page().findChild<QMenu *>(u"boardMenu"_s);
    QVERIFY(menu);
    QCOMPARE(menu->actions().first()->text(), u"Delete and re-route C"_s);
    menu->actions().first()->trigger();
    menu->close();
    QVERIFY(bench.ready());
    QVERIFY(trace().isEmpty());
    QCOMPARE(bench.window.tools().active(), u"route"_s);
    QCOMPARE(bench.paper().board()[u"airwires"].toArray().size(), 3);
    bench.project.undo();
    QVERIFY(bench.ready());
    QVERIFY(!trace().isEmpty());
}

// TC-3 of R-ELEC-011.
void ViewportBoardTest::missingHeight() {
    const Bench bench;
    QVERIFY(bench.make(u"add_layout"_s, {{u"type"_s, u"milled"_s}, {u"width"_s, 80}, {u"height"_s, 60}}));
    QVERIFY(bench.placeNew(u"raspberry-pi-pico"_s, 0, 0));
    QVERIFY(bench.open());
    bench.click(u"SCR-ELEC-02.E16"_s);
    QVERIFY(bench.ready());
    QVERIFY(!bench.mode().isShown());
    const auto *words = bench.in<QLabel>(u"heightsWords"_s);
    QVERIFY(words->isVisible());
    QVERIFY2(words->text().contains(u"U1"_s), qPrintable(words->text()));
    QVERIFY(!bench.in<QWidget>(u"SCR-ELEC-02.E2"_s)->isVisible());
    const auto height = [&bench] {
        for (const auto &body : bench.window.findChild<BodyProcesses *>()->all())
            if (body.name.contains(u"U1"_s))
                return heightOf(bench.window.viewport(), body.id);
        return 0.0;
    };
    QVERIFY2(std::abs(height() - 1) < 1e-4, qPrintable(QString::number(height())));
    bench.type(u"height-U1"_s, u"8"_s);
    QVERIFY(bench.ready());
    QVERIFY2(std::abs(height() - 8) < 1e-4, qPrintable(QString::number(height())));
    QVERIFY(!bench.panel().isVisible());
}

// UXR-ELEC-003 C1 and C2: a sentence without a code, and a fix beside it.
void ViewportBoardTest::refusalsOfferAFix() {
    const Bench bench;
    QVERIFY(bench.make(u"add_layout"_s, {{u"type"_s, u"milled"_s}, {u"width"_s, 60}, {u"height"_s, 40}, {u"copper"_s, 1}}));
    QVERIFY(bench.open());
    QCOMPARE(bench.paper().copperLayers(), 1);
    QTest::keyClick(&bench.paper(), Qt::Key_X);
    settleLayout();
    if (bench.said().isEmpty())
        bench.click(u"layerTop"_s);
    QVERIFY2(bench.said().contains(u"bottom only"_s), qPrintable(bench.said()));
    QCOMPARE(bench.mode().page().findChild<QAbstractButton *>(u"boardFix1"_s)->text(), u"Use 2 layers"_s);
    bench.click(u"boardFix1"_s);
    QVERIFY(bench.ready());
    QCOMPARE(bench.paper().copperLayers(), 2);
    QVERIFY(bench.said().isEmpty());
}

// SCR-ELEC-02.I4: a trace from pad to pad, with a bend; an unconnected pin asks first (A-ELEC-1 K2).
void ViewportBoardTest::drawATrace() {
    const Bench bench;
    QVERIFY(faultyBoard(bench));
    QVERIFY(bench.open());
    bench.window.tools().start(u"route"_s);
    settleLayout();
    const auto traces = [&bench] { return bench.paper().board()[u"traces"].toArray().size(); };
    // B: R1.1 to R2.1, straight down on the left.
    bench.clickAt(-5.56, 0);
    QVERIFY(bench.paper().isRouting());
    bench.clickAt(-8, -3);
    bench.clickAt(-8, -12);
    bench.clickAt(-5.56, -15);
    QVERIFY(!bench.paper().isRouting());
    QCOMPARE(traces(), 2);
    QCOMPARE(bench.window.tools().active(), u"route"_s);
    QCOMPARE(bench.paper().board()[u"open"].toInt(), 1);

    // R3.2 and R4.2 are in no net together.
    bench.clickAt(20.08, -10);
    bench.clickAt(20.08, 10);
    QVERIFY(bench.paper().isRouting());
    QVERIFY2(bench.said().contains(u"not connected"_s), qPrintable(bench.said()));
    QCOMPARE(traces(), 2);
    QCOMPARE(bench.mode().page().findChild<QAbstractButton *>(u"boardFix1"_s)->text(), u"Connect and finish"_s);
    bench.click(u"boardFix1"_s);
    QVERIFY(bench.ready());
    QCOMPARE(traces(), 3);

    // Esc gives up the trace first, then the tool.
    bench.clickAt(4.6, 0);
    QVERIFY(bench.paper().isRouting());
    QTest::keyClick(&bench.paper(), Qt::Key_Escape);
    settleLayout();
    QVERIFY(!bench.paper().isRouting());
    QCOMPARE(bench.window.tools().active(), u"route"_s);
    QTest::keyClick(&bench.paper(), Qt::Key_Escape);
    settleLayout();
    QVERIFY(bench.window.tools().active().isEmpty());
    QVERIFY(bench.mode().isShown());

    // A trace that crosses C on the way is refused with the reason, and one bend back repairs it.
    bench.window.tools().start(u"route"_s);
    bench.clickAt(4.6, 0);
    bench.clickAt(9.92, -10);
    QVERIFY(bench.paper().isRouting());
    QVERIFY(!bench.said().isEmpty());
    QCOMPARE(traces(), 3);
}

// Without a board the tools ask for one; another tool of the model closes the drawing, and the step of the board opens it again.
void ViewportBoardTest::theToolsAndThePage() {
    const Bench bench;
    bench.window.tools().start(u"route"_s);
    QVERIFY(bench.mode().dialog());
    QCOMPARE(bench.mode().dialog()->findChild<QLabel *>(u"boardWhy"_s)->text(), u"Parts go on a board. Pick how you want to make the board."_s);
    bench.mode().dialog()->reject();
    settleLayout();
    QVERIFY(bench.window.tools().active().isEmpty());
    QVERIFY(!bench.mode().isShown());

    bench.window.tools().start(u"place_part"_s);
    QTest::mouseClick(bench.mode().dialog()->findChild<QAbstractButton *>(u"boardDraw"_s), Qt::LeftButton);
    QTest::mouseClick(bench.mode().dialog()->findChild<QAbstractButton *>(u"DLG-ELEC-01.E2"_s), Qt::LeftButton);
    settleLayout();
    QCOMPARE(bench.window.tools().active(), u"board"_s);
    QVERIFY(bench.mode().isShown());
    bench.click(u"boardCancel"_s);
    QVERIFY(bench.window.tools().active().isEmpty());
    QVERIFY(!bench.mode().isShown());
    QCOMPARE(bench.boards(), 0);

    QVERIFY(bench.make(u"add_layout"_s, {{u"type"_s, u"milled"_s}, {u"width"_s, 60}, {u"height"_s, 40}}));
    QVERIFY(bench.ready());
    QString step;
    for (const auto &part : bench.project.parts())
        for (const auto &feature : part.features)
            if (feature.type == "board"_L1)
                step = feature.id;
    QVERIFY(!step.isEmpty());
    bench.window.findChild<StepEdit *>()->edit(step);
    QVERIFY(bench.ready());
    QVERIFY(bench.mode().isShown());
    QCOMPARE(bench.mode().layout(), u"layout-1"_s);

    // A part from the library hangs at the pointer until a click.
    QVERIFY(bench.rail().isTaken({.part = u"led-red"_s, .size = {}, .mode = {}, .settings = {}}));
    QVERIFY(bench.paper().isHolding());
    bench.clickAt(10, 5);
    QVERIFY(!bench.paper().isHolding());
    QCOMPARE(bench.part(u"D1"_s)[u"x"].toDouble(), 10.0);

    bench.window.tools().start(u"sketch"_s);
    settleLayout();
    QVERIFY(!bench.mode().isShown());
    bench.window.tools().endActive();
    settleLayout();
    QVERIFY(!bench.rail().isTaken({.part = u"led-red"_s, .size = {}, .mode = {}, .settings = {}}));

    // Undone to before the board: nothing is left to show.
    QVERIFY(bench.open());
    bench.project.undo();
    bench.project.undo();
    QVERIFY(bench.ready());
    QCOMPARE(bench.boards(), 0);
    QVERIFY(!bench.mode().isShown());
}

void ViewportBoardTest::holesAndAreas() {
    const Bench bench;
    QVERIFY(bench.make(u"add_layout"_s, {{u"type"_s, u"milled"_s}, {u"width"_s, 60}, {u"height"_s, 40}}));
    QVERIFY(bench.open());
    bench.click(u"boardAddHole"_s);
    bench.clickAt(-20, 10);
    QCOMPARE(bench.paper().board()[u"holes"].toArray().size(), 1);
    QCOMPARE(bench.paper().board()[u"holes"][0][u"diameter"].toDouble(), 3.2);
    bench.window.tools().start(u"place_part"_s);
    bench.window.tools().endActive();
    bench.clickAt(-20, 10);
    QCOMPARE(bench.paper().selected(), u"drill-1"_s);
    bench.type(u"holeDiameter"_s, u"4"_s);
    QVERIFY(bench.ready());
    QCOMPARE(bench.paper().board()[u"holes"][0][u"diameter"].toDouble(), 4.0);
    bench.paper().select({});
    bench.click(u"boardAddArea"_s);
    bench.drag({5, 5}, {15, 12});
    QCOMPARE(bench.paper().board()[u"keep_outs"].toArray().size(), 1);
}

// A drawn board as the part of a machining job, set up straight from its page (R-CAM-001 C1, R-CAM-002 C2).
void ViewportBoardTest::aJobForTheBoard() {
    const Bench bench;
    QVERIFY(faultyBoard(bench));
    QVERIFY(bench.open());
    auto &cam = *bench.window.findChild<CamMode *>();
    const auto read = [&] { return bench.ready() && QTest::qWaitFor([&] { return !cam.isReading() && !cam.machines().isReading(); }, 30000); };
    const auto job = [&] { return QJsonDocument::fromJson(bench.project.query(u"jobs"_s, "{}").value_or("{}")).object()[u"jobs"][0].toObject(); };

    bench.window.tools().start(u"job_setup"_s);
    QVERIFY(read());
    QVERIFY(!bench.mode().isShown());
    QVERIFY(cam.panel().isVisible());
    const auto *body = cam.panel().findChild<QComboBox *>(u"jobBody"_s);
    QCOMPARE(body->currentData().toString(), u"board-1"_s); // the board first, then the resistors on it
    QCOMPARE(body->count(), 5);
    QCOMPARE(cam.panel().findChild<QLabel *>(u"jobProblem"_s)->text(), QString());
    const auto size = cam.panel().findChild<QLabel *>(u"DLG-CAM-01.E3"_s)->text();
    QVERIFY2(size.startsWith(u"Blank 80 × 60 mm, 1.6 mm thick ✓"_s), qPrintable(size));
    QTest::mouseClick(cam.panel().findChild<QAbstractButton *>(u"jobOk"_s), Qt::LeftButton);
    QVERIFY(read());
    QCOMPARE(job()[u"body"].toString(), u"board-1"_s);

    // A trace is not cut by a job yet, so it does not make one out of date.
    const auto key = job()[u"key"].toString();
    QVERIFY(!key.isEmpty());
    QVERIFY(bench.change(u"change_trace"_s, {{u"trace"_s, u"trace-1"_s}, {u"width"_s, 0.7}}));
    QVERIFY(read());
    QCOMPARE(job()[u"key"].toString(), key);

    QVERIFY(bench.window.findChild<CamBar *>()->isVisible());
    QVERIFY(bench.open());
    QVERIFY(!bench.window.findChild<CamBar *>()->isVisible());
}

QTEST_MAIN(ViewportBoardTest)
#include "viewport_board_test.moc"
