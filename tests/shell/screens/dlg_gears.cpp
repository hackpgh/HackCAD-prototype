// The panel of a pair of gears (DLG-MOTION-01) in the Assembly workspace: 3 : 1 on the top of a carriage, with More open; "real" asks for a
// ratio that whole teeth only come near, "offers" for one that does not fit between two shafts, "change" has the pair of a link.
#include "screen_states.h"

#include "../geared_parts.h"
#include "assembly_mode.h"
#include "gear_mode.h"
#include "gear_panel.h"
#include "start_window.h"
#include "viewport.h"
#include "workspace_frame.h"

#include <QDoubleSpinBox>
#include <QPushButton>
#include <QToolButton>
#include <QtTest>

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

const QString REAL = u"real"_s, OFFERS = u"offers"_s, CHANGE = u"change"_s;

void openGears(Opened &opened, const QString &state) {
    auto &project = *opened.project;
    if (!project.create(Project::Start{u"print3d"_s, u"empty"_s, {}, {}}) || !runCommand(project, "set_units", R"({"units":"mm"})") ||
        !geared_parts::carriage(project) || (state == OFFERS && !geared_parts::bores(project)) || (state == CHANGE && !geared_parts::pair(project)))
        return;
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    auto &frame = *window->findChild<WorkspaceFrame *>();
    frame.setWorkspace(WorkspaceFrame::Assembly);
    if (!project.waitForRebuild())
        return;
    auto &view = window->viewport();
    view.setCamera({{100, 80, 6}, 0, 90, 240, false}); // from above, so that a click meets what it is aimed at
    auto &gears = frame.modes().find<AssemblyMode>()->gears();
    auto &panel = gears.panel();
    const auto tried = [&gears] { return QTest::qWaitFor([&gears] { return !gears.isTrying(); }, 20000); };
    const auto pick = [&](const render::Vec3 &at) {
        settleLayout();
        const auto seen = view.camera().project(at, {double(view.width()), double(view.height())}).at;
        gears.click(QPointF(seen.x, seen.y));
        return tried();
    };
    if (state == CHANGE)
        gears.edit(u"link-1"_s);
    else
        gears.open();
    if (!tried())
        return;
    if (state == OFFERS) {
        panel.onShafts().click();
        if (!pick({104, 80, 6}) || !pick({64, 80, 6})) // the rims of the bores
            return;
        panel.ratio().setValue(2.5);
    } else if (state != CHANGE && !pick({80, 80, 6})) {
        return;
    }
    if (state == REAL)
        panel.ratio().setValue(3.141);
    if (state.isEmpty())
        panel.more().click();
    if (!tried())
        return;
    const auto direction = render::direction(render::StandardView::isometric);
    view.setCamera({{100, 80, 6}, direction.azimuth, direction.elevation, 260, false});
    settleLayout();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"DLG-MOTION-01"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{REAL, OFFERS, CHANGE};
    screen.open = openGears;
    return screen;
}());

} // namespace
