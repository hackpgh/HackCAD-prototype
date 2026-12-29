// Dragging a library part into the model, its ghost cut, the chip of its mode, and where machines move (SCR-LIB-02 E5, E8, E9, S1 to
// S4, I1 to I3; R-LIB-012, R-LIB-013; UXR-LIB-002 C1).
#include "../core/timing.h"
#include "library_details.h"
#include "library_drag.h"
#include "library_placing.h"
#include "library_rail.h"
#include "model_tree.h"
#include "preview_ghost.h"
#include "theme.h"
#include "timeline.h"
#include "travel_envelope.h"
#include "viewport_fixture.h"
#include "waiting.h"

#include <QAction>
#include <QComboBox>
#include <QDir>
#include <QDragEnterEvent>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QMimeData>
#include <QPushButton>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QToolButton>
#include <QTreeWidget>
#include <QtTest>

#include <memory>

using namespace Qt::StringLiterals;

namespace {

QJsonObject cut(const QString &diameter, const QString &depth, const QString &x = u"0 mm"_s, const QString &y = u"0 mm"_s) {
    return {{u"shape"_s, u"cylinder"_s}, {u"diameter"_s, diameter}, {u"top"_s, u"0 mm"_s}, {u"depth"_s, depth}, {u"x"_s, x}, {u"y"_s, y}};
}

// A NEMA 17 stepper motor in the member's library: a boss of 22 mm, 2 mm deep, and four M3 screws on a square of 31 mm (NEMA ICS 16).
bool writeMotor(const QString &profile) {
    QFile built(u"" HACKCAD_DATA "/library/disc-magnet.json"_s);
    if (!QDir(profile).mkpath(u"library"_s) || !built.open(QIODevice::ReadOnly))
        return false;
    auto part = QJsonDocument::fromJson(built.readAll()).object();
    part[u"id"_s] = u"nema-17"_s;
    part[u"name"_s] = u"NEMA 17"_s;
    part[u"sizes"_s] = QJsonArray{QJsonObject{{u"name"_s, u"NEMA 17"_s}, {u"values"_s, QJsonObject{{u"outside"_s, u"42.3 mm"_s}, {u"h"_s, u"40 mm"_s}}}}};
    const auto low = u"-15.5 mm"_s, high = u"15.5 mm"_s;
    part[u"footprint"_s] = QJsonArray{cut(u"22 mm"_s, u"2 mm"_s), cut(u"3.4 mm"_s, u"10 mm"_s, high, high), cut(u"3.4 mm"_s, u"10 mm"_s, low, high),
                                      cut(u"3.4 mm"_s, u"10 mm"_s, low, low), cut(u"3.4 mm"_s, u"10 mm"_s, high, low)};
    auto metadata = part[u"metadata"_s].toObject();
    metadata[u"bom"_s] = u"NEMA 17 stepper motor"_s;
    metadata[u"mode"_s] = u"footprint"_s;
    metadata[u"bought"_s] = true;
    part[u"metadata"_s] = metadata;
    const auto write = [&](const QString &name) {
        QFile file(QDir(profile).filePath(u"library/%1.json"_s.arg(name)));
        return file.open(QIODevice::WriteOnly) && file.write(QJsonDocument(part).toJson()) > 0;
    };
    if (!write(u"nema-17"_s))
        return false;
    // The same with a cheek on each side that holds it.
    const auto cheek = [](const QString &x) {
        return QJsonObject{{u"shape"_s, u"slot"_s}, {u"diameter"_s, u"3 mm"_s}, {u"length"_s, u"30 mm"_s}, {u"top"_s, u"20 mm"_s}, {u"depth"_s, u"20 mm"_s}, {u"x"_s, x}, {u"y"_s, u"0 mm"_s}};
    };
    part[u"id"_s] = u"held-motor"_s;
    part[u"name"_s] = u"Held motor"_s;
    part[u"mount"_s] = QJsonObject{{u"name"_s, u"Motor mount"_s}, {u"add"_s, QJsonArray{cheek(u"24 mm"_s), cheek(u"-24 mm"_s)}}};
    return write(u"held-motor"_s);
}

// A project with a plate of 200 × 200 × 12 mm seen from above, and the library with the motor in it.
struct Placing : Opened {
    QTemporaryDir profile;

