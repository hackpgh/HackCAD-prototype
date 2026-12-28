// Cut list, Lumber order and Sheet layout (SCR-WOOD-08), in the whole window: the bookshelf of the mockup with its joined face frame,
// its order and its layout, an empty project (S1), a part that is larger than its sheet (S2), and parts without a stock (S3).
#include "screen_states.h"

#include "cabinet_table.h"
#include "cut_list_mode.h"
#include "project.h"
#include "selection.h"
#include "settings.h"
#include "start_window.h"
#include "tool_register.h"
#include "viewport.h"
#include "waiting.h"

#include <QTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_L1;
using Qt::StringLiterals::operator""_s;
using joinery_table::board;
using joinery_table::run;

const QString ORDER = u"order"_s, LAYOUT = u"layout"_s, EMPTY = u"nothing to cut"_s, TOO_LARGE = u"too large"_s, NO_STOCK = u"no stock"_s;

/** The sheet of the cabinet tests with its grain, as the plywood of the library has it. */
bool useSheet(Project &project) {
    auto sheet = cabinet_table::stock(u"own-birch"_s, u"3/4 in birch plywood"_s, u"sheet"_s, {0.71, 48, 96});
    sheet["grain"_L1] = true;
    return cabinet_table::use(project, sheet);
}

/** 36 1/2 in wide, 11 1/4 in deep and 60 in high, with a frame of lumber in front of it. The back rail extrude-12 is the last board. */
bool bookshelf(Project &project) {
    constexpr double SHEET = 0.71, WIDE = 35, DEEP = 11.25, HIGH = 60, FRONT = -0.75;
    if (!useSheet(project) || !board(project, 1, u"Side panel"_s, {0, 0, 0}, {SHEET, DEEP, HIGH}) ||
        !board(project, 2, u"Side panel"_s, {SHEET + WIDE, 0, 0}, {SHEET, DEEP, HIGH}) || !board(project, 3, u"Top"_s, {SHEET, 0, HIGH - SHEET}, {WIDE, DEEP, SHEET}) ||
        !board(project, 4, u"Bottom"_s, {SHEET, 0, 0}, {WIDE, DEEP, SHEET}))
        return false;
    for (int i = 0; i < 4; ++i)
        if (!board(project, 5 + i, u"Shelf"_s, {SHEET, 0, 12.0 * (i + 1)}, {WIDE, DEEP, SHEET}))
            return false;
    return cabinet_table::useLumber(project) && board(project, 9, u"Stile"_s, {0, FRONT, 0}, {1.5, 0.75, HIGH}) &&
           board(project, 10, u"Stile"_s, {WIDE + 2 * SHEET - 1.5, FRONT, 0}, {1.5, 0.75, HIGH}) &&
           board(project, 11, u"Rail"_s, {1.5, FRONT, 0}, {WIDE + 2 * SHEET - 3, 0.75, 1.5}) &&
           board(project, 12, u"Rail"_s, {1.5, FRONT, HIGH - 1.5}, {WIDE + 2 * SHEET - 3, 0.75, 1.5}) && project.waitForRebuild() &&
           run(project, u"add_joint"_s, {{u"kind"_s, u"tenon"_s}, {u"first"_s, u"extrude-9"_s}, {u"second"_s, u"extrude-11"_s}, {u"length"_s, u"1 in"_s}, {u"all"_s, true}}) &&
           project.waitForRebuild();
}

bool model(Project &project, const QString &state) {
    if (state == EMPTY)
        return true;
    if (state == NO_STOCK)
        return joinery_table::frame(project);
    if (!bookshelf(project))
        return false;
    // The tool Cut from stock takes no more than there is on a sheet, so this one is drawn.
    return state != TOO_LARGE || (useSheet(project) && board(project, 13, u"Table top"_s, {-30, 20, 0}, {100, 50, 0.71}) && project.waitForRebuild());
}

void openCutList(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>(); // the member's own library: none
    opened.settings->setProfileFolder(opened.folder->path());
    auto &project = *opened.project;
    project.create(Project::Start{u"woodworking"_s, u"bookshelf"_s, {}, {}});
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    if (!model(project, state))
        return;
    settleLayout();
    if (state != EMPTY && !QTest::qWaitFor([&] { return window->viewport().scene().find(state == NO_STOCK ? "extrude-8" : "extrude-12") != nullptr; }, 20000))
        return;
    window->tools().start(u"cut_list"_s);
    auto &mode = *window->findChild<CutListMode *>();
    mode.panel().openTab(state == ORDER ? CutListPanel::Order : state == LAYOUT || state == TOO_LARGE ? CutListPanel::Layout : CutListPanel::List);
    settleLayout();
    window->viewport().zoomToFit();
    if (state.isEmpty())
        window->selection().set({render::Item{.body = "extrude-11", .kind = render::Kind::body, .number = 0}});
    if (!QTest::qWaitFor([&] { return !mode.isReading() && !window->viewport().isMoving(); }, 30000))
        return;
    settleLayout();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-WOOD-08"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{ORDER, LAYOUT, EMPTY, TOO_LARGE, NO_STOCK};
    screen.pictureStates = screen.states;
    screen.open = openCutList;
    return screen;
}());

} // namespace
