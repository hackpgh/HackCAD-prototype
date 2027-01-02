// The three views of one circuit in the window: the switcher, two views side by side, and what is chosen in one lit in all of them
// (R-ELEC-014 TC-2, UXR-ELEC-001), and the schematic, in which nothing can be changed (R-ELEC-015 TC-3); SCR-ELEC-03.
#include "add_board_dialog.h"
#include "board_drawing.h"
#include "circuit_panel.h"
#include "circuit_views.h"
#include "interface_scale.h"
#include "proto_bench.h"
#include "schematic_paper.h"

#include <QAbstractButton>
#include <QComboBox>
#include <QFile>
#include <QJsonDocument>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QTemporaryDir>
#include <QTimer>
#include <QTreeWidget>

#include <algorithm>
#include <cstdlib>
#include <functional>
#include <memory>
#include <utility>

namespace {

using namespace Qt::StringLiterals;
using proto_bench::ProtoBench;
using proto_bench::treeRow;

struct ViewsBench : ProtoBench {
    SchematicPaper &drawing() const { return mode().page().views().schematic(); }
    BoardPaper &looked() const { return mode().page().views().looked(); }
    const CircuitPanel &words() const { return *window.findChild<CircuitPanel *>(); }

    /** Clicks the button of this name that can be seen. */
    QAbstractButton *button(const QString &name) const {
        const auto all = mode().page().findChildren<QAbstractButton *>(name);
        const auto found = std::ranges::find_if(all, [](const auto *one) { return one->isVisible(); });
        return found == all.end() ? nullptr : *found;
    }
    void press(const QString &name) const {
        auto *wanted = button(name);
        QVERIFY2(wanted, qPrintable(name));
        QTest::mouseClick(wanted, Qt::LeftButton);
        [this] { QVERIFY(ready()); }();
    }
    QString textOn(const QString &name) const {
        const auto *wanted = button(name);
        return wanted ? wanted->text() : QString();
    }
    /** Chooses what stands beside the first view, in the menu of Split. */
    void split(const QString &name) const {
        auto *action = mode().page().findChild<QAction *>(name);
        QVERIFY2(action && action->isVisible(), qPrintable(name));
        action->trigger();
        [this] { QVERIFY(ready()); }();
    }
    /** What each view that can be seen is called, from the left. */
    QStringList views() const {
        QList<QLabel *> names;
        const auto all = mode().page().findChildren<QLabel *>(u"viewName"_s);
        for (auto *one : all)
            if (one->isVisible())
                names << one;
        std::ranges::sort(names, {}, [](const QLabel *one) { return one->mapToGlobal(QPoint()).x(); });
        QStringList result;
        for (const auto *one : std::as_const(names))
            result << one->text();
        return result;
    }
    void clickDrawing(const QPointF &at) const {
        QTest::mouseClick(&drawing(), Qt::LeftButton, {}, drawing().toWidget(at).toPoint());
        [this] { QVERIFY(ready()); }();
    }
    void clickSymbol(const QString &part) const {
        const auto body = found(u"parts", u"part", part)[u"body"].toArray();
        QVERIFY2(body.size() == 4, qPrintable(part));
        clickDrawing({(body[0].toDouble() + body[2].toDouble()) / 2, (body[1].toDouble() + body[3].toDouble()) / 2});
    }
    /** Clicks what the drawing shows of a net: its line, or else a label. */
    void clickNet(const QString &shown) const {
        const auto net = found(u"nets", u"shown", shown);
        if (const auto lines = net[u"lines"].toArray(); !lines.isEmpty()) {
            const auto from = lines[0][0].toArray(), to = lines[0][1].toArray();
            clickDrawing({(from[0].toDouble() + to[0].toDouble()) / 2, (from[1].toDouble() + to[1].toDouble()) / 2});
            return;
        }
        const auto box = net[u"labels"][0][u"box"].toArray();
        QVERIFY2(box.size() == 4, qPrintable(shown));
        clickDrawing({(box[0].toDouble() + box[2].toDouble()) / 2, (box[1].toDouble() + box[3].toDouble()) / 2});
    }
    QJsonObject found(QStringView list, QStringView field, const QString &wanted) const {
        const auto all = drawing().drawing()[list].toArray();
        for (const auto &one : all)
            if (one.toObject()[field].toString() == wanted)
                return one.toObject();
        return {};
    }
    /** The parts of the circuit that are selected in the model tree. */
    QStringList chosen() const {
        QStringList result;
        const auto rows = window.findChild<ModelTree *>()->findChild<QTreeWidget *>(u"parts"_s)->selectedItems();
        for (const auto *row : rows)
            if (row->parent() && row->parent()->text(0) == u"Netlist"_s)
                result << row->text(0);
        result.sort();
        return result;
    }
    QString hint() const { return mode().hint().value_or(QString()); }
    QString netlist() const { return QString::fromUtf8(project.query(u"netlist"_s, "{}").value_or("")); }

