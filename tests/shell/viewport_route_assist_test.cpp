// Route assist in the window: a net is chosen and gets its way, or words that say what is in the way (R-ELEC-012 TC-4), and the board that
// comes ready made, with the suggestion of KiCad for a large one (R-ELEC-013 TC-2); SCR-ELEC-02, DLG-ELEC-01, UXR-ELEC-003.
#include "add_board_dialog.h"
#include "assist_bench.h"
#include "status_block.h"

#include <QTimer>

#include <algorithm>

namespace {

using namespace Qt::StringLiterals;

struct ControllerBench : assist_bench::AssistBench {
    /** The controller board of the library, without its traces. */
    bool controller() const {
        if (!make(u"insert_board_template"_s, {{u"template"_s, u"game-controller"_s}}) || !openBoard())
            return false;
        QJsonArray items;
        for (const auto &name : {u"traces"_s, u"vias"_s}) {
            const auto all = list(name);
            for (const auto &one : all)
                items.append(one[u"id"]);
        }
        return change(u"delete_board_items"_s, {{u"items"_s, items}}) && ready();
    }
};

} // namespace

class ViewportRouteAssistTest : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void everyNetOfTheController();
    void whatIsInTheWay();
    void aSearchCanBeStopped();
    void aBoardThatChangedMeanwhile();
    void tidyRouting();
    void aReadyBoardFromTheDialog();
    void aLargeBoardSuggestsKicad();
};

VIEWPORT_INIT_TEST_CASE(ViewportRouteAssistTest)

// TC-4 of R-ELEC-012: net after net, each one step to undo.
void ViewportRouteAssistTest::everyNetOfTheController() {
    const ControllerBench bench;
    QVERIFY(bench.controller());
    QVERIFY(bench.open() > 22);
    QString last;
    int before = 0;
    while (bench.open() > 0) {
        last = bench.list(u"airwires"_s).first()[u"shown"].toString();
        before = bench.open();
        const int own = bench.open(last);
        QVERIFY2(bench.choose(last), qPrintable(last));
        QVERIFY(bench.assist().isVisible() && bench.assist().isEnabled());
        QCOMPARE(bench.assist().text(), u"Assist"_s);
        bench.click(u"routeAssist"_s);
        QVERIFY(bench.ready());
        QVERIFY2(bench.said().startsWith(last + u" is routed."_s), qPrintable(bench.said()));
        QCOMPARE(bench.open(), before - own);
        QVERIFY2(bench.checked().startsWith(u"0 errors"_s), qPrintable(bench.checked()));
        QVERIFY(!bench.assist().isEnabled());
        QCOMPARE(bench.assist().toolTip(), u"Every connection of this net is made"_s);
    }
    QVERIFY2(bench.checked().endsWith(u"0 errors · 0 unrouted"_s), qPrintable(bench.checked()));
    bench.project.undo();
    QVERIFY(bench.ready());
    QCOMPARE(bench.open(), before);
    QCOMPARE(bench.open(last), before);
}

// TC-4 of R-ELEC-012, UXR-ELEC-003: the words name the net, and the buttons help.
void ViewportRouteAssistTest::whatIsInTheWay() {
    const ControllerBench bench;
    QVERIFY(bench.walled());
    const auto before = bench.paper().board();
    QVERIFY(bench.choose(u"SDA"_s));
    bench.click(u"routeAssist"_s);
    QVERIFY(bench.ready());
    QCOMPARE(bench.said(), u"No room for SDA. GND is in the way."_s);
    QCOMPARE(bench.paper().board(), before);
    QCOMPARE(bench.fix(1), u"Unlock them and try again"_s);
    QCOMPARE(bench.fix(2), u"Use 2 layers"_s);
    const auto placeOf = [](const QWidget &widget) { return QRect(widget.mapToGlobal(QPoint()), widget.size()); };
    const auto &count = bench.window.findChild<StatusBlock *>()->pill();
    QVERIFY(count.isVisible()); // "1 to route", in the same corner
    QVERIFY(!placeOf(count).intersects(placeOf(*bench.mode().page().findChild<QAbstractButton *>(u"boardFix2"_s))));
    bench.click(u"boardFix2"_s);
    QVERIFY(bench.ready());
    bench.click(u"routeAssist"_s);
    QVERIFY(bench.ready());
    QCOMPARE(bench.said(), u"SDA is routed."_s);
    QCOMPARE(bench.checked(), u"0 errors · 0 unrouted"_s);
    QCOMPARE(bench.paper().trace(u"trace-1"_s), before[u"traces"][0].toObject());

    bench.project.undo(); // the trace, and then the second layer
    bench.project.undo();
    QVERIFY(bench.ready());
    QCOMPARE(bench.paper().board(), before);
    bench.click(u"routeAssist"_s);
    QVERIFY(bench.ready());
    bench.click(u"boardFix1"_s); // which looks again at once
    QVERIFY(bench.ready());
    QCOMPARE(bench.said(), u"SDA is routed. 1 trace of another net made room."_s);
    QCOMPARE(bench.checked(), u"0 errors · 0 unrouted"_s);
}

