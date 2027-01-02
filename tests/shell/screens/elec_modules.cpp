// Modules: the mounting plate (DLG-ELEC-06), the case around a board (DLG-ELEC-03), openings in a shell (DLG-ELEC-04), the board that is
// typed from its measurements (DLG-ELEC-07) and the design check of a module in a case, of an emergency stop, a battery and two cables that
// move (SCR-ELEC-09).
#include "screen_states.h"

#include "control_case.h"
#include "cutout_mode.h"
#include "enclosure_mode.h"
#include "measure_table.h"
#include "module_case.h"
#include "module_check_mode.h"
#include "mounting_plate_mode.h"
#include "photo_tracer.h"
#include "reference_board_mode.h"
#include "safety_bench.h"
#include "selection.h"
#include "settings.h"
#include "start_window.h"
#include "tool_register.h"
#include "value_field.h"
#include "viewport.h"
#include "waiting.h"

#include <QComboBox>
#include <QFile>
#include <QJsonArray>
#include <QJsonObject>
#include <QLineEdit>
#include <QListWidget>
#include <QTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;
using Qt::StringLiterals::operator""_L1;

const QString NOTHING = u"no modules"_s, SMALL = u"too small"_s, RECTANGLE = u"rectangle"_s, OUTSIDE = u"hole outside"_s, STALE = u"out of date"_s,
              STOP = u"E-stop only tells"_s, BATTERY = u"battery to confirm"_s, CABLES = u"cables that move"_s, NO_HOLES = u"no holes"_s, CASE_PORTS = u"ports"_s, WARM = u"warm parts"_s, NO_BOARD = u"no board"_s,
              NO_SIZES = u"no cap sizes"_s, LOW = u"cap too low"_s, CLOSE = u"openings too close"_s, STICK = u"stick"_s, INTO_WALL = u"ports in a wall"_s, DISPLAY = u"display"_s,
              NO_PHOTO = u"no photo"_s, NO_RULER = u"photo without ruler"_s, TRACED = u"photo traced"_s, TILTED = u"photo tilted"_s;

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

/** Picks a body as a click before the tool does, so that the fields come over the view in a narrow window too. */
void pick(StartWindow &window, const QString &body) {
    window.selection().set({render::Item{.body = body.toStdString(), .kind = render::Kind::body, .number = 0}});
}

/** What a case goes around in a state. */
bool fillForCase(Project &project, const QString &state) {
    if (state == WARM) {
        for (const double x : {0.0, 25.0, 50.0})
            if (!module_case::insert(project, u"tmc2209-driver"_s, x, 0))
                return false;
        return module_case::run(project, u"add_mounting_plate"_s, {{u"modules"_s, QJsonArray{u"library_part-1"_s, u"library_part-2"_s, u"library_part-3"_s}}});
    }
    const auto port = [](const QString &name, const QString &edge, double distance, double width, double height) {
        return QJsonObject{{u"name"_s, name}, {u"edge"_s, edge}, {u"distance"_s, distance}, {u"width"_s, width}, {u"height"_s, height}, {u"above"_s, 1}};
    };
    QJsonObject board{{u"length"_s, 100}, {u"width"_s, 70}, {u"above"_s, 15}, {u"at"_s, module_case::at(0, 0, 0)}};
    if (state == CASE_PORTS) {
        board.insert(u"ports"_s, QJsonArray{port(u"USB"_s, u"front"_s, 20, 8, 3.2), port(u"microSD"_s, u"front"_s, 60, 12, 1.8)});
        for (const auto &[key, value] : {std::pair{u"hole"_s, 3.2}, {u"across"_s, 92.0}, {u"along"_s, 62.0}})
            board.insert(key, value);
    }
    return module_case::run(project, u"add_reference_board"_s, board);
}

void openCase(Opened &opened, const QString &state) {
    auto window = electronicsWindow(opened, u"mill-box"_s);
    if (!(state == NO_BOARD || fillForCase(*opened.project, state)) || !opened.project->waitForRebuild(120000))
        return;
    if (state == WARM)
        for (const auto &part : opened.project->parts())
            for (const auto &feature : part.features)
                if (feature.type == u"mounting_plate"_s)
                    pick(*window, feature.id);
    window->tools().start(u"enclosure"_s);
    settleLayout();
    auto &mode = *window->findChild<EnclosureMode *>();
    if (!answered(mode))
        return;
    window->viewport().zoomToFit();
    settleLayout();
    opened.window = std::move(window);
}

