// The simulation of a job (SCR-CAM-03) in the CAM tab, in the whole window: the top of the router table with an outline that runs on its line
// and a clamp in the way, at its first finding (S4), the same job without them (S3), before it is simulated (S1), and changed afterwards (S5).
#include "milled_top.h"

#include "cam_bar.h"
#include "simulation_bar.h"
#include "simulation_layer.h"
#include "simulation_panel.h"

#include <QAction>
#include <QJsonArray>
#include <QPushButton>

namespace {

using Qt::StringLiterals::operator""_s;
using joinery_table::INCH;
using joinery_table::run;

const QString CLEAN = u"clean"_s, NOT_RUN = u"not simulated"_s, CHANGED = u"changed since"_s;

/** A clamp in the way of the outline, and one in the way of the pocket. */
bool clampsInTheWay(Project &project) {
    QJsonArray clamps;
    for (const double x : {-0.5, 5.5})
        clamps.append(QJsonObject{{u"x"_s, x * INCH}, {u"y"_s, 5 * INCH}, {u"width"_s, INCH}, {u"depth"_s, INCH}, {u"height"_s, 1.2 * INCH}});
    return run(project, u"change_setup"_s, {{u"setup"_s, u"setup-1"_s}, {u"workholding"_s, QJsonObject{{u"kind"_s, u"clamps"_s}, {u"clamps"_s, clamps}}}});
}

void openSimulation(Opened &opened, const QString &state) {
    auto window = milled_top::openWindow(opened);
    auto &project = *opened.project;
    if (!window || (state.isEmpty() && !clampsInTheWay(project)) || !milled_top::isStill(project, *window))
        return;
    auto &desk = window->findChild<CamMode *>()->simulation();
    window->findChild<CamBar *>()->findChild<QAction *>(u"cam-simulate"_s)->trigger();
    settleLayout();
    if (state == NOT_RUN)
        desk.panel().findChild<QPushButton *>(u"simulationCancel"_s)->click();
    if (!milled_top::isSimulated(project, *window) || (state != NOT_RUN && !desk.run().result().isComplete) || (state == CHANGED && !(clampsInTheWay(project) && milled_top::isStill(project, *window))))
        return;
    if (state.isEmpty())
        desk.panel().findings().first()->click();
    else
        window->viewport().zoomToFit();
    if (state == CLEAN)
        desk.player().seek(desk.run().result().length * 0.7);
    if (!QTest::qWaitFor([&] { return !window->viewport().isMoving(); }, 10000))
        return;
    settleLayout();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-CAM-03"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{CLEAN, NOT_RUN, CHANGED};
    screen.pictureStates = screen.states;
    screen.open = openSimulation;
    return screen;
}());

} // namespace
