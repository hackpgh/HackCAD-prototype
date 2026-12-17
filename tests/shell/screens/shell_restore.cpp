// The dialog to restore a project that was left open (DLG-SHELL-02).
#include "screen_states.h"

#include "project.h"
#include "restore_dialog.h"

#include <QDateTime>

namespace {

using Qt::StringLiterals::operator""_s;

void openState(Opened &opened, const QString &) {
    opened.window = std::make_unique<RestoreDialog>(*opened.project,
        Project::Recoverable{u"id"_s, u"bookshelf"_s, u"bookshelf.hackcad"_s, 7, QDateTime(QDate::currentDate(), QTime(14, 32))});
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"DLG-SHELL-02"_s;
    screen.open = openState;
    return screen;
}());

} // namespace
