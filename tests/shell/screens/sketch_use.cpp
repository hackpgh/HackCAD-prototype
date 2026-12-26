// The question of what to do with a sketch (DLG-SKETCH-05): the case's openings dropped on the open outline of the board, the pointer on
// Show as reference; and a sketch that is a reference already, which can only be added (S2).
// A NEMA 17 motor of the library dropped there, with the sides of its shape over the choices (S3), and its shape on the pointer beside a
// nut that was added and another motor that is a reference (SCR-LIB-01 I5).
#include "screen_states.h"
#include "sketch_window.h"

#include "left_behind.h"
#include "library_details.h"
#include "library_drag.h"
#include "library_rail.h"
#include "overlay_card.h"
#include "project.h"
#include "sketch_mode.h"
#include "sketch_overlays.h"
#include "start_window.h"
#include "workspace_frame.h"

#include <QAbstractButton>
#include <QApplication>
#include <QCheckBox>
#include <QDropEvent>
#include <QMimeData>
#include <QTabWidget>
#include <QtTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

const QString REFUSED = u"shown already"_s, PART = u"library part"_s, HELD = u"shape on the pointer"_s;

// Drops a part of the library on the open sketch, and waits for its sides.
bool drop(StartWindow &window, const LibraryInsertion &part, const QPointF &at) {
    const std::unique_ptr<QMimeData> data(LibraryDrag::dragData(part));
    QDragEnterEvent enter(at, Qt::CopyAction, data.get(), Qt::LeftButton, {});
    QApplication::sendEvent(&window.viewport(), &enter);
    QDropEvent let(at, Qt::CopyAction, data.get(), Qt::LeftButton, {});
    QApplication::sendEvent(&window.viewport(), &let);
    const auto &card = window.frame().sketchMode().overlays().card();
    return QTest::qWaitFor([&card] {
        const auto *top = card.findChild<QAbstractButton *>(u"seenTop"_s);
        return top && top->isEnabled() && !top->icon().isNull();
    }, 20000);
}

void openShapes(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>(); // the member's own library: none
    opened.settings->setProfileFolder(opened.folder->path());
    auto &project = *opened.project;
    project.create(Project::Start{u"print3d"_s, u"motor plate"_s, {}, {}});
    runCommand(project, "create_part", R"({"name":"Plate"})");
    auto window = openSketchWindow(opened, R"({"id":"line-1","kind":"line","start":[-60,-40],"end":[60,-40]},{"id":"line-2","kind":"line","start":[60,-40],"end":[60,40]},
        {"id":"line-3","kind":"line","start":[60,40],"end":[-60,40]},{"id":"line-4","kind":"line","start":[-60,40],"end":[-60,-40]})", {});
    if (!window)
        return;
    window->findChild<QTabWidget *>(u"SCR-SHELL-02.E5"_s)->setCurrentWidget(window->findChild<LibraryRail *>());
    const auto *rail = window->findChild<LibraryRail *>();
    if (!QTest::qWaitFor([rail] { return !rail->isReading(); }, 20000))
        return;
    const auto &view = window->viewport();
    const LibraryInsertion motor{.part = u"stepper-motor-nema-17"_s, .size = u"47 mm long"_s, .mode = u"reference"_s, .settings = {}};
    auto &mode = window->frame().sketchMode();
    const auto corner = [&view](double x, double y) { return QPointF(view.width() * x, view.height() * y); };
    if (state == PART) {
        if (!drop(*window, motor, {80, 60})) // a place that does not go with the size of the view
            return;
        auto &card = mode.overlays().card();
        QEnterEvent enter({5, 5}, {5, 5}, card.button(OverlayUse::reference)->mapToGlobal(QPointF(5, 5)));
        QApplication::sendEvent(card.button(OverlayUse::reference), &enter);
    } else {
        const LibraryInsertion nut{.part = u"hex-nut-metric"_s, .size = u"M8"_s, .mode = u"part"_s, .settings = {}};
        if (!drop(*window, nut, corner(0.3, 0.6)))
            return;
        mode.overlays().card().button(OverlayUse::add)->click();
        QTest::keyClick(&window->viewport(), Qt::Key_Return);
        if (!drop(*window, motor, corner(0.4, 0.4)))
            return;
        mode.overlays().card().findChild<QCheckBox *>(u"innerEdges"_s)->click();
        if (!QTest::qWaitFor([&mode] { return mode.overlays().card().button(OverlayUse::reference)->isEnabled(); }, 20000))
            return;
        mode.overlays().card().button(OverlayUse::reference)->click();
        QTest::keyClick(&window->viewport(), Qt::Key_Return);
        if (!drop(*window, motor, corner(0.6, 0.55)))
            return;
        mode.overlays().card().button(OverlayUse::add)->click();
    }
    QApplication::processEvents();
    opened.window = std::move(window);
}

void openQuestion(Opened &opened, const QString &state) {
    if (state == PART || state == HELD)
        return openShapes(opened, state);
    auto &project = *opened.project;
    project.create(Project::Start{u"print3d"_s, u"pocket arcade"_s, {}, {}});
    runCommand(project, "create_part", R"({"name":"Main board"})");
    auto window = openSketchWindow(opened, R"({"id":"line-1","kind":"line","start":[-60,-40],"end":[60,-40]},{"id":"line-2","kind":"line","start":[60,-40],"end":[60,40]},
        {"id":"line-3","kind":"line","start":[60,40],"end":[-60,40]},{"id":"line-4","kind":"line","start":[-60,40],"end":[-60,-40]})", {});
    if (!window || !runCommand(project, "create_part", R"({"name":"Case"})") ||
        !runCommand(project, "add_sketch", R"({"part":"part-2","entities":[{"id":"circle-1","kind":"circle","center":[-40,15],"radius":10},
            {"id":"circle-2","kind":"circle","center":[-40,-15],"radius":10}],"constraints":[]})") ||
        !runCommand(project, "rename_feature", R"({"feature":"sketch-2","name":"Case openings"})"))
        return;
    auto &overlays = window->frame().sketchMode().overlays();
    if (state == REFUSED && !overlays.take(u"sketch-2"_s, OverlayUse::reference))
        return;
    if (!overlays.ask(u"sketch-2"_s, QPoint(80, 60))) // a place that does not go with the size of the view
        return;
    if (state != REFUSED)
        overlays.preview(u"sketch-2"_s, OverlayUse::reference); // I1
    QApplication::processEvents();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"DLG-SKETCH-05"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{REFUSED, PART, HELD};
    screen.pictureStates = QStringList{REFUSED, HELD};
    screen.open = openQuestion;
    return screen;
}());

} // namespace
