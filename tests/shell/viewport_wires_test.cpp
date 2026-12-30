// Connecting on a board with holes in the window: wires, solder, cuts and the underside (R-ELEC-006 TC-3), and the next connection
// with Tab (R-ELEC-007 TC-2); SCR-ELEC-01, UXR-ELEC-002, UXR-ELEC-004.
#include "proto_bench.h"
#include "status_block.h"

#include <QAbstractButton>
#include <QLabel>
#include <QListWidget>
#include <QMap>
#include <QMenu>
#include <QRadioButton>

#include <algorithm>

namespace {

using namespace Qt::StringLiterals;
using proto_bench::ProtoBench;
using proto_bench::treeRow;
using Tool = BoardPaper::Tool;

struct WireBench : ProtoBench {
    bool board(const QString &type) const {
        return make(u"add_layout"_s, {{u"type"_s, type}, {u"columns"_s, 24}, {u"rows"_s, 18}}) && open();
    }
    QJsonArray of(QStringView list) const { return paper().board()[list].toArray(); }
    void clickHole(const QString &name) const { clickAt(hole(name).x(), hole(name).y()); }
    void clickBetween(const QString &one, const QString &other) const {
        const auto middle = (hole(one) + hole(other)) / 2;
        clickAt(middle.x(), middle.y());
    }
    void key(Qt::Key key) const {
        QTest::keyClick(&paper(), key);
        settleLayout();
    }
    QString next() const { return paper().nextConnection()[u"shown"].toString(); }
    QString status() const { return window.findChild<StatusBlock *>()->pill().text(); }
    QStringList rows() const {
        QStringList result;
        const auto *list = in<QListWidget>(u"wiresList"_s);
        for (int i = 0; i < list->count(); ++i)
            result << list->item(i)->text();
        return result;
    }
    qsizetype ticks() const {
        const auto all = rows();
        return std::ranges::count_if(all, [](const QString &row) { return row.startsWith(u'✓'); });
    }

    /** A free hole of the strip that one end of a connection is in. */
    QString freeIn(const QJsonValue &end) const {
        QStringList taken;
        const auto parts = of(u"parts"), wires = of(u"wires");
        for (const auto &part : parts) {
            const auto legs = part[u"legs"].toArray();
            for (const auto &leg : legs)
                taken << leg[u"hole"].toString();
        }
        for (const auto &wire : wires)
            taken << wire[u"from"].toString() << wire[u"to"].toString();
        const auto &sheet = paper().sheet();
        const auto *from = sheet.named(end[u"hole"].toString());
        if (from)
            for (const auto &hole : sheet.holes())
                if (hole.group == from->group && !taken.contains(hole.name))
                    return hole.name;
        return {};
    }
    /** A free hole beside a leg of the Nano. */
    QString freeAt(const QString &pin) const {
        const auto legs = part(u"U1"_s)[u"legs"].toArray();
        for (const auto &leg : legs)
            if (leg[u"name"].toString() == pin)
                return freeIn(leg);
        return {};
    }
    /** Two clicks in the strips that are lit. */
    void makeNext() const {
        const auto next = paper().nextConnection();
        QVERIFY(!next.isEmpty());
        const auto from = freeIn(next[u"from"]), to = freeIn(next[u"to"]);
        QVERIFY2(!from.isEmpty() && !to.isEmpty(), qPrintable(next[u"shown"].toString()));
        const auto before = of(u"wires").size();
        clickHole(from);
        QVERIFY(paper().isWiring());
        clickHole(to);
        QVERIFY2(of(u"wires").size() == before + 1, qPrintable(said()));
    }
    void makeAll() const {
        for (int i = 0; i < 20 && !paper().nextConnection().isEmpty(); ++i)
            makeNext();
    }
    QMap<QString, QStringList> colours() const {
        QMap<QString, QStringList> result;
        const auto wires = of(u"wires");
        for (const auto &wire : wires)
            result[wire[u"shown"].toString()] << wire[u"colour"].toString();
        return result;
    }
    QColor pixel(const QImage &image, const QPointF &place) const { return image.pixelColor((paper().toWidget(place) * image.devicePixelRatio()).toPoint()); }
    QImage picture() const { return paper().grab().toImage(); }
    void turnOver() const { click(u"SCR-ELEC-01.E13"_s); }
    /** Clicks the only button beside the message. */
    void takeFix(const QString &label) const {
        auto *fix = mode().page().findChild<QAbstractButton *>(u"boardFix1"_s);
        QVERIFY(fix);
        QCOMPARE(fix->text(), label);
        QTest::mouseClick(fix, Qt::LeftButton);
        QVERIFY(ready());
    }
};

} // namespace

class ViewportWiresTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void theNextConnection();
    void coloursStay();
    void theUnderside();
    void cutsOnTheUnderside();
    void wiresOnTheUnderside();
    void bendsAndStyle();
    void aConflictChangesNothing();
    void aNewConnectionIsTold();
    void theConnectionStays();
    void removingAConnection();
    void anExtraWireSaysWhy();
    void aTrailOfSolder();
    void aNanoOnACutStripboard();
    void onlyWithTheKeys();
    void whichToolsABoardHas();
};

VIEWPORT_INIT_TEST_CASE(ViewportWiresTest)

// TC-2 of R-ELEC-007.
void ViewportWiresTest::theNextConnection() {
    const WireBench bench;
    QVERIFY(bench.nightLight());
    const auto before = bench.ticks();
    QCOMPARE(bench.status(), u"9 unmade"_s);
    QVERIFY(bench.paper().nextConnection().isEmpty());
    bench.paper().setFocus();
    bench.key(Qt::Key_W);
    QCOMPARE(bench.window.tools().active(), u"route"_s);
    QCOMPARE(bench.next(), u"5V"_s);
    bench.makeNext();
    QCOMPARE(bench.next(), u"5V"_s);
    bench.makeNext();
    QCOMPARE(bench.next(), u"D2"_s);
    QVERIFY2(bench.rows().contains(u"▸ D2: U1 to S1"_s), qPrintable(bench.rows().join(u'\n')));
    QCOMPARE(bench.ticks() - before, 2);
    QCOMPARE(bench.status(), u"7 unmade"_s);
    QCOMPARE(bench.text(u"wiresHeading"_s), u"Wires × 2 · 7 to go"_s);

    bench.key(Qt::Key_Tab);
    QCOMPARE(bench.next(), u"D9"_s);
    for (int i = 0; i < 6; ++i)
        bench.key(Qt::Key_Tab);
    QCOMPARE(bench.next(), u"D2"_s);
    bench.key(Qt::Key_Backtab);
    QCOMPARE(bench.next(), u"GND"_s);
    bench.key(Qt::Key_Tab);

    for (int i = 0; i < 7; ++i)
        bench.makeNext();
    QCOMPARE(bench.status(), u"0 unmade"_s);
    QCOMPARE(bench.text(u"wiresWords"_s), u"✓ Every connection is made."_s);
    QVERIFY(bench.in<QLabel>(u"wiresWords"_s)->isVisible());
    QCOMPARE(bench.ticks(), bench.rows().size());
    auto *row = treeRow(bench, u"Breadboard layout"_s);
    QVERIFY(row && row->childCount() == 1);
    QCOMPARE(row->child(0)->text(0), u"Wires × 9"_s);
    QVERIFY(bench.of(u"extras").isEmpty());
}

// TC-3 of R-ELEC-006, the first half.
void ViewportWiresTest::coloursStay() {
    const WireBench bench;
    QVERIFY(bench.nightLight());
    bench.click(u"linkWire"_s);
    bench.makeAll();
    const auto colours = bench.colours();
    QCOMPARE(colours[u"5V"_s], QStringList({u"red"_s, u"red"_s}));
    QCOMPARE(colours[u"GND"_s], QStringList(4, u"black"_s));
    QStringList signal{u"red"_s, u"black"_s};
    for (const auto &net : {u"D2"_s, u"D9"_s, u"A0"_s}) {
        QCOMPARE(colours[net].size(), 1);
        QVERIFY2(!signal.contains(colours[net].first()), qPrintable(net));
        signal << colours[net];
    }
    const auto path = bench.folder.filePath(u"night-light.hackcad"_s);
    QVERIFY(bench.project.save(path));
    QVERIFY(bench.project.open(path));
    QVERIFY(bench.open());
    QCOMPARE(bench.colours(), colours);
}

