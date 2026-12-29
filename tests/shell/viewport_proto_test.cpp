// A board with holes in the window: it is made from the dialog (R-ELEC-003 TC-4), parts snap to its holes (R-ELEC-004 TC-3) and joined
// holes light up (R-ELEC-005 TC-2); DLG-ELEC-01, SCR-ELEC-01, UXR-ELEC-002, UXR-ELEC-003.
#include "../core/timing.h"
#include "add_board_dialog.h"
#include "board_bench.h"
#include "cam_mode.h"
#include "hole_sheet.h"
#include "job_panel.h"
#include "model_tree.h"

#include <QAbstractButton>
#include <QComboBox>
#include <QElapsedTimer>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QSpinBox>
#include <QTreeWidget>

#include <algorithm>
#include <memory>

namespace {

using namespace Qt::StringLiterals;

struct ProtoBench : board_bench::Bench {
    QPointF hole(const QString &name) const {
        const auto *found = paper().sheet().named(name);
        return found ? found->at : QPointF(1e6, 1e6);
    }
    void pointAt(const QString &name) const {
        move(hole(name));
        settleLayout();
    }
    bool add(const QString &library, const QString &prefix) const {
        const QJsonArray pins{QJsonObject{{u"number"_s, u"1"_s}}, QJsonObject{{u"number"_s, u"2"_s}}};
        return make(u"add_electronic_part"_s, {{u"library"_s, library}, {u"prefix"_s, prefix}, {u"value"_s, u""_s}, {u"pins"_s, pins}});
    }
    bool put(const QString &name, const QString &from, const QString &to) const {
        return change(u"place_in_holes"_s, {{u"part"_s, name}, {u"hole"_s, from}, {u"to_hole"_s, to}});
    }
    bool half() const { return make(u"add_layout"_s, {{u"type"_s, u"breadboard-half"_s}}) && open(); }
    QStringList holesOf(const QString &name) const {
        QStringList result;
        const auto legs = Bench::part(name)[u"legs"].toArray();
        for (const auto &leg : legs)
            result << leg[u"hole"].toString();
        result.sort();
        return result;
    }
    QString text(const QString &name) const { return in<QLabel>(name)->text(); }
};

template <typename Widget = QAbstractButton> Widget *in(QWidget *dialog, const QString &name) { return dialog->findChild<Widget *>(name); }

void press(QWidget *dialog, const QString &name) {
    auto *button = in(dialog, name);
    QVERIFY2(button, qPrintable(name));
    QVERIFY2(button->isVisible(), qPrintable(name));
    QTest::mouseClick(button, Qt::LeftButton);
    settleLayout();
}

QTreeWidgetItem *treeRow(const board_bench::Bench &bench, const QString &name) {
    const auto rows = bench.window.findChild<ModelTree *>()->findChild<QTreeWidget *>(u"parts"_s)->findItems(name, Qt::MatchExactly);
    return rows.isEmpty() ? nullptr : rows.first();
}

} // namespace

class ViewportProtoTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void theHalfBreadboard();
    void theSizeFields();
    void theNanoSnapsQuickly();
    void theResistorAcrossColumns();
    void theJoinedColumn();
    void hoveringAFullBoardIsQuick();
    void theKeyboardPlacesAPart();
    void aLeadStretches();
    void railsAndRemoval();
    void severalBoards();
    void joinedHolesWithoutColour();
    void noJobForABreadboard();
};

VIEWPORT_INIT_TEST_CASE(ViewportProtoTest)