    Placing() : Opened({}, {1500, 900}) {
        [&] {
            QVERIFY(writeMotor(profile.path()));
            settings.setProfileFolder(profile.path());
            runCommand(project, "create_part", R"({"name":"Plate"})");
            runCommand(project, "add_extrude", R"({"part":"part-1","width":200,"depth":200,"distance":12})");
            QVERIFY(rebuilt(project));
            rail().readLibrary();
            QVERIFY(QTest::qWaitFor([this] { return !rail().isReading(); }, 20000));
            QVERIFY(rail().parts() && rail().parts()->part(u"nema-17"_s));
            QVERIFY(QTest::qWaitFor([this] { return view.scene().bodies().size() == 1; }, 20000));
            top = view.scene().bodies().begin()->second->bounds.high.z;
            middle = (view.scene().bodies().begin()->second->bounds.low + view.scene().bodies().begin()->second->bounds.high) * 0.5;
            look(StandardView::top, {middle.x, middle.y, top}, 320, false);
        }();
    }
    double top = 0;
    Vec3 middle;

    LibraryRail &rail() { return *window.findChild<LibraryRail *>(); }
    LibraryDetails &details() { return *window.findChild<LibraryDetails *>(u"SCR-LIB-01.E4"_s); }
    LibraryPlacing &placing() { return *window.findChild<LibraryPlacing *>(); }
    TravelEnvelope &envelope() { return *window.findChild<TravelEnvelope *>(); }
    ModelTree &tree() { return *window.findChild<ModelTree *>(); }
    QString hint() { return window.findChild<QLabel *>(u"hint"_s)->toolTip() + window.findChild<QLabel *>(u"hint"_s)->text(); }
    QJsonArray inserted() {
        const auto seen = project.query(u"inserted_parts"_s);
        return seen ? QJsonDocument::fromJson(*seen).object()[u"parts"_s].toArray() : QJsonArray();
    }
    QTreeWidgetItem *row(const QString &id) {
        for (auto *item : window.findChild<QTreeWidget *>(u"parts"_s)->findItems(u"*"_s, Qt::MatchWildcard | Qt::MatchRecursive))
            if (item->data(0, Qt::UserRole).toString() == id)
                return item;
        return nullptr;
    }
    QToolButton *chip(const QString &id) {
        auto *item = row(id);
        return item ? qobject_cast<QToolButton *>(item->treeWidget()->itemWidget(item, 1)) : nullptr;
    }
    // A point of the top of the plate, from its middle.
    QPointF onPlate(double x, double y) const { return seen({middle.x + x, middle.y + y, top}); }

    template <typename Event> bool send(const LibraryInsertion &part, const QPointF &at) {
        const std::unique_ptr<QMimeData> data(LibraryDrag::dragData(part));
        Event event(at, Qt::CopyAction, data.get(), Qt::LeftButton, {});
        QApplication::sendEvent(&view, &event);
        return event.isAccepted();
    }
    bool dropPart(const LibraryInsertion &part, const QPointF &at) { return send<QDragEnterEvent>(part, at) && send<QDragMoveEvent>(part, at) && send<QDropEvent>(part, at); }
    bool ghostComes(int within) {
        return QTest::qWaitFor([this] { return placing().ghost().isCurrent() && placing().ghost().body(); }, within);
    }
    double volume() {
        double sum = 0;
        const auto &body = *view.bodies().bodies().begin()->second;
        for (std::size_t i = 0; i + 2 < body.triangles.size(); i += 3) {
            const auto at = [&](std::size_t n) {
                const auto &p = body.vertices[body.triangles[n]].position;
                return Vec3{p[0], p[1], p[2]};
            };
            sum += dot(at(i), cross(at(i + 1), at(i + 2))) / 6;
        }
        return sum;
    }
};

const LibraryInsertion MOTOR{.part = u"nema-17"_s, .size = u"NEMA 17"_s, .mode = u"footprint"_s, .settings = {}};
const LibraryInsertion HELD{.part = u"held-motor"_s, .size = u"NEMA 17"_s, .mode = u"mount"_s, .settings = {}};
const LibraryInsertion SHAPEOKO{.part = u"shapeoko-3-xl"_s, .size = {}, .mode = u"reference"_s, .settings = {}};

} // namespace

class LibraryPlacingTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();

    void theGhostCutFollowsTheDrag();
    void enterAddsThePartWhereItWasDropped();
    void escapeTakesItOffTheFaceFirst();
    void overNothingItStandsOnTheGround();
    void anythingElseEndsIt();
    void aCardIsDragged();
    void theChipSaysAndChangesTheMode();
    void aMountIsAStepOfItsOwn();
    void theTravelBoxIsDrawnUntilSwitchedOff();
    void bodiesInTheTravelBoxAreNamed();
};

VIEWPORT_INIT_TEST_CASE(LibraryPlacingTest)

// R-LIB-013 TC-1: over 20 movements the red ghost of the bore and the four holes is under the motor within 100 ms; Esc twice leaves
// nothing behind.
void LibraryPlacingTest::theGhostCutFollowsTheDrag() {
    Placing window;
    const QSignalSpy changes(&window.project, &Project::changed); // one for each change of the document
    const auto before = window.volume();
    QVERIFY(window.send<QDragEnterEvent>(MOTOR, window.onPlate(-60, -40)));
    QVERIFY(window.ghostComes(5000)); // the first also reads the part
    constexpr double LIMIT = 100; // ms (R-LIB-013 C2)
    double slowest = 0;
    for (int i = 1; i <= 20 && slowest <= LIMIT; ++i) { // one place that is too slow in every try is enough
        const double y = -40 + 4 * i;
        double x = -60 + 6 * i - 0.5;
        bool comes = true;
        slowest = std::max(slowest, timing::best_within(LIMIT, [&] {
            x += 0.5; // a place where no ghost was before
            QElapsedTimer clock;
            clock.start();
            comes = comes && window.send<QDragMoveEvent>(MOTOR, window.onPlate(x, y)) && window.ghostComes(20000);
            return static_cast<double>(clock.nsecsElapsed()) / 1e6;
        }));
        QVERIFY2(comes, qPrintable(window.placing().ghost().reason()));
        const auto &ghost = window.placing().ghost();
        QVERIFY(ghost.removes() && !ghost.isFailed());
        const auto box = ghost.body()->bounds;
        QVERIFY(std::abs((box.low.x + box.high.x) / 2 - window.middle.x - x) < 0.6); // the pointer is on whole pixels
        QVERIFY(std::abs((box.low.y + box.high.y) / 2 - window.middle.y - y) < 0.6);
        QVERIFY(std::abs(box.high.x - box.low.x - 34.4) < 0.1); // 31 and the width of a screw hole
        QVERIFY(std::abs(box.high.z - window.top) < 0.01 && std::abs(box.low.z - window.top + 10) < 0.01);
    }
    qInfo() << "Slowest ghost:" << slowest << "ms";
    QVERIFY2(slowest <= LIMIT, qPrintable(QString::number(slowest)));

    render::View drawn;
    const auto colours = viewColours(window.view.palette());
    window.placing().draw(drawn, colours);
    QVERIFY(std::ranges::any_of(drawn.layers, [&](const render::Layer &layer) {
        return layer.body == window.placing().ghost().body() && std::abs(layer.fill.red - colours.ghostFailed.redF()) < 0.01 && layer.fill.alpha < 0.5 && layer.through;
    }));

    QVERIFY(window.send<QDropEvent>(MOTOR, window.onPlate(60, 40)));
    QTest::keyClick(&window.view, Qt::Key_Escape);
    QTest::keyClick(&window.view, Qt::Key_Escape);
    QVERIFY(!window.placing().isPlacing());
    QVERIFY(!window.placing().ghost().body());
    QCOMPARE(changes.size(), 0);
    QCOMPARE(window.volume(), before);
    QVERIFY(window.inserted().isEmpty());
}

