// The bill of materials (SCR-ASM-03): the camera slider of the mockup with two printed parts, a rail that is cut to length, bought parts,
// a belt and two wires, one without a length, and a project in which there is only a reference (S2).
#include "screen_states.h"

#include "../model.h"
#include "bill_dialog.h"
#include "library_parts.h"
#include "project.h"
#include "settings.h"
#include "sketch_command.h"

#include <QtTest>

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_L1;
using Qt::StringLiterals::operator""_s;

const QString EMPTY = u"empty"_s;

bool place(Project &project, int part, int times) {
    for (int i = 0; i < times; ++i)
        if (!runCommand(project, "insert_instance", QStringLiteral(R"({"part":"part-%1"})").arg(part).toUtf8()))
            return false;
    return true;
}

// Two parts of the circuit that are not in the model: the length of the red wire is typed, the black one has none (E4, S5).
bool wires(Project &project) {
    const QByteArray part = R"({"library":"thing","prefix":"X","pins":[{"number":"1"},{"number":"2"}]})";
    return runCommand(project, "add_electronic_part", part) && runCommand(project, "add_electronic_part", part) &&
           runCommand(project, "add_net", R"({"name":"5V","role":"supply","pins":["X1.1","X2.1"]})") &&
           runCommand(project, "add_net", R"({"name":"GND","role":"ground","pins":["X1.2","X2.2"]})") &&
           runCommand(project, "connect_wire", R"({"from":"X1.1","to":"X2.1"})") && runCommand(project, "connect_wire", R"({"from":"X1.2","to":"X2.2"})") &&
           runCommand(project, "set_wire_length", R"({"from":"X1.1","to":"X2.1","length":1100})");
}

// Each part of the library becomes a part of its own, from the third on.
bool slider(Project &project) {
    addBlock(project, 1, R"("width":124,"depth":78,"distance":8)");
    addBlock(project, 2, R"("width":128,"depth":110,"distance":6)");
    if (!runCommand(project, "rename_part", R"({"part":"part-1","name":"End plate"})") || !runCommand(project, "rename_part", R"({"part":"part-2","name":"Carriage"})") ||
        !place(project, 1, 2) || !place(project, 2, 1))
        return false;
    const struct {
        QString id, length;
        int times;
    } bought[] = {{u"v-slot-2040"_s, u"600 mm"_s, 1}, {u"gt2-belt"_s, u"1380 mm"_s, 1}, {u"stepper-motor-nema-17"_s, {}, 2}, {u"v-wheel-kit"_s, {}, 4}, {u"ball-bearing-608"_s, {}, 1}};
    const LibraryParts library({}, {});
    int part = 3;
    for (const auto &one : bought) {
        const auto number = u"part-%1"_s.arg(part);
        QJsonObject args{{u"file"_s, library.file(one.id)}, {u"into"_s, number}, {u"as"_s, u"part"_s}};
        if (!one.length.isEmpty())
            args[u"settings"_s] = QJsonObject{{u"length"_s, one.length}};
        if (!runCommand(project, "create_part", R"({"name":")" + one.id.toUtf8() + "\"}") || !project.execute(commandText(u"insert_part"_s, args, newId())) ||
            !place(project, part++, one.times))
            return false;
    }
    return wires(project);
}

void openBill(Opened &opened, const QString &state) {
    auto &project = *opened.project;
    project.create(Project::Start{u"print3d"_s, u"camera slider"_s, {}, {}});
    runCommand(project, "set_units", R"({"units":"mm"})");
    if (state == EMPTY) {
        addBlock(project, 1);
        if (!runCommand(project, "set_process", R"({"bodies":["extrude-1"],"process":"ref"})"))
            return;
    } else if (!slider(project)) {
        return;
    }
    if (!project.waitForRebuild())
        return;
    auto dialog = std::make_unique<BillDialog>(project, *opened.settings, BillDialog::Work{});
    dialog->show();
    if (!QTest::qWaitFor([&dialog] { return !dialog->isReading(); }, 20000))
        return;
    settleLayout();
    opened.window = std::move(dialog);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-ASM-03"_s;
    screen.states = QStringList{EMPTY};
    screen.pictureStates = screen.states;
    screen.open = openBill;
    return screen;
}());

} // namespace