// TC-4 of R-ELEC-003, the first half.
void ViewportProtoTest::theHalfBreadboard() {
    const ProtoBench bench;
    QVERIFY(!treeRow(bench, u"Netlist"_s));
    bench.window.tools().start(u"board"_s);
    auto *dialog = bench.mode().dialog();
    QVERIFY(dialog);
    press(dialog, u"boardProto"_s);
    auto *add = in(dialog, u"DLG-ELEC-01.E7"_s) ? in(dialog, u"DLG-ELEC-01.E7"_s) : in(dialog, u"DLG-ELEC-01.E2"_s);
    QVERIFY(add);
    QCOMPARE(add->text(), u"Add board"_s);
    QVERIFY(!add->isEnabled());
    press(dialog, u"proto-half"_s);
    QVERIFY(add->isEnabled());
    QTest::mouseClick(add, Qt::LeftButton);
    QVERIFY(bench.ready());
    QVERIFY(bench.mode().isShown());
    QVERIFY(bench.paper().isProto());
    QCOMPARE(bench.paper().board()[u"columns"].toInt(), 30);
    QCOMPARE(bench.mode().page().accessibleName(), u"Breadboard"_s);
    QVERIFY(treeRow(bench, u"Netlist"_s));
    QVERIFY(treeRow(bench, u"Breadboard layout"_s));
    QVERIFY(bench.window.tools().active().isEmpty());

    // Its row in the tree opens it again.
    bench.click(u"SCR-ELEC-01.E16"_s);
    QVERIFY(!bench.mode().isShown());
    auto *list = treeRow(bench, u"Breadboard layout"_s)->treeWidget();
    list->setCurrentItem(treeRow(bench, u"Breadboard layout"_s));
    list->setFocus();
    QTest::keyClick(list, Qt::Key_Return);
    QTRY_VERIFY(bench.mode().isShown());
    QVERIFY(bench.paper().isProto());
    bench.click(u"SCR-ELEC-01.E16"_s);
    const auto place = list->visualItemRect(treeRow(bench, u"Breadboard layout"_s)).center();
    QTest::mouseClick(list->viewport(), Qt::LeftButton, {}, place);
    QTest::mouseDClick(list->viewport(), Qt::LeftButton, {}, place);
    QTRY_VERIFY(bench.mode().isShown());
}

// TC-4 of R-ELEC-003, the second half.
void ViewportProtoTest::theSizeFields() {
    const ProtoBench bench;
    bench.window.tools().start(u"board"_s);
    auto *dialog = bench.mode().dialog();
    press(dialog, u"boardProto"_s);
    press(dialog, u"proto-perfboard"_s);
    auto *columns = in<QSpinBox>(dialog, u"protoColumns"_s);
    auto *rows = in<QSpinBox>(dialog, u"protoRows"_s);
    QCOMPARE(columns->value(), 24);
    QCOMPARE(rows->value(), 18);
    const auto adds = dialog->findChildren<QPushButton *>();
    const auto add = std::ranges::find_if(adds, [](const auto *one) { return one->text() == u"Add board"_s; });
    QVERIFY(add != adds.end());
    QVERIFY((*add)->isEnabled());
    columns->setFocus();
    columns->selectAll();
    QTest::keyClicks(columns, u"101"_s);
    QVERIFY(!(*add)->isEnabled());
    QCOMPARE(in<QLabel>(dialog, u"protoProblem"_s)->text(), u"Use 1 to 100 holes."_s);
    QVERIFY(in<QLabel>(dialog, u"protoProblem"_s)->isVisible());
    columns->selectAll();
    QTest::keyClicks(columns, u"30"_s);
    QVERIFY((*add)->isEnabled());
    QVERIFY(!in<QLabel>(dialog, u"protoProblem"_s)->isVisible());
    press(dialog, u"proto-buspattern"_s);
    QVERIFY(columns->isVisible());
    QVERIFY(!rows->isVisible()); // it has ten rows as made
    press(dialog, u"proto-stripboard"_s);
    QVERIFY(rows->isVisible());
    QTest::mouseClick(*add, Qt::LeftButton);
    QVERIFY(bench.ready());
    QCOMPARE(bench.paper().board()[u"type"].toString(), u"stripboard"_s);
    QCOMPARE(bench.mode().page().accessibleName(), u"Stripboard"_s);
    QCOMPARE(bench.mode().name().value_or(QString()), u"Stripboard"_s);
    QCOMPARE(bench.paper().board()[u"columns"].toInt(), 30);
    QCOMPARE(bench.paper().board()[u"rows"].toInt(), 18);
}

