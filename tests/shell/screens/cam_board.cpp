// Board milling (SCR-CAM-05) and Import copper layers (DLG-CAM-07), in the whole window: the isolation of a board with a gap that no bit
// gets through, a job from a board of the project that changed since (S2), the panel before a file is chosen (S1), and files that are chosen.
#include "linked_board.h"
#include "screen_states.h"

#include "bit_library.h"
#include "board_import_panel.h"
#include "board_work.h"
#include "cam_board.h"
#include "cam_mode.h"
#include "cam_table.h"
#include "isolation_panel.h"
#include "project.h"
#include "start_window.h"
#include "waiting.h"
#include "workspace_tabs.h"

#include <QListWidget>
#include <QPushButton>
#include <QTest>
#include <QToolButton>

#include <memory>

namespace {

using namespace Qt::StringLiterals;

const QString NO_FILES = u"no files"_s, MILLING = u"milling"_s, LINKED = u"linked"_s;

bool isStill(StartWindow &window) {
    auto &mode = *window.findChild<CamMode *>();
    settleLayout();
    return QTest::qWaitFor([&] { return !mode.isReading() && !mode.machines().isReading() && !mode.bits().isReading(); }, 60000);
}

void openBoard(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>();
    auto &project = *opened.project;
    project.create(Project::Start{u"woodworking"_s, u"night-light"_s, {}, {}});
    const auto space = opened.folder->filePath(u"space"_s);
    const auto files = cam_board::files(opened.folder->path());
    if (!cam_board::fill(space) || files.isEmpty())
        return;
    opened.settings->setSpaceFolder(space);
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    if (!cam_table::readLibraries(*window, *opened.settings, opened.folder->path()))
        return;
    window->findChild<WorkspaceSwitch *>()->go(WorkspaceSwitch::Cam);
    if (!isStill(*window))
        return;
    window->findChild<QAction *>(u"cam-board"_s)->trigger();
    auto &boards = window->findChild<CamMode *>()->boards();
    if (state != NO_FILES)
        for (const auto &layer : {u"top"_s, u"holes"_s, u"outline"_s}) {
            boards.files().setAskFile([path = files[layer]] { return path; });
            boards.files().findChild<QToolButton *>(u"boardFile-"_s + layer)->click();
            if (!isStill(*window))
                return;
        }
    if (state == MILLING) {
        boards.files().findChild<QPushButton *>(u"boardOk"_s)->click();
        if (!project.waitForRebuild() || !isStill(*window))
            return;
        settleLayout();
        boards.isolation().findChild<QListWidget *>(u"isolationGapList"_s)->setCurrentRow(0);
    }
    if (!isStill(*window))
        return;
    settleLayout();
    opened.window = std::move(window);
}

const ScreenRegistration milling([] {
    ScreenSetup screen;
    screen.id = u"SCR-CAM-05"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{LINKED};
    screen.open = [](Opened &opened, const QString &state) {
        if (state == LINKED)
            opened.window = openLinkedBoard(opened);
        else
            openBoard(opened, MILLING);
    };
    return screen;
}());

const ScreenRegistration importing([] {
    ScreenSetup screen;
    screen.id = u"DLG-CAM-07"_s;
    screen.needsGraphics = true;
    screen.states = screen.pictureStates = QStringList{NO_FILES};
    screen.open = openBoard;
    return screen;
}());

} // namespace