// TC-3 of R-ELEC-006, the second half.
void ViewportWiresTest::theUnderside() {
    const WireBench bench;
    QVERIFY(bench.board(u"perfboard"_s));
    QVERIFY(bench.add(u"resistor"_s, u"R"_s) && bench.put(u"R1"_s, u"c4"_s, u"c8"_s) && bench.ready());
    const auto across = [&bench](const QString &name) { return bench.at(bench.hole(name).x(), 0).x(); };
    const auto up = [&bench](const QString &name) { return bench.at(0, bench.hole(name).y()).y(); };
    QVERIFY(across(u"a1"_s) < across(u"a24"_s));
    const int right = across(u"a24"_s), row = up(u"c4"_s);
    const auto body = (bench.hole(u"c4"_s) + bench.hole(u"c8"_s)) / 2;
    const auto solid = bench.pixel(bench.picture(), body);
    bench.turnOver();
    QVERIFY(bench.paper().isUnderside());
    QCOMPARE(bench.paper().accessibleName(), u"Underside (flipped on X)"_s);
    const auto label = bench.picture(); // its box is as wide as the words
    const double words = bench.paper().fontMetrics().horizontalAdvance(bench.paper().accessibleName()), ratio = label.devicePixelRatio();
    for (const double part : {0.1, 0.5, 0.9})
        QVERIFY(label.pixelColor(int((10 + part * words) * ratio), int(10 * ratio)).lightness() < 128);
    QCOMPARE(across(u"a1"_s), right); // column 1 is where the last one was, and no row moved
    QCOMPARE(up(u"c4"_s), row);
    QVERIFY(bench.pixel(bench.picture(), body) != solid); // a ghost

    bench.click(u"linkBridge"_s);
    const auto joint = (bench.hole(u"f10"_s) + bench.hole(u"f11"_s)) / 2;
    const auto bare = bench.pixel(bench.picture(), joint);
    bench.clickBetween(u"f10"_s, u"f11"_s);
    QCOMPARE(bench.of(u"bridges").size(), 1);
    QCOMPARE(QSet<QString>({bench.of(u"bridges")[0][u"from"].toString(), bench.of(u"bridges")[0][u"to"].toString()}), QSet<QString>({u"f10"_s, u"f11"_s}));
    QVERIFY(bench.pixel(bench.picture(), joint) != bare);
    const auto mirrored = QPointF(-joint.x(), joint.y());
    QCOMPARE(bench.pixel(bench.picture(), mirrored), bare); // nothing at its mirror image
    bench.turnOver();
    QVERIFY(!bench.paper().isUnderside());
    QCOMPARE(bench.of(u"bridges").size(), 1);
    QVERIFY(bench.pixel(bench.picture(), joint) != bench.pixel(bench.picture(), mirrored));

    bench.clickBetween(u"f11"_s, u"f10"_s); // the same two pads from the top part them again
    QVERIFY(bench.of(u"bridges").isEmpty());
}

void ViewportWiresTest::cutsOnTheUnderside() {
    const WireBench bench;
    QVERIFY(bench.board(u"stripboard"_s));
    bench.turnOver();
    bench.click(u"linkCut"_s);
    const auto place = bench.at(bench.hole(u"d5"_s).x(), bench.hole(u"d5"_s).y());
    QVERIFY(place.x() > bench.paper().width() / 2); // column 5 of 24 is on the right
    const auto before = bench.picture();
    bench.clickHole(u"d5"_s);
    QCOMPARE(bench.of(u"cuts"), QJsonArray{u"d5"_s});
    const auto after = bench.picture();
    const auto beside = bench.hole(u"d5"_s) + QPointF(0.35 * HoleSheet::PITCH, 0.1 * HoleSheet::PITCH);
    QVERIFY(bench.pixel(after, beside) != bench.pixel(before, beside));
    const auto mirrored = QPointF(-beside.x(), beside.y());
    QCOMPARE(bench.pixel(after, mirrored), bench.pixel(before, mirrored));
    const auto &sheet = bench.paper().sheet();
    QVERIFY(sheet.named(u"d4"_s)->group != sheet.named(u"d6"_s)->group);
    bench.turnOver();
    QCOMPARE(bench.of(u"cuts"), QJsonArray{u"d5"_s});
    bench.clickHole(u"d5"_s);
    QVERIFY(bench.of(u"cuts").isEmpty());
}