// TC-3 of R-ELEC-004, the first half.
void ViewportProtoTest::theNanoSnapsQuickly() {
    const ProtoBench bench;
    QVERIFY(bench.half());
    bench.window.tools().start(u"place_part"_s);
    emit bench.rail().insertWanted({.part = u"arduino-nano"_s, .size = {}, .mode = {}, .settings = {}});
    QVERIFY(bench.paper().isHolding());
    const auto middle = [&bench](int column) { return QPointF((bench.hole(u"d%1"_s.arg(column)).x() + bench.hole(u"d%1"_s.arg(column + 14)).x()) / 2, 0); };
    bench.move(middle(9));
    QVERIFY(bench.ready());
    const auto moveTo = [&bench, &middle](int column) {
        QElapsedTimer timer;
        timer.start();
        bench.move(middle(column));
        const auto isThere = [&bench, column] {
            const auto legs = bench.paper().preview()[u"legs"].toArray();
            const auto columnOf = [](const auto &leg) { return QStringView(leg[u"hole"].toString()).mid(1).toInt(); };
            return !legs.isEmpty() && columnOf(*std::ranges::min_element(legs, {}, columnOf)) == column;
        };
        while (timer.elapsed() < 5000 && (bench.mode().isReading() || !isThere()))
            QCoreApplication::processEvents(QEventLoop::AllEvents, 1);
        bench.paper().repaint();
        return static_cast<double>(timer.nsecsElapsed()) / 1e6;
    };
    double slowest = 0;
    for (int column = 8; column >= 1; --column)
        slowest = std::max(slowest, timing::best_within(50, [&moveTo, column] {
            moveTo(column + 1); // so that a further try has the way to go again
            return moveTo(column);
        }));
    qInfo("the marks are there after %.0f ms at most", slowest);
    QVERIFY2(slowest <= 50, qPrintable(QString::number(slowest)));
    const auto preview = bench.paper().preview();
    QCOMPARE(preview[u"good"].toInt(), 30);
    QCOMPARE(preview[u"legs"].toArray().size(), 30);
    QCOMPARE(bench.text(u"protoLegs"_s), u"All 30 legs land in free holes"_s);
    QTest::mouseClick(&bench.paper(), Qt::LeftButton, {}, bench.at(middle(1).x(), 0));
    QVERIFY(bench.ready());
    const auto parts = bench.paper().board()[u"parts"].toArray();
    QCOMPARE(parts.size(), 1);
    const auto name = parts[0][u"part"].toString();
    const auto holes = bench.holesOf(name);
    QCOMPARE(holes.size(), 30);
    QVERIFY(std::ranges::all_of(holes, [](const QString &hole) { return QStringView(hole).mid(1).toInt() <= 15; }));
    bench.paper().giveUp();
    bench.paper().select(name);
    settleLayout();
    QCOMPARE(bench.text(u"protoLegs"_s), u"All 30 legs land in free holes"_s);
}

// TC-3 of R-ELEC-004, the second half.
void ViewportProtoTest::theResistorAcrossColumns() {
    const ProtoBench bench;
    QVERIFY(bench.half());
    QVERIFY(bench.add(u"resistor"_s, u"R"_s));
    QVERIFY(bench.ready());
    bench.paper().hold({{u"part"_s, u"R1"_s}, {u"rotation"_s, 90}});
    const auto over = (bench.hole(u"a18"_s) + bench.hole(u"e18"_s)) / 2;
    bench.move(over);
    QVERIFY(bench.ready());
    const auto sentence = u"Both leads of R1 are in column 18, so it does nothing."_s;
    QCOMPARE(bench.paper().preview()[u"reason"].toString(), u"shorted"_s);
    QCOMPARE(bench.paper().note(), sentence);
    QTest::mouseClick(&bench.paper(), Qt::LeftButton, {}, bench.at(over.x(), over.y()));
    QVERIFY(bench.ready());
    QVERIFY(bench.paper().board()[u"parts"].toArray().isEmpty());
    QVERIFY(bench.paper().isHolding()); // and can go to a better place

    QTest::keyClick(&bench.paper(), Qt::Key_R);
    const auto across = (bench.hole(u"a18"_s) + bench.hole(u"a22"_s)) / 2;
    bench.move(across);
    QVERIFY(bench.ready());
    QCOMPARE(bench.paper().note(), QString());
    QTest::mouseClick(&bench.paper(), Qt::LeftButton, {}, bench.at(across.x(), across.y()));
    QVERIFY(bench.ready());
    QCOMPARE(bench.holesOf(u"R1"_s), QStringList({u"a18"_s, u"a22"_s}));
    bench.paper().select(u"R1"_s);
    settleLayout();
    auto *value = bench.in<QLineEdit>(u"protoValue"_s);
    value->setFocus();
    value->selectAll();
    value->insert(u"220 Ω"_s); // no key of the test library is an omega
    QTest::keyClick(value, Qt::Key_Tab);
    QVERIFY(bench.ready());
    QCOMPARE(bench.in<QLineEdit>(u"protoValue"_s)->text(), u"220 Ω"_s);
    QCOMPARE(bench.part(u"R1"_s)[u"value"].toString(), u"220 Ω"_s);
    QCOMPARE(bench.text(u"protoSpan"_s), u"R1 · 4 holes"_s);
    QStringList shown{bench.in<QLineEdit>(u"protoHole"_s)->text(), bench.in<QLineEdit>(u"protoToHole"_s)->text()};
    shown.sort();
    QCOMPARE(shown, QStringList({u"a18"_s, u"a22"_s}));
}

