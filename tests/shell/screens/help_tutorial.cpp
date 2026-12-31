// A built-in tutorial (SCR-HELP-04) beside the model: the phone stand at the step that pulls the outline up, and in the other states of
// the panel for the pictures: something else was changed, and all steps are done.
#include "screen_states.h"

#include "sketch_command.h"
#include "start_window.h"
#include "tutorial_mode.h"
#include "workspace_frame.h"
#include "workspace_mode.h"

#include <QAction>
#include <QLabel>
#include <QtTest>

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;
using Qt::StringLiterals::operator""_L1;

void openState(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>();
    opened.settings->addRecent(opened.folder->filePath(u"before.hackcad"_s)); // the project of the tutorial is saved beside it
    auto window = std::make_unique<StartWindow>(*opened.project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    window->findChild<QAction *>(u"tutorial-phone-stand"_s)->trigger();
    auto *tutorial = window->frame().modes().find<TutorialMode>();
    const int last = state == "finished"_L1 ? 0 : 2;
    for (int i = 0; i < 12 && tutorial->step() != last; ++i)
        tutorial->skip();
    if (tutorial->step() != last || !opened.project->waitForRebuild())
        return;
    if (state == "off"_L1)
        opened.project->execute(commandText(u"delete_feature"_s, {{u"feature"_s, u"sketch-1"_s}}, newId()));
    if (!QTest::qWaitFor([&] { return last == 0 || !tutorial->action().text.isEmpty(); }))
        return;
    // The picture is taken when the panel shows the state and has the room that its texts need
    const auto *left = window->findChild<QLabel *>(u"tutorialLeft"_s);
    const auto *off = window->findChild<QWidget *>(u"tutorialOff"_s);
    if (!QTest::qWaitFor([&] { return (state != "off"_L1 || off->isVisible()) && (last == 0 || left->width() == left->sizeHint().width()); }))
        return;
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-HELP-04"_s;
    screen.needsGraphics = true;
    screen.states = {u"off"_s, u"finished"_s};
    screen.pictureStates = screen.states;
    screen.open = openState;
    return screen;
}());

} // namespace