// A wire is on the side that was shown while it was drawn, and is dashed on the other.
void ViewportWiresTest::wiresOnTheUnderside() {
    const WireBench bench;
    QVERIFY(bench.board(u"perfboard"_s));
    bench.turnOver();
    bench.click(u"linkWire"_s);
    bench.clickHole(u"b3"_s);
    bench.clickHole(u"b16"_s);
    QCOMPARE(bench.of(u"wires").size(), 1);
    QCOMPARE(bench.of(u"wires")[0][u"side"].toString(), u"bottom"_s);
    bench.window.tools().endActive();
    const QColor ink(0x20, 0x20, 0x22);
    QVERIFY(bench.dashes(bench.hole(u"b3"_s), bench.hole(u"b16"_s), ink) <= 2);
    const auto middle = (bench.hole(u"b9"_s) + bench.hole(u"b10"_s)) / 2;
    bench.clickAt(middle.x(), middle.y());
    QCOMPARE(bench.text(u"wireName"_s).section(u" · "_s, -1), u"on the underside"_s);
    bench.turnOver();
    bench.paper().select({});
    QVERIFY(bench.dashes(bench.hole(u"b3"_s), bench.hole(u"b16"_s), ink) > 5);
}

void ViewportWiresTest::bendsAndStyle() {
    const WireBench bench;
    QVERIFY(bench.half() && bench.ready());
    bench.click(u"linkWire"_s);
    bench.clickHole(u"b7"_s);
    const auto shiftClick = [&bench](const QString &name) {
        const auto place = bench.hole(name);
        bench.move(place);
        QTest::mouseClick(&bench.paper(), Qt::LeftButton, Qt::ShiftModifier, bench.at(place.x(), place.y()));
        QVERIFY(bench.ready());
    };
    shiftClick(u"b18"_s);
    shiftClick(u"b20"_s);
    bench.key(Qt::Key_Backspace);
    bench.clickHole(u"e18"_s);
    QCOMPARE(bench.of(u"wires").size(), 1);
    const auto wire = bench.of(u"wires")[0].toObject();
    QCOMPARE(wire[u"bends"].toArray(), QJsonArray{u"b18"_s});
    QCOMPARE(wire[u"style"].toString(), u"flat"_s);
    bench.window.tools().endActive();
    bench.paper().select(BoardPaper::wireId(wire));
    settleLayout();
    QVERIFY2(bench.text(u"wireName"_s).contains(u"1.4 in"_s), qPrintable(bench.text(u"wireName"_s)));

    bench.click(u"wireFlexible"_s);
    bench.click(u"linkWire"_s);
    bench.clickHole(u"c2"_s);
    bench.clickHole(u"c12"_s);
    QCOMPARE(bench.of(u"wires")[1][u"style"].toString(), u"flexible"_s);
    bench.clickHole(u"c2"_s); // taken
    QVERIFY(!bench.paper().isWiring());
    QVERIFY2(bench.said().contains(u"c2 is not free"_s), qPrintable(bench.said()));
}

// The circuit stays as it is, and the message says which two nets the wire would join.
void ViewportWiresTest::aConflictChangesNothing() {
    const WireBench bench;
    QVERIFY(bench.nightLight());
    const auto before = bench.project.query(u"netlist"_s, "{}");
    bench.click(u"linkWire"_s);
    bench.clickHole(u"+5"_s);
    bench.clickHole(u"-8"_s);
    QVERIFY(bench.of(u"wires").isEmpty());
    QVERIFY2(bench.said().contains(u"5V"_s) && bench.said().contains(u"GND"_s) && bench.said().contains(u"Nothing was changed."_s), qPrintable(bench.said()));
    QVERIFY(!bench.said().contains(u"net_name_conflict"_s));
    QCOMPARE(bench.project.query(u"netlist"_s, "{}"), before);
}

// C3: what a wire adds to the circuit is said, with the way back; a wire that the circuit asked for says nothing.
void ViewportWiresTest::aNewConnectionIsTold() {
    const WireBench bench;
    QVERIFY(bench.nightLight());
    const auto before = bench.project.query(u"netlist"_s, "{}");
    bench.click(u"linkWire"_s);
    bench.clickHole(bench.freeAt(u"D3"_s));
    bench.clickHole(bench.freeAt(u"D2"_s));
    QCOMPARE(bench.of(u"wires").size(), 1);
    QVERIFY2(bench.said().startsWith(u"The circuit now joins "_s) && bench.said().contains(u"U1.D2"_s) && bench.said().contains(u"U1.D3"_s), qPrintable(bench.said()));
    bench.takeFix(u"Undo"_s);
    QCOMPARE(bench.of(u"wires").size(), 0);
    QCOMPARE(bench.project.query(u"netlist"_s, "{}"), before);
    bench.makeNext();
    QVERIFY2(bench.said().isEmpty(), qPrintable(bench.said()));
}

