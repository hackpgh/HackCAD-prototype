// The library rail (SCR-LIB-01) on its own, as wide as the left panel: a search, the details of a part, no match (S1) and an empty
// shelf (S2). The details are also where a part is inserted (SCR-LIB-02): the socket head cap screw, whose Insert as is preset to
// Footprint, with the line that says what that means and Insert under it; the steps in the view (E4 to E7) are not built.
#include "screen_states.h"

#include "library_rail.h"
#include "project.h"
#include "project_types.h"
#include "settings.h"

#include <QLineEdit>
#include <QListWidget>
#include <QTest>
#include <QTreeWidget>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

const QString DETAILS = u"part details"_s, NO_MATCH = u"no match"_s, EMPTY_SHELF = u"shelf empty"_s, INSERT_AS = u"insert as"_s;

void openState(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>(); // the member's own library: none
    opened.settings->setProfileFolder(opened.folder->path());
    opened.project->create(u"woodworking"_s);
    opened.types = std::make_unique<ProjectTypes>(*opened.settings);
    auto rail = std::make_unique<LibraryRail>(*opened.project, *opened.types, *opened.settings);
    rail->resize(300, 720);
    rail->showShelves({});
    if (!QTest::qWaitFor([&rail] { return !rail->isReading(); }, 20000))
        return;
    auto *search = rail->findChild<QLineEdit *>(u"SCR-LIB-01.E1"_s);
    if (state == EMPTY_SHELF) {
        auto *shelves = rail->findChild<QTreeWidget *>(u"SCR-LIB-01.E2"_s);
        shelves->setCurrentItem(shelves->topLevelItem(0)); // Lumber
    } else {
        search->setText(state == NO_MATCH ? u"nema 99"_s : u"screw M3"_s);
    }
    if (state == DETAILS || state == INSERT_AS) { // a screw cuts its hole: Insert as is preset to Footprint
        auto *cards = rail->findChild<QListWidget *>(u"SCR-LIB-01.E3"_s);
        for (int i = 0; i < cards->count(); ++i)
            if (cards->item(i)->text().startsWith(u"Socket head cap screw (metric)"_s))
                emit cards->itemActivated(cards->item(i));
    }
    if (!QTest::qWaitFor([&rail] { return !rail->isDrawing(); }, 20000))
        return;
    opened.window = std::move(rail);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-LIB-01"_s;
    screen.states = QStringList{DETAILS, NO_MATCH, EMPTY_SHELF};
    screen.pictureStates = QStringList{NO_MATCH, EMPTY_SHELF};
    screen.open = openState;
    return screen;
}());

const ScreenRegistration insertion([] {
    ScreenSetup screen;
    screen.id = u"SCR-LIB-02"_s; // only the state of its mockup
    screen.open = [](Opened &opened, const QString &) { openState(opened, INSERT_AS); };
    return screen;
}());

} // namespace
