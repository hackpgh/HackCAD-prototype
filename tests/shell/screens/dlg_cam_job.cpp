// Job setup (DLG-CAM-01), in the whole window: the top of the router table on the Shapeoko, a piece of a sheet that is larger than its
// travel (S2), a machine whose travel nobody has entered (S3), and a project without a part (S5).
#include "screen_states.h"

#include "cam_mode.h"
#include "cam_table.h"
#include "job_panel.h"
#include "length_field.h"
#include "project.h"
#include "start_window.h"
#include "tool_register.h"
#include "viewport.h"
#include "waiting.h"

#include <QComboBox>
#include <QRadioButton>
#include <QTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

const QString TOO_LARGE = u"does not fit"_s, NOT_READY = u"machine not ready"_s, NO_PART = u"nothing to cut"_s;

/** Chooses an entry as somebody does it. */
bool choose(const JobPanel &panel, const QString &list, const QString &id) {
    auto &box = *panel.findChild<QComboBox *>(list);
    const int row = box.findData(id);
    box.setCurrentIndex(row);
    emit box.activated(row);
    return row >= 0;
}

bool fill(const CamMode &mode, const QString &state) {
    const auto &panel = mode.panel();
    if (state == NOT_READY)
        return choose(panel, u"jobMachine"_s, u"old-mill"_s);
    if (state != TOO_LARGE)
        return true;
    panel.findChild<QRadioButton *>(u"blankItem"_s)->click();
    if (!choose(panel, u"jobItem"_s, u"mdf-3-4"_s) || !QTest::qWaitFor([&] { return !mode.isReading(); }, 30000))
        return false;
    auto &along = *panel.findChild<LengthField *>(u"jobPieceX"_s);
    along.setText(u"40 in"_s);
    along.read();
    return true;
}

void openJobSetup(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>();
    auto &project = *opened.project;
    project.create(Project::Start{u"woodworking"_s, u"router-top"_s, {}, {}});
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    if (!cam_table::readLibraries(*window, *opened.settings, opened.folder->path()) || (state != NO_PART && !cam_table::tableTop(project)))
        return;
    settleLayout();
    window->tools().start(u"job_setup"_s);
    const auto &mode = *window->findChild<CamMode *>();
    const auto isStill = [&] { return QTest::qWaitFor([&] { return !mode.isReading() && !mode.machines().isReading(); }, 30000); };
    if (!isStill() || !fill(mode, state) || !isStill())
        return;
    window->viewport().zoomToFit();
    if (!QTest::qWaitFor([&] { return !window->viewport().isMoving(); }, 10000))
        return;
    settleLayout();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"DLG-CAM-01"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{TOO_LARGE, NOT_READY, NO_PART};
    screen.pictureStates = screen.states;
    screen.open = openJobSetup;
    return screen;
}());

} // namespace
