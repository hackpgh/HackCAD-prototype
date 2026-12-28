// The tool Tolerance on a bore and on its pin (SCR-MACH-02), in the whole window: a sliding fit as in the mockup, typed limits, values of one's
// own in place of a fit, a pin outside the table (S1), wrong limits (S2) and a straight edge (S3).
#include "screen_states.h"

#include "../../core/bore_and_pin.h"
#include "../drawing_window.h"
#include "project.h"
#include "settings.h"
#include "start_window.h"
#include "tolerance_mode.h"
#include "tolerance_panel.h"
#include "value_field.h"
#include "viewport.h"

#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

const QString LIMITS = u"limits"_s, OWN_VALUES = u"own values"_s, TOO_LARGE = u"out of range"_s, WRONG = u"wrong limits"_s, EDGE = u"straight edge"_s;

void typeInto(const TolerancePanel &panel, const QString &field, const QString &text) {
    auto *line = panel.findChild<ValueField *>(field)->line();
    line->setFocus();
    line->selectAll();
    QTest::keyClicks(line, text);
}

void openTolerance(Opened &opened, const QString &state) {
    auto &project = *opened.project;
    project.create(Project::Start{u"machining"_s, u"empty"_s, {}, {}});
    runCommand(project, "set_units", R"({"units":"mm"})");
    for (const auto &command : bore_and_pin_commands(80))
        if (!runWritten(project, command))
            return;
    if (state == TOO_LARGE)
        runCommand(project, "change_rule", R"({"feature":"sketch-1","rule":"across","value":140})");
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    if (!rebuilt(project))
        return;
    auto &mode = *window->findChild<ToleranceMode *>();
    auto &panel = mode.panel();
    const bool isBore = state != TOO_LARGE && state != EDGE;
    mode.openWith(isBore ? u"hole-1"_s : u"sketch-1"_s, isBore ? u"diameter"_s : state == EDGE ? u"edge"_s : u"across"_s);
    const auto *sizes = window->findChild<QComboBox *>(u"toleranceSize"_s);
    if (!QTest::qWaitFor([sizes] { return sizes->currentIndex() >= 0; }, 20000))
        return;
    const auto choose = [&panel](const QString &type) { panel.findChild<QPushButton *>(u"toleranceType-"_s + type)->click(); };
    if (state.isEmpty() || state == OWN_VALUES)
        choose(u"fit"_s);
    if (state == LIMITS || state == WRONG) {
        choose(u"limits"_s);
        typeInto(panel, u"toleranceUpper-length"_s, state == WRONG ? u"21.9"_s : u"22.05"_s);
        typeInto(panel, u"toleranceLower-length"_s, state == WRONG ? u"22.1"_s : u"21.95"_s);
    }
    if (state == OWN_VALUES) {
        choose(u"deviations"_s);
        typeInto(panel, u"toleranceUpper-length"_s, u"0.03"_s);
    }
    settleLayout();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-MACH-02"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{LIMITS, OWN_VALUES, TOO_LARGE, WRONG, EDGE};
    screen.pictureStates = screen.states;
    screen.open = openTolerance;
    return screen;
}());

} // namespace
