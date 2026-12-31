// Modules: the mounting plate (DLG-ELEC-06), the board that is typed from its measurements (DLG-ELEC-07) and the design check of a
// module in a case, of an emergency stop, a battery and two cables that move (SCR-ELEC-09).
#include "screen_states.h"

#include "measure_table.h"
#include "module_case.h"
#include "module_check_mode.h"
#include "mounting_plate_mode.h"
#include "reference_board_mode.h"
#include "safety_bench.h"
#include "settings.h"
#include "start_window.h"
#include "tool_register.h"
#include "value_field.h"
#include "viewport.h"
#include "waiting.h"

#include <QComboBox>
#include <QLineEdit>
#include <QTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

const QString NOTHING = u"no modules"_s, SMALL = u"too small"_s, RECTANGLE = u"rectangle"_s, OUTSIDE = u"hole outside"_s, STALE = u"out of date"_s,
              STOP = u"E-stop only tells"_s, BATTERY = u"battery to confirm"_s, CABLES = u"cables that move"_s;

std::unique_ptr<StartWindow> electronicsWindow(Opened &opened, const QString &name) {
    opened.project->create(Project::Start{u"electronics"_s, name, {}, {}});
    auto window = std::make_unique<StartWindow>(*opened.project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    settleLayout();
    return window;
}

template <typename Mode> bool answered(const Mode &mode) {
    return QTest::qWaitFor([&] { return mode.isCurrent(); }, 20000);
}

void openPlate(Opened &opened, const QString &state) {
    auto window = electronicsWindow(opened, u"camera-slider"_s);
    auto &project = *opened.project;
    if (state != NOTHING && !(module_case::insert(project, u"relay-module"_s, 0, 0) && module_case::insert(project, u"tmc2209-driver"_s, 30, 0) &&
                              module_case::insert(project, u"tmc2209-driver"_s, 40, 0) && module_case::insert(project, u"buck-converter-5v"_s, 70, 0)))
        return;
    window->tools().start(u"mounting_plate"_s);
    settleLayout();
    auto &mode = *window->findChild<MountingPlateMode *>();
    if (state != NOTHING && !answered(mode))
        return;
    if (state == SMALL) {
        mode.panel().fit().setCurrentIndex(1);
        auto &length = *mode.panel().sizes().field(u"length"_s);
        length.line()->setFocus();
        length.line()->selectAll();
        QTest::keyClicks(length.line(), u"40 mm"_s);
        QTest::keyClick(length.line(), Qt::Key_Tab);
        if (!answered(mode))
            return;
    }
    window->viewport().zoomToFit();
    settleLayout();
    opened.window = std::move(window);
}

void openBoard(Opened &opened, const QString &state) {
    auto window = electronicsWindow(opened, u"mill-stand"_s);
    window->tools().start(u"reference_board"_s);
    settleLayout();
    auto &mode = *window->findChild<ReferenceBoardMode *>();
    if (!answered(mode))
        return;
    auto &panel = mode.panel();
    panel.addPort(u"left"_s, 15);
    if (state == RECTANGLE)
        panel.pattern().setCurrentIndex(1);
    if (state == OUTSIDE) {
        panel.pattern().setCurrentIndex(2);
        panel.holes().add({{u"x"_s, 60}, {u"y"_s, 5}});
    }
    if (!answered(mode))
        return;
    panel.enter(); // as when the panel opens: a port or hole that is added takes the keys to its table
    window->viewport().zoomToFit();
    settleLayout();
    opened.window = std::move(window);
}

/** What the design check looks at in a state. */
bool fillForCheck(Project &project, const QString &state) {
    if (state == STOP)
        return safety_bench::mill(project) && safety_bench::stopOnlyTells(project);
    if (state == BATTERY)
        return module_case::insert(project, u"lipo-battery"_s, 0, 0) &&
               module_case::run(project, u"confirm_battery"_s, {{u"feature"_s, u"library_part-1"_s}, {u"points"_s, QJsonArray{u"protected"_s}}});
    if (state != CABLES)
        return module_case::superMiniInCase(project);
    const auto add = [&project](const QString &from, const QString &to, const QString &way) {
        return module_case::run(project, u"add_cable"_s, {{u"from"_s, from}, {u"to"_s, to}, {u"thickness"_s, 6}, {u"bend"_s, 25}, {u"way"_s, way}});
    };
    return safety_bench::slide(project) && safety_bench::wire(project, {{u"D1.2"_s, u"D2.2"_s}}) && add(u"D1.1"_s, u"D2.1"_s, u"free"_s) &&
           add(u"D1.2"_s, u"D2.2"_s, u"chain"_s);
}

void openCheck(Opened &opened, const QString &state) {
    auto window = electronicsWindow(opened, u"pocket-arcade"_s);
    auto &project = *opened.project;
    if (!fillForCheck(project, state) || !project.waitForRebuild(120000))
        return;
    settleLayout();
    window->tools().start(u"design_check"_s);
    const auto &mode = *window->findChild<ModuleCheckMode *>();
    if (!QTest::qWaitFor([&] { return !mode.isChecking(); }, 60000))
        return;
    if (state == STALE && !module_case::run(project, u"edit_part"_s, {{u"feature"_s, u"library_part-1"_s}, {u"at"_s, module_case::at(22, 20, 8)}}))
        return;
    window->viewport().zoomToFit();
    settleLayout();
    opened.window = std::move(window);
}

ScreenSetup setup(const QString &id, const QStringList &states, void (*open)(Opened &, const QString &)) {
    ScreenSetup screen;
    screen.id = id;
    screen.needsGraphics = true;
    screen.states = states;
    screen.pictureStates = states;
    screen.open = open;
    return screen;
}

const ScreenRegistration plate(setup(u"DLG-ELEC-06"_s, {NOTHING, SMALL}, openPlate));
const ScreenRegistration board(setup(u"DLG-ELEC-07"_s, {RECTANGLE, OUTSIDE}, openBoard));
const ScreenRegistration check(setup(u"SCR-ELEC-09"_s, {STALE, STOP, BATTERY, CABLES}, openCheck));

} // namespace
