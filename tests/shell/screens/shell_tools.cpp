// The tool bar of the model (SCR-SHELL-05), with all tools shown, and with the offer to hide its pictures (S3, #38).
#include "screen_states.h"

#include "left_behind.h"
#include "picture_offer.h"
#include "project.h"
#include "settings.h"
#include "start_window.h"
#include "tool_bar.h"

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

void openState(Opened &opened, const QString &state) {
    if (state == u"all tools") {
        opened.settings->setShowsAllTools(true);
        opened.settings->setShrunkGroups({u"Woodworking"_s, u"Motion"_s});
    }
    opened.project->create(Project::Start{u"print3d"_s, u"flying toaster"_s, {}, {u"motion"_s, u"electronics"_s}});
    runCommand(*opened.project, "create_part", R"({"name":"Body"})");
    runCommand(*opened.project, "add_extrude", R"({"part":"part-1","width":80,"depth":50,"distance":40})");
    opened.window = std::make_unique<StartWindow>(*opened.project, *opened.settings);
    if (state != u"offer due")
        return;
    // every tool in the row used often enough, once the row is laid out (the tools it shows depend on its width)
    auto *bar = opened.window->findChild<ToolBar *>();
    auto *settings = opened.settings.get();
    QObject::connect(bar, &ToolBar::toolsShown, bar, [bar, settings] {
        for (const auto &tool : bar->shownTools())
            while (settings->toolUses(tool) < PictureOffer::USES)
                settings->addToolUse(tool);
    });
}

const ScreenRegistration reg([] {
    ScreenSetup screen;
    screen.id = u"SCR-SHELL-05"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{u"all tools"_s, u"offer due"_s};
    screen.open = openState;
    screen.morePictures = [](const QString &state, const QString &name, const QDir &pictures) {
    if (state != u"all tools")
        return;
    // the groups in other ways, to be looked at
    const QStringList others{u"All crafts"_s, u"Woodworking"_s, u"3D print"_s, u"Machining"_s, u"Motion"_s, u"CNC toolpaths"_s, u"Casting"_s};
    const std::pair<QString, QStringList> ways[] = {{u" none shrunk"_s, {}}, {u" only Electronics"_s, others},
                                                    {u" every one shrunk"_s, others + QStringList{u"Electronics"_s}}};
    for (const auto &[what, shrunk] : ways) {
        const auto groups = openScreen(u"SCR-SHELL-05"_s, state);
        groups.settings->setShrunkGroups(shrunk);
        pictureOf(groups, {1280, 720}).save(pictures.filePath(name + what + u".png"_s));
    }
};
    return screen;
}());

} // namespace