    /** The boards with holes that the project has, by what the switcher of boards calls their kind. */
    QStringList layouts() const {
        QStringList result;
        const auto all = QJsonDocument::fromJson(netlist().toUtf8())[u"layouts"].toArray();
        for (const auto &one : all)
            result << one[u"type"].toString();
        return result;
    }
    /** The step of the grid that a symbol stands at. */
    QPoint stepOf(const QString &part) const {
        const auto at = found(u"parts", u"part", part)[u"at"].toArray();
        return {at[0].toInt(), at[1].toInt()};
    }
    /** Drags a symbol by steps of the grid, and lets go only when `drops`. */
    void drag(const QString &part, const QPoint &steps, bool drops = true) const {
        const auto body = found(u"parts", u"part", part)[u"body"].toArray();
        QVERIFY2(body.size() == 4, qPrintable(part));
        const QPointF from((body[0].toDouble() + body[2].toDouble()) / 2, (body[1].toDouble() + body[3].toDouble()) / 2);
        const auto start = drawing().toWidget(from).toPoint(), end = drawing().toWidget(from + QPointF(steps) * 10).toPoint();
        QTest::mousePress(&drawing(), Qt::LeftButton, {}, start);
        QTest::mouseMove(&drawing(), (start + end) / 2);
        QTest::mouseMove(&drawing(), end);
        if (!drops)
            return;
        QTest::mouseRelease(&drawing(), Qt::LeftButton, {}, end);
        [this] { QVERIFY(ready()); }();
    }
    /** Whether each connected pin of a part has an end of a line, a label or a dot of its net where it is. */
    bool isJoined(const QString &part) const {
        const auto pins = found(u"parts", u"part", part)[u"pins"].toArray();
        return std::ranges::all_of(pins, [this](const auto &pin) {
            const auto net = found(u"nets", u"id", pin[u"net"].toString());
            const auto lines = net[u"lines"].toArray();
            const auto labels = net[u"labels"].toArray();
            const auto at = pin[u"at"].toArray();
            return pin[u"net"].toString().isEmpty() || std::ranges::any_of(lines, [&at](const auto &line) { return line.toArray().first() == at || line.toArray().last() == at; }) ||
                   std::ranges::any_of(labels, [&at](const auto &label) { return label[u"strokes"][0][u"points"][0].toArray() == at; });
        });
    }

    /** A milled board, layout-2, with a trace between R3 and R4, which the circuit then no longer joins. */
    bool extraOnBoard() const {
        const auto on = [this](const QString &type, QJsonObject args) {
            args[u"layout"_s] = u"layout-2"_s;
            return board_bench::run(project, type, args);
        };
        const auto put = [this](const QString &hole, const QString &to) {
            return change(u"place_in_holes"_s, {{u"library"_s, u"resistor"_s}, {u"hole"_s, hole}, {u"to_hole"_s, to}});
        };
        const auto on_board = [&on](const QString &part, int y) { return on(u"place_on_board"_s, {{u"part"_s, part}, {u"x"_s, 0}, {u"y"_s, y}}); };
        if (!put(u"j22"_s, u"j26"_s) || !put(u"a16"_s, u"a20"_s) || !make(u"add_layout"_s, {{u"type"_s, u"milled"_s}, {u"width"_s, 80}, {u"height"_s, 50}}) || !on_board(u"R3"_s, 12) ||
            !on_board(u"R4"_s, -12) || !make(u"connect_pins"_s, {{u"from"_s, u"R3.1"_s}, {u"to"_s, u"R4.1"_s}}))
            return false;
        press(u"viewBoard"_s);
        const auto wires = paper().board()[u"airwires"].toArray();
        const auto open = std::ranges::find_if(wires, [](const auto &one) { return one[u"from"].toString().startsWith(u"R3"_s) || one[u"to"].toString().startsWith(u"R3"_s); });
        return open != wires.end() && on(u"add_trace"_s, {{u"layer"_s, u"bottom"_s}, {u"width"_s, 0.6}, {u"points"_s, QJsonArray{(*open)[u"start"], (*open)[u"end"]}}}) &&
               change(u"remove_connection"_s, {{u"from"_s, u"R3.1"_s}, {u"to"_s, u"R4.1"_s}}) && ready();
    }
};

/** How many points of a picture have nearly this colour. */
int near_colour(const QImage &image, const QColor &colour) {
    int count = 0;
    for (int y = 0; y < image.height(); ++y)
        for (int x = 0; x < image.width(); ++x) {
            const auto one = image.pixelColor(x, y);
            count += std::abs(one.red() - colour.red()) + std::abs(one.green() - colour.green()) + std::abs(one.blue() - colour.blue()) < 40 ? 1 : 0;
        }
    return count;
}

} // namespace