// C8: without its wire a connection is still to be made, until it is removed as well.
void ViewportWiresTest::theConnectionStays() {
    const WireBench bench;
    QVERIFY(bench.nightLight());
    bench.click(u"linkWire"_s);
    bench.key(Qt::Key_Tab);
    bench.key(Qt::Key_Tab);
    QCOMPARE(bench.next(), u"D2"_s);
    bench.makeNext();
    bench.window.tools().endActive();
    QCOMPARE(bench.status(), u"8 unmade"_s);
    bench.paper().select(BoardPaper::wireId(bench.of(u"wires")[0].toObject()));
    settleLayout();
    bench.click(u"wireDelete"_s);
    QVERIFY(bench.ready());
    QVERIFY(bench.of(u"wires").isEmpty());
    QCOMPARE(bench.status(), u"9 unmade"_s);
    QCOMPARE(bench.said(), u"The wire is gone. D2: U1 to S1 is still to be connected."_s);
    bench.takeFix(u"Remove the connection too"_s);
    QCOMPARE(bench.status(), u"8 unmade"_s);
    QVERIFY(bench.rows().filter(u"D2"_s).isEmpty());
}

void ViewportWiresTest::removingAConnection() {
    const WireBench bench;
    QVERIFY(bench.nightLight());
    auto *list = bench.in<QListWidget>(u"wiresList"_s);
    const auto row = bench.rows().indexOf(u"○ D9: U1 to R1"_s);
    QVERIFY2(row >= 0, qPrintable(bench.rows().join(u'\n')));
    QTest::mouseClick(list->viewport(), Qt::LeftButton, {}, list->visualItemRect(list->item(int(row))).center());
    settleLayout();
    QCOMPARE(bench.next(), u"D9"_s); // a row makes its connection the next one, and starts the tool
    QCOMPARE(bench.paper().tool(), Tool::Wire);
    bench.click(u"wiresRemove"_s);
    QVERIFY(bench.ready());
    QCOMPARE(bench.status(), u"8 unmade"_s);
    QVERIFY(bench.rows().filter(u"D9"_s).isEmpty());

    // From the menu of its dashed line.
    bench.window.tools().endActive();
    const auto open = bench.paper().unmade();
    const auto found = std::ranges::find_if(open, [](const QJsonObject &one) { return one[u"shown"].toString() == u"D2"; });
    QVERIFY(found != open.end());
    const auto placeOf = [&](QStringView end) { return QPointF((*found)[end][u"x"].toDouble(), (*found)[end][u"y"].toDouble()); };
    const auto place = placeOf(u"from") + (placeOf(u"to") - placeOf(u"from")) * 0.4;
    QTest::mouseClick(&bench.paper(), Qt::RightButton, {}, bench.at(place.x(), place.y()));
    auto *menu = bench.mode().page().findChild<QMenu *>(u"boardMenu"_s);
    QVERIFY(menu);
    const auto actions = menu->actions();
    const auto remove = std::ranges::find_if(actions, [](const QAction *action) { return action->text() == u"Remove connection D2: U1 to S1"; });
    QVERIFY(remove != actions.end());
    (*remove)->trigger();
    menu->close();
    QVERIFY(bench.ready());
    QCOMPARE(bench.status(), u"7 unmade"_s);
}

// A connection is removed and its wire stays: it is an extra one then, and words say what it joins (R-ELEC-006, UXR-ELEC-004).
void ViewportWiresTest::anExtraWireSaysWhy() {
    const WireBench bench;
    QVERIFY(bench.nightLight());
    bench.click(u"linkWire"_s);
    bench.key(Qt::Key_Tab);
    bench.key(Qt::Key_Tab);
    bench.makeNext();
    bench.window.tools().endActive();
    QVERIFY(!bench.in<QLabel>(u"wiresExtras"_s)->isVisible());
    const auto before = bench.picture();
    const auto made = bench.rows().indexOf(u"✓ D2: U1 to S1"_s);
    QVERIFY2(made >= 0, qPrintable(bench.rows().join(u'\n')));
    bench.in<QListWidget>(u"wiresList"_s)->setCurrentRow(int(made));
    bench.click(u"wiresRemove"_s);
    QVERIFY(bench.ready());
    QCOMPARE(bench.of(u"extras").size(), 1);
    QVERIFY(bench.in<QLabel>(u"wiresExtras"_s)->isVisible());
    QVERIFY2(bench.text(u"wiresExtras"_s).contains(u"which the circuit keeps apart."_s), qPrintable(bench.text(u"wiresExtras"_s)));
    QVERIFY(bench.picture() != before);
    QCOMPARE(bench.of(u"wires").size(), 1); // it is not taken away
}

