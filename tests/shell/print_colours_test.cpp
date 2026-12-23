// Filaments and slots on the Print tab: R-PRT-004 TC-3, R-PRT-005 TC-3, SCR-PRINT-01 E2, E3, I2, I3, S5, A2.
#include "viewport_fixture.h"

#include "filament_panel.h"
#include "print_colours.h"
#include "print_scenes.h"
#include "printer_profiles.h"
#include "sketch_command.h"
#include "theme.h"
#include "workspace_tabs.h"

#include <QAction>
#include <QContextMenuEvent>
#include <QDropEvent>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QMimeData>

#include <array>
#include <memory>

using namespace Qt::StringLiterals;

class PrintColoursTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void filamentsGoOnBodiesAndUndoTakesThemBack();
    void theRowSaysTheWeightAndOneSlotIsAmber();
};

VIEWPORT_INIT_TEST_CASE(PrintColoursTest)

namespace {

struct Filament {
    int slot;
    QString material, colour;
};

// Silver, White, Black and Natural, as R-PRT-004 TC-3 names them.
const std::array FILAMENTS{Filament{.slot = 1, .material = u"PLA"_s, .colour = u"#A8A9AD"_s},
                           Filament{.slot = 2, .material = u"PLA"_s, .colour = u"#F4F4F4"_s},
                           Filament{.slot = 3, .material = u"PLA"_s, .colour = u"#1C1C1C"_s},
                           Filament{.slot = 4, .material = u"PETG"_s, .colour = u"#D9B97A"_s}};

// A project with cubes side by side on the ground, each a body of its own (extrude-1, extrude-2, …), and a printer of HackCAD.
struct Cubes : Opened {
    Cubes(const QString &printer, const std::vector<double> &sides) : Opened("") {
        if (!QTest::qWaitForWindowActive(&window))
            qWarning("the window did not become active");
        const PrinterProfiles profiles(settings);
        const auto *found = profiles.find(printer);
        QVERIFY(found);
        QVERIFY(project.execute(commandText(u"set_printer"_s, {{u"printer"_s, found->source}}, {})));
        print_scenes::Blocks blocks(project);
        QVERIFY(runCommand(project, "create_part", R"({"name":"Cubes"})"));
        double x = 0;
        for (const double side : sides) {
            QVERIFY(blocks.add(x, 0, side, side, side));
            centres.push_back({x + side / 2, side / 2, side});
            x += side + 15;
        }
        QVERIFY(project.waitForRebuild());
        window.findChild<WorkspaceSwitch *>()->go(WorkspaceSwitch::Print);
        look(StandardView::top, {x / 2, 10, 0}, 90, false);
        settle();
    }
    PrintColours &mode() const { return *window.findChild<PrintColours *>(); }
    FilamentPanel &panel() const { return mode().panel(); }
    void settle() {
        QVERIFY(QTest::qWaitFor([this] { return !project.rebuild().isRunning; }, 15000));
        for (int i = 0; i < 5; ++i)
            QTest::qWait(20);
    }
    // The slot of a body, as the core says.
    int slotOf(const QString &body) const {
        const auto map = QJsonDocument::fromJson(project.query(u"slot_map"_s).value_or(QByteArray())).object();
        for (const auto &value : map[u"bodies"].toArray())
            if (value[u"id"].toString() == body)
                return value[u"slot"].toInt();
        return 0;
    }
    // Drags the filament of a slot from the panel onto a point of the view, as Qt delivers it.
    void dropFilament(int slot, const QPointF &at, Qt::KeyboardModifiers keys = Qt::NoModifier) {
        const std::unique_ptr<QMimeData> data(FilamentPanel::dragData(slot));
        QDragEnterEvent enter(at, Qt::CopyAction, data.get(), Qt::LeftButton, keys);
        QApplication::sendEvent(&view, &enter);
        QVERIFY(enter.isAccepted());
        QDragMoveEvent move(at, Qt::CopyAction, data.get(), Qt::LeftButton, keys);
        QApplication::sendEvent(&view, &move);
        QVERIFY(move.isAccepted());
        QVERIFY(mode().isShown());
        QDropEvent drop(at, Qt::CopyAction, data.get(), Qt::LeftButton, keys);
        QApplication::sendEvent(&view, &drop);
        QVERIFY(drop.isAccepted());
    }
    std::vector<Vec3> centres;
};

// The pixel of a picture at a point of the view, which may have more pixels than points.
QRgb pixelAt(const QImage &picture, const QPointF &at, const QWidget &view) {
    return picture.pixel((at * picture.width() / view.width()).toPoint());
}

// The slot whose colour is nearest to that of a pixel.
int nearestSlot(QRgb pixel) {
    int best = 0, distance = 1000;
    for (const auto &filament : FILAMENTS)
        if (const int apart = difference(pixel, QColor(filament.colour).rgb()); apart < distance) {
            distance = apart;
            best = filament.slot;
        }
    return best;
}

} // namespace