class ViewportCircuitViewsTest : public QObject {
    Q_OBJECT

private slots:
    void aPartIsLitInEveryView();
    void aNetIsLitOnBothSides();
    void aConnectionThatIsTooMuchIsNamed();
    void aViewWithoutABoardOffersOne();
    void theSchematicIsReadOnly();
    void theBreadboardIsMadeOnceAndKept();
    void aProtoBoardLeadsToABreadboard();
    void whatTakesLongCanBeStopped();
    void aPartWithoutLegsIsNamed();
    void aSymbolIsDraggedAndTurned();
    void theStyleOfTheSymbolsIsKept();
    void tidyLayoutAsksFirst();
    void aPartOfTheModelIsLit();
    void twoBoardsSideBySide();
    void tabGoesThroughTheParts();
    void anOpenBoardThatGoesLeavesTheOthers();
    void aToolBringsItsBoardBack();
    void aLowPageHasRoomForTheDrawing();
};

// R-ELEC-014 TC-2, the switcher and one part; UXR-ELEC-001 C1, C2
void ViewportCircuitViewsTest::aPartIsLitInEveryView() {
    const ViewsBench bench;
    QVERIFY(bench.nightLight());
    QCOMPARE(bench.views(), QStringList{u"Breadboard"_s});
    bench.press(u"viewSchematic"_s);
    QCOMPARE(bench.views(), QStringList{u"Schematic"_s});
    QVERIFY(!bench.panel().isVisible());
    QVERIFY(bench.words().isVisible());
    QCOMPARE(bench.mode().name().value_or(QString()), u"Schematic"_s);
    bench.clickSymbol(u"R1"_s);
    QCOMPARE(bench.mode().mark().part, u"R1"_s);
    QCOMPARE(bench.chosen(), QStringList{u"R1"_s});
    QCOMPARE(bench.drawing().litParts(), QStringList{u"R1"_s});
    QVERIFY2(bench.words().told().contains(u"Pin 1: net D9"_s), qPrintable(bench.words().told().join(u'|')));

    bench.press(u"viewBreadboard"_s);
    QCOMPARE(bench.views(), QStringList{u"Breadboard"_s});
    QCOMPARE(bench.paper().litParts(), QStringList{u"R1"_s});
    QCOMPARE(bench.paper().selected(), u"R1"_s);
    QVERIFY2(bench.words().told().contains(u"Breadboard: b18, b22"_s), qPrintable(bench.words().told().join(u'|')));

    // The other way, from the board and from the tree, and gone with Esc.
    const auto hole = bench.hole(u"c25"_s);
    bench.clickAt(hole.x(), hole.y());
    QCOMPARE(bench.chosen(), QStringList{u"D1"_s});
    auto *netlist = treeRow(bench, u"Netlist"_s);
    QVERIFY(netlist);
    netlist->treeWidget()->setCurrentItem(netlist->child(0));
    QCOMPARE(bench.mode().mark().part, netlist->child(0)->text(0));
    QCOMPARE(bench.paper().litParts(), QStringList{netlist->child(0)->text(0)});
    QTest::keyClick(&bench.paper(), Qt::Key_Escape);
    QVERIFY(bench.mode().mark().isEmpty());
    QVERIFY(bench.chosen().isEmpty());
    QVERIFY(bench.paper().litParts().isEmpty());
}

// R-ELEC-014 TC-2, a net in two views
void ViewportCircuitViewsTest::aNetIsLitOnBothSides() {
    const ViewsBench bench;
    QVERIFY(bench.nightLight());
    bench.press(u"viewSchematic"_s);
    bench.split(u"splitBreadboard"_s);
    QCOMPARE(bench.views(), (QStringList{u"Schematic"_s, u"Breadboard"_s}));
    const QStringList ground{u"D1"_s, u"R2"_s, u"S1"_s, u"U1"_s};
    const auto lit = [](QStringList parts) {
        parts.sort();
        return parts;
    };
    const auto before = bench.paper().grab().toImage();
    bench.clickNet(u"GND"_s);
    QCOMPARE(bench.mode().mark().net, u"net-6"_s);
    QCOMPARE(lit(bench.drawing().litParts()), ground);
    QCOMPARE(lit(bench.paper().litParts()), ground);
    QCOMPARE(bench.chosen(), ground);
    QVERIFY(bench.paper().grab().toImage() != before);

    // A hole of the breadboard lights the net that it is on, here D9 at the leg of R1; free holes of its strip mean the same.
    const auto hole = bench.hole(u"a18"_s);
    bench.clickAt(hole.x(), hole.y());
    QCOMPARE(lit(bench.drawing().litParts()), (QStringList{u"R1"_s, u"U1"_s}));
    QVERIFY(bench.drawing().isLit(bench.mode().mark().net));

    // The views stay in step when the project is changed: what is taken off the net goes out at once, without the net nothing is lit.
    QVERIFY(bench.change(u"remove_connection"_s, {{u"from"_s, u"U1.D9"_s}, {u"to"_s, u"R1.1"_s}}) && bench.ready());
    QCOMPARE(bench.drawing().litParts().size(), 1);
    QCOMPARE(lit(bench.drawing().litParts()), lit(bench.looked().isVisible() ? bench.looked().litParts() : bench.paper().litParts()));
    bench.project.undo();
    QVERIFY(bench.ready());
    QCOMPARE(lit(bench.drawing().litParts()), (QStringList{u"R1"_s, u"U1"_s}));
    for (int step = 0; step < 6; ++step) // back to before the net was made
        bench.project.undo();
    QVERIFY(bench.ready());
    QVERIFY(bench.mode().mark().isEmpty());
    QVERIFY(bench.drawing().litParts().isEmpty());
}