// R-ASM-007 C1, C5: what holds the part is a step of the body it stands on; without the part, History offers to delete it.
void LibraryPlacingTest::aMountIsAStepOfItsOwn() {
    Placing window;
    const auto before = window.volume();
    QVERIFY(window.dropPart(HELD, window.onPlate(0, 0)));
    QTest::keyClick(&window.view, Qt::Key_Return);
    QVERIFY(rebuilt(window.project));
    QCOMPARE(window.inserted().size(), 1);
    const auto part = window.inserted()[0].toObject()[u"feature"_s].toString();
    const auto isHeld = [&] { return window.volume() > before + 1000; }; // the cheeks have about 3900 mm³, the holes take 1100 to 1300
    QVERIFY(QTest::qWaitFor(isHeld, 5000));

    auto &history = *window.window.findChild<Timeline *>();
    QString mount;
    const auto parts = window.project.history();
    QVERIFY(parts);
    for (const auto &one : *parts)
        for (const auto &step : one.steps)
            if (step.name == u"Motor mount"_s) {
                mount = step.id;
                QVERIFY(step.gone.isEmpty());
            }
    QVERIFY(!mount.isEmpty());
    const std::unique_ptr<QMenu> held(history.menu(mount));
    QVERIFY(!held->findChild<QAction *>(u"deleteGone"_s));

    QVERIFY(runCommand(window.project, "delete_feature", "{\"feature\":\"" + part.toUtf8() + "\"}"));
    QVERIFY(rebuilt(window.project));
    QVERIFY(QTest::qWaitFor([&] { return std::abs(window.volume() - before) < 1; }, 5000));
    const std::unique_ptr<QMenu> left(history.menu(mount));
    auto *remove = left->findChild<QAction *>(u"deleteGone"_s);
    QVERIFY(remove);
    remove->trigger();
    QVERIFY(QTest::qWaitFor([&] { return !history.button(mount); }, 5000));
}

// SCR-LIB-02 I2: the drop changes nothing yet; a click moves the part; Enter adds it, joined to the face, as one step of undo.
void LibraryPlacingTest::enterAddsThePartWhereItWasDropped() {
    Placing window;
    const auto before = window.volume();
    const QSignalSpy changes(&window.project, &Project::changed); // one for each change of the document
    QVERIFY(window.dropPart(MOTOR, window.onPlate(0, 0)));
    QVERIFY(window.placing().waits() && window.placing().isSeated());
    QVERIFY(window.hint().contains(u"Enter adds NEMA 17 here"_s));
    QCOMPARE(changes.size(), 0);
    window.click(window.onPlate(40, 30));
    QVERIFY(window.placing().waits());
    QVERIFY(window.ghostComes(5000));
    QTest::keyClick(&window.view, Qt::Key_Return);
    QVERIFY(!window.placing().isPlacing());
    QVERIFY(rebuilt(window.project));
    const auto part = window.inserted().at(0).toObject();
    QCOMPARE(part[u"as"_s].toString(), u"footprint"_s);
    QCOMPARE(part[u"joint"_s].toObject()[u"body"_s].toString(), QString::fromStdString(window.view.bodies().bodies().begin()->first));
    const auto at = part[u"at"_s].toArray();
    QVERIFY(std::abs(at[9].toDouble() - window.middle.x - 40) < 0.6 && std::abs(at[10].toDouble() - window.middle.y - 30) < 0.6);
    QVERIFY(std::abs(at[11].toDouble() - window.top) < 1e-3);
    QVERIFY(window.volume() < before - 1000); // the boss alone is 760 mm³, the screws 4 × 91
    window.project.undo();
    QVERIFY(rebuilt(window.project));
    QVERIFY(window.inserted().isEmpty());
    QVERIFY(std::abs(window.volume() - before) < 1);
}