// R-PRT-004 TC-3: a filament dragged onto a body, a slot from a body's menu in the view and the key 4 in the list each put one body on
// its slot; the body is drawn in that colour; three undos give slot 1 back to all of them.
void PrintColoursTest::filamentsGoOnBodiesAndUndoTakesThemBack() {
    Cubes at(u"bambu-p1s-ams"_s, {20, 20, 20});
    for (const auto &filament : FILAMENTS)
        QVERIFY(at.project.execute(commandText(
            u"set_filament"_s, {{u"slot"_s, filament.slot}, {u"material"_s, filament.material}, {u"colour"_s, filament.colour}}, {})));
    at.settle();
    QVERIFY(at.mode().isWorking());
    QVERIFY(!at.panel().isHidden()); // the window may be narrow, with the panels behind rails
    QCOMPARE(at.panel().bodies()->count(), 3);
    for (const auto *body : {"extrude-1", "extrude-2", "extrude-3"})
        QCOMPARE(at.slotOf(QString::fromLatin1(body)), 1);

    at.dropFilament(2, at.seen(at.centres[0]));
    at.settle();
    QCOMPARE(at.slotOf(u"extrude-1"_s), 2);

    const auto second = at.seen(at.centres[1]).toPoint();
    QContextMenuEvent right(QContextMenuEvent::Mouse, second, at.view.mapToGlobal(second));
    QApplication::sendEvent(&at.view, &right);
    auto *menu = at.view.findChild<QMenu *>(u"slotMenu"_s);
    QVERIFY(menu);
    QCOMPARE(menu->actions().size(), 4);
    auto *black = menu->findChild<QAction *>(u"slot3"_s);
    QVERIFY(black);
    QCOMPARE(black->text(), u"3 · PLA"_s);
    black->trigger();
    menu->close();
    at.settle();
    QCOMPARE(at.slotOf(u"extrude-2"_s), 3);

    at.window.selection().set({Item{.body = "extrude-3", .kind = Kind::body, .number = 0}});
    QCOMPARE(at.panel().markedBody(), u"extrude-3"_s);
    at.panel().bodies()->setFocus();
    QTest::keyClick(at.panel().bodies(), Qt::Key_4);
    at.settle();
    QCOMPARE(at.slotOf(u"extrude-3"_s), 4);

    at.window.selection().clear(); // a selected body is tinted
    QApplication::processEvents();
    const auto picture = at.view.capture();
    for (int body = 0; body < 3; ++body) {
        const auto pixel = pixelAt(picture, at.seen(at.centres[std::size_t(body)]), at.view);
        QVERIFY2(nearestSlot(pixel) == body + 2, qPrintable(u"body %1 is drawn in %2"_s.arg(body + 1).arg(QColor(pixel).name())));
    }

    for (int i = 0; i < 3; ++i)
        at.project.undo();
    at.settle();
    for (const auto *body : {"extrude-1", "extrude-2", "extrude-3"})
        QCOMPARE(at.slotOf(QString::fromLatin1(body)), 1);
    const auto before = at.view.capture();
    QCOMPARE(nearestSlot(pixelAt(before, at.seen(at.centres[0]), at.view)), 1);

    // With Shift the filament goes onto the face under the pointer, and the rest of the body keeps its slot (R-PRT-004 C2).
    at.dropFilament(4, at.seen(at.centres[0]), Qt::ShiftModifier);
    at.settle();
    QCOMPARE(at.slotOf(u"extrude-1"_s), 1);
    QApplication::processEvents();
    QCOMPARE(nearestSlot(pixelAt(at.view.capture(), at.seen(at.centres[0]), at.view)), 4);
}

// R-PRT-005 TC-3: on the Prusa MK4 a cube of 20 mm and one of 5 mm in white PLA weigh "about 5 g"; with the small one on slot 2 the
// panel says in amber that the printer prints one colour at a time (SCR-PRINT-01.S5).
void PrintColoursTest::theRowSaysTheWeightAndOneSlotIsAmber() {
    Cubes at(u"prusa-mk4"_s, {20, 5});
    QVERIFY(at.project.execute(
        commandText(u"set_filament"_s, {{u"slot"_s, 1}, {u"material"_s, u"PLA"_s}, {u"colour"_s, u"#FFFFFF"_s}}, {})));
    at.settle();
    QCOMPARE(at.panel().gramsOf(1), u"about 5 g"_s);
    QVERIFY(!at.panel().oneColour()->isVisibleTo(&at.panel()));
    QVERIFY(at.window.findChild<QWidget *>(u"SCR-PRINT-01.E2"_s)->isVisibleTo(&at.panel()));

    at.window.selection().set({Item{.body = "extrude-2", .kind = Kind::body, .number = 0}});
    at.panel().bodies()->setFocus();
    QTest::keyClick(at.panel().bodies(), Qt::Key_2);
    at.settle();
    QCOMPARE(at.slotOf(u"extrude-2"_s), 2);
    QVERIFY(at.panel().oneColour()->isVisibleTo(&at.panel()));
    QCOMPARE(at.panel().oneColour()->text(),
             u"This printer prints one colour at a time. Bodies are grouped by colour on separate plates."_s);
    QCOMPARE(at.panel().oneColour()->palette().color(QPalette::WindowText), checkColour(at.panel().palette()));
    QVERIFY(at.panel().bodies()->item(1)->text().contains(u"slot 2 is not on this printer"_s));
}

QTEST_MAIN(PrintColoursTest)
#include "print_colours_test.moc"