// R-ELEC-014 TC-2, copper that joins too much; C6
void ViewportCircuitViewsTest::aConnectionThatIsTooMuchIsNamed() {
    const ViewsBench bench;
    QVERIFY(bench.nightLight() && bench.extraOnBoard());
    QCOMPARE(bench.views(), QStringList{u"Board"_s});
    const auto extras = bench.paper().board()[u"extras"].toArray();
    QCOMPARE(extras.size(), 1);
    QVERIFY(BoardPaper::extraWords().contains(u"Extra connection"_s));
    const auto with = bench.paper().grab().toImage();
    QVERIFY(near_colour(with, board_drawing::WRONG) > 0);
}

// R-ELEC-014 TC-2, C7
void ViewportCircuitViewsTest::aViewWithoutABoardOffersOne() {
    const ViewsBench bench;
    QVERIFY(bench.nightLight());
    bench.press(u"viewBoard"_s);
    QCOMPARE(bench.views(), QStringList{u"Board"_s});
    QVERIFY(!bench.paper().isVisible());
    QCOMPARE(bench.hint(), u"Click Add board to make one"_s);
    bench.press(u"addBoard"_s);
    QVERIFY(bench.mode().dialog());
    bench.mode().dialog()->reject();
    QVERIFY(bench.ready());
    QVERIFY(bench.mode().isShown());
    QCOMPARE(bench.views(), QStringList{u"Board"_s});
    bench.press(u"viewBreadboard"_s);
    QVERIFY(bench.paper().isVisible());
}

// R-ELEC-045 TC-3
void ViewportCircuitViewsTest::theBreadboardIsMadeOnceAndKept() {
    const ViewsBench bench;
    QVERIFY(bench.nightLight());
    QVERIFY(bench.make(u"add_layout"_s, {{u"type"_s, u"milled"_s}, {u"width"_s, 80}, {u"height"_s, 50}}));
    QVERIFY(bench.make(u"delete_layout"_s, {{u"layout"_s, u"layout-1"_s}}) && bench.ready());
    QCOMPARE(bench.layouts(), QStringList{u"milled"_s});
    emit bench.window.findChild<ModelTree *>()->boardWanted(u"layout-2"_s);
    QVERIFY(bench.ready());
    bench.press(u"viewBoard"_s);
    bench.press(u"viewBreadboard"_s);
    QCOMPARE(bench.textOn(u"showAsBreadboard"_s), u"Show as breadboard"_s);
    QVERIFY(bench.hint().startsWith(u"Click Show as breadboard"_s));
    bench.press(u"showAsBreadboard"_s);
    QCOMPARE(bench.layouts(), (QStringList{u"milled"_s, u"breadboard-half"_s}));
    QVERIFY(bench.paper().isVisible());
    QCOMPARE(bench.paper().board()[u"parts"].toArray().size(), 6);
    QCOMPARE(bench.paper().board()[u"open"].toInt(), 0);
    QVERIFY2(bench.mode().page().said().contains(u"yours to change"_s), qPrintable(bench.mode().page().said()));
    QVERIFY(treeRow(bench, u"Half breadboard"_s) || treeRow(bench, u"Breadboard layout"_s));

    // A part is moved, another view is opened, and the breadboard again: it is the same one.
    const auto before = bench.holesOf(u"S1"_s);
    const auto hole = before.first();
    const auto numberAt = hole.indexOf(QRegularExpression(u"[0-9]"_s));
    const auto elsewhere = hole.left(numberAt) + QString::number(28);
    QVERIFY2(bench.make(u"place_in_holes"_s, {{u"layout"_s, bench.mode().layout()}, {u"part"_s, u"S1"_s}, {u"hole"_s, elsewhere}}) && bench.ready(), qPrintable(bench.project.problem()));
    const auto moved = bench.holesOf(u"S1"_s);
    QVERIFY(moved != before);
    bench.press(u"viewSchematic"_s);
    bench.press(u"viewBreadboard"_s);
    QCOMPARE(bench.holesOf(u"S1"_s), moved);
    QCOMPARE(bench.layouts().size(), 2);

    // Drawn again only after a question, in its place, and in one step back.
    bench.press(u"SCR-ELEC-01.E19"_s);
    QCOMPARE(bench.holesOf(u"S1"_s), moved);
    QCOMPARE(bench.mode().page().said(),
             u"Draw this breadboard again? The parts and wires on it are replaced, also those you placed or moved. Undo brings them back."_s);
    QCOMPARE((QStringList{bench.textOn(u"boardFix1"_s), bench.textOn(u"boardFix2"_s)}), (QStringList{u"Draw again"_s, u"Keep it"_s}));
    bench.press(u"boardFix2"_s);
    QCOMPARE(bench.mode().page().said(), QString());
    bench.press(u"SCR-ELEC-01.E19"_s);
    bench.press(u"boardFix1"_s);
    QCOMPARE(bench.holesOf(u"S1"_s), before);
    QCOMPARE(bench.layouts().size(), 2);
    bench.project.undo();
    QVERIFY(bench.ready());
    QCOMPARE(bench.holesOf(u"S1"_s), moved);
}

