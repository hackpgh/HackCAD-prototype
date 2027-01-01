// Route assist in the window: a net is chosen and gets its way, or words that say what is in the way (R-ELEC-012 TC-4), and the board that
// comes ready made, with the suggestion of KiCad for a large one (R-ELEC-013 TC-2); SCR-ELEC-02, DLG-ELEC-01, UXR-ELEC-003.
#include "add_board_dialog.h"
#include "board_bench.h"
#include "status_block.h"

#include <QPushButton>
#include <QTimer>

#include <algorithm>

namespace {

using namespace Qt::StringLiterals;

struct AssistBench : board_bench::Bench {
    QPushButton &assist() const { return *in<QPushButton>(u"routeAssist"_s); }
    QPushButton &tidy() const { return *in<QPushButton>(u"boardTidy"_s); }
    QString fix(int number) const {
        const auto *button = mode().page().findChild<QAbstractButton *>(u"boardFix%1"_s.arg(number));
        return button && button->isVisible() ? button->text() : QString();
    }
    QJsonArray list(const QString &name) const { return paper().board()[name].toArray(); }
    /** The connections without a trace whose ends are both on the board. */
    int open(const QString &net = {}) const {
        const auto wires = list(u"airwires"_s);
        return static_cast<int>(std::ranges::count_if(wires, [&net](const auto &wire) { return net.isEmpty() || wire[u"shown"].toString() == net; }));
    }
    bool openBoard() const { return Bench::open(); }
    /** Clicks the line of an open connection of this net, where no part is over it. */
    bool choose(const QString &net) const {
        const auto wires = list(u"airwires"_s);
        for (const auto &wire : wires) {
            if (wire[u"shown"].toString() != net)
                continue;
            const QPointF from(wire[u"start"][0].toDouble(), wire[u"start"][1].toDouble()), to(wire[u"end"][0].toDouble(), wire[u"end"][1].toDouble());
            for (int part = 1; part < 40; ++part) {
                const auto at = from + (to - from) * part / 40;
                clickAt(at.x(), at.y());
                if (in<QLabel>(u"traceNet"_s)->isVisible() && in<QLabel>(u"traceNet"_s)->text() == u"Net · "_s + net)
                    return true;
            }
        }
        return false;
    }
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
    /** Two pins of SDA on one copper layer, and between them a locked trace of GND from edge to edge. */
    bool walled() const {
        const QJsonArray pins{QJsonObject{{u"number"_s, u"1"_s}}, QJsonObject{{u"number"_s, u"2"_s}}};
        bool made = make(u"add_layout"_s, {{u"type"_s, u"milled"_s}, {u"width"_s, 60}, {u"height"_s, 13.2}, {u"copper"_s, 1}});
        for (int i = 0; i < 3; ++i)
            made = made && make(u"add_electronic_part"_s, {{u"library"_s, u"resistor"_s}, {u"prefix"_s, u"R"_s}, {u"value"_s, u"220 Ω"_s}, {u"pins"_s, pins}});
        const auto net = [this](const QString &name, const QStringList &of) {
            return make(u"add_net"_s, {{u"name"_s, name}, {u"role"_s, u"signal"_s}, {u"pins"_s, QJsonArray::fromStringList(of)}});
        };
        return made && net(u"SDA"_s, {u"R1.2"_s, u"R2.1"_s}) && net(u"GND"_s, {u"R3.1"_s, u"R3.2"_s}) && place(u"R1"_s, -20, 0) && place(u"R2"_s, 22, 0) && change(u"place_on_board"_s, {{u"part"_s, u"R3"_s}, {u"x"_s, 0}, {u"y"_s, 0}, {u"rotation"_s, 90}}) &&
               change(u"add_trace"_s, {{u"layer"_s, u"bottom"_s}, {u"width"_s, 0.6}, {u"points"_s, QJsonArray{QJsonArray{0, -5.08}, QJsonArray{0, 5.08}}}}) &&
                change(u"lock_traces"_s, {{u"traces"_s, QJsonArray{u"trace-1"_s}}, {u"locked"_s, true}}) && openBoard();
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
    const AssistBench bench;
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
    const AssistBench bench;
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
    const AssistBench bench;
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
    const AssistBench bench;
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
    const AssistBench bench;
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
    const AssistBench bench;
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
    const AssistBench bench;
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
