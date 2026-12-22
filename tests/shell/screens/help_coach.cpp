// The error coach (SCR-HELP-03) in the card that repairs a step: a fillet too large for the edges of a plate, with the size that fits.
#include "screen_states.h"

#include "broken_project.h"
#include "start_window.h"

#include <QApplication>
#include <QPushButton>
#include <QtTest>

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

void openState(Opened &opened, const QString & /*state*/) {
    opened.project->create(Project::Start{u"print3d"_s, u"parts box"_s, {}, {}});
    if (!roundThePlate(*opened.project, "4", 0) || !opened.project->waitForRebuild())
        return;
    auto window = std::make_unique<StartWindow>(*opened.project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    QApplication::processEvents();
    auto *fix = window->findChild<QPushButton *>(u"fixStep"_s);
    if (!fix)
        return;
    fix->click();
    const auto *offer = window->findChild<QWidget *>(u"SCR-HELP-03.E3"_s);
    if (!offer || !QTest::qWaitFor([offer] { return offer->isVisible(); }))
        return;
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-HELP-03"_s;
    screen.needsGraphics = true;
    screen.open = openState;
    return screen;
}());

} // namespace