// SCR-ELEC-01 E19 over a board with holes that is no breadboard
void ViewportCircuitViewsTest::aProtoBoardLeadsToABreadboard() {
    const ViewsBench bench;
    QVERIFY(bench.nightLight());
    QVERIFY(bench.make(u"add_layout"_s, {{u"type"_s, u"perfboard"_s}, {u"columns"_s, 30}, {u"rows"_s, 18}}));
    QVERIFY(bench.make(u"delete_layout"_s, {{u"layout"_s, u"layout-1"_s}}) && bench.ready());
    emit bench.window.findChild<ModelTree *>()->boardWanted(u"layout-2"_s);
    QVERIFY(bench.ready());
    QCOMPARE(bench.textOn(u"SCR-ELEC-01.E19"_s), u"Show as breadboard"_s);
    bench.press(u"SCR-ELEC-01.E19"_s);
    QCOMPARE(bench.layouts(), (QStringList{u"perfboard"_s, u"breadboard-half"_s}));
    QCOMPARE(bench.textOn(u"SCR-ELEC-01.E19"_s), u"Draw again…"_s);
}

// What is worked out beside the window ends with Stop and with Esc, and then nothing has changed
void ViewportCircuitViewsTest::whatTakesLongCanBeStopped() {
    const ViewsBench bench;
    QVERIFY(bench.nightLight() && bench.ready());
    bench.press(u"viewBreadboard"_s);
    auto *patience = bench.mode().findChild<QTimer *>(u"planPatience"_s);
    QVERIFY(patience);
    patience->setInterval(0); // says at once that it works
    const auto before = bench.holesOf(u"S1"_s);
    const auto stopsBy = [&bench](const std::function<void()> &stop) {
        bench.press(u"SCR-ELEC-01.E19"_s);
        QTest::mouseClick(bench.button(u"boardFix1"_s), Qt::LeftButton);
        QTRY_COMPARE(bench.mode().page().said(), u"Finding a place for every part and wire…"_s);
        QCOMPARE(bench.textOn(u"boardFix1"_s), u"Stop"_s);
        stop();
        QCOMPARE(bench.mode().page().said(), u"Stopped. Nothing has changed."_s);
        QVERIFY(bench.ready());
        QTest::qWait(300); // a result that comes late is not taken
        QCOMPARE(bench.mode().page().said(), u"Stopped. Nothing has changed."_s);
    };
    QVERIFY(bench.make(u"place_in_holes"_s, {{u"layout"_s, bench.mode().layout()}, {u"part"_s, u"S1"_s}, {u"hole"_s, before.first().left(1) + u"28"_s}}) && bench.ready());
    const auto moved = bench.holesOf(u"S1"_s);
    QVERIFY(moved != before);
    stopsBy([&bench] { QTest::mouseClick(bench.button(u"boardFix1"_s), Qt::LeftButton); });
    QCOMPARE(bench.holesOf(u"S1"_s), moved);
    stopsBy([&bench] { QTest::keyClick(&bench.paper(), Qt::Key_Escape); });
    QCOMPARE(bench.holesOf(u"S1"_s), moved);
}

// R-ELEC-045 TC-2, C4 in the window
void ViewportCircuitViewsTest::aPartWithoutLegsIsNamed() {
    const ViewsBench bench;
    QVERIFY(bench.nightLight());
    const QJsonArray pins{QJsonObject{{u"number"_s, u"A4"_s}, {u"name"_s, u"VBUS"_s}}};
    QVERIFY(bench.make(u"add_electronic_part"_s, {{u"library"_s, u"usb-c-power"_s}, {u"prefix"_s, u"J"_s}, {u"value"_s, u""_s}, {u"pins"_s, pins}}));
    QVERIFY(bench.make(u"delete_layout"_s, {{u"layout"_s, u"layout-1"_s}}) && bench.ready());
    bench.window.tools().start(u"route"_s);
    if (bench.mode().dialog())
        bench.mode().dialog()->reject();
    QVERIFY(bench.make(u"add_layout"_s, {{u"type"_s, u"milled"_s}, {u"width"_s, 80}, {u"height"_s, 50}}) && bench.ready());
    emit bench.window.findChild<ModelTree *>()->boardWanted(u"layout-2"_s);
    bench.press(u"viewBreadboard"_s);
    bench.press(u"showAsBreadboard"_s);
    QVERIFY2(bench.mode().page().said().contains(u"J1 is not shown"_s), qPrintable(bench.mode().page().said()));
    const auto *list = bench.window.findChild<QListWidget *>(u"SCR-ELEC-01.E20"_s);
    QVERIFY(list && list->isVisible());
    QCOMPARE(list->count(), 1);
    QCOMPARE(list->item(0)->text(), u"J1 is soldered onto the surface of a board and has no legs for holes."_s);
    bench.press(u"viewBoard"_s);
    QVERIFY(!list->isVisible());
}

