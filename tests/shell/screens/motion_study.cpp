// Motion (SCR-MOTION-01) in the Assembly workspace: the linkage of a lamp after one turn of its motor; "contact" has a carriage that runs into a
// wheel, "old" a part that became shorter after the run, "stuck" a crank that cannot turn round, "press" caps over switches, "custom" the
// table of a study, "empty" an assembly without a joint.
#include "screen_states.h"

#include "../driven_parts.h"
#include "../lamp_parts.h"
#include "../linked_parts.h"
#include "assembly_mode.h"
#include "assembly_work.h"
#include "motion_mode.h"
#include "motion_panel.h"
#include "motion_player.h"
#include "motion_studies.h"
#include "motion_table.h"
#include "start_window.h"
#include "viewport.h"
#include "workspace_frame.h"

#include <QtTest>

#include <memory>
#include <numbers>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

const QString CONTACT = u"contact"_s, OLD = u"old"_s, STUCK = u"stuck"_s, PRESS = u"press"_s, CUSTOM = u"custom"_s, EMPTY = u"empty"_s;

/** Two push buttons with a cap each; the second cap sits too high. */
bool buttons(Project &project) {
    const auto button = driven_parts::shelf(u"tactile-button"_s);
    return driven_parts::shelfPart(project, button, driven_parts::shifted(0, 0, 0)) && driven_parts::shelfPart(project, button, driven_parts::shifted(20, 0, 0)) &&
           addBlock(project, 1, R"("width":8,"depth":8,"distance":3)") && runCommand(project, "rename_part", R"({"part":"part-1","name":"Cap"})") &&
           runCommand(project, "insert_instance", R"({"part":"part-1","at":)" + driven_parts::shifted(-4, -4, 5.75) + "}") &&
           runCommand(project, "insert_instance", R"({"part":"part-1","at":)" + driven_parts::shifted(16, -4, 6.5) + "}");
}

bool made(Project &project, const QString &state) {
    if (state == PRESS)
        return buttons(project);
    if (state == CONTACT)
        return linked_parts::joined(project) &&
               runCommand(project, "edit_mate", R"({"mate":"mate-3","limits":{"travel":{"lowest":0,"highest":260}}})");
    if (state == EMPTY)
        return linked_parts::parts(project) && linked_parts::put(project, 1, 0, 0, 0) && linked_parts::put(project, 2, 0, 0, 20);
    return state == STUCK ? lamp_parts::linkage(project, 6, std::numbers::pi / 2) : lamp_parts::linkage(project);
}

QJsonObject askedIn(const QString &state, const MotionStudies &studies) {
    if (state == CUSTOM)
        return {{u"kind"_s, u"custom"_s}, {u"rows"_s, MotionTable::start(studies.ways().first())}};
    return {{u"kind"_s, state == PRESS ? u"press"_s : state == CONTACT ? u"travel"_s : u"turn"_s}};
}

/** Runs the study of a state and waits for all that it finds. */
bool ran(Project &project, MotionMode &motion, const QString &state) {
    auto &studies = motion.studies();
    if (!studies.take(askedIn(state, studies)))
        return false;
    studies.run(false);
    if (!QTest::qWaitFor([&] { return !studies.isRunning() && !studies.isChecking(); }, 60000) || !studies.result())
        return false;
    const auto &result = *studies.result();
    motion.player().seek(motion.player().length() * 0.3);
    if (state == CONTACT && !result.collisions.contacts.isEmpty())
        emit motion.panel().foundWanted(result.collisions.contacts.first(), true);
    return state != OLD || (lamp_parts::setRocker(project, "15 mm") && project.waitForRebuild());
}

void openMotion(Opened &opened, const QString &state) {
    auto &project = *opened.project;
    if (!project.create(Project::Start{u"print3d"_s, u"empty"_s, {}, {}}) || !runCommand(project, "set_units", R"({"units":"mm"})") || !made(project, state))
        return;
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    auto &frame = *window->findChild<WorkspaceFrame *>();
    frame.setWorkspace(WorkspaceFrame::Assembly);
    if (!project.waitForRebuild())
        return;
    const auto direction = render::direction(render::StandardView::isometric);
    const bool isLamp = state != CONTACT && state != PRESS && state != EMPTY;
    window->viewport().setCamera(isLamp ? render::Camera{{14, 4, 0}, 0, 90, 60, false} : state == PRESS ? render::Camera{{10, 0, 4}, direction.azimuth, direction.elevation, 50, false}
                                                                                                       : render::Camera{{150, 100, 10}, direction.azimuth, direction.elevation, 420, false});
    auto &mode = *frame.modes().find<AssemblyMode>();
    settleLayout();
    window->viewport().setWantsNoMotion([] { return true; }); // the picture is of one moment
    mode.motion().open();
    if (state != EMPTY && !ran(project, mode.motion(), state))
        return;
    if (!QTest::qWaitFor([&] { return !mode.work().isPreparing(); }))
        return;
    settleLayout();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-MOTION-01"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{CONTACT, OLD, STUCK, PRESS, CUSTOM, EMPTY};
    screen.pictureStates = QStringList{CONTACT, STUCK, PRESS, EMPTY};
    screen.open = openMotion;
    return screen;
}());

} // namespace
