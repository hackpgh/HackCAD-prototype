// The window with one of the tools of the circuit started, for the screens of the wiring list (elec_wiring.cpp) and of the pin map
// (elec_pin_map.cpp).
#pragma once

#include "circuit_parts.h"
#include "screen_states.h"

#include "circuit_tool.h"
#include "preset_row.h"
#include "start_window.h"
#include "tool_register.h"
#include "viewport.h"
#include "waiting.h"

#include <QComboBox>
#include <QTableWidget>
#include <QTest>

#include <functional>
#include <memory>

namespace circuit_screen {

using namespace Qt::StringLiterals;

/** Waits until the tool shows the circuit as it is, and its presets. */
template <class Mode> bool waitUntilRead(StartWindow &window, const Mode &mode) {
    const bool isRead = QTest::qWaitFor([&] { return !mode.isReading() && !mode.presets().isReading() && !window.viewport().isMoving(); }, 30000);
    settleLayout();
    return isRead;
}

/** Opens the window, fills the project and starts the tool. Null when any of it fails. */
template <class Mode>
std::unique_ptr<StartWindow> open(Opened &opened, const QString &tool, const std::function<bool(Project &)> &fill) {
    opened.folder = std::make_unique<QTemporaryDir>(); // the member's own library: none
    opened.settings->setProfileFolder(opened.folder->path());
    auto &project = *opened.project;
    project.create(Project::Start{u"electronics"_s, u"pocket-arcade"_s, {}, {}});
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    if (!fill(project) || !project.waitForRebuild())
        return nullptr;
    settleLayout();
    window->tools().start(tool);
    const auto *mode = window->findChild<Mode *>();
    if (!mode || !waitUntilRead(*window, *mode))
        return nullptr;
    return window;
}

/** Chooses in the list of presets, as a member does. */
inline void choosePreset(const PresetRow &presets, const QString &list, const QString &name) {
    auto *choices = presets.findChild<QComboBox *>(list);
    if (const int index = choices ? choices->findText(name) : -1; index >= 0) {
        choices->setCurrentIndex(index);
        emit choices->activated(index);
    }
}

/** Selects the first row whose first cell starts with a text. */
inline void selectRow(QTableWidget &table, const QString &text) {
    for (int row = 0; row < table.rowCount(); ++row)
        if (table.item(row, 0) && table.item(row, 0)->text().startsWith(text)) {
            table.selectRow(row);
            break;
        }
    settleLayout();
}

} // namespace circuit_screen
