// The operation panel (SCR-CAM-02) in the CAM tab, in the whole window: a slot of the model for which a bit is recommended, a
// pocket with a neck that its bit does not reach (E8), the outline with its tabs (E7), and a countersink for which the space has no
// bit (S2).
#include "screen_states.h"

#include "bit_library.h"
#include "cam_bits.h"
#include "cam_mode.h"
#include "cam_table.h"
#include "cut_panel.h"
#include "job_overview.h"
#include "length_field.h"
#include "project.h"
#include "setup_tree.h"
#include "start_window.h"
#include "viewport.h"
#include "waiting.h"
#include "workspace_tabs.h"

#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;
using joinery_table::run;

const QString MISSING = u"needs a bit"_s, OUTLINE = u"outline"_s, NECK = u"cannot reach"_s;

void choose(const CutPanel &panel, const QString &list, const QString &id) {
    auto &box = *panel.findChild<QComboBox *>(list);
    box.setCurrentIndex(box.findData(id));
    emit box.activated(box.currentIndex());
}

void type(const CutPanel &panel, const QString &name, const QString &text) {
    auto &field = *panel.findChild<LengthField *>(name);
    field.setText(text);
    field.read();
}

void countersink(const CutPanel &panel) {
    choose(panel, u"cutType"_s, u"countersink"_s);
    type(panel, u"cut-hole"_s, u"0.201 in"_s);
    type(panel, u"cut-head"_s, u"0.385 in"_s);
    auto &angle = *panel.findChild<QLineEdit *>(u"cut-angle"_s);
    angle.setText(u"82"_s);
    emit angle.editingFinished();
}

void openCut(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>();
    auto &project = *opened.project;
    project.create(Project::Start{u"woodworking"_s, u"router-top"_s, {}, {}});
    const auto space = opened.folder->filePath(u"space"_s);
    if (!cam_bits::fill(space))
        return;
    opened.settings->setSpaceFolder(space);
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    if (!cam_table::readLibraries(*window, *opened.settings, opened.folder->path()) || !cam_table::tableTop(project) ||
        !cam_table::pocket(project, state == NECK ? cam_table::Corners{{4, 5}, {10, 5}, {10, 5.75}, {12, 5.75}, {12, 5.95}, {10, 5.95}, {10, 8}, {4, 8}}
                                                  : cam_table::Corners{{2, 6}, {18, 6}, {18, 6.75}, {2, 6.75}}) ||
        !run(project, u"add_job"_s,
             {{u"machine"_s, QJsonObject{{u"id"_s, u"shapeoko-3-xl"_s}, {u"name"_s, u"Shapeoko 3 XL"_s}}}, {u"body"_s, u"extrude-1"_s}, {u"fromModel"_s, true}}) ||
        !run(project, u"change_job"_s, {{u"job"_s, u"job-1"_s}, {u"material"_s, u"softwood"_s}}))
        return;
    window->findChild<WorkspaceSwitch *>()->go(WorkspaceSwitch::Cam);
    const auto &mode = *window->findChild<CamMode *>();
    const auto isStill = [&] {
        settleLayout();
        return project.waitForRebuild() && QTest::qWaitFor([&] { return !mode.isReading() && !mode.machines().isReading() && !mode.bits().isReading(); }, 30000);
    };
    if (!isStill())
        return;
    if (state == MISSING) {
        mode.overview().findChild<QPushButton *>(u"camPlanCut"_s)->click();
        if (!isStill())
            return;
        countersink(mode.cut());
    } else {
        mode.bits().readAgain(); // the window reads them only once a cut is planned
        if (!isStill())
            return;
        const auto operation = state == OUTLINE ? u"operation-2"_s : u"operation-1"_s;
        if (!state.isEmpty() && (!run(project, u"change_operation"_s, {{u"operation"_s, operation}, {u"bit"_s, mode.bits().find(state == OUTLINE ? u"whiteside-ru2100"_s : u"carbide3d-201"_s)}}) || !isStill()))
            return;
        emit mode.overview().setups().openWanted(operation);
    }
    if (!isStill())
        return;
    window->viewport().zoomToFit();
    if (!QTest::qWaitFor([&] { return !window->viewport().isMoving(); }, 10000))
        return;
    settleLayout();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-CAM-02"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{MISSING, OUTLINE, NECK};
    screen.pictureStates = screen.states;
    screen.open = openCut;
    return screen;
}());

} // namespace