// C7: Stop, or Esc, and the board is as it was.
void ViewportRouteAssistTest::aSearchCanBeStopped() {
    const ControllerBench bench;
    QVERIFY(bench.controller());
    const auto before = bench.paper().board();
    QVERIFY(bench.choose(u"GND"_s));
    const auto beginLongSearch = [&bench] { // for the window it is one once the timer has run out
        QTest::mouseClick(&bench.assist(), Qt::LeftButton);
        QVERIFY(QMetaObject::invokeMethod(bench.mode().findChild<QTimer *>(u"assistPatience"_s), "timeout"));
    };
    beginLongSearch();
    QCOMPARE(bench.said(), u"Looking for a way for GND…"_s);
    QCOMPARE(bench.assist().text(), u"Stop"_s);
    QVERIFY(!bench.tidy().isEnabled());
    QTest::mouseClick(&bench.assist(), Qt::LeftButton);
    QCOMPARE(bench.said(), u"Stopped. The board is as it was."_s);
    QCOMPARE(bench.assist().text(), u"Assist"_s);
    QVERIFY(bench.ready());
    QCOMPARE(bench.paper().board(), before);

    beginLongSearch();
    QCOMPARE(bench.assist().text(), u"Stop"_s);
    QTest::keyClick(&bench.paper(), Qt::Key_Escape);
    QCOMPARE(bench.said(), u"Stopped. The board is as it was."_s);
    QVERIFY(bench.ready());
    QCOMPARE(bench.paper().board(), before);
}

void ViewportRouteAssistTest::aBoardThatChangedMeanwhile() {
    const ControllerBench bench;
    QVERIFY(bench.controller());
    QVERIFY(bench.choose(u"SDA"_s));
    const int before = bench.open();
    QTest::mouseClick(&bench.assist(), Qt::LeftButton);
    QVERIFY(bench.change(u"add_board_hole"_s, {{u"x"_s, 0}, {u"y"_s, 38}, {u"diameter"_s, 3}}));
    QVERIFY(bench.ready());
    QCOMPARE(bench.said(), u"The board changed while a way was looked for, so nothing was added."_s);
    QCOMPARE(bench.open(), before);
    QCOMPARE(bench.fix(1), u"Look again"_s);
    bench.click(u"boardFix1"_s);
    QVERIFY(bench.ready());
    QCOMPARE(bench.said(), u"SDA is routed."_s);
}

// SCR-ELEC-02.I6: a trace with a long way round gets shorter, one step to undo.
void ViewportRouteAssistTest::tidyRouting() {
    const ControllerBench bench;
    QVERIFY(bench.make(u"add_layout"_s, {{u"type"_s, u"milled"_s}, {u"width"_s, 60}, {u"height"_s, 40}}));
    QVERIFY(bench.placeNew(u"resistor"_s, -15, 0) && bench.placeNew(u"resistor"_s, 15, 0));
    QVERIFY(bench.make(u"connect_pins"_s, {{u"from"_s, u"R1.2"_s}, {u"to"_s, u"R2.1"_s}}) && bench.openBoard());
    QVERIFY(!bench.tidy().isEnabled());
    QCOMPARE(bench.tidy().toolTip(), u"There are no traces yet"_s);
    const auto wire = bench.list(u"airwires"_s).first();
    QVERIFY(bench.change(u"add_trace"_s, {{u"layer"_s, u"bottom"_s}, {u"width"_s, 0.6}, {u"points"_s, QJsonArray{wire[u"start"], QJsonArray{0, 15}, wire[u"end"]}}}));
    QVERIFY(bench.ready());
    QCOMPARE(bench.tidy().toolTip(), u"Every trace is locked. Unlock those that may move"_s); // as somebody drew it by hand
    QVERIFY(bench.change(u"lock_traces"_s, {{u"traces"_s, QJsonArray{u"trace-1"_s}}, {u"locked"_s, false}}) && bench.ready());
    QVERIFY(bench.tidy().isEnabled());
    const auto before = bench.paper().board();
    bench.click(u"boardTidy"_s);
    QVERIFY(bench.ready());
    QCOMPARE(bench.said(), u"The traces that are not locked are drawn again, and shorter."_s);
    QCOMPARE(bench.checked(), u"0 errors · 0 unrouted"_s);
    bench.click(u"boardTidy"_s);
    QVERIFY(bench.ready());
    QCOMPARE(bench.said(), u"The traces that are not locked cannot get shorter."_s);
    bench.project.undo();
    QVERIFY(bench.ready());
    QCOMPARE(bench.paper().board(), before);
}

