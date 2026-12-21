// The printer picker (DLG-PRINT-01) of a project with a printer, without one, and while the clearances are edited.
#include "screen_states.h"

#include "printer_dialog.h"
#include "project.h"
#include "settings.h"

#include <QPushButton>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

const QString NO_PRINTER = u"no printer yet"_s, EDITING = u"clearances edited"_s;

void openState(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>();
    opened.settings->setProfileFolder(opened.folder->path());
    opened.project->create(u"print3d"_s);
    if (state != NO_PRINTER && !choosePrinter(*opened.project, *opened.settings, u"prusa-mk4"_s))
        return;
    opened.window = std::make_unique<PrinterDialog>(*opened.project, *opened.settings);
    if (state == EDITING)
        opened.window->findChild<QPushButton *>(u"DLG-PRINT-01.E4"_s)->click();
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"DLG-PRINT-01"_s;
    screen.states = QStringList{NO_PRINTER, EDITING};
    screen.pictureStates = screen.states;
    screen.open = openState;
    return screen;
}());

} // namespace