// R-ELEC-046 TC-3, C4
void ViewportCircuitViewsTest::aSymbolIsDraggedAndTurned() {
    const ViewsBench bench;
    QVERIFY(bench.nightLight());
    bench.press(u"viewSchematic"_s);
    const auto circuit = bench.netlist();
    const auto before = bench.stepOf(u"R1"_s), other = bench.stepOf(u"D1"_s);
    QVERIFY(bench.isJoined(u"R1"_s));
    bench.drag(u"R1"_s, {4, -9});
    QVERIFY2(bench.stepOf(u"R1"_s) == before + QPoint(4, -9), qPrintable(bench.mode().page().said()));
    QVERIFY(bench.isJoined(u"R1"_s));
    QCOMPARE(bench.stepOf(u"D1"_s), other);
    QCOMPARE(bench.netlist(), circuit);

    // The keys do the same.
    QTest::keyClick(&bench.drawing(), Qt::Key_Up);
    QVERIFY(bench.ready());
    QCOMPARE(bench.stepOf(u"R1"_s), before + QPoint(4, -10));
    const auto turn = bench.found(u"parts", u"part", u"R1"_s)[u"turn"].toInt();
    QTest::keyClick(&bench.drawing(), Qt::Key_R);
    QVERIFY(bench.ready());
    QVERIFY2(bench.found(u"parts", u"part", u"R1"_s)[u"turn"].toInt() != turn, qPrintable(bench.mode().page().said()));
    QVERIFY(bench.isJoined(u"R1"_s));
    bench.project.undo();
    bench.project.undo();
    QVERIFY(bench.ready());
    QCOMPARE(bench.stepOf(u"R1"_s), before + QPoint(4, -9));

    // Where no room is it goes back, and the page says why; Esc lets go of a symbol that is held.
    const auto to = bench.stepOf(u"U1"_s) - bench.stepOf(u"R1"_s);
    bench.drag(u"R1"_s, to);
    QCOMPARE(bench.stepOf(u"R1"_s), before + QPoint(4, -9));
    QVERIFY(!bench.mode().page().said().isEmpty());
    bench.drag(u"R1"_s, {6, 0}, false);
    QVERIFY(bench.drawing().isMoving());
    QTest::keyClick(&bench.drawing(), Qt::Key_Escape);
    QVERIFY(!bench.drawing().isMoving());
    QTest::mouseRelease(&bench.drawing(), Qt::LeftButton);
    QVERIFY(bench.ready());
    QCOMPARE(bench.stepOf(u"R1"_s), before + QPoint(4, -9));
}

// R-ELEC-046 TC-3, C5, C6
void ViewportCircuitViewsTest::theStyleOfTheSymbolsIsKept() {
    const ViewsBench bench;
    QVERIFY(bench.nightLight());
    bench.press(u"viewSchematic"_s);
    auto *style = bench.mode().page().findChild<QComboBox *>(u"SCR-ELEC-03.E4"_s);
    QVERIFY(style && style->isVisible());
    QCOMPARE(style->currentText(), u"ANSI"_s);
    const auto zigzag = bench.found(u"parts", u"part", u"R1"_s)[u"strokes"].toArray();
    bench.drag(u"R1"_s, {4, -9});
    const auto place = bench.stepOf(u"R1"_s);
    style->setCurrentIndex(style->findText(u"IEC"_s));
    emit style->activated(style->currentIndex());
    QVERIFY(bench.ready());
    QCOMPARE(bench.drawing().drawing()[u"style"].toString(), u"iec"_s);
    QVERIFY(bench.found(u"parts", u"part", u"R1"_s)[u"strokes"].toArray() != zigzag);
    const QTemporaryDir folder;
    const auto path = folder.filePath(u"night-light.hackcad"_s);
    QVERIFY(bench.project.save(path) && bench.project.open(path) && bench.ready());
    emit bench.window.findChild<ModelTree *>()->schematicWanted();
    QVERIFY(bench.ready());
    QCOMPARE(style->currentText(), u"IEC"_s);
    QCOMPARE(bench.stepOf(u"R1"_s), place);
}

