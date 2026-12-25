// Publish as sample project (DLG-LIB-02) for a saved 3D print project beside a space library that can be written to; and for a
// project with changes not saved yet ("save first", S1). A motion study and a moving picture (E3, E4) are not built.
#include "screen_states.h"

#include "left_behind.h"
#include "sample_gallery.h"
#include "sample_publish_dialog.h"
#include "start_screen.h"
#include "start_window.h"

#include <QAction>
#include <QDir>
#include <QTest>

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

const QString SAVE_FIRST = u"save first"_s;

void openState(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>();
    const QDir folder(opened.folder->path());
    opened.settings->setProfileFolder(folder.filePath(u"member"_s));
    const auto space = folder.filePath(u"space"_s);
    if (!QDir().mkpath(space))
        return;
    opened.settings->setSpaceFolder(space);
    // The project first, so that the window is made as it is opened at any scale.
    auto &project = *opened.project;
    if (!project.create(u"print3d"_s) || !runCommand(project, "create_part", R"({"name":"Phone stand"})"))
        return;
    if (state != SAVE_FIRST && !project.save(folder.filePath(u"phone stand.hackcad"_s)))
        return;
    auto window = std::make_unique<StartWindow>(*opened.project, *opened.settings);
    window->startScreen().gallery().read();
    if (!QTest::qWaitFor([&window] { return !window->startScreen().isReading(); }, 20000))
        return;
    auto *action = window->findChild<QAction *>(u"projectPublishSample"_s);
    if (!action)
        return;
    opened.popup = [action, shown = window.get()]() -> QWidget * {
        action->trigger();
        return shown->findChild<SamplePublishDialog *>();
    };
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"DLG-LIB-02"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{SAVE_FIRST};
    screen.pictureStates = QStringList{SAVE_FIRST};
    screen.open = openState;
    return screen;
}());

} // namespace
