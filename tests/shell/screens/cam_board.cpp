// Board milling (SCR-CAM-05) and Import copper layers (DLG-CAM-07), in the whole window: the isolation of a board with a gap that no bit
// gets through, a job from a board of the project that changed since (S2), the panel before a file is chosen (S1), files that are
// chosen, holes that are drawn as wide rings and copper of closed lines (E1, E3), and the height map of the isolation (DLG-CAM-06).
#include "linked_board.h"
#include "screen_states.h"

#include "bit_library.h"
#include "board_import_panel.h"
#include "board_work.h"
#include "cam_board.h"
#include "cam_mode.h"
#include "cam_table.h"
#include "height_dialog.h"
#include "height_work.h"
#include "isolation_panel.h"
#include "project.h"
#include "start_window.h"
#include "waiting.h"
#include "workspace_tabs.h"

#include <QComboBox>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QRadioButton>
#include <QTest>
#include <QToolButton>

#include <memory>

namespace {

using namespace Qt::StringLiterals;

const QString NO_FILES = u"no files"_s, MILLING = u"milling"_s, LINKED = u"linked"_s, FAR_OFF = u"far off"_s, PROBE = u"probe"_s, STANDS_OUT = u"stands out"_s, HEIGHTS = u"height map"_s, RINGS = u"wide rings"_s, CLOSED = u"closed lines"_s;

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
            boards.files().setAskFile([path = files[state == RINGS && layer == "holes"_L1 ? u"rings"_s : state == CLOSED && layer == "top"_L1 ? u"closed"_s : layer]] { return path; });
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

// The height map of an isolation with 11 of its 15 points, with a reading that cannot be right (S2), or with one that stands out (S6).
void openHeights(Opened &opened, const QString &state) {
    openBoard(opened, MILLING);
    if (!opened.window)
        return;
    auto &window = static_cast<StartWindow &>(*opened.window);
    auto &boards = window.findChild<CamMode *>()->boards();
    QJsonObject map;
    const auto listening = QObject::connect(&boards.heights(), &HeightWork::mapRead, &window, [&map](const QJsonObject &read) { map = read; });
    boards.isolation().findChild<QRadioButton *>(u"heightMapOn"_s)->click();
    if (!isStill(window) || !boards.heights().dialog())
        return;
    auto &dialog = *boards.heights().dialog();
    dialog.findChild<QComboBox *>(u"heightUnits"_s)->setCurrentIndex(0);
    auto &reading = *dialog.findChild<QLineEdit *>(u"heightReading"_s);
    for (const auto *height : {"-0.04", "-0.02", "0.01", "0.05", "0.09", "-0.01", "0.08", "0.17", "0.11", "0.12", "0.02"}) {
        const bool isOdd = state == STANDS_OUT && QLatin1StringView(height) == "0.17"_L1;
        reading.setText(isOdd ? u"0.7"_s : QString(QLatin1StringView(height)));
        dialog.findChild<QPushButton *>(u"heightNext"_s)->click();
        if (!isStill(window))
            return;
    }
    if (state == FAR_OFF) {
        reading.setText(u"-2.4"_s);
        dialog.findChild<QPushButton *>(u"heightNext"_s)->click();
    }
    QObject::disconnect(listening);
    if (state == PROBE) { // as the core answers for a machine with a probe, of which none is shipped
        map["method"_L1] = PROBE;
        map["file"_L1] = QJsonObject{{u"name"_s, u"lamp, top, probe.nc"_s}, {u"text"_s, u"G38.2 Z-3 F50\n"_s}};
        dialog.showMap(map);
    }
    settleLayout();
    opened.popup = [&dialog] { return &dialog; };
}

const ScreenRegistration milling([] {
    ScreenSetup screen;
    screen.id = u"SCR-CAM-05"_s;
    screen.needsGraphics = true;
    screen.states = {LINKED, HEIGHTS};
    screen.open = [](Opened &opened, const QString &state) {
        if (state == LINKED)
            opened.window = openLinkedBoard(opened);
        else if (state == HEIGHTS) {
            openHeights(opened, state);
            if (opened.popup)
                opened.popup()->close();
            opened.popup = {};
            settleLayout();
        } else
            openBoard(opened, MILLING);
    };
    return screen;
}());

const ScreenRegistration measuring([] {
    ScreenSetup screen;
    screen.id = u"DLG-CAM-06"_s;
    screen.needsGraphics = true;
    screen.states = {FAR_OFF, PROBE, STANDS_OUT};
    screen.pictureStates = {FAR_OFF, STANDS_OUT};
    screen.open = openHeights;
    return screen;
}());

const ScreenRegistration importing([] {
    ScreenSetup screen;
    screen.id = u"DLG-CAM-07"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{NO_FILES, RINGS, CLOSED};
    screen.pictureStates = {NO_FILES};
    screen.open = openBoard;
    return screen;
}());

} // namespace
