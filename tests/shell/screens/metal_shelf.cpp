// The shelf of metal stock with a bar that is being made (SCR-MACH-01), in the whole window: a flat bar in inches with its length ready to
// type, as in the mockup, a tube in millimetres, a search that finds nothing (S1), and no length (S2).
#include "screen_states.h"

#include "interface_scale.h"
#include "left_behind.h"
#include "library_rail.h"
#include "metal_bar_mode.h"
#include "metal_bar_panel.h"
#include "metal_shelf.h"
#include "preview_ghost.h"
#include "project.h"
#include "settings.h"
#include "start_window.h"
#include "stock_library.h"
#include "tool_register.h"
#include "value_field.h"

#include <QAbstractButton>
#include <QDir>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

const QString TUBE = u"tube in mm"_s, NO_MATCH = u"no match"_s, NO_LENGTH = u"no length"_s;

void openShelf(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>(); // the member's own library: none
    opened.settings->setProfileFolder(opened.folder->path());
    auto &project = *opened.project;
    project.create(Project::Start{u"machining"_s, u"empty"_s, {}, {}});
    if (state == TUBE)
        runCommand(project, "set_units", R"({"units":"mm"})");
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    auto *rail = window->findChild<LibraryRail *>();
    rail->readLibrary();
    if (!QTest::qWaitFor([rail] { return !rail->isReading(); }, 20000))
        return;
    rail->openShelf(u"metal_stock"_s);
    auto &shelf = rail->metalShelf();
    if (state == TUBE)
        shelf.shapeButton(u"tube"_s)->click();
    if (state == NO_MATCH) {
        shelf.shapeButton(u"round"_s)->click();
        shelf.search().setText(u"9-7/8"_s);
    } else {
        const auto wanted = state == TUBE ? u"metal-square-tube-25x"_s : u"metal-flat-1-4x2"_s; // by its ID: the words may be in another language
        const auto rows = shelf.sizes().model()->match(shelf.sizes().model()->index(0, 0), Qt::UserRole, wanted, 1, Qt::MatchStartsWith);
        if (rows.isEmpty())
            return;
        auto *row = shelf.sizes().item(rows.first().row());
        shelf.sizes().setCurrentItem(row);
        shelf.sizes().scrollToItem(row, QAbstractItemView::PositionAtCenter);
        emit shelf.sizes().itemDoubleClicked(row);
        const auto &mode = *window->findChild<MetalBarMode *>();
        const auto *ghost = mode.findChild<PreviewGhost *>();
        if (!ghost || !QTest::qWaitFor([ghost] { return ghost->isCurrent() && ghost->body(); }, 20000))
            return;
        if (state == NO_LENGTH) {
            mode.panel().length().line()->selectAll();
            QTest::keyClick(mode.panel().length().line(), Qt::Key_Backspace);
            const auto *problem = mode.panel().findChild<QLabel *>(u"metalBarProblem"_s);
            if (!QTest::qWaitFor([problem] { return !problem->text().isEmpty(); }, 5000))
                return;
            settleLayout();
        }
    }
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-MACH-01"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{TUBE, NO_MATCH, NO_LENGTH};
    screen.pictureStates = screen.states;
    screen.open = openShelf;
    screen.morePictures = [](const QString &state, const QString &name, const QDir &pictures) {
        if (!state.isEmpty())
            return;
        setInterfaceScale(200); // the library is folded away then, and comes over the view
        const auto opened = openScreen(u"SCR-MACH-01"_s, state);
        pictureOf(opened, {1280, 800});
        opened.window->findChild<QAbstractButton *>(u"libraryIcon"_s)->click();
        pictureOf(opened, {1280, 800}).save(pictures.filePath(name + u" with the library at 200 %.png"_s));
        setInterfaceScale(100);
    };
    return screen;
}());

} // namespace