// TC-2 of R-ELEC-005.
void ViewportProtoTest::theJoinedColumn() {
    const ProtoBench bench;
    QVERIFY(bench.half());
    QVERIFY(bench.add(u"photoresistor"_s, u"LDR"_s) && bench.add(u"resistor"_s, u"R"_s) && bench.add(u"resistor"_s, u"R"_s));
    QVERIFY(bench.make(u"add_net"_s, {{u"name"_s, u"A0"_s}, {u"role"_s, u"signal"_s}, {u"pins"_s, QJsonArray{u"LDR1.1"_s, u"R2.1"_s}}}));
    QVERIFY(bench.put(u"LDR1"_s, u"h19"_s, u"h21"_s) && bench.put(u"R2"_s, u"i19"_s, u"-19"_s));
    QVERIFY(bench.ready());
    const auto words = u"Column 19, rows f–j: LDR1 leg, R2 leg · A0"_s;
    bench.pointAt(u"g19"_s);
    QCOMPARE(bench.paper().note(), words);
    const auto &sheet = bench.paper().sheet();
    QCOMPARE(bench.paper().litGroup(), sheet.named(u"j19"_s)->group);
    QCOMPARE(std::ranges::count_if(sheet.holes(), [&bench](const BoardHole &hole) { return hole.group == bench.paper().litGroup(); }), 5);

    QEvent leave(QEvent::Leave);
    QCoreApplication::sendEvent(&bench.paper(), &leave);
    QCOMPARE(bench.paper().litGroup(), -1);
    QVERIFY(bench.paper().note().isEmpty());

    bench.paper().setFocus();
    QTest::keyClick(&bench.paper(), Qt::Key_Right); // shows the hole cursor
    const auto press = [&bench](Qt::Key key, const auto &done) {
        for (int i = 0; i < 80 && !done(); ++i)
            QTest::keyClick(&bench.paper(), key);
    };
    press(Qt::Key_Right, [&bench] { return bench.paper().cursorHole().endsWith(u"19"_s); });
    press(Qt::Key_Up, [&bench] { return bench.paper().cursorHole() == u"g19"_s; });
    QCOMPARE(bench.paper().cursorHole(), u"g19"_s);
    QCOMPARE(bench.paper().said(), words);
}

// 830 holes: moving the pointer along them draws the new light within one frame of 60 a second.
void ViewportProtoTest::hoveringAFullBoardIsQuick() {
    const ProtoBench bench;
    QVERIFY(bench.make(u"add_layout"_s, {{u"type"_s, u"breadboard-full"_s}}) && bench.open());
    for (int i = 0; i < 12; ++i)
        QVERIFY(bench.change(u"place_in_holes"_s, {{u"library"_s, u"resistor"_s}, {u"hole"_s, u"b%1"_s.arg(1 + 5 * i)}, {u"to_hole"_s, u"b%1"_s.arg(5 + 5 * i)}}));
    QVERIFY(bench.ready());
    QCOMPARE(bench.paper().sheet().holes().size(), 830);
    bench.pointAt(u"g1"_s);
    bench.paper().repaint();
    const double each = timing::best_within(16, [&bench] {
        QElapsedTimer timer;
        timer.start();
        for (int column = 2; column <= 63; ++column) {
            bench.move(bench.hole(u"c%1"_s.arg(column)));
            bench.paper().repaint();
        }
        return static_cast<double>(timer.nsecsElapsed()) / 1e6 / 62;
    });
    qInfo("%.2f ms a move", each);
    QVERIFY2(each <= 16, qPrintable(QString::number(each)));
}

