// Job setup (DLG-CAM-01), in the whole window: the top of the router table on the Shapeoko, a piece of a sheet that is larger than its
// travel (S2), a machine whose travel nobody has entered (S3), a project without a part (S5), two clamps, and the jaws of a vise that touch
// too little (E6, E7).
#include "screen_states.h"

#include "cam_mode.h"
#include "cam_table.h"
#include "job_panel.h"
#include "joinery_table.h"
#include "length_field.h"
#include "project.h"
#include "start_window.h"
#include "tool_register.h"
#include "viewport.h"
#include "waiting.h"
#include "workholding_field.h"

#include <QApplication>
#include <QComboBox>
#include <QMouseEvent>
#include <QRadioButton>
#include <QToolButton>
#include <QTest>

#include <memory>
#include <tuple>

namespace {

using Qt::StringLiterals::operator""_s;
using joinery_table::INCH;

const QString TOO_LARGE = u"does not fit"_s, NOT_READY = u"machine not ready"_s, NO_PART = u"nothing to cut"_s, CLAMPS = u"two clamps"_s, VISE = u"in a vise"_s;

/** Chooses an entry as somebody does it. */
bool choose(const JobPanel &panel, const QString &list, const QString &id) {
    auto &box = *panel.findChild<QComboBox *>(list);
    const int row = box.findData(id);
    box.setCurrentIndex(row);
    emit box.activated(row);
    return row >= 0;
}

bool type(const JobPanel &panel, const QString &name, const QString &text) {
    auto &field = *panel.findChild<LengthField *>(name);
    field.setText(text);
    field.read();
    return true;
}

/** Looks at the front of the table top and clicks it. */
void clickFront(Viewport &view) {
    const auto from = render::direction(render::StandardView::front);
    const render::Vec3 middle{10 * INCH, 7 * INCH, 0.375 * INCH};
    view.setCamera({middle, from.azimuth, from.elevation, 20 * INCH, false});
    settleLayout();
    const auto seen = view.camera().project(middle, {double(view.width()), double(view.height())}).at;
    const QPointF at(seen.x, seen.y);
    for (const auto &[type, button, buttons] : {std::tuple{QEvent::MouseMove, Qt::NoButton, Qt::NoButton}, std::tuple{QEvent::MouseButtonPress, Qt::LeftButton, Qt::LeftButton},
                                                std::tuple{QEvent::MouseButtonRelease, Qt::LeftButton, Qt::NoButton}}) {
        QMouseEvent event(type, at, view.mapToGlobal(at), button, buttons, {});
        QApplication::sendEvent(&view, &event);
    }
}

template <typename Ready> bool hold(StartWindow &window, const JobPanel &panel, const QString &state, const Ready &isStill) {
    if (state == CLAMPS) {
        panel.findChild<QRadioButton *>(u"holdClamps"_s)->click();
        for (int i = 0; i < 2; ++i) {
            if (!isStill())
                return false;
            panel.findChild<QToolButton *>(u"clampAdd"_s)->click();
        }
    } else if (state == VISE) {
        panel.findChild<QRadioButton *>(u"holdVise"_s)->click();
        if (!isStill())
            return false;
        clickFront(window.viewport());
        return isStill() && !panel.holding().isPicking() && type(panel, u"jawHeight"_s, u"50 mm"_s);
    }
    return true;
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
    if (!isStill() || !fill(mode, state) || !isStill() || !hold(*window, mode.panel(), state, isStill) || !isStill())
        return;
    if (state == CLAMPS || state == VISE) { // over the edge of the blank and seen from the side they stand on
        const auto corner = render::direction(render::StandardView::isometric);
        window->viewport().setCamera({{10 * INCH, 7 * INCH, 0.375 * INCH}, corner.azimuth, corner.elevation, 28 * INCH, false});
    }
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
    screen.states = QStringList{TOO_LARGE, NOT_READY, NO_PART, CLAMPS, VISE};
    screen.pictureStates = screen.states;
    screen.open = openJobSetup;
    return screen;
}());

} // namespace
