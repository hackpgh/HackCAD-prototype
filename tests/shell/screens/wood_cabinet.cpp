// Cabinet and Drawers (DLG-WOOD-01), in the whole window: the outside size, no sheet yet (S1), too small (S2), the list of the
// panels with one of them open (E3), the drawers, slides that are too long (S3), and the cabinet with its drawers.
#include "screen_states.h"

#include "cabinet_facts.h"
#include "cabinet_mode.h"
#include "cabinet_table.h"
#include "drawers_mode.h"
#include "project.h"
#include "render_image.h"
#include "selection.h"
#include "settings.h"
#include "start_window.h"
#include "tool_register.h"
#include "value_field.h"
#include "viewport.h"
#include "waiting.h"

#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QTest>
#include <QToolButton>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

const QString NO_SHEET = u"no sheet"_s, TOO_SMALL = u"too small"_s, PANELS = u"panels"_s, DRAWERS = u"drawers"_s, TOO_LONG = u"slides too long"_s,
              MADE = u"with drawers"_s;

/** Presses Edit panel of the top, and leaves the pointer on its row. */
void openTop(CabinetSection &section) {
    auto *row = section.row(u"top"_s);
    if (!row)
        return;
    row->findChildren<QPushButton *>().last()->click();
    QEnterEvent enter({5, 5}, {5, 5}, row->mapToGlobal(QPointF(5, 5)));
    QApplication::sendEvent(row, &enter);
}

void openCabinet(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>(); // the member's own library: none
    opened.settings->setProfileFolder(opened.folder->path());
    auto &project = *opened.project;
    project.create(Project::Start{u"woodworking"_s, u"workshop-stand"_s, {}, {}});
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    const bool isThere = state == PANELS || state == DRAWERS || state == MADE;
    if (state != NO_SHEET && !cabinet_table::useSheet(project))
        return;
    if (isThere && !cabinet_table::cabinet(project))
        return;
    if (state == TOO_LONG && !(cabinet_table::run(project, u"add_cabinet"_s, {{u"width"_s, u"21 in"_s}, {u"depth"_s, u"20 in"_s}, {u"height"_s, u"27 in"_s}}) &&
                               project.waitForRebuild()))
        return;
    if (state == MADE && !cabinet_table::drawers(project, 3))
        return;
    settleLayout();
    const auto still = [&] { return QTest::qWaitFor([&] { return !window->viewport().isMoving(); }, 20000); };
    if (isThere || state == TOO_LONG) {
        if (!QTest::qWaitFor([&] { return window->viewport().scene().find("cabinet-1") != nullptr; }, 20000))
            return;
        window->viewport().zoomToFit();
        window->selection().set({render::Item{.body = "cabinet-1", .kind = render::Kind::body, .number = 0}});
    }
    if (state == PANELS) {
        openTop(window->findChild<CabinetFacts *>()->section());
    } else if (state == DRAWERS || state == TOO_LONG) {
        window->tools().start(u"drawers"_s);
        auto &mode = *window->findChild<DrawersMode *>();
        auto &slides = *mode.panel().findChild<QComboBox *>();
        if (!QTest::qWaitFor([&] { return slides.count() > 5 && mode.isCurrent(); }, 20000))
            return;
        if (state == TOO_LONG) {
            slides.setCurrentIndex(slides.findText(u"22 in, 1/2 in gap"_s));
            emit slides.activated(slides.currentIndex());
        }
        if (!QTest::qWaitFor([&] { return mode.isCurrent(); }, 20000))
            return;
    } else if (state != MADE) {
        window->tools().start(u"cabinet"_s);
        auto &mode = *window->findChild<CabinetMode *>();
        settleLayout();
        if (!QTest::qWaitFor([&] { return mode.isCurrent(); }, 20000))
            return;
        if (state == TOO_SMALL) {
            auto &width = *mode.panel().sizes().field(u"width"_s);
            width.line()->setFocus();
            width.line()->selectAll();
            QTest::keyClicks(width.line(), u"1.4 in"_s);
            QTest::keyClick(width.line(), Qt::Key_Tab);
            if (!QTest::qWaitFor([&] { return mode.isCurrent(); }, 20000))
                return;
        }
    }
    settleLayout();
    if (!still())
        return;
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"DLG-WOOD-01"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{NO_SHEET, TOO_SMALL, PANELS, DRAWERS, TOO_LONG, MADE};
    screen.pictureStates = screen.states;
    screen.open = openCabinet;
    return screen;
}());

} // namespace