// A1: arrow keys, Enter and R alone.
void ViewportProtoTest::theKeyboardPlacesAPart() {
    const ProtoBench bench;
    QVERIFY(bench.half());
    QVERIFY(bench.add(u"resistor"_s, u"R"_s) && bench.put(u"R1"_s, u"c5"_s, u"c9"_s) && bench.ready());
    auto &paper = bench.paper();
    paper.select(u"R1"_s);
    paper.setFocus();
    QTest::keyClick(&paper, Qt::Key_Right);
    QCOMPARE(paper.cursorHole(), u"c5"_s);
    QTest::keyClick(&paper, Qt::Key_Return);
    QVERIFY(paper.isHolding());
    for (int i = 0; i < 3; ++i)
        QTest::keyClick(&paper, Qt::Key_Right);
    QTest::keyClick(&paper, Qt::Key_Up);
    QVERIFY(bench.ready());
    QCOMPARE(paper.cursorHole(), u"d8"_s);
    QTest::keyClick(&paper, Qt::Key_Return);
    QVERIFY(bench.ready());
    QVERIFY(!paper.isHolding());
    QCOMPARE(bench.holesOf(u"R1"_s), QStringList({u"d12"_s, u"d8"_s}));
}

// I3: a lead is dragged to another hole; a hole that is too near is refused, and nothing changes.
void ViewportProtoTest::aLeadStretches() {
    const ProtoBench bench;
    QVERIFY(bench.half());
    QVERIFY(bench.add(u"resistor"_s, u"R"_s) && bench.put(u"R1"_s, u"b10"_s, u"b14"_s) && bench.ready());
    bench.drag(bench.hole(u"b14"_s), bench.hole(u"b18"_s));
    QCOMPARE(bench.holesOf(u"R1"_s), QStringList({u"b10"_s, u"b18"_s}));
    bench.drag(bench.hole(u"b18"_s), bench.hole(u"b11"_s), false);
    QVERIFY(!bench.paper().note().isEmpty());
    bench.letGo(bench.hole(u"b11"_s));
    QCOMPARE(bench.holesOf(u"R1"_s), QStringList({u"b10"_s, u"b18"_s}));
    // Dragged by its body it keeps its length.
    const auto middle = (bench.hole(u"b10"_s) + bench.hole(u"b18"_s)) / 2;
    bench.drag(middle, middle + bench.hole(u"d13"_s) - bench.hole(u"b10"_s));
    QCOMPARE(bench.holesOf(u"R1"_s), QStringList({u"d13"_s, u"d21"_s}));
}

// The rails take a net, a part goes back to the list, and the board can be deleted, with undo.
void ViewportProtoTest::railsAndRemoval() {
    const ProtoBench bench;
    QVERIFY(bench.half());
    QVERIFY(bench.add(u"resistor"_s, u"R"_s) && bench.make(u"add_net"_s, {{u"name"_s, u"5V"_s}, {u"role"_s, u"supply"_s}, {u"pins"_s, QJsonArray{u"R1.1"_s}}}));
    QVERIFY(bench.put(u"R1"_s, u"b10"_s, u"b14"_s) && bench.ready());
    auto *rail = bench.in<QComboBox>(u"rail+"_s);
    QVERIFY(rail);
    const int row = rail->findText(u"5V"_s);
    QVERIFY(row >= 0);
    rail->setCurrentIndex(row);
    emit rail->activated(row);
    QVERIFY(bench.ready());
    bench.pointAt(u"+3"_s);
    QVERIFY2(bench.paper().note().endsWith(u"5V"_s), qPrintable(bench.paper().note()));

    // The menu of the part has Export circuit too.
    bench.paper().select(u"R1"_s);
    emit bench.paper().menuWanted(u"R1"_s, bench.window.mapToGlobal(QPoint(50, 50)), {});
    auto *menu = bench.mode().page().findChild<QMenu *>(u"boardMenu"_s);
    QVERIFY(menu);
    const auto actions = menu->actions();
    QVERIFY(std::ranges::any_of(actions, [](const QAction *one) { return one->text().startsWith(u"Export c"_s); }));
    menu->close();
    bench.click(u"protoOff"_s);
    QVERIFY(bench.ready());
    QVERIFY(bench.paper().board()[u"parts"].toArray().isEmpty());
    QCOMPARE(bench.paper().board()[u"unplaced"].toArray().size(), 1);
    bench.click(u"SCR-ELEC-01.E18"_s);
    QVERIFY(bench.ready());
    QCOMPARE(bench.boards(), 0);
    QTRY_VERIFY(!bench.mode().isShown());
    QVERIFY(!treeRow(bench, u"Breadboard layout"_s));
    bench.project.undo();
    QVERIFY(bench.ready());
    QCOMPARE(bench.boards(), 1);
    QVERIFY(treeRow(bench, u"Breadboard layout"_s));
}

