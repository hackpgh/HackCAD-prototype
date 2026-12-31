// Modules: the mounting plate (DLG-ELEC-06), the board that is typed from its measurements (DLG-ELEC-07) and the design check of a
// module in a case (SCR-ELEC-09).
#include "screen_states.h"

#include "measure_table.h"
#include "module_case.h"
#include "module_check_mode.h"
#include "mounting_plate_mode.h"
#include "reference_board_mode.h"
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

const QString NOTHING = u"no modules"_s, SMALL = u"too small"_s, RECTANGLE = u"rectangle"_s, OUTSIDE = u"hole outside"_s, STALE = u"out of date"_s;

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

void openCheck(Opened &opened, const QString &state) {
    auto window = electronicsWindow(opened, u"pocket-arcade"_s);
    auto &project = *opened.project;
    if (!module_case::superMiniInCase(project))
        return;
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
const ScreenRegistration check(setup(u"SCR-ELEC-09"_s, {STALE}, openCheck));

} // namespace