// R-ELEC-013 C1 to C3: the card of the dialog makes the board, with nothing left to connect.
void ViewportRouteAssistTest::aReadyBoardFromTheDialog() {
    const ControllerBench bench;
    bench.window.tools().start(u"board"_s);
    auto *dialog = bench.mode().dialog();
    QVERIFY(dialog);
    QTest::mouseClick(dialog->findChild<QAbstractButton *>(u"boardController"_s), Qt::LeftButton);
    auto *add = dialog->findChild<QAbstractButton *>(u"DLG-ELEC-01.E2"_s);
    QCOMPARE(add->text(), u"Add board"_s);
    QTest::mouseClick(add, Qt::LeftButton);
    QVERIFY(bench.ready());
    QVERIFY(bench.mode().isShown());
    QCOMPARE(bench.boards(), 1);
    QCOMPARE(bench.paper().board()[u"width"].toDouble(), 220.0);
    QCOMPARE(bench.open(), 0);
    QVERIFY(!bench.panel().findChild<QWidget *>(u"boardStayHere"_s)->isVisible());
    bench.click(u"boardCheck"_s);
    QVERIFY(bench.ready());
    QCOMPARE(bench.checked(), u"0 errors · 0 unrouted"_s);
    bench.project.undo();
    QVERIFY(bench.ready());
    QCOMPARE(bench.boards(), 0);
}

// TC-2 of R-ELEC-013.
void ViewportRouteAssistTest::aLargeBoardSuggestsKicad() {
    const ControllerBench bench;
    QVERIFY(bench.make(u"add_layout"_s, {{u"type"_s, u"milled"_s}, {u"width"_s, 200}, {u"height"_s, 150}}));
    int parts = 0;
    const auto add = [&bench, &parts] {
        const auto next = [&bench, &parts] { return bench.placeNew(u"resistor"_s, -80 + 25 * (parts % 7), -60 + 12 * (parts / 7)); };
        const auto name = [&parts] { return u"R%1.%2"_s.arg(parts); };
        if (!next())
            return false;
        ++parts;
        return parts == 1 || (bench.make(u"connect_pins"_s, {{u"from"_s, u"R1.1"_s}, {u"to"_s, name().arg(1)}}) &&
                              (parts > 26 || bench.make(u"connect_pins"_s, {{u"from"_s, u"R1.2"_s}, {u"to"_s, name().arg(2)}})));
    };
    while (parts < 26)
        QVERIFY(add());
    QVERIFY(bench.openBoard());
    const auto suggested = [&bench] { return bench.in<QLabel>(u"kicadWords"_s)->isVisible(); };
    QCOMPARE(bench.open(), 50);
    QVERIFY(!suggested());
    QVERIFY(add() && bench.ready());
    QVERIFY(suggested());
    QCOMPARE(bench.in<QLabel>(u"kicadWords"_s)->text(), u"This board has 51 connections. KiCad is a better tool for it."_s);
    QCOMPARE(bench.in<QPushButton>(u"boardLinkKicad"_s)->text(), u"Link a KiCad file"_s);
    bool isAsked = false;
    bench.mode().setAskFile([&isAsked] {
        isAsked = true;
        return QString();
    });
    bench.click(u"boardLinkKicad"_s); // leads to the card of the dialog, and from there to the file
    QTRY_VERIFY(bench.mode().dialog());
    QVERIFY(bench.mode().dialog()->findChild<QAbstractButton *>(u"boardKicad"_s)->isChecked());
    bench.mode().dialog()->findChild<QPushButton *>(u"linkBrowse"_s)->click();
    QVERIFY(isAsked);
    bench.mode().dialog()->reject();
    QTRY_VERIFY(!bench.mode().dialog());
    bench.click(u"boardStayHere"_s);
    QVERIFY(bench.ready());
    QVERIFY(!suggested());
    for (int more = 0; more < 5; ++more)
        QVERIFY(add());
    QVERIFY(bench.ready());
    QVERIFY(!suggested());
    const auto path = bench.folder.filePath(u"large.hackcad"_s);
    QVERIFY(bench.project.save(path) && bench.project.open(path));
    QVERIFY(bench.openBoard());
    QCOMPARE(bench.open(), 56);
    QVERIFY(!suggested());
}

QTEST_MAIN(ViewportRouteAssistTest)
#include "viewport_route_assist_test.moc"
