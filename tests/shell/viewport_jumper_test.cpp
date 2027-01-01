// Jumpers in the window: an open connection becomes one with a key, and a trace again, by the button, the properties and the menu
// (R-ELEC-018 TC-4); what is offered when a route finds no way, and by whom it can be set down by hand; SCR-ELEC-02.E14, E15, I8, S4.
#include "../core/night_light.h"
#include "assist_bench.h"
#include "board_mill.h"
#include "machine_library.h"

#include <QMenu>
#include <QTreeWidget>

#include <algorithm>

namespace {

using namespace Qt::StringLiterals;

struct JumperBench : assist_bench::AssistBench {
    QJsonObject view(const QString &name, QJsonObject args = {}) const {
        args[u"layout"_s] = u"layout-1"_s;
        return QJsonDocument::fromJson(project.query(name, QJsonDocument(args).toJson()).value_or("{}")).object();
    }
    QJsonArray pad(const QString &part, const QString &pin) const {
        const auto pads = this->part(part)[u"pads"_s].toArray();
        for (const auto &one : pads)
            if (one[u"pin"].toString() == pin) {
                const auto points = one[u"copper"][u"points"].toArray();
                double x = 0, y = 0;
                for (const auto &point : points) {
                    x += point[0].toDouble() / double(points.size());
                    y += point[1].toDouble() / double(points.size());
                }
                return {x, y};
            }
        return {};
    }
    /** The night light on 70 x 50 mm with copper on the bottom, where D2 goes around the photoresistor and only 5V is still open. */
    bool nightLight() const {
        const auto commands = night_light::circuit();
        bool made = std::ranges::all_of(commands, [this](const auto &one) { return project.execute(QByteArray::fromStdString(one)); });
        made = made && make(u"add_layout"_s, {{u"type"_s, u"milled"_s}, {u"width"_s, 70}, {u"height"_s, 50}, {u"copper"_s, 1}});
        const auto put = [this](const QString &part, double x, double y, double turned) {
            return change(u"place_on_board"_s, {{u"part"_s, part}, {u"x"_s, x}, {u"y"_s, y}, {u"rotation"_s, turned}});
        };
        made = made && put(u"U1"_s, 0, 12, 90) && put(u"R1"_s, -12, -1, 0) && put(u"D1"_s, 1, -1, 0) && put(u"R2"_s, -5, -8, 0) && put(u"S1"_s, 30.9, -9, 180) && put(u"LDR1"_s, -10, -14, 90);
        if (!made || !openBoard())
            return false;
        const auto from = pad(u"U1"_s, u"D2"_s), to = pad(u"S1"_s, u"1"_s);
        made = change(u"add_trace"_s, {{u"layer"_s, u"bottom"_s}, {u"points"_s, QJsonArray{from, QJsonArray{from[0], 22.8}, QJsonArray{-34.4, 22.8}, QJsonArray{-34.4, -14}, QJsonArray{to[0], -14}, to}}});
        QStringList nets;
        for (const auto &one : view(u"board_check"_s)[u"unrouted"_s].toArray())
            if (const auto net = one[u"net"].toString(); net != u"net-1"_s && !nets.contains(net))
                nets << net;
        for (const auto &net : std::as_const(nets))
            made = made && change(u"apply_routes"_s, {{u"net"_s, net}, {u"change"_s, view(u"route_assist"_s, {{u"net"_s, net}})[u"change"_s]}});
        return made && ready() && open() == 1;
    }
    /** The texts in the row of the board in the tree. */
    QStringList rows() const {
        QStringList result;
        for (const auto *tree : window.findChildren<QTreeWidget *>())
            for (int i = 0; i < tree->topLevelItemCount(); ++i)
                for (int j = 0; j < tree->topLevelItem(i)->childCount(); ++j)
                    result << tree->topLevelItem(i)->child(j)->text(0);
        return result;
    }
    QAbstractButton &makeJumper() const { return *mode().page().findChild<QAbstractButton *>(u"makeJumper"_s); }
    QWidget &fields() const { return *in<QWidget>(u"SCR-ELEC-02.E15"_s); }
    QJsonObject jumper() const { return list(u"jumpers"_s).first().toObject(); }
    /** The entries of the menu that a right click opens here, and the one with this text is taken. */
    QStringList menu(const QPointF &place, const QString &taken = {}) const {
        clickAt(place.x(), place.y(), Qt::RightButton);
        const auto menus = mode().page().findChildren<QMenu *>(u"boardMenu"_s);
        if (menus.isEmpty())
            return {};
        QStringList texts;
        QAction *chosen = nullptr;
        for (auto *one : menus.last()->actions()) {
            texts << one->text();
            if (one->text() == taken)
                chosen = one->menu() ? one->menu()->actions().value(1) : one;
        }
        if (chosen)
            chosen->trigger();
        menus.last()->close();
        [this] { QVERIFY(ready()); }();
        return texts;
    }
    QPointF end(int number) const {
        const auto point = jumper()[u"points"_s][number];
        return {point[0].toDouble(), point[1].toDouble()};
    }
};

} // namespace

