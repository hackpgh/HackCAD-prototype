// New sheet (DLG-DRAW-01) for a woodworking project: a board on Letter in third angle, the project with nothing to draw, and a
// beam too long for any scale of the paper.
#include "screen_states.h"

#include "left_behind.h"
#include "new_sheet_dialog.h"
#include "project.h"

#include <QtTest>

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

const QString EMPTY = u"nothing to draw"_s, LARGE = u"too large"_s;

void openNewSheet(Opened &opened, const QString &state) {
    auto &project = *opened.project;
    project.create(Project::Start{u"woodworking"_s, u"shelf"_s, {}, {}}); // in inches
    if (state != EMPTY) {
        const QByteArray size = state == LARGE ? R"("width":25400,"depth":1270,"distance":508)" // a beam of 1000 in
                                               : R"("width":101.6,"depth":50.8,"distance":19.05)";
        if (!runCommand(project, "create_part", R"({"name":"Board"})") ||
            !runCommand(project, "add_extrude", R"({"part":"part-1",)" + size + "}") || !project.waitForRebuild())
            return;
    }
    auto dialog = std::make_unique<NewSheetDialog>(project, QStringList());
    dialog->show();
    if (!QTest::qWaitFor([&dialog] { return !dialog->isPlanning(); }, 20000))
        return;
    opened.window = std::move(dialog);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"DLG-DRAW-01"_s;
    screen.states = QStringList{EMPTY, LARGE};
    screen.pictureStates = screen.states;
    screen.open = openNewSheet;
    return screen;
}());

} // namespace