void ViewportWiresTest::aTrailOfSolder() {
    const WireBench bench;
    QVERIFY(bench.board(u"perfboard"_s) && bench.ready());
    bench.click(u"linkBridge"_s);
    bench.drag(bench.hole(u"d4"_s), bench.hole(u"d8"_s));
    QCOMPARE(bench.of(u"bridges").size(), 4);
    const auto &sheet = bench.paper().sheet();
    QCOMPARE(sheet.named(u"d4"_s)->group, sheet.named(u"d8"_s)->group);
    bench.drag(bench.hole(u"d4"_s), bench.hole(u"d5"_s)); // over solder that is there
    QCOMPARE(bench.of(u"bridges").size(), 4);
    bench.clickHole(u"m4"_s); // on a pad, not between two
    QCOMPARE(bench.of(u"bridges").size(), 4);
    QCOMPARE(bench.said(), u"Click between two pads, or drag over several."_s);
}

// #119 refused a Nano on a stripboard until its strips can be cut.
void ViewportWiresTest::aNanoOnACutStripboard() {
    const WireBench bench;
    QVERIFY(bench.board(u"stripboard"_s) && bench.ready());
    const QJsonObject nano{{u"library"_s, u"arduino-nano"_s}, {u"hole"_s, u"b4"_s}, {u"rotation"_s, 0}};
    QVERIFY(!bench.change(u"place_in_holes"_s, nano));
    QVERIFY(bench.ready());
    bench.click(u"linkCut"_s);
    for (char row = 'b'; row < 'b' + 15; ++row)
        bench.clickHole(QChar::fromLatin1(row) + u"7"_s);
    QCOMPARE(bench.of(u"cuts").size(), 15);
    QVERIFY(bench.change(u"place_in_holes"_s, nano));
    QVERIFY(bench.ready());
    QCOMPARE(bench.holesOf(u"U1"_s).size(), 30);
    QVERIFY(bench.of(u"extras").isEmpty());
}

// A1: W, the arrows and Enter draw a wire.
void ViewportWiresTest::onlyWithTheKeys() {
    const WireBench bench;
    QVERIFY(bench.half() && bench.ready());
    auto &paper = bench.paper();
    paper.setFocus();
    bench.key(Qt::Key_W);
    const auto go = [&bench](Qt::Key key, const auto &done) {
        for (int i = 0; i < 80 && !done(); ++i)
            bench.key(key);
    };
    bench.key(Qt::Key_Right);
    const auto start = paper.cursorHole();
    QVERIFY(!start.isEmpty());
    bench.key(Qt::Key_Return);
    QVERIFY(paper.isWiring());
    go(Qt::Key_Right, [&] { return paper.sheet().named(paper.cursorHole())->column == paper.sheet().named(start)->column + 3; });
    const auto end = paper.cursorHole();
    bench.key(Qt::Key_Return);
    QVERIFY(bench.ready());
    QCOMPARE(bench.of(u"wires").size(), 1);
    QCOMPARE(bench.of(u"wires")[0][u"from"].toString(), start);
    QCOMPARE(bench.of(u"wires")[0][u"to"].toString(), end);
    bench.key(Qt::Key_Escape);
    QVERIFY(bench.window.tools().active().isEmpty());
    QCOMPARE(paper.tool(), Tool::Select);
}

void ViewportWiresTest::whichToolsABoardHas() {
    const auto shown = [](const WireBench &bench) {
        QStringList result;
        for (const auto &name : {u"linkWire"_s, u"linkBridge"_s, u"linkCut"_s, u"SCR-ELEC-01.E13"_s})
            if (bench.mode().page().findChild<QAbstractButton *>(name)->isVisible())
                result << name;
        return result;
    };
    const auto on = [&shown](const QString &type) {
        const WireBench bench;
        return bench.board(type) && bench.ready() ? shown(bench) : QStringList();
    };
    QCOMPARE(on(u"perfboard"_s), QStringList({u"linkWire"_s, u"linkBridge"_s, u"SCR-ELEC-01.E13"_s}));
    QCOMPARE(on(u"stripboard"_s), QStringList({u"linkWire"_s, u"linkCut"_s, u"SCR-ELEC-01.E13"_s}));
    const WireBench bench;
    QVERIFY(bench.half() && bench.ready());
    QCOMPARE(shown(bench), QStringList({u"linkWire"_s}));
}

QTEST_MAIN(ViewportWiresTest)
#include "viewport_wires_test.moc"