/** The caps of the controller as a member types them, made worse as a state wants it. */
QJsonArray capsFor(const QJsonArray &controls, const QString &state) {
    QJsonArray caps;
    for (const auto &control : controls) {
        QJsonObject cap{{u"controls"_s, control["controls"_L1]}, {u"shape"_s, control["shape"_L1]}, {u"size"_s, state == CLOSE ? 15 : 8}, {u"height"_s, state == LOW ? 4 : 7}};
        if (control["shape"_L1] == "cross"_L1)
            cap[u"size"_s] = 26, cap[u"arm"_s] = 9;
        if (control["shape"_L1] == "stick"_L1)
            for (const auto &[key, value] : {std::pair{u"size"_s, 20}, {u"height"_s, 2}, {u"neck"_s, 4}, {u"thick"_s, 3}, {u"pivot"_s, 4}, {u"tilt"_s, 20}})
                cap[key] = value;
        caps << cap;
    }
    return caps;
}

void openCutout(Opened &opened, const QString &state) {
    const bool isPorts = state == INTO_WALL, isDisplay = state == DISPLAY;
    auto window = electronicsWindow(opened, u"pocket-arcade"_s);
    auto &project = *opened.project;
    const bool isFilled = isPorts     ? control_case::plate(project, {-60, -38}, {60, -36}, -5, 25) && fillForCase(project, CASE_PORTS)
                          : isDisplay ? control_case::plate(project, {-80, -60}, {80, 60}, 5, 2) && module_case::insert(project, u"display-panel-5-inch-800x480"_s, 0, 0)
                                      : control_case::controller(project);
    if (!isFilled || !project.waitForRebuild(120000))
        return;
    pick(*window, control_case::SHELL);
    window->tools().start(u"cutout"_s);
    settleLayout();
    auto &mode = *window->findChild<CutoutMode *>();
    auto &panel = mode.panel();
    if (isPorts)
        panel.from().setCurrentIndex(1);
    if (isDisplay) {
        panel.boards().setCurrentIndex(0);
        panel.from().setCurrentIndex(2);
    }
    panel.setShell(control_case::SHELL);
    emit panel.edited();
    if (!answered(mode))
        return;
    if (!isPorts && !isDisplay && state != NO_SIZES) {
        panel.load({{u"body"_s, control_case::SHELL}, {u"board"_s, panel.chosenBoard()}, {u"from"_s, u"controls"_s}, {u"caps"_s, capsFor(mode.answer()["controls"_L1].toArray(), state)}}, {});
        emit panel.edited();
        if (!answered(mode))
            return;
        for (int row = 0; row < panel.controls().count(); ++row)
            if (panel.controls().item(row)->text().startsWith(state == STICK ? u"Analog"_s : u"A "_s))
                panel.controls().setCurrentRow(row);
    }
    window->viewport().zoomToFit();
    settleLayout();
    opened.window = std::move(window);
}

/** The dialog of a photo, which the button of the tool opens. */
void openPhoto(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>();
    const auto path = opened.folder->filePath(u"sensor-board.jpg"_s);
    opened.project->create(u"electronics"_s);
    auto dialog = std::make_unique<BoardPhotoDialog>(*opened.project, [path] { return path; });
    dialog->show();
    settleLayout();
    if (state != NO_PHOTO) {
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly) || file.write(photos::fromPhone(photos::board())) < 0)
            return;
        file.close();
        const Tracer tracer{*dialog};
        if (!tracer.open())
            return;
        if (state != NO_RULER) {
            const auto photo = tracer.picture();
            tracer.type(u"rulerLength"_s, u"100 mm"_s);
            tracer.markRuler(photo);
            tracer.traceBoard(photo);
            tracer.type(u"trueLength"_s, state == TILTED ? u"103.53 mm"_s : u"99 mm"_s);
            tracer.press(u"photoWhole"_s);
        }
    }
    opened.window = std::move(dialog);
}

void openBoard(Opened &opened, const QString &state) {
    if (QStringList{NO_PHOTO, NO_RULER, TRACED, TILTED}.contains(state)) {
        openPhoto(opened, state);
        return;
    }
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
const ScreenRegistration enclosure(setup(u"DLG-ELEC-03"_s, {CASE_PORTS, NO_BOARD, NO_HOLES, WARM}, openCase));
const ScreenRegistration cutout(setup(u"DLG-ELEC-04"_s, {NO_SIZES, LOW, CLOSE, STICK, INTO_WALL, DISPLAY}, openCutout));
const ScreenRegistration board(setup(u"DLG-ELEC-07"_s, {RECTANGLE, OUTSIDE, NO_PHOTO, NO_RULER, TRACED, TILTED}, openBoard));
const ScreenRegistration check(setup(u"SCR-ELEC-09"_s, {STALE, STOP, BATTERY, CABLES}, openCheck));

} // namespace
