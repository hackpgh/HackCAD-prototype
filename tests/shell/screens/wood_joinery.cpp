// The tool Joinery (SCR-WOOD-03), in the whole window: the tenons of a table frame as the mockup has them, no parts yet (S1), a shelf
// in a side where some joints do not fit (S2), two parts that do not meet, pocket holes, the frame when it
// is joined (E5), and a part that was made too short for its joint (S3).
#include "screen_states.h"

#include "fit_notice.h"
#include "joinery_table.h"
#include "joint_mode.h"
#include "joint_panel.h"
#include "project.h"
#include "rack.h"
#include "selection.h"
#include "settings.h"
#include "start_window.h"
#include "tool_register.h"
#include "viewport.h"
#include "waiting.h"

#include <QTest>
#include <QToolButton>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;
using joinery_table::board;

const QString NO_PARTS = u"no parts"_s, DADO = u"dado"_s, APART = u"apart"_s, POCKET = u"pocket holes"_s, JOINED = u"joined"_s, GAP = u"gap"_s;

void openGap(Opened &opened);

void openJoinery(Opened &opened, const QString &state) {
    if (state == GAP)
        return openGap(opened);
    opened.folder = std::make_unique<QTemporaryDir>(); // the member's own library: none
    opened.settings->setProfileFolder(opened.folder->path());
    auto &project = *opened.project;
    project.create(Project::Start{u"woodworking"_s, u"coffee-table"_s, {}, {}});
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    const bool isShelf = state == DADO || state == APART;
    const bool made = isShelf ? board(project, 1, u"Side"_s, {0, 0, 0}, {0.75, 11, 30}) &&
                                    board(project, 2, u"Shelf"_s, {state == APART ? 1.5 : 0.75, 0, 15}, {24, 11, 0.75}) && project.waitForRebuild()
                              : joinery_table::frame(project);
    if (!made)
        return;
    settleLayout();
    if (!QTest::qWaitFor([&] { return window->viewport().scene().find(isShelf ? "extrude-2" : "extrude-8") != nullptr; }, 20000))
        return;
    window->viewport().zoomToFit();
    if (state != NO_PARTS)
        window->selection().set({render::Item{.body = "extrude-1", .kind = render::Kind::body, .number = 0},
                                 render::Item{.body = isShelf ? "extrude-2" : "extrude-5", .kind = render::Kind::body, .number = 0}});
    window->tools().start(u"joinery"_s);
    settleLayout();
    auto *mode = window->findChild<JointMode *>();
    const auto answered = [&] { return QTest::qWaitFor([&] { return mode->isCurrent() && !window->viewport().isMoving(); }, 20000); };
    if (!answered())
        return;
    if (!isShelf && state != NO_PARTS) { // by itself it takes the dado, the first that fits
        mode->panel().picture(state == POCKET ? u"pocket"_s : u"tenon"_s)->click();
        if (!answered())
            return;
    }
    if (state == JOINED) {
        emit mode->panel().accepted();
        if (!QTest::qWaitFor([&] { return window->tools().active().isEmpty(); }, 20000) || !project.waitForRebuild())
            return;
    }
    settleLayout();
    opened.window = std::move(window);
}

void openGap(Opened &opened) {
    opened.folder = std::make_unique<QTemporaryDir>(); // the member's own library: none
    opened.settings->setProfileFolder(opened.folder->path());
    auto window = rack::open(*opened.project, *opened.settings);
    if (!window || !rack::make(*opened.project, u"extrude-5"_s, 19.9375))
        return;
    auto *notice = window->findChild<FitNotice *>();
    if (!QTest::qWaitFor([&] { return !notice->told()->isHidden(); }, 20000))
        return;
    settleLayout();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-WOOD-03"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{NO_PARTS, DADO, APART, POCKET, JOINED, GAP};
    screen.pictureStates = screen.states;
    screen.open = openJoinery;
    return screen;
}());

} // namespace
