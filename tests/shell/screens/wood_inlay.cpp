// The inlay (SCR-WOOD-07), in the whole window: the compass rose of the mockup with its insert, the picture of the bit over it, a shape
// that is not closed (S1) and one that the bit does not reach (S2).
#include "screen_states.h"

#include "bit_picture.h"
#include "decoration_table.h"
#include "drawing_fields.h"
#include "inlay_mode.h"
#include "inlay_panel.h"
#include "preview_ghost.h"

#include <QComboBox>
#include <QEnterEvent>

#include <memory>

namespace {

using namespace decoration_table;

const QString BIT = u"bit"_s, OPEN_SHAPE = u"open shape"_s, TOO_FINE = u"too fine"_s;

void openInlay(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>(); // the member's own library: none
    opened.settings->setProfileFolder(opened.folder->path());
    opened.settings->setShowsGrid(false);
    opened.project->create(Project::Start{u"woodworking"_s, u"coffee table"_s, {}, {}});
    auto window = std::make_unique<StartWindow>(*opened.project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    TableWindow on(*opened.project, *window);
    const std::vector<std::pair<double, double>> narrow{{40, 80}, {160, 80}, {160, 110}, {101, 110}, {101, 150}, {99, 150}, {99, 110}, {40, 110}};
    if (!on.panel(200, 200, TOP, u"Top"_s) || !run(*opened.project, u"use_stock"_s, {{u"stock"_s, maple()}, {u"project"_s, true}}) ||
        !on.draw(state == TOO_FINE ? narrow : star(152.4), state == OPEN_SHAPE ? 3 : 0))
        return;
    settleLayout();
    const auto direction = render::direction(render::StandardView::top);
    on.view.setCamera({{100, 100, 0}, direction.azimuth, direction.elevation, 260, false});
    settleLayout();
    window->tools().start(u"inlay"_s);
    settleLayout();
    auto &mode = *window->findChild<InlayMode *>();
    on.click(state == OPEN_SHAPE ? on.seen(149.2, 104.6) : on.seen(100, 100));
    if (state != OPEN_SHAPE &&
        !QTest::qWaitFor([&] { return mode.shownGhost().isCurrent() && (mode.shownGhost().body() || mode.shownGhost().isFailed()); }, 30000))
        return;
    if (state == TOO_FINE) { // left to itself the tool takes the 1/16 in bit, which does reach
        auto &bits = mode.panel().bitBox();
        bits.setCurrentIndex(bits.findText(u"1/8 in"_s));
        if (!QTest::qWaitFor([&] { return mode.shownGhost().isCurrent() && mode.panel().radius() == u"1/16 in"_s; }, 30000))
            return;
    }
    if (state == BIT)
        opened.popup = [&panel = mode.panel()]() -> QWidget * {
            auto *radius = panel.findChild<QWidget *>(u"SCR-WOOD-07.E4"_s);
            QEnterEvent enter({5, 5}, {5, 5}, radius->mapToGlobal(QPointF(5, 5)));
            QApplication::sendEvent(radius, &enter);
            return &panel.picture();
        };
    settleLayout();
    on.view.setObjectName(u"SCR-WOOD-07.E5"_s); // the preview is drawn in the view and has no control
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-WOOD-07"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{BIT, OPEN_SHAPE, TOO_FINE};
    screen.pictureStates = screen.states;
    screen.open = openInlay;
    return screen;
}());

} // namespace
