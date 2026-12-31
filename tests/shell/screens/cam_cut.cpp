// The operation panel (SCR-CAM-02) in the CAM tab, in the whole window: a slot of the model for which a bit is recommended, a
// pocket with a neck that its bit does not reach (E8), the outline with its tabs (E7), a countersink for which the space has no bit (S2),
// and a hole with a drill of another size (E2).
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

const QString MISSING = u"needs a bit"_s, OUTLINE = u"outline"_s, NECK = u"cannot reach"_s, WRONG_DRILL = u"another size"_s;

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

/** A hole of 6 mm through the table top. */
bool addHole(Project &project) {
    return run(project, u"add_hole"_s,
               {{u"part"_s, u"part-1"_s}, {u"kind"_s, u"simple"_s}, {u"size"_s, u"custom"_s}, {u"diameter"_s, 6}, {u"through"_s, true}, {u"positions"_s, QJsonArray{QJsonObject{{u"x"_s, 250}, {u"y"_s, 80}}}},
                {u"face"_s, QJsonObject{{u"feature"_s, u"extrude-1"_s}, {u"path"_s, u"extrude-1/region(line-1,line-2,line-3,line-4)/end"_s}}}}) &&
           project.waitForRebuild();
}

/** A drill of 1/4 in and a flat bit that is long enough to circle in the hole, as a shop wrote them down. */
bool addDrill(const QString &space) {
    const QJsonObject cutting{{u"softwood"_s, QJsonObject{{u"chipLoad"_s, 0.002}, {u"speed"_s, 12000}}}};
    const auto bit = [&cutting](const QString &id, const QString &name, const QString &type, double diameter) {
        return QJsonObject{{u"id"_s, id}, {u"name"_s, name}, {u"type"_s, type}, {u"unit"_s, u"in"_s}, {u"diameter"_s, diameter}, {u"cuttingLength"_s, 1.5}, {u"reach"_s, 1.5}, {u"shank"_s, 0.25}, {u"flutes"_s, 2}, {u"cutting"_s, cutting}, {u"drawer"_s, u"D1"_s}};
    };
    auto drill = bit(u"own-drill"_s, u"1/4 in drill"_s, u"drill"_s, 0.25);
    drill.insert(u"angle"_s, 118);
    return cam_bits::write(space, drill) && cam_bits::write(space, bit(u"own-flat"_s, u"1/8 in flat, extra long"_s, u"flat"_s, 0.125));
}

void openCut(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>();
    auto &project = *opened.project;
    project.create(Project::Start{u"woodworking"_s, u"router-top"_s, {}, {}});
    const auto space = opened.folder->filePath(u"space"_s);
    if (!cam_bits::fill(space) || (state == WRONG_DRILL && !addDrill(space)))
        return;
    opened.settings->setSpaceFolder(space);
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    if (!cam_table::readLibraries(*window, *opened.settings, opened.folder->path()) || !cam_table::tableTop(project) ||
        !cam_table::pocket(project, state == NECK ? cam_table::Corners{{4, 5}, {10, 5}, {10, 5.75}, {12, 5.75}, {12, 5.95}, {10, 5.95}, {10, 8}, {4, 8}}
                                                  : cam_table::Corners{{2, 6}, {18, 6}, {18, 6.75}, {2, 6.75}}) ||
        (state == WRONG_DRILL && !addHole(project)) ||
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
        // With a hole its mark and its drill are between the pocket and the outline.
        const auto operation = state == OUTLINE ? u"operation-2"_s : state == WRONG_DRILL ? u"operation-3"_s : u"operation-1"_s;
        const auto bit = state == OUTLINE ? u"whiteside-ru2100"_s : state == WRONG_DRILL ? u"own-drill"_s : u"carbide3d-201"_s;
        if (!state.isEmpty() && (!run(project, u"change_operation"_s, {{u"operation"_s, operation}, {u"bit"_s, mode.bits().find(bit)}}) || !isStill()))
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
    screen.states = QStringList{MISSING, OUTLINE, NECK, WRONG_DRILL};
    screen.pictureStates = screen.states;
    screen.open = openCut;
    return screen;
}());

} // namespace
