// The operation panel (SCR-CAM-02) in the CAM tab, in the whole window: a pocket with the bit that is recommended for it and its numbers,
// and a countersink for which the space has no bit (S2).
#include "screen_states.h"

#include "cam_bits.h"
#include "cam_mode.h"
#include "cam_table.h"
#include "cut_panel.h"
#include "job_overview.h"
#include "length_field.h"
#include "project.h"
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

const QString MISSING = u"needs a bit"_s;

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

void fill(const CutPanel &panel, const QString &state) {
    if (state == MISSING) {
        choose(panel, u"cutType"_s, u"countersink"_s);
        type(panel, u"cut-hole"_s, u"0.201 in"_s);
        type(panel, u"cut-head"_s, u"0.385 in"_s);
        auto &angle = *panel.findChild<QLineEdit *>(u"cut-angle"_s);
        angle.setText(u"82"_s);
        emit angle.editingFinished();
        return;
    }
    choose(panel, u"cutMaterial"_s, u"softwood"_s);
    type(panel, u"cut-narrowest"_s, u"3/4 in"_s);
    type(panel, u"cutDepth"_s, u"3/8 in"_s);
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
        !run(project, u"add_job"_s, {{u"machine"_s, QJsonObject{{u"id"_s, u"shapeoko-3-xl"_s}, {u"name"_s, u"Shapeoko 3 XL"_s}}}, {u"body"_s, u"extrude-1"_s}}))
        return;
    window->findChild<WorkspaceSwitch *>()->go(WorkspaceSwitch::Cam);
    const auto &mode = *window->findChild<CamMode *>();
    const auto isStill = [&] {
        settleLayout();
        return project.waitForRebuild() && QTest::qWaitFor([&] { return !mode.isReading() && !mode.machines().isReading(); }, 30000);
    };
    if (!isStill())
        return;
    mode.overview().findChild<QPushButton *>(u"camPlanCut"_s)->click();
    if (!isStill())
        return;
    fill(mode.cut(), state);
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
    screen.states = QStringList{MISSING};
    screen.pictureStates = screen.states;
    screen.open = openCut;
    return screen;
}());

} // namespace