// R-ELEC-046 C7
void ViewportCircuitViewsTest::tidyLayoutAsksFirst() {
    const ViewsBench bench;
    QVERIFY(bench.nightLight());
    bench.press(u"viewSchematic"_s);
    const auto before = bench.stepOf(u"R1"_s);
    bench.drag(u"R1"_s, {4, -9});
    bench.press(u"SCR-ELEC-03.E5"_s);
    QCOMPARE(bench.mode().page().said(), u"This moves symbols you placed."_s);
    QCOMPARE((QStringList{bench.textOn(u"boardFix1"_s), bench.textOn(u"boardFix2"_s)}), (QStringList{u"Tidy layout"_s, u"Keep them"_s}));
    QCOMPARE(bench.stepOf(u"R1"_s), before + QPoint(4, -9));
    bench.press(u"boardFix2"_s);
    QCOMPARE(bench.stepOf(u"R1"_s), before + QPoint(4, -9));
    bench.press(u"SCR-ELEC-03.E5"_s);
    bench.press(u"boardFix1"_s);
    QCOMPARE(bench.stepOf(u"R1"_s), before);
    bench.project.undo();
    QVERIFY(bench.ready());
    QCOMPARE(bench.stepOf(u"R1"_s), before + QPoint(4, -9));
}

// UXR-ELEC-001 C1, from the 3D view
void ViewportCircuitViewsTest::aPartOfTheModelIsLit() {
    const ViewsBench bench;
    QVERIFY(bench.nightLight());
    QFile library(u"" HACKCAD_DATA "/library/lipo-battery.json"_s);
    QVERIFY(library.open(QIODevice::ReadOnly));
    const auto file = QString::fromUtf8(library.readAll());
    QVERIFY2(bench.make(u"insert_part"_s, {{u"file"_s, file}, {u"as"_s, u"part"_s}}) && bench.ready(), qPrintable(bench.project.problem()));
    QVERIFY(bench.net(u"MOTOR"_s, u"signal"_s, {}) && bench.ready()); // with the next change of the circuit the body becomes a part of it
    const auto parts = QJsonDocument::fromJson(bench.netlist().toUtf8())[u"parts"].toArray();
    const auto part = parts.last();
    QVERIFY(!part[u"body"].toString().isEmpty());
    bench.press(u"viewSchematic"_s);
    bench.window.selection().set({{.body = part[u"body"].toString().toStdString()}});
    QCOMPARE(bench.drawing().litParts(), QStringList{part[u"designator"].toString()});
}

// R-ELEC-015 TC-3
void ViewportCircuitViewsTest::theSchematicIsReadOnly() {
    const ViewsBench bench;
    QVERIFY(bench.nightLight());
    bench.press(u"viewSchematic"_s);
    const auto before = bench.netlist();
    auto &tools = bench.window.tools();
    tools.start(u"route"_s);
    QVERIFY(tools.active().isEmpty());
    QCOMPARE(bench.views(), QStringList{u"Schematic"_s});
    for (const auto *button : {"linkWire", "linkBridge", "linkCut"}) // the tools of the boards are not there at all
        QVERIFY(!bench.mode().page().findChild<QAbstractButton *>(QString::fromLatin1(button))->isVisible());

    const auto refusal = u"Read-only in this version. Change connections on the breadboard or board."_s;
    bench.clickNet(u"GND"_s);
    QVERIFY(!bench.mode().mark().isEmpty());
    QVERIFY(bench.hint() != refusal);
    QTest::keyClick(&bench.drawing(), Qt::Key_Delete);
    QVERIFY(bench.ready());
    QCOMPARE(bench.hint(), refusal);
    QCOMPARE(bench.netlist(), before);
    bench.clickSymbol(u"R1"_s);
    QVERIFY(bench.hint() != refusal);
    QTest::keyClick(&bench.drawing(), Qt::Key_W);
    QCOMPARE(bench.hint(), refusal);
    QCOMPARE(bench.netlist(), before);

    bench.press(u"viewBreadboard"_s); // where they can be changed again
    tools.start(u"route"_s);
    QCOMPARE(tools.active(), u"route"_s);
}

// R-ELEC-014 C1, C2; UXR-ELEC-001 C2
void ViewportCircuitViewsTest::twoBoardsSideBySide() {
    const ViewsBench bench;
    QVERIFY(bench.nightLight() && bench.extraOnBoard());
    bench.split(u"splitBreadboard"_s);
    QCOMPARE(bench.views(), (QStringList{u"Board"_s, u"Breadboard"_s}));
    QCOMPARE(bench.mode().layout(), u"layout-2"_s);
    QCOMPARE(bench.looked().board()[u"layout"].toString(), u"layout-1"_s);

    // What is clicked on the board that is only looked at is lit, and said to be missing on the other.
    const auto hole = bench.looked().sheet().named(u"c25"_s)->at;
    QTest::mouseClick(&bench.looked(), Qt::LeftButton, {}, bench.looked().toWidget(hole).toPoint());
    QCOMPARE(bench.mode().mark().part, u"D1"_s);
    QVERIFY(bench.words().isVisible());
    QVERIFY2(bench.words().told().contains(u"Board: D1 is not on this board"_s), qPrintable(bench.words().told().join(u'|')));
    const auto before = bench.netlist();
    QTest::keyClick(&bench.looked(), Qt::Key_Delete);
    QVERIFY(bench.ready());
    QCOMPARE(bench.netlist(), before);
    QCOMPARE(bench.looked().litParts(), QStringList{u"D1"_s});

    bench.press(u"editHere"_s); // changes which of them is edited, not where they stand
    QCOMPARE(bench.views(), (QStringList{u"Board"_s, u"Breadboard"_s}));
    QCOMPARE(bench.mode().layout(), u"layout-1"_s);
    QCOMPARE(bench.looked().board()[u"layout"].toString(), u"layout-2"_s);
    QCOMPARE(bench.mode().mark().part, u"D1"_s);

    bench.split(u"splitNone"_s);
    QCOMPARE(bench.views(), QStringList{u"Board"_s});
    QCOMPARE(bench.mode().layout(), u"layout-2"_s); // the board that was open last of its kind
}

