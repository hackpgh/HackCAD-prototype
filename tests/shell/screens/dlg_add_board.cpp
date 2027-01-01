// Add board (DLG-ELEC-01) for an electronics project: the five ways as cards with nothing picked, with the drawn board picked, and with
// the proto board picked before its type (S1), as a perfboard with its size, and with a size that is too large (S2); and with a KiCad
// file to pick, one of another version (S3), and one that is not a board (S4).
#include "screen_states.h"

#include "add_board_dialog.h"
#include "project.h"

#include <QAbstractButton>
#include <QSpinBox>

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

const QString PICKED = u"picked"_s, PROTO = u"proto"_s, PERFBOARD = u"perfboard"_s, TOO_LARGE = u"too large"_s;
const QString KICAD = u"kicad"_s, OTHER_VERSION = u"other version"_s, DAMAGED = u"damaged"_s;

void openAddBoard(Opened &opened, const QString &state) {
    opened.project->create(Project::Start{u"electronics"_s, u"night-light"_s, {}, {}});
    auto dialog = std::make_unique<AddBoardDialog>(QString());
    dialog->show();
    if (state == PICKED)
        dialog->findChild<QAbstractButton *>(u"boardDraw"_s)->click();
    else if (state == KICAD || state == OTHER_VERSION || state == DAMAGED)
        dialog->chooseKicad();
    else if (!state.isEmpty())
        dialog->findChild<QAbstractButton *>(u"boardProto"_s)->click();
    if (state == PERFBOARD || state == TOO_LARGE)
        dialog->findChild<QAbstractButton *>(u"proto-perfboard"_s)->click();
    if (state == TOO_LARGE)
        dialog->findChild<QSpinBox *>(u"protoColumns"_s)->setValue(101);
    if (state == OTHER_VERSION)
        dialog->showRefusal(u"kicad_version_not_supported: This file was saved by KiCad 7. HackCAD reads KiCad 9 and 10."_s);
    if (state == DAMAGED)
        dialog->showRefusal(u"Line 447: the file ends here, but the bracket opened in line 445 is not closed. It was not saved completely."_s);
    opened.window = std::move(dialog);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"DLG-ELEC-01"_s;
    screen.states = QStringList{PICKED, PROTO, PERFBOARD, TOO_LARGE, KICAD, OTHER_VERSION, DAMAGED};
    screen.pictureStates = screen.states;
    screen.open = openAddBoard;
    return screen;
}());

} // namespace
