// The relief (DLG-CAM-05), in the whole window: a dome with the levels of 8 bits (S2), nothing chosen yet (S1), too deep for its stock (S3), a
// file that is no picture (S4), and a relief read from a model.
#include "screen_states.h"

#include "decoration_table.h"
#include "preview_ghost.h"
#include "relief_mode.h"
#include "relief_panel.h"
#include "relief_pictures.h"
#include "relief_source.h"

#include <QComboBox>
#include <QLabel>
#include <QScrollArea>
#include <QScrollBar>
#include <QToolButton>

#include <memory>

namespace {

using namespace decoration_table;

const QString EMPTY = u"empty"_s, TOO_DEEP = u"too deep"_s, UNREADABLE = u"unreadable"_s, FROM_MODEL = u"from a model"_s;

/** Waits for what is read beside the window and then for its preview. */
bool settled(const ReliefMode &mode) {
    const auto &source = mode.panel().source();
    if (!QTest::qWaitFor([&] { return !source.isReading(); }, 60000))
        return false;
    QTest::qWait(200); // a slider at rest
    const auto *problem = mode.panel().findChild<QLabel *>(u"reliefProblem"_s);
    if (!source.hasPicture() || (problem && !problem->text().isEmpty())) // no preview of what cannot be made
        return true;
    return QTest::qWaitFor([&] { return mode.shownGhost().isCurrent(); }, 60000);
}

void openRelief(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>(); // the member's own library: none
    opened.settings->setProfileFolder(opened.folder->path());
    opened.settings->setShowsGrid(false);
    opened.project->create(Project::Start{u"print3d"_s, u"flying toaster"_s, {}, {}});
    auto window = std::make_unique<StartWindow>(*opened.project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    TableWindow on(*opened.project, *window);
    if (!on.panel(200, 150, TOP, u"Plaque"_s))
        return;
    on.look(230);
    window->tools().start(u"carved_relief"_s);
    settleLayout();
    auto &mode = *window->findChild<ReliefMode *>();
    auto &panel = mode.panel();
    const auto path = state == UNREADABLE ? on.file(u"toaster.png"_s, "not a picture")
                                          : on.file(u"toaster.png"_s, relief_pictures::png(relief_pictures::dome(128, 88, false)));
    if (state != EMPTY) {
        panel.source().read(path);
        if (!settled(mode))
            return;
    }
    if (state.isEmpty() || state == TOO_DEEP) {
        on.click(on.seen(100, 75));
        type(panel.field(u"width"_s), u"160 mm"_s);
        type(panel.field(u"depth"_s), u"10 mm"_s);
        type(panel.field(u"base"_s), u"9 mm"_s);
        if (state == TOO_DEEP)
            type(panel.field(u"stock"_s), u"12 mm"_s);
    }
    if (state == FROM_MODEL) {
        if (!run(*opened.project, u"add_carved_relief"_s, {{u"depths"_s, panel.source().picture().kept}, {u"width"_s, 100}, {u"depth"_s, 12}}) || !rebuilt(*opened.project))
            return;
        panel.source().modelButton().click();
        auto &bodies = panel.source().bodyBox();
        bodies.setCurrentIndex(bodies.findData(u"carved_relief-1"_s));
    }
    if (!settled(mode))
        return;
    settleLayout();
    if (auto *fields = panel.findChild<QScrollArea *>()) // the Tab key has scrolled it
        fields->verticalScrollBar()->setValue(0);
    on.view.setObjectName(u"DLG-CAM-05.E6"_s); // the preview is drawn in the view and has no control
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"DLG-CAM-05"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{EMPTY, TOO_DEEP, UNREADABLE, FROM_MODEL};
    screen.pictureStates = screen.states;
    screen.open = openRelief;
    return screen;
}());

} // namespace
