// The Drawing workspace (SCR-DRAW-01): a sheet of a block in third angle with its front view chosen, a project without sheets,
// a sheet whose part was deleted, which keeps its lines, the sizes of the model on the sheet, one of them whose hole is gone, a pocket
// whose depth the sheet does not show yet, a section and a detail of it, and a hole table with a row
// under the pointer. Then a plate with finish symbols, datums and a geometric tolerance: the panel of the tool Tolerance with a position
// that is about to be added, and the frame that waits as the face of a datum lost its letter.
#include "../core/marked_plate_commands.h"
#include "drawing_window.h"
#include "screen_states.h"

#include "drawing_mode.h"
#include "drawing_page.h"
#include "face_tool.h"
#include "left_behind.h"
#include "project.h"
#include "sheet_paper.h"
#include "sheet_symbols.h"
#include "start_window.h"
#include "symbol_properties.h"
#include "value_field.h"
#include "waiting.h"
#include "workspace_frame.h"

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QJsonArray>
#include <QJsonObject>
#include <QLineEdit>
#include <QtTest>

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

const QString NO_SHEETS = u"no sheets"_s, DELETED = u"part deleted"_s, SIZES = u"dimensions"_s, LOST = u"lost dimension"_s,
              DEPTH = u"hidden depth"_s, CUT = u"section and detail"_s, HOLES = u"hole table"_s,
              TOLERANCE = u"geometric tolerance"_s, NO_DATUM = u"datum gone"_s;

// The plate of R-DRW-010 with two finish symbols, and its bore 0.1 in place to two datums: about to be added, or with one of them gone.
bool openTolerance(Project &project, DrawingMode &mode, DrawingPage &page, bool isGone) {
    auto &paper = page.paper();
    const auto settle = [&] {
        return QTest::qWaitFor([&] { return !page.isReading() && (!mode.faceTool()->isOn() || mode.faceTool()->isReady()) && !mode.symbolProperties()->isReading(); }, 20000);
    };
    const auto click = [&](QPointF at) {
        QTest::mouseClick(&paper, Qt::LeftButton, {}, paper.screenAt(at).toPoint());
        return settle();
    };
    const auto start = [&](const QString &tool) {
        page.window()->findChild<QAction *>(tool)->trigger();
        return settle();
    };
    const auto button = [&](const QString &name) { return page.window()->findChild<QAbstractButton *>(name); };
    if (!start(u"drawing-finish"_s) || !click({78, 100}) || !click({101, 150}) || !start(u"drawing-tolerance"_s) || !click({101, 150}))
        return false;
    button(u"geometric-position"_s)->click();
    auto *value = page.window()->findChild<ValueField *>(u"geometricValue"_s)->line();
    QTest::keyClicks(value, u"0.1"_s);
    if (!click({80, 80}) || !click({80, 120}) || !isGone)
        return !isGone;
    button(u"geometricOk"_s)->click();
    if (!settle() || !runCommand(project, "remove_datum", R"({"mark":"face-mark-4"})") || !settle())
        return false;
    for (const auto &one : paper.symbols())
        if (isFrame(one.toObject()))
            paper.selectSymbol(SheetPaper::symbolKey(one.toObject()));
    return settle();
}

