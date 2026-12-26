// The tool Cut from stock (SCR-WOOD-02), in the whole window: a part of 20 x 14 in on a birch sheet as the mockup has it, no stock
// yet (S1), a part that is too long (S2), a sheet without grain (S3), a board, and the finished part.
#include "screen_states.h"

#include "interface_scale.h"
#include "library_rail.h"
#include "project.h"
#include "settings.h"
#include "sketch_values.h"
#include "start_window.h"
#include "stock_cut_mode.h"
#include "stock_cut_panel.h"
#include "stock_mode.h"
#include "tool_register.h"
#include "viewport.h"
#include "waiting.h"

#include <QAbstractButton>
#include <QApplication>
#include <QMouseEvent>
#include <QTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

const QString NO_STOCK = u"no stock"_s, TOO_BIG = u"too big"_s, NO_GRAIN = u"no grain"_s, BOARD = u"board"_s, FINISHED = u"finished"_s;
constexpr double INCH = 25.4;

// Drags a rectangle from the corner of the sheet and types the sizes, as somebody does it.
void drawPart(StartWindow &window, StockCutMode &mode, const QString &length, const QString &width) {
    auto &view = window.viewport();
    const render::Size size{double(view.width()), double(view.height())};
    const auto seen = [&](double x, double y) {
        const auto at = view.camera().project({x * INCH, y * INCH, mode.sheetTop()}, size).at;
        return QPointF(at.x, at.y).toPoint();
    };
    const auto from = seen(0, 0), to = seen(24, width.isEmpty() ? 1 : 16);
    QTest::mousePress(&view, Qt::LeftButton, {}, from);
    QTest::mouseMove(&view, (from + to) / 2);
    QTest::mouseMove(&view, to);
    QTest::mouseRelease(&view, Qt::LeftButton, {}, to);
    mode.sizes().fill(0, length);
    if (!width.isEmpty())
        mode.sizes().fill(1, width);
    QApplication::processEvents();
}

void openCut(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>(); // the member's own library: none
    opened.settings->setProfileFolder(opened.folder->path());
    auto &project = *opened.project;
    project.create(Project::Start{u"woodworking"_s, u"coffee-table"_s, {}, {}});
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    auto *rail = window->findChild<LibraryRail *>();
    auto *mode = window->findChild<StockCutMode *>();
    rail->readLibrary();
    if (!QTest::qWaitFor([rail] { return !rail->isReading(); }, 20000))
        return;
    if (state != NO_STOCK)
        window->findChild<StockMode *>()->use(state == NO_GRAIN ? u"mdf-3-4"_s : state == BOARD ? u"softwood-2x4"_s : u"plywood-birch-3-4"_s);
    settleLayout();
    window->tools().start(u"cut_from_stock"_s);
    settleLayout();
    if (!QTest::qWaitFor([&] { return !window->viewport().isMoving(); }))
        return;
    if (state != NO_STOCK) {
        drawPart(*window, *mode, state == TOO_BIG ? u"100"_s : u"20"_s, state == BOARD ? QString() : u"14"_s);
        if (!project.waitForRebuild())
            return;
        QTest::qWait(300); // the ghost has a thread of its own
    }
    if (state == FINISHED) {
        emit mode->panel().accepted();
        if (!QTest::qWaitFor([&] { return window->tools().active().isEmpty(); }, 20000) || !project.waitForRebuild())
            return;
    }
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-WOOD-02"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{NO_STOCK, TOO_BIG, NO_GRAIN, BOARD, FINISHED};
    screen.pictureStates = screen.states;
    screen.open = openCut;
    return screen;
}());

} // namespace
