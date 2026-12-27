// The tool Test fit (SCR-WOOD-04), in the whole window: parts without joints (S1), a gap and an overlap (S2), all joints fit, and the
// build order while the third part is on its way (S3), stopped there, so that every picture is the same.
#include "screen_states.h"

#include "exploded_view.h"
#include "fit_test.h"
#include "rack.h"
#include "test_fit_mode.h"
#include "tool_register.h"

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

const QString NO_JOINTS = u"no joints"_s, FOUND = u"found"_s, FITS = u"fits"_s, APART = u"apart"_s;

void openTestFit(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>(); // the member's own library: none
    opened.settings->setProfileFolder(opened.folder->path());
    auto window = rack::open(*opened.project, *opened.settings, state != NO_JOINTS);
    if (!window)
        return;
    if (state == FOUND && !(rack::make(*opened.project, u"extrude-4"_s, 20.03125) && rack::make(*opened.project, u"extrude-5"_s, 19.9375)))
        return;
    window->tools().start(u"exploded_view"_s);
    settleLayout();
    auto *mode = window->findChild<TestFitMode *>();
    const auto *test = window->findChild<FitTest *>();
    if (!QTest::qWaitFor([&] { return mode->isCurrent() && test->isCurrent(); }, 20000))
        return;
    if (state == APART) {
        window->viewport().setWantsNoMotion([] { return true; });
        for (int i = 0; i < 2; ++i)
            mode->exploded().step(-1);
    }
    if (!QTest::qWaitFor([&] { return !window->viewport().isMoving() && !mode->exploded().isMoving(); }, 20000))
        return;
    settleLayout();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-WOOD-04"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{NO_JOINTS, FOUND, FITS, APART};
    screen.pictureStates = screen.states;
    screen.open = openTestFit;
    return screen;
}());

} // namespace