// SCR-LIB-02 I2, S5: the first Esc leaves the part where it is, free; Enter then adds it without holes.
void LibraryPlacingTest::escapeTakesItOffTheFaceFirst() {
    Placing window;
    const auto before = window.volume();
    QVERIFY(window.dropPart(MOTOR, window.onPlate(20, 10)));
    QVERIFY(window.ghostComes(5000));
    QTest::keyClick(&window.view, Qt::Key_Escape);
    QVERIFY(window.placing().waits() && !window.placing().isSeated());
    QVERIFY(!window.placing().ghost().body());
    QTest::keyClick(&window.view, Qt::Key_Enter);
    QVERIFY(rebuilt(window.project));
    const auto part = window.inserted().at(0).toObject();
    QVERIFY(!part.contains(u"joint"_s));
    QVERIFY(std::abs(part[u"at"_s].toArray()[9].toDouble() - window.middle.x - 20) < 0.6);
    QVERIFY(std::abs(window.volume() - before) < 1);
}

// SCR-LIB-02 S1: beside the model the part stands on the ground plane, free; one Esc removes it.
void LibraryPlacingTest::overNothingItStandsOnTheGround() {
    Placing window;
    window.look(StandardView::top, {window.middle.x, window.middle.y, 0}, 400, false);
    QVERIFY(window.dropPart(MOTOR, window.seen({window.middle.x + 150, window.middle.y, 0})));
    QVERIFY(window.placing().waits() && !window.placing().isSeated());
    QVERIFY(window.hint().contains(u"free"_s));
    QTest::keyClick(&window.view, Qt::Key_Return);
    QVERIFY(rebuilt(window.project));
    const auto at = window.inserted().at(0).toObject()[u"at"_s].toArray();
    QVERIFY(std::abs(at[9].toDouble() - window.middle.x - 150) < 0.6 && std::abs(at[11].toDouble()) < 1e-6);
    QVERIFY(window.dropPart(MOTOR, window.seen({window.middle.x - 150, window.middle.y, 0})));
    QTest::keyClick(&window.view, Qt::Key_Escape);
    QVERIFY(!window.placing().isPlacing());
    QCOMPARE(window.inserted().size(), 1);
}

// A drag that leaves the view, a drag of something else and an undo leave nothing wrong behind.
void LibraryPlacingTest::anythingElseEndsIt() {
    Placing window;
    QVERIFY(window.send<QDragEnterEvent>(MOTOR, window.onPlate(0, 0)));
    QVERIFY(window.placing().isPlacing());
    QDragLeaveEvent leave;
    QApplication::sendEvent(&window.view, &leave);
    QVERIFY(!window.placing().isPlacing());

    QMimeData other; // of another HackCAD
    other.setData(u"application/x-hackcad-library-part"_s, "0 {\"part\":\"nema-17\"}");
    QVERIFY(LibraryDrag::insertionIn(other).part.isEmpty());

    QVERIFY(window.dropPart(MOTOR, window.onPlate(0, 0)));
    window.project.undo(); // the plate goes
    QVERIFY(rebuilt(window.project));
    QVERIFY(QTest::qWaitFor([&] { return !window.placing().isSeated(); }, 5000));
    window.project.create(u"print3d"_s);
    QVERIFY(!window.placing().isPlacing());
}

