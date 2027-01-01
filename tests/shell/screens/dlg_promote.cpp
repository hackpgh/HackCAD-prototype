// Promote (DLG-ELEC-02) for the night light on a breadboard: to a milled board, on a blank that is too small (S1), with a part that is not
// on the breadboard (S2) and a rail that nobody named (E6), and to a perfboard with its size (E8).
#include "screen_states.h"

#include "joinery_table.h"
#include "project.h"
#include "promote_dialog.h"
#include "stock_facts.h"
#include "waiting.h"

#include <QComboBox>
#include <QTest>

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;
using joinery_table::run;

const QString TOO_SMALL = u"too small"_s, RAIL = u"rail"_s, PERFBOARD = u"perfboard"_s;

LibraryStock blank(double width, double length) {
    LibraryStock made;
    made.material = u"Circuit board"_s;
    made.actual = {.thickness = 1.6, .width = width, .length = length};
    return made;
}

bool place(Project &project, const QString &library, const QString &hole, const QString &toHole) {
    return run(project, u"place_in_holes"_s, {{u"layout"_s, u"layout-1"_s}, {u"library"_s, library}, {u"hole"_s, hole}, {u"to_hole"_s, toHole}});
}

/** Three parts in a row; in RAIL two of them reach a rail without a name, and one more part is not on the board. */
bool breadboard(Project &project, const QString &state) {
    const auto resistor = u"resistor"_s;
    if (!run(project, u"add_layout"_s, {{u"type"_s, u"breadboard-half"_s}}) || !place(project, resistor, u"b3"_s, u"b7"_s) || !place(project, u"led-red"_s, u"c7"_s, u"c8"_s) ||
        !run(project, u"add_net"_s, {{u"name"_s, u"OUT"_s}, {u"role"_s, u"signal"_s}, {u"pins"_s, QJsonArray{u"R1.1"_s, u"D1.2"_s}}}))
        return false;
    const QJsonArray pins{QJsonObject{{u"number"_s, u"1"_s}}, QJsonObject{{u"number"_s, u"2"_s}}};
    return state != RAIL || (place(project, resistor, u"i5"_s, u"+5"_s) && place(project, resistor, u"i9"_s, u"+9"_s) &&
                             run(project, u"add_electronic_part"_s, {{u"library"_s, resistor}, {u"prefix"_s, u"R"_s}, {u"value"_s, u"1 kΩ"_s}, {u"pins"_s, pins}}));
}

void openPromote(Opened &opened, const QString &state) {
    auto &project = *opened.project;
    project.create(Project::Start{u"electronics"_s, u"night-light"_s, {}, {}});
    if (!breadboard(project, state) || !project.waitForRebuild())
        return;
    auto dialog = std::make_unique<PromoteDialog>(project, u"layout-1"_s, state == PERFBOARD ? PERFBOARD : u"milled"_s, nullptr);
    dialog->showBlanks({blank(70, 50), blank(100, 70), blank(15, 10)});
    dialog->show();
    if (state == TOO_SMALL) {
        auto *sizes = dialog->findChild<QComboBox *>(u"promoteSize"_s);
        sizes->setCurrentIndex(1); // the smallest one
        emit sizes->activated(1);
    }
    if (!QTest::qWaitFor([&dialog] { return !dialog->isReading(); }, 20000))
        return;
    settleLayout();
    opened.window = std::move(dialog);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"DLG-ELEC-02"_s;
    screen.states = QStringList{TOO_SMALL, RAIL, PERFBOARD};
    screen.pictureStates = screen.states;
    screen.open = openPromote;
    return screen;
}());

} // namespace
