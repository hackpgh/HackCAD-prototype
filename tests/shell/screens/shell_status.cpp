// The status bar (SCR-SHELL-04), after a copy of the project was saved.
#include "screen_states.h"

#include "left_behind.h"
#include "project.h"
#include "selection.h"
#include "settings.h"
#include "status_bar.h"

#include <QDateTime>
#include <QtTest>

#include <cstdint>
#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

void openState(Opened &opened, const QString &) {
    opened.folder = std::make_unique<QTemporaryDir>();
    auto now = std::make_shared<QDateTime>(QDate::currentDate(), QTime(14, 31));
    opened.project = std::make_unique<Project>(Project::Recovery{opened.folder->path(), [now] { return *now; }});
    runCommand(*opened.project, "create_part", R"({"name":"Cube"})");
    runCommand(*opened.project, "add_extrude", R"({"part":"part-1","width":40,"depth":40,"distance":10})");
    opened.selection = std::make_unique<Selection>();
    *now = now->addSecs(60);
    const auto copied = [&] {
        opened.project->tick();
        return opened.project->saveState().copied.isValid();
    };
    if (QTest::qWaitFor(copied)) {
        auto bar = std::make_unique<StatusBar>(*opened.project, opened.selection.get());
        bar->setMessage(u"2 things free: height, position"_s); // the sketcher will say it
        for (std::uint32_t face = 1; face <= 6; ++face)
            if (const auto size = opened.project->measureFace(u"extrude-1"_s, face); size && size->area > 1000)
                opened.selection->set({{"extrude-1", render::Kind::face, face}});
        opened.window = std::move(bar);
    }
}

const ScreenRegistration reg([] {
    ScreenSetup screen;
    screen.id = u"SCR-SHELL-04"_s;
    screen.keepsRebuiltTimer = true;
    screen.open = openState;
    return screen;
}());

} // namespace