// SCR-LIB-01.I1: what a card carries is the part in the size and the mode that the card has.
void LibraryPlacingTest::aCardIsDragged() {
    const std::unique_ptr<QMimeData> data(LibraryDrag::dragData({.part = u"t-track"_s, .size = u"3/4 in"_s, .mode = u"part"_s, .settings = {{u"L"_s, u"12 in"_s}}}));
    const auto carried = LibraryDrag::insertionIn(*data);
    QCOMPARE(carried.part, u"t-track"_s);
    QCOMPARE(carried.size, u"3/4 in"_s);
    QCOMPARE(carried.mode, u"part"_s);
    QCOMPARE(carried.settings.value(u"L"_s), u"12 in"_s);

    int asked = 0;
    QWidget card;
    card.resize(100, 100);
    new LibraryDrag(
        card,
        [&asked](const QPoint &) {
            ++asked;
            return LibraryInsertion();
        },
        [](const QPoint &) { return QPixmap(); });
    QTest::mousePress(&card, Qt::LeftButton, {}, {10, 10}); // no part there: no drag starts
    QTest::mouseMove(&card, {60, 60});
    QTest::mouseRelease(&card, Qt::LeftButton, {}, {60, 60});
    QCOMPARE(asked, 1);
}

// R-LIB-013 TC-2, UXR-LIB-002 C1: each mode has its chip; Reference in the menu of the Footprint's chip takes the holes away.
void LibraryPlacingTest::theChipSaysAndChangesTheMode() {
    Placing window;
    const auto before = window.volume();
    const std::array places{QPointF(-60, 0), QPointF(0, 0), QPointF(60, 0)};
    const std::array modes{u"footprint"_s, u"part"_s, u"reference"_s};
    for (int i = 0; i < 3; ++i) {
        auto motor = MOTOR;
        motor.mode = modes[i];
        QVERIFY(window.dropPart(motor, window.onPlate(places[i].x(), places[i].y() - 60)));
        QTest::keyClick(&window.view, Qt::Key_Return);
        QVERIFY(rebuilt(window.project));
        QCOMPARE(window.inserted().size(), i + 1);
    }
    QVERIFY(window.volume() < before - 1000);
    QStringList chips;
    for (int i = 1; i <= 3; ++i) {
        auto *chip = window.chip(u"library_part-%1"_s.arg(i));
        QVERIFY(chip);
        chips << chip->text();
    }
    QCOMPARE(chips, (QStringList{u"Footprint"_s, u"Part"_s, u"Reference"_s}));

    window.chip(u"library_part-1"_s)->click();
    auto *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
    QVERIFY(menu);
    auto *reference = menu->findChild<QAction *>(u"insertAs-reference"_s);
    QVERIFY(reference);
    QCOMPARE(reference->text(), u"Reference · not in the parts list, not exported"_s);
    QCOMPARE(menu->findChild<QAction *>(u"insertAs-part"_s)->text(), u"Part · in the parts list, not exported"_s); // bought
    menu->setActiveAction(reference);
    QTest::keyClick(menu, Qt::Key_Return);
    QVERIFY(rebuilt(window.project));
    QCOMPARE(window.chip(u"library_part-1"_s)->text(), u"Reference"_s);
    QVERIFY(std::abs(window.volume() - before) < 1);
    window.project.undo();
    QVERIFY(rebuilt(window.project));
    QCOMPARE(window.chip(u"library_part-1"_s)->text(), u"Footprint"_s);
}