class ViewportJumperTest : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void aKeyMakesAJumper();
    void aTraceAgain();
    void anotherPartAndOtherPads();
    void whenNoWayIsFound();
    void noRoomForOne();
    void byHandWhereANetIsLit();
    void nothingIsSelected();
    void theMachineSaysHowLargeThePadsAre();
};

VIEWPORT_INIT_TEST_CASE(ViewportJumperTest)

// TC-4 of R-ELEC-018: J on the open connection of 5V, one step to undo.
void ViewportJumperTest::aKeyMakesAJumper() {
    const JumperBench bench;
    QVERIFY(bench.nightLight());
    const auto before = bench.paper().board();
    QVERIFY(!bench.rows().contains(u"J1 jumper"_s));
    QVERIFY(!bench.fields().isVisible());
    QVERIFY(bench.choose(u"5V"_s));
    QVERIFY(bench.makeJumper().isVisible());
    QCOMPARE(bench.makeJumper().text(), u"Make jumper"_s);
    QTest::keyClick(&bench.paper(), Qt::Key_J);
    QVERIFY(bench.ready());
    QCOMPARE(bench.said(), u"J1 joins 5V with a wire of 0.2 in on the parts side."_s);
    QCOMPARE(bench.checked(), u"0 errors · 0 unrouted"_s);
    QCOMPARE(bench.open(), 0);
    QVERIFY(bench.rows().contains(u"J1 jumper"_s));
    QVERIFY(bench.fields().isVisible());
    QCOMPARE(bench.in<QLabel>(u"jumperName"_s)->text(), u"J1 jumper"_s);
    QCOMPARE(bench.in<QLabel>(u"jumperLength"_s)->text(), u"0.2 in"_s);
    QCOMPARE(bench.makeJumper().text(), u"Make trace"_s);
    bench.paper().select({});
    bench.paper().setFocus();
    settleLayout();
    const auto from = bench.end(0), to = bench.end(1);
    QVERIFY(std::abs(QLineF(from, to).length() - 5.08) < 1e-6);
    bench.project.undo();
    QVERIFY(bench.ready());
    QCOMPARE(bench.paper().board(), before);
    QVERIFY(!bench.rows().contains(u"J1 jumper"_s));
    bench.project.redo();
    QVERIFY(bench.ready());
    const auto path = bench.folder.filePath(u"jumper.hackcad"_s);
    const auto made = bench.jumper();
    QVERIFY(bench.project.save(path) && bench.project.open(path));
    QVERIFY(bench.openBoard());
    QCOMPARE(bench.jumper(), made);
    QVERIFY(bench.rows().contains(u"J1 jumper"_s));
}

// R-ELEC-018 C9: the copper needs room, and takes the place of the pads once there is some.
void ViewportJumperTest::aTraceAgain() {
    const JumperBench bench;
    QVERIFY(bench.nightLight());
    QVERIFY(bench.choose(u"5V"_s));
    bench.click(u"makeJumper"_s);
    QVERIFY(bench.ready());
    const auto before = bench.paper().board();
    bench.click(u"makeJumper"_s); // Make trace now
    QVERIFY(bench.ready());
    QCOMPARE(bench.said(), u"No room for a trace, so J1 stays. D2 is in the way."_s);
    QCOMPARE(bench.paper().board(), before);
    QString wall;
    for (const auto &one : bench.list(u"traces"_s))
        if (one[u"shown"].toString() == "D2"_L1)
            wall = one[u"id"].toString();
    QVERIFY(bench.change(u"delete_board_items"_s, {{u"items"_s, QJsonArray{wall}}}) && bench.ready());
    const auto entries = bench.menu(bench.end(0), u"Make trace"_s);
    QVERIFY(entries.contains(u"Make trace"_s) && entries.contains(u"Use 0 Ω resistor"_s) && entries.contains(u"Delete"_s));
    QCOMPARE(bench.said(), u"J1 is a trace now."_s);
    QVERIFY(bench.list(u"jumpers"_s).isEmpty());
    QCOMPARE(bench.open(u"5V"_s), 0);
    QVERIFY2(bench.checked().startsWith(u"0 errors"_s), qPrintable(bench.checked()));
}

