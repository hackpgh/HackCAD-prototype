// Add board (DLG-ELEC-01) for an electronics project: the four ways as cards with nothing picked, and with the drawn board picked.
#include "screen_states.h"

#include "add_board_dialog.h"
#include "project.h"

#include <QAbstractButton>

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

const QString PICKED = u"picked"_s;

void openAddBoard(Opened &opened, const QString &state) {
    opened.project->create(Project::Start{u"electronics"_s, u"night-light"_s, {}, {}});
    auto dialog = std::make_unique<AddBoardDialog>(QString());
    dialog->show();
    if (state == PICKED)
        dialog->findChild<QAbstractButton *>(u"boardDraw"_s)->click();
    opened.window = std::move(dialog);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"DLG-ELEC-01"_s;
    screen.states = QStringList{PICKED};
    screen.pictureStates = screen.states;
    screen.open = openAddBoard;
    return screen;
}());

} // namespace
