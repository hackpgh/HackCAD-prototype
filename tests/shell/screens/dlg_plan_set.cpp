// The printed plans (DLG-WOOD-03): the bookshelf with its leg on Letter pages, one with a shelf that is too short (S2, S3), and an
// empty project (S1).
#include "screen_states.h"

#include "bookshelf.h"
#include "plan_set_dialog.h"
#include "waiting.h"

#include <QTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

const QString TOO_SHORT = u"too short"_s, EMPTY = u"nothing to plan"_s;

void openPlans(Opened &opened, const QString &state) {
    auto &project = *opened.project;
    opened.folder = std::make_unique<QTemporaryDir>();
    opened.settings->setProfileFolder(opened.folder->path());
    project.create(Project::Start{u"woodworking"_s, u"bookshelf"_s, {}, {}});
    if (state != EMPTY && (!bookshelf::make(project, state == TOO_SHORT ? bookshelf::SHORT : 0) || (state.isEmpty() && !bookshelf::leg(project))))
        return;
    auto dialog = std::make_unique<PlanSetDialog>(project, *opened.settings, [](QWidget &, const QString &) { return QString(); });
    dialog->show();
    if (!QTest::qWaitFor([&] { return !dialog->isWorking(); }, 60000))
        return;
    settleLayout();
    opened.window = std::move(dialog);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"DLG-WOOD-03"_s;
    screen.states = QStringList{TOO_SHORT, EMPTY};
    screen.pictureStates = screen.states;
    screen.open = openPlans;
    return screen;
}());

} // namespace