// C1 and C6: pads of another size, and a resistor of 0 Ω in place of the wire.
void ViewportJumperTest::anotherPartAndOtherPads() {
    const JumperBench bench;
    QVERIFY(bench.nightLight());
    QVERIFY(bench.choose(u"5V"_s));
    QTest::keyClick(&bench.paper(), Qt::Key_J);
    QVERIFY(bench.ready());
    bench.type(u"jumperPad"_s, u"2.2 mm"_s);
    bench.type(u"jumperDrill"_s, u"1 mm"_s);
    QVERIFY(bench.ready());
    QCOMPARE(bench.jumper()[u"size"].toDouble(), 2.2);
    QCOMPARE(bench.jumper()[u"drill"].toDouble(), 1.0);
    QCOMPARE(bench.in<QAbstractButton>(u"jumperPart"_s)->text(), u"Use 0 Ω resistor"_s);
    const auto before = bench.paper().board();
    bench.click(u"jumperPart"_s); // its body is wider than a wire
    QVERIFY(bench.ready());
    QCOMPARE(bench.said(), u"The design check would find a new fault at LDR1. J1 stays as it was."_s);
    QCOMPARE(bench.paper().board(), before);
    bench.click(u"jumperDelete"_s);
    QVERIFY(bench.ready());
    QVERIFY(bench.list(u"jumpers"_s).isEmpty());
    QVERIFY(!bench.fields().isVisible());
    QCOMPARE(bench.open(u"5V"_s), 1);
}

// SCR-ELEC-02.S4: Make jumper is the last of the ways out.
void ViewportJumperTest::whenNoWayIsFound() {
    const JumperBench bench;
    QVERIFY(bench.nightLight());
    QVERIFY(bench.choose(u"5V"_s));
    bench.click(u"routeAssist"_s);
    QVERIFY(bench.ready());
    QVERIFY2(bench.said().startsWith(u"No room for 5V."_s), qPrintable(bench.said()));
    int last = 1;
    while (!bench.fix(last + 1).isEmpty())
        ++last;
    QCOMPARE(bench.fix(last), u"Make jumper"_s);
    bench.click(u"boardFix%1"_s.arg(last));
    QVERIFY(bench.ready());
    QCOMPARE(bench.said(), u"J1 joins 5V with a wire of 0.2 in on the parts side."_s);
    QCOMPARE(bench.checked(), u"0 errors · 0 unrouted"_s);
}

// C4: the board is as it was, and the words say why.
void ViewportJumperTest::noRoomForOne() {
    const JumperBench bench;
    QVERIFY(bench.make(u"add_layout"_s, {{u"type"_s, u"milled"_s}, {u"width"_s, 120}, {u"height"_s, 30}, {u"copper"_s, 1}}));
    QVERIFY(bench.placeNew(u"resistor"_s, -42, 0) && bench.placeNew(u"resistor"_s, 42, 0));
    const QJsonArray wide{QJsonArray{-32, -15}, QJsonArray{32, -15}, QJsonArray{32, 15}, QJsonArray{-32, 15}};
    QVERIFY(bench.change(u"add_keep_out"_s, {{u"points"_s, wide}}));
    QVERIFY(bench.make(u"connect_pins"_s, {{u"from"_s, u"R1.2"_s}, {u"to"_s, u"R2.1"_s}}) && bench.openBoard());
    QVERIFY(bench.choose(bench.list(u"airwires"_s).first()[u"shown"].toString()));
    const auto before = bench.paper().board();
    QTest::keyClick(&bench.paper(), Qt::Key_J);
    QVERIFY(bench.ready());
    QVERIFY2(bench.said().contains(u"2.0 in"_s) && bench.said().endsWith(u"The board stays as it was."_s), qPrintable(bench.said()));
    QCOMPARE(bench.paper().board(), before);
}