// One circuit on a breadboard and a milled board: the page changes with the board, and Route offers the milled one.
void ViewportProtoTest::severalBoards() {
    const ProtoBench bench;
    QVERIFY(bench.make(u"add_layout"_s, {{u"type"_s, u"milled"_s}, {u"width"_s, 60}, {u"height"_s, 40}}));
    QVERIFY(bench.make(u"add_layout"_s, {{u"type"_s, u"breadboard-mini"_s}}));
    QVERIFY(bench.add(u"resistor"_s, u"R"_s));
    emit bench.window.findChild<ModelTree *>()->boardWanted(u"layout-2"_s);
    QVERIFY(bench.ready());
    QVERIFY(bench.paper().isProto());
    QCOMPARE(bench.paper().sheet().holes().size(), 170);
    QCOMPARE(bench.paper().board()[u"unplaced"].toArray().size(), 1);
    QVERIFY(!bench.in<QWidget>(u"boardWidth"_s)->isVisible());
    bench.window.tools().start(u"route"_s);
    QVERIFY2(bench.said().contains(u"milled"_s), qPrintable(bench.said()));
    QVERIFY(bench.window.tools().active().isEmpty());
    emit bench.window.findChild<ModelTree *>()->boardWanted(u"layout-1"_s);
    QVERIFY(bench.ready());
    QVERIFY(!bench.paper().isProto());
    QVERIFY(bench.in<QWidget>(u"boardWidth"_s)->isVisible());
    QCOMPARE(bench.paper().board()[u"unplaced"].toArray().size(), 1);
}

// A2: in shades of grey the lit holes still differ from the others, by their ring and the bar that joins them.
void ViewportProtoTest::joinedHolesWithoutColour() {
    const ProtoBench bench;
    QVERIFY(bench.half());
    const auto grey = [&bench] { return bench.paper().grab().toImage().convertToFormat(QImage::Format_Grayscale8); };
    const auto before = grey();
    bench.pointAt(u"g19"_s);
    const auto after = grey();
    const double ratio = after.devicePixelRatio();
    const auto changed = [&](const QString &name) {
        const auto middle = QPointF(bench.at(bench.hole(name).x(), bench.hole(name).y())) * ratio;
        const int reach = static_cast<int>((bench.paper().toWidget({HoleSheet::PITCH / 2, 0}).x() - bench.paper().toWidget({}).x()) * ratio);
        int count = 0;
        for (int y = -reach; y <= reach; ++y)
            for (int x = -reach; x <= reach; ++x)
                count += std::abs(qGray(before.pixel(middle.toPoint() + QPoint(x, y))) - qGray(after.pixel(middle.toPoint() + QPoint(x, y)))) > 40 ? 1 : 0;
        return count;
    };
    QVERIFY(changed(u"j19"_s) > 10);
    QCOMPARE(changed(u"j15"_s), 0);
    QCOMPARE(changed(u"c12"_s), 0);
}

// A breadboard has no body, so there is nothing that a machine could cut (R-CAM-003).
void ViewportProtoTest::noJobForABreadboard() {
    const ProtoBench bench;
    QVERIFY(bench.make(u"add_layout"_s, {{u"type"_s, u"breadboard-half"_s}}) && bench.open());
    auto &cam = *bench.window.findChild<CamMode *>();
    bench.window.tools().start(u"job_setup"_s);
    QVERIFY(bench.ready() && QTest::qWaitFor([&cam] { return !cam.isReading() && !cam.machines().isReading(); }, 30000));
    QVERIFY(cam.panel().isVisible());
    QCOMPARE(cam.panel().findChild<QComboBox *>(u"jobBody"_s)->count(), 0);
    QCOMPARE(cam.panel().findChild<QLabel *>(u"jobProblem"_s)->text(), u"Draw a part first. A job cuts a body."_s);
    QVERIFY(!cam.panel().findChild<QAbstractButton *>(u"jobOk"_s)->isEnabled());
}

QTEST_MAIN(ViewportProtoTest)
#include "viewport_proto_test.moc"
