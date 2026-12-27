// Panel from boards (SCR-WOOD-05), in the whole window: four boards with their joints, one board that is wide enough (S1), no lumber
// yet (S2), and the panel when it is made.
#include "screen_states.h"

#include "cabinet_table.h"
#include "glue_up_mode.h"
#include "project.h"
#include "settings.h"
#include "start_window.h"
#include "tool_register.h"
#include "value_field.h"
#include "viewport.h"
#include "waiting.h"

#include <QLineEdit>
#include <QTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

const QString ONE = u"one board"_s, NO_LUMBER = u"no lumber"_s, MADE = u"made"_s;

void openGlueUp(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>(); // the member's own library: none
    opened.settings->setProfileFolder(opened.folder->path());
    auto &project = *opened.project;
    project.create(Project::Start{u"woodworking"_s, u"coffee-table"_s, {}, {}});
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    if (state != NO_LUMBER && !cabinet_table::useLumber(project))
        return;
    settleLayout();
    window->tools().start(u"glue_up"_s);
    settleLayout();
    auto &mode = *window->findChild<GlueUpMode *>();
    const auto answered = [&] { return QTest::qWaitFor([&] { return mode.isCurrent() && !window->viewport().isMoving(); }, 20000); };
    if (!answered())
        return;
    if (state == ONE) {
        auto &width = *mode.panel().sizes().field(u"width"_s);
        width.line()->setFocus();
        width.line()->selectAll();
        QTest::keyClicks(width.line(), u"5 in"_s);
        QTest::keyClick(width.line(), Qt::Key_Tab);
        if (!answered())
            return;
    }
    if (state == MADE) {
        emit mode.panel().accepted();
        if (!QTest::qWaitFor([&] { return window->tools().active().isEmpty(); }, 20000) || !project.waitForRebuild())
            return;
    }
    settleLayout();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-WOOD-05"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{ONE, NO_LUMBER, MADE};
    screen.pictureStates = screen.states;
    screen.open = openGlueUp;
    return screen;
}());

} // namespace
