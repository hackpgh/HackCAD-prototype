// The dialog to delete a parameter that places use (DLG-PARAM-02), with the places shown or hidden.
#include "screen_states.h"

#include "delete_parameter_dialog.h"
#include "left_behind.h"
#include "project.h"
#include "selection.h"

#include <QAbstractButton>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

void openState(Opened &opened, const QString &state) {
    addParameter(*opened.project, "wall", "2");
    if (state != u"no other")
        addParameter(*opened.project, "fit_slip", "0.2"), addParameter(*opened.project, "lid_h", "12");
    runCommand(*opened.project, "create_part", R"({"name":"Body"})");
    for (int i = 0; i < 5; ++i)
        runCommand(*opened.project, "add_extrude", R"({"part":"part-1","width":"wall","depth":40,"distance":"wall"})");
    opened.selection = std::make_unique<Selection>();
    for (const auto &parameter : readParameters(*opened.project))
        if (parameter.name == u"wall")
            opened.window = std::make_unique<DeleteParameterDialog>(*opened.project, *opened.selection, parameter);
    if (state == u"places open" && opened.window)
        opened.window->findChild<QAbstractButton *>(u"DLG-PARAM-02.E4"_s)->click();
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"DLG-PARAM-02"_s;
    screen.states = QStringList{u"places open"_s, u"no other"_s};
    screen.open = openState;
    return screen;
}());

} // namespace