// SCR-ELEC-03 A1
void ViewportCircuitViewsTest::tabGoesThroughTheParts() {
    const ViewsBench bench;
    QVERIFY(bench.nightLight());
    auto *netlist = treeRow(bench, u"Netlist"_s);
    QVERIFY(netlist);
    const auto open = std::unique_ptr<QMenu>(bench.window.findChild<ModelTree *>()->rowMenu(u"netlist"_s));
    QVERIFY(open);
    emit netlist->treeWidget()->itemDoubleClicked(netlist, 0); // SCR-ELEC-03 I1
    QVERIFY(QTest::qWaitFor([&] { return bench.views() == QStringList{u"Schematic"_s}; }));
    QVERIFY(bench.ready());
    bench.drawing().setFocus();
    const auto order = bench.drawing().drawing()[u"order"].toArray();
    QCOMPARE(order.size(), 6);
    for (const auto &part : order) {
        QTest::keyClick(&bench.drawing(), Qt::Key_Tab);
        QCOMPARE(bench.mode().mark().part, part.toString());
        QVERIFY2(bench.drawing().said().startsWith(part.toString()), qPrintable(bench.drawing().said()));
    }
    const auto words = bench.drawing().wordsOf(u"R1"_s);
    QVERIFY2(words.contains(u"D9"_s) && words.contains(u"LED_A"_s), qPrintable(words));
}

void ViewportCircuitViewsTest::anOpenBoardThatGoesLeavesTheOthers() {
    const ViewsBench bench;
    QVERIFY(bench.nightLight());
    bench.press(u"viewSchematic"_s);
    bench.split(u"splitBreadboard"_s);
    QVERIFY(bench.make(u"delete_layout"_s, {{u"layout"_s, u"layout-1"_s}}) && bench.ready());
    QCOMPARE(bench.views(), (QStringList{u"Schematic"_s, u"Breadboard"_s}));
    QVERIFY(!bench.paper().isVisible());
    bench.project.undo();
    QVERIFY(bench.ready());
    QCOMPARE(bench.views(), (QStringList{u"Schematic"_s, u"Breadboard"_s}));
    bench.press(u"viewSchematic"_s);
    QCOMPARE(bench.drawing().drawing()[u"parts"].toArray().size(), 6);
    bench.press(u"leaveSchematic"_s);
    QVERIFY(!bench.mode().isShown());
}

void ViewportCircuitViewsTest::aToolBringsItsBoardBack() {
    const ViewsBench bench;
    QVERIFY(bench.nightLight());
    bench.press(u"viewSchematic"_s);
    bench.window.tools().start(u"place_part"_s);
    QVERIFY(bench.ready());
    QCOMPARE(bench.views(), QStringList{u"Breadboard"_s});
    QCOMPARE(bench.window.tools().active(), u"place_part"_s);
}

// R-ELEC-014 C1: over the table of the pin map the view is low; the drawing ends inside it, and the words come back with the room
void ViewportCircuitViewsTest::aLowPageHasRoomForTheDrawing() {
    const ViewsBench bench;
    QVERIFY(bench.nightLight());
    auto &page = bench.mode().page();
    const auto full = page.size();
    QCOMPARE(bench.views(), QStringList{u"Breadboard"_s});
    page.resize(full.width(), scaled(170));
    QTRY_COMPARE(bench.views(), QStringList());
    const auto &paper = bench.paper();
    QTRY_VERIFY2(paper.mapTo(&page, paper.rect().bottomRight()).y() <= page.height(), qPrintable(QString::number(paper.height())));
    bench.split(u"splitSchematic"_s); // the names of two views always show
    QCOMPARE(bench.views().size(), 2);
    bench.split(u"splitNone"_s);
    page.resize(full);
    QTRY_COMPARE(bench.views(), QStringList{u"Breadboard"_s});
}

QTEST_MAIN(ViewportCircuitViewsTest)
#include "viewport_circuit_views_test.moc"