void openDrawing(Opened &opened, const QString &state) {
    auto &project = *opened.project;
    project.create(Project::Start{u"print3d"_s, u"bracket"_s, {}, {}});
    runCommand(project, "set_units", R"({"units":"mm"})");
    const bool withTolerance = state == TOLERANCE || state == NO_DATUM;
    if (withTolerance) {
        for (const auto &command : marked::plate_with_bore())
            if (!runWritten(project, command))
                return;
        if (!project.waitForRebuild())
            return;
    } else if (!runCommand(project, "create_part", R"({"name":"Bracket"})") ||
        !runCommand(project, "add_extrude", R"({"part":"part-1","width":60,"depth":30,"distance":20})") || !project.waitForRebuild())
        return;
    const bool withHole = state == SIZES || state == LOST, withSizes = withHole || state == HOLES;
    if (withHole && !runCommand(project, "add_hole",
                                 R"({"part":"part-1","kind":"simple","size":"custom","diameter":8,"through":true,"face":{"feature":"extrude-1",)"
                                 R"("path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"},"positions":[{"x":20,"y":15}]})"))
        return;
    const bool withPocket = state == DEPTH || state == CUT;
    if (withPocket && !runCommand(project, "add_hole",
                                  R"({"part":"part-1","kind":"simple","size":"custom","diameter":16,"depth":12,"face":{"feature":"extrude-1",)"
                                  R"("path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"},"positions":[{"x":20,"y":15}]})"))
        return;
    const QByteArray top = R"("face":{"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"},"positions":)";
    if (state == HOLES &&
        (!runCommand(project, "add_hole", R"({"part":"part-1","kind":"tapped","size":"M5","depth":10,)" + top + R"([{"x":8,"y":8},{"x":52,"y":22}]})") ||
         !runCommand(project, "add_hole", R"({"part":"part-1","kind":"counterbore","size":"custom","diameter":6.6,"head":11,"headDepth":6,"through":true,)" + top +
                                              R"([{"x":30,"y":15}]})")))
        return;
    if (state != NO_SHEETS &&
        !runCommand(project, "add_sheet",
                    R"({"parts":["part-1"],"size":"A4","projection":"third","layout":"plain","scale":1,)"
                    R"("views":[{"kind":"front","x":90,"y":90},{"kind":"top","x":90,"y":150},{"kind":"right","x":170,"y":90},)"
                    R"({"kind":"iso","x":220,"y":160}],"date":"2026-12-22"})"))
        return;
    if (state == CUT && (!runCommand(project, "add_section", R"({"sheet":"sheet-1","view":"top","from":{"x":50,"y":150},"to":{"x":130,"y":150},"at":{"x":90,"y":42}})") ||
                         !runCommand(project, "add_detail", R"({"sheet":"sheet-1","view":"front","centre":{"x":80,"y":98},"radius":9,"at":{"x":170,"y":150}})")))
        return;
    if (state == HOLES && !runCommand(project, "add_hole_table", R"({"sheet":"sheet-1","view":"top"})"))
        return;
    if (state == DELETED && !runCommand(project, "delete_part", R"({"part":"part-1"})"))
        return;
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    window->frame().setWorkspace(WorkspaceFrame::Drawing);
    auto *mode = window->frame().modes().find<DrawingMode>();
    auto *page = mode->page();
    const auto isRead = [&] { return QTest::qWaitFor([&] { return !page->isReading() && !mode->sheetImport()->isRunning(); }, 20000); };
    if (!page || !isRead())
        return;
    if (withSizes) {
        mode->sheetImport()->start();
        if (!isRead())
            return;
    }
    if (state == LOST) {
        if (!runCommand(project, "suppress_steps", R"({"features":["hole-1"],"suppressed":true})") || !project.waitForRebuild())
            return;
        QApplication::processEvents(); // the page hears of it
        if (!isRead())
            return;
        for (const auto &one : page->paper().dimensions())
            if (one.toObject()[u"state"].toString() == u"lost"_s)
                page->paper().selectDimension(one.toObject()[u"id"].toString());
    }
    if (state == HOLES) {
        const auto table = page->paper().holeTables().first().toObject();
        page->paper().selectTable(table[u"id"].toString());
        const auto row = table[u"rows"].toArray().first().toObject()[u"row"].toObject();
        QTest::mouseMove(&page->paper(), page->paper().screenAt({row[u"x"].toDouble() + 3, row[u"y"].toDouble() + 2}).toPoint());
    }
    if (withTolerance && !openTolerance(project, *mode, *page, state == NO_DATUM))
        return;
    if (state.isEmpty())
        page->paper().select(u"front"_s);
    settleLayout();
    if (!isRead())
        return;
    settleLayout();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-DRAW-01"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{NO_SHEETS, DELETED, SIZES, LOST, DEPTH, CUT, HOLES, TOLERANCE, NO_DATUM};
    screen.pictureStates = screen.states;
    screen.open = openDrawing;
    return screen;
}());

} // namespace