// R-LIB-012 TC-1: a machine is offered as Reference only; its travel box has dashed edges until Travel envelope is off.
void LibraryPlacingTest::theTravelBoxIsDrawnUntilSwitchedOff() {
    Placing window;
    window.details().showPart(window.rail().parts(), u"shapeoko-3-xl"_s);
    auto *mode = window.details().findChild<QComboBox *>(u"libraryMode"_s);
    QCOMPARE(mode->count(), 1);
    QCOMPARE(mode->currentData().toString(), u"reference"_s);
    window.details().findChild<QPushButton *>(u"libraryInsert"_s)->click();
    QVERIFY(rebuilt(window.project));
    QVERIFY(QTest::qWaitFor([&] { return !window.envelope().isReading() && window.envelope().machines().size() == 1; }, 20000));
    const auto machine = window.envelope().machines().first();
    const auto size = machine.high - machine.low; // R-CAM-004 C6
    QVERIFY(std::abs(size.x - 812) < 0.1 && std::abs(size.y - 406) < 0.1 && std::abs(size.z - 76) < 0.1);
    {
        const std::unique_ptr<QMenu> menu(window.tree().modeMenu(machine.step));
        QVERIFY(!menu->findChild<QAction *>(u"insertAs-part"_s));
        QVERIFY(menu->findChild<QAction *>(u"travelEnvelope"_s)->isChecked());
    }

    // Close up, so that a gap between two dashes is wider than what is looked at.
    const Vec3 middle{(machine.low.x + machine.high.x) / 2, machine.low.y, machine.high.z};
    window.look(StandardView::top, middle, 200, false);
    const auto coloured = [&] { // how much of the front edge of the box is drawn in the colour of a reference or of the check
        const auto colours = viewColours(window.view.palette());
        const auto picture = window.view.offScreen();
        const double ratio = window.view.devicePixelRatio();
        int found = 0, all = 0;
        for (double x = middle.x - 80; x < middle.x + 80; x += 1, ++all)
            for (const auto &tint : {colours.reference, colours.ghostCheck})
                if (hasColour(picture, window.seen({x, machine.low.y, machine.high.z}) * ratio, tint, 1, 24)) {
                    ++found;
                    break;
                }
        return double(found) / all;
    };
    QTRY_VERIFY_WITH_TIMEOUT(coloured() > 0.3, 5000);
    const auto on = coloured();
    QVERIFY2(on < 0.95, qPrintable(QString::number(on))); // dashes, not a line
    {
        const std::unique_ptr<QMenu> menu(window.tree().modeMenu(machine.step));
        menu->findChild<QAction *>(u"travelEnvelope"_s)->trigger();
    }
    QVERIFY(!window.envelope().isShown(machine.step));
    QTRY_VERIFY_WITH_TIMEOUT(coloured() < on / 3, 5000);
}

// R-LIB-012 C4: the tree names the bodies that reach into the travel box, and no longer when they do not.
void LibraryPlacingTest::bodiesInTheTravelBoxAreNamed() {
    Placing window;
    QVERIFY(window.dropPart(SHAPEOKO, window.seen({window.middle.x + 5, window.middle.y + 5, 0})));
    QVERIFY(window.placing().isPlacing());
    window.placing().escape(); // off the plate
    if (window.placing().isPlacing())
        QVERIFY(window.placing().accept());
    QVERIFY(rebuilt(window.project));
    runCommand(window.project, "create_part", R"({"name":"Post"})");
    runCommand(window.project, "add_extrude", R"({"part":"part-3","width":20,"depth":20,"distance":200})");
    QVERIFY(rebuilt(window.project));
    QVERIFY(QTest::qWaitFor([&] { return !window.envelope().isReading() && !window.envelope().machines().isEmpty(); }, 20000));
    QVERIFY2(window.envelope().machines().first().inside.contains(u"Post"_s), qPrintable(window.envelope().machines().first().inside.join(u',')));
    const auto step = window.envelope().machines().first().step;
    QVERIFY(window.row(step)->toolTip(0).contains(u"Post"_s));
    window.project.undo();
    QVERIFY(rebuilt(window.project));
    QVERIFY(QTest::qWaitFor([&] { return !window.envelope().isReading(); }, 20000));
    QVERIFY(!window.envelope().machines().first().inside.contains(u"Post"_s));
    QVERIFY(!window.row(step)->toolTip(0).contains(u"Post"_s));
}

QTEST_MAIN(LibraryPlacingTest)
#include "library_placing_test.moc"
