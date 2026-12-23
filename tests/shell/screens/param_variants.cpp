// The Variants tab of the Parameters panel (SCR-PARAM-03): the four bins shown side by side, with no rows or no parameters yet,
// while the pictures are drawn, and with a row that cannot be built.
#include "screen_states.h"

#include "left_behind.h"
#include "project.h"
#include "start_window.h"
#include "tool_register.h"
#include "variant_bins.h"
#include "variant_pictures.h"
#include "variants_show.h"

#include <QAbstractButton>
#include <QTabBar>
#include <QtTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

const QString EMPTY = u"empty"_s, NO_PARAMETERS = u"no parameters"_s, DRAWING = u"drawing pictures"_s, FAILED = u"failed row"_s;

// The values of the mockup that do not vary, besides those of the bins.
bool addOthers(Project &project) {
    return addParameter(project, "grid", "42") && addParameter(project, "unit_h", "7") && addParameter(project, "wall", "1.2");
}

// Whether every variant is built and has its picture.
bool drawn(const VariantPictures &pictures) {
    if (pictures.isReading())
        return false;
    for (const auto &shape : pictures.shapes())
        if (pictures.isPending(shape.id))
            return false;
    return true;
}

void openVariants(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>();
    opened.settings->setProfileFolder(opened.folder->path());
    auto &project = *opened.project;
    project.create(Project::Start{u"print3d"_s, u"bit-bins"_s, {}, {}});
    if (state == EMPTY) { // the sizes, and no column or row yet
        if (!(addParameter(project, "units_x", "2") && addParameter(project, "units_y", "1") && addParameter(project, "units_h", "3") &&
              addOthers(project)))
            return;
    } else if (state != NO_PARAMETERS) {
        if (!(state == FAILED || addOthers(project)) || !makeBins(project, {.wall = state == FAILED, .baseplate = state != FAILED, .fifth = state == FAILED}))
            return;
    }
    if (!project.waitForRebuild())
        return;
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->tools().start(u"parameters"_s);
    window->findChild<QTabBar *>(u"SCR-PARAM-01.E8"_s)->setCurrentIndex(1);
    if (state != EMPTY && state != NO_PARAMETERS && state != DRAWING) {
        window->show();
        auto &pictures = *window->findChild<VariantPictures *>();
        if (!QTest::qWaitFor([&] { return drawn(pictures); }, 30000))
            return;
        if (state.isEmpty()) { // E4 is on in the mockup
            window->findChild<QAbstractButton *>(u"SCR-PARAM-03.E4"_s)->click();
            const auto &show = *window->findChild<VariantsShow *>();
            if (!QTest::qWaitFor([&] { return show.names().size() == 4; }, 30000))
                return;
        }
    }
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-PARAM-03"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{EMPTY, NO_PARAMETERS, DRAWING, FAILED};
    screen.pictureStates = QStringList{EMPTY, NO_PARAMETERS, FAILED}; // the pictures come while it is taken
    screen.open = openVariants;
    return screen;
}());

} // namespace
