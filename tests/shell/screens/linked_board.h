// A window with the milling job of a board whose traces were drawn after the job was made: the job is older than the board, and two of
// the traces are too close for its bit. For the pictures of both ends of the link (SCR-CAM-05, SCR-ELEC-02).
#pragma once

#include "screen_states.h"

#include "board_mill.h"
#include "board_mode.h"
#include "start_window.h"
#include "tool_register.h"
#include "workspace_tabs.h"

#include <memory>

/** Nothing when a step failed; the CAM tab is shown. */
inline std::unique_ptr<StartWindow> openLinkedBoard(Opened &opened) {
    using namespace Qt::StringLiterals;
    opened.folder = std::make_unique<QTemporaryDir>();
    auto &project = *opened.project;
    project.create(Project::Start{u"electronics"_s, u"night-light"_s, {}, {}});
    const auto space = opened.folder->filePath(u"space"_s);
    if (!board_mill::fillWithBluntBit(space) || !board_mill::addMachine(opened.folder->path(), true))
        return nullptr;
    opened.settings->setProfileFolder(opened.folder->path());
    opened.settings->setSpaceFolder(space);
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    if (!board_mill::board(project) || !board_mill::settled(project, *window))
        return nullptr;
    window->tools().start(u"place_part"_s); // opens the page of the board
    window->tools().endActive();
    if (!board_mill::settled(project, *window) || !board_mill::press(project, *window, u"millBoard"_s) || !board_mill::press(project, *window, u"millConfirm"_s))
        return nullptr;
    return board_mill::closeTraces(project) && board_mill::settled(project, *window) ? std::move(window) : nullptr;
}
