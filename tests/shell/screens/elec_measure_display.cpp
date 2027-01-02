// Measure my display (DLG-ELEC-08) at the last of its seven measurements as in the mockup; at the first one, with a picture wider than the
// display (S1), past its right edge (S2), and with all of them taken.
#include "rail_keeper.h"
#include "screen_states.h"

#include "library_rail.h"
#include "measure_display_dialog.h"
#include "project.h"
#include "project_types.h"
#include "settings.h"

#include <QLineEdit>
#include <QPushButton>
#include <QTest>

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

const QString FIRST = u"first"_s, WIDER = u"wider than the display"_s, PAST = u"past the edge"_s, DONE = u"all measured"_s;

void openState(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>(); // the member's own library: none
    opened.settings->setProfileFolder(opened.folder->path());
    opened.project->create(u"electronics"_s);
    opened.types = std::make_unique<ProjectTypes>(*opened.settings);
    auto rail = std::make_unique<LibraryRail>(*opened.project, *opened.types, *opened.settings);
    if (!QTest::qWaitFor([&rail] { return !rail->isReading() && rail->parts(); }, 20000))
        return;
    auto dialog = std::make_unique<MeasureDisplayDialog>(*opened.project, *rail);
    new RailKeeper(std::move(rail), dialog.get());
    QStringList typed{u"121"_s, u"76"_s, u"8"_s, u"108"_s, u"65"_s, u"8.6"_s};
    if (state == FIRST)
        typed.clear();
    else if (state == WIDER)
        typed = {u"121"_s, u"76"_s, u"8"_s, u"125"_s};
    else if (state == PAST)
        typed.back() = u"16"_s;
    else
        typed << u"4.1"_s;
    const QStringList fields{u"width"_s, u"height"_s, u"thickness"_s, u"pictureWidth"_s, u"pictureHeight"_s, u"left"_s, u"top"_s};
    for (qsizetype i = 0; i < typed.size(); ++i) {
        dialog->findChild<QLineEdit *>(fields[i])->setText(typed[i]);
        if (!state.isEmpty() || i < 6)
            dialog->findChild<QPushButton *>(u"displayNext"_s)->click();
    }
    opened.window = std::move(dialog);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"DLG-ELEC-08"_s;
    screen.states = QStringList{FIRST, WIDER, PAST, DONE};
    screen.pictureStates = screen.states;
    screen.open = openState;
    return screen;
}());

} // namespace
