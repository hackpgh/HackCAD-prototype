// Machine setup (DLG-CAM-04): a new machine on the first step, and on each later one the Shapeoko under another name with a travel that
// was typed. Its bit-change commands are missing on the fourth, and on the fifth its test file is saved.
#include "screen_states.h"

#include "machine_setup_dialog.h"
#include "waiting.h"

#include <hackcad/hc_api.h>

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLineEdit>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTest>

#include <memory>
#include <utility>

namespace {

using namespace Qt::StringLiterals;

const QString TRAVEL = u"travel"_s, SPINDLE = u"spindle"_s, BITS = u"bits"_s, AIR_CUT = u"air cut"_s, RESULT = u"result"_s;
const QStringList STEPS{QString(), TRAVEL, SPINDLE, BITS, AIR_CUT, RESULT}; ///< The state of each step.

bool isStill(const MachineSetupDialog &dialog) {
    return QTest::qWaitFor([&dialog] { return !dialog.isBusy(); }, 20000);
}

void press(const MachineSetupDialog &dialog, const QString &name) {
    dialog.findChild<QPushButton *>(name)->click();
    isStill(dialog);
}

void openSetup(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>();
    const std::unique_ptr<hc_machines, decltype(&hc_free_machines)> known(hc_load_machines("", ""), &hc_free_machines);
    if (!opened.folder->isValid() || !known)
        return;
    const auto shapeoko = QJsonDocument::fromJson(hc_machines_text(known.get())).object()["machines"_L1].toArray().first().toObject();
    MachineSetupDialog::Subject subject{.machine = {}, .machines = {shapeoko}, .folder = opened.folder->path()};
    if (!state.isEmpty()) {
        subject.machine = shapeoko;
        subject.machine["travel"_L1] = QJsonObject();
        subject.machine["id"_L1] = u"desk-mill"_s;
        subject.machine["name"_L1] = u"Desk mill"_s;
        if (state == BITS || state == RESULT) {
            auto pattern = shapeoko["template"_L1].toObject();
            auto blocks = pattern["blocks"_L1].toObject();
            blocks.remove("bit_change"_L1);
            pattern["blocks"_L1] = blocks;
            subject.machine["template"_L1] = pattern;
        }
    }
    const auto folder = opened.folder->path();
    const PostDialog::Work work{.askFolder = [folder](QWidget &, const QString &) { return folder; },
                                .askCut = [](QWidget &, const QString &) { return false; },
                                .askExisting = [](QWidget &, const QStringList &) { return PostDialog::Existing::Cancel; },
                                .openFolder = [](const QString &) {}};
    auto dialog = std::make_unique<MachineSetupDialog>(subject, MachineSetup::Places{.member = folder, .space = {}, .who = u"Sam"_s}, work);
    dialog->show(); // it grows with its lines only while it is shown
    if (!isStill(*dialog))
        return;
    if (!state.isEmpty() && state != TRAVEL)
        for (const auto &[axis, length] : {std::pair(u"x"_s, u"800"_s), std::pair(u"y"_s, u"810"_s), std::pair(u"z"_s, u"70"_s)}) {
            auto *field = dialog->findChild<QLineEdit *>(u"setup-travel."_s + axis);
            field->setText(length);
            emit field->textEdited(length); // as typed
        }
    while (dialog->step() <= STEPS.indexOf(state)) {
        const int before = dialog->step();
        press(*dialog, u"setupNext"_s);
        if (dialog->step() == before)
            return; // the step cannot be left: no window, and the test says so
    }
    if (state == AIR_CUT)
        for (int i = 0; i < 2; ++i) // the second names the file of the first
            press(*dialog, u"airCutSave"_s);
    settleLayout();
    opened.window = std::move(dialog);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"DLG-CAM-04"_s;
    screen.states = STEPS.mid(1);
    screen.pictureStates = screen.states;
    screen.open = openSetup;
    return screen;
}());

} // namespace