// C1: where a net is lit, a right click on a free place offers a jumper of this net.
void ViewportJumperTest::byHandWhereANetIsLit() {
    const JumperBench bench;
    QVERIFY(bench.make(u"add_layout"_s, {{u"type"_s, u"milled"_s}, {u"width"_s, 60}, {u"height"_s, 40}}));
    QVERIFY(bench.placeNew(u"resistor"_s, -18, 0) && bench.placeNew(u"resistor"_s, 18, 0));
    QVERIFY(bench.make(u"connect_pins"_s, {{u"from"_s, u"R1.2"_s}, {u"to"_s, u"R2.1"_s}}) && bench.openBoard());
    const auto net = bench.list(u"airwires"_s).first()[u"shown"].toString();
    QVERIFY(bench.menu({0, 15}).isEmpty()); // no net is lit
    QVERIFY(bench.choose(net));
    const auto across = u"Add jumper for %1 here, to the right"_s.arg(net);
    const auto offered = bench.menu({0, 10}, across);
    QVERIFY2(offered == (QStringList{u"Make jumper"_s, across, u"Add jumper for %1 here, upwards"_s.arg(net)}), qPrintable(offered.join(u" | "_s)));
    QCOMPARE(bench.list(u"jumpers"_s).size(), 1);
    QCOMPARE(bench.jumper()[u"steps"].toInt(), 3);
    QCOMPARE(bench.in<QLabel>(u"jumperLength"_s)->text(), u"0.3 in"_s);
    bench.click(u"jumperPart"_s);
    QVERIFY(bench.ready());
    QCOMPARE(bench.in<QLabel>(u"jumperName"_s)->text(), u"R3 0 Ω resistor"_s);
    QVERIFY(bench.rows().contains(u"R3 0 Ω resistor"_s));
    QCOMPARE(bench.in<QAbstractButton>(u"jumperPart"_s)->text(), u"Use a wire"_s);
    bench.click(u"jumperPart"_s);
    QVERIFY(bench.ready());
    QCOMPARE(bench.in<QLabel>(u"jumperName"_s)->text(), u"J1 jumper"_s);
}

void ViewportJumperTest::nothingIsSelected() {
    const JumperBench bench;
    QVERIFY(bench.make(u"add_layout"_s, {{u"type"_s, u"milled"_s}, {u"width"_s, 60}, {u"height"_s, 40}}) && bench.openBoard());
    bench.paper().setFocus();
    QTest::keyClick(&bench.paper(), Qt::Key_J);
    QCOMPARE(bench.said(), u"Click a dashed line or a trace first. A jumper takes its place."_s);
}

// R-ELEC-018 C1: the one machine that is marked for circuit boards has a hole and a ring of its own.
void ViewportJumperTest::theMachineSaysHowLargeThePadsAre() {
    JumperBench bench;
    QVERIFY(board_mill::addMachine(bench.folder.path(), true));
    QFile file(bench.folder.filePath(u"machines/board-mill.json"_s));
    QVERIFY(file.open(QIODevice::ReadOnly));
    auto machine = QJsonDocument::fromJson(file.readAll()).object();
    file.close();
    machine["jumperHole"_L1] = 1;
    machine["jumperPad"_L1] = 1.8;
    QVERIFY(file.open(QIODevice::WriteOnly) && file.write(QJsonDocument(machine).toJson()) > 0);
    file.close();
    auto &machines = bench.window.findChild<CamMode *>()->machines();
    machines.readAgain();
    QVERIFY(QTest::qWaitFor([&machines] { return !machines.isReading(); }, 20000));
    QVERIFY(bench.nightLight());
    QVERIFY(bench.choose(u"5V"_s));
    QTest::keyClick(&bench.paper(), Qt::Key_J);
    QVERIFY(bench.ready());
    QCOMPARE(bench.jumper()[u"drill"_s].toDouble(), 1.0);
    QCOMPARE(bench.jumper()[u"size"_s].toDouble(), 1.8);
}

QTEST_MAIN(ViewportJumperTest)
#include "viewport_jumper_test.moc"
