// The turning profile (SCR-WOOD-06), in the whole window: nothing drawn yet, the outline of the table leg with its sizes, a diameter
// larger than the blank (S2), an outline across the centre line (S3), and one that begins below the square top (S4).
#include "screen_states.h"

#include "sketch_mode.h"
#include "table_leg.h"
#include "value_field.h"
#include "workspace_frame.h"

#include <QLineEdit>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

const QString EMPTY = u"nothing drawn"_s, READY = u"outline"_s, THICK = u"too thick"_s, ACROSS = u"across the centre line"_s, BELOW = u"below the square"_s;

bool started(Project &project) { return table_leg::blank(project) && table_leg::start(project); }

bool tooThick(Project &project) {
    auto places = table_leg::LEG;
    places[2].first = 1.25;
    return started(project) && table_leg::draw(project, places) && table_leg::size(project, places, 2);
}

bool acrossTheLine(Project &project) {
    auto places = table_leg::LEG;
    places[3].first = -0.25;
    return started(project) && table_leg::draw(project, places);
}

void openTurning(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>(); // the member's own library: none
    opened.settings->setProfileFolder(opened.folder->path());
    auto *make = state == EMPTY ? &started : state == THICK ? &tooThick : state == ACROSS ? &acrossTheLine : &table_leg::profile;
    auto window = table_leg::open(*opened.project, *opened.settings, make);
    if (!window)
        return;
    window->frame().sketchMode().open(u"sketch-1"_s);
    settleLayout();
    if (!QTest::qWaitFor([&] { return window->findChild<ValueField *>(u"turningSquare"_s) && !window->viewport().isMoving(); }, 20000))
        return;
    if (state == READY || state == BELOW) {
        auto *field = window->findChild<ValueField *>(u"turningSquare"_s)->line();
        field->setFocus();
        field->selectAll();
        QTest::keyClicks(field, state == READY ? u"5"_s : u"4"_s);
        QTest::keyClick(field, Qt::Key_Tab);
    }
    settleLayout();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-WOOD-06"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{EMPTY, READY, THICK, ACROSS, BELOW};
    screen.pictureStates = screen.states;
    screen.open = openTurning;
    return screen;
}());

} // namespace
