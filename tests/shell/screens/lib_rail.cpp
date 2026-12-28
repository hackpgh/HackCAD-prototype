// The library rail (SCR-LIB-01) on its own, as wide as the left panel: a search, the details of a part, no match (S1) and an empty
// shelf (S2). The details are also where a part is inserted (SCR-LIB-02): the socket head cap screw, whose Insert as is preset to
// Footprint, with the line that says what that means and Insert under it. What is in the view and in the tree (SCR-LIB-02 E5, E8, E9)
// is checked by library_placing_test; E4, E6 and E7 are not built. A part of the space library that Ana shares shows the owner line
// with Suggest change (E6 of SCR-LIB-01). While a sketch is open the details have the shape of the part in place of the insert choice
// (E9): a nut from its three sides, a motor with its inner edges, and a disc so thin that only its top has an outline (S6).
// The shelf of the router bases has Measure from my plate under its cards (E7), and the details of a base say its screw and its holes.
#include "screen_states.h"

#include "library_rail.h"
#include "project.h"
#include "project_types.h"
#include "settings.h"

#include <QAbstractButton>
#include <QCheckBox>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLineEdit>
#include <QListWidget>
#include <QTest>
#include <QTreeWidget>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

const QString DETAILS = u"part details"_s, NO_MATCH = u"no match"_s, EMPTY_SHELF = u"shelf empty"_s, INSERT_AS = u"insert as"_s,
              SHARED = u"shared part"_s, SKETCH = u"a sketch open"_s, INNER = u"a sketch open, inner edges"_s, NO_SHAPE = u"a side without a shape"_s,
              BASES = u"router bases"_s, BASE = u"a router base"_s;

// The part whose details a state shows with a sketch open.
QString shapeOf(const QString &state) {
    return state == SKETCH ? u"Hex nut (metric)"_s : state == INNER ? u"NEMA 17 stepper motor"_s : state == NO_SHAPE ? u"Disc magnet, thin"_s : QString();
}

// Puts a disc magnet of 0.005 mm into the member's own library.
bool addThinDisc(const QDir &profile) {
    QFile built(u"" HACKCAD_DATA "/library/disc-magnet.json"_s);
    QFile own(profile.filePath(u"library/thin-disc.json"_s));
    if (!QDir().mkpath(profile.filePath(u"library"_s)) || !built.open(QIODevice::ReadOnly) || !own.open(QIODevice::WriteOnly))
        return false;
    auto part = QJsonDocument::fromJson(built.readAll()).object();
    part[u"id"_s] = u"thin-disc"_s;
    part[u"name"_s] = shapeOf(NO_SHAPE);
    auto body = part[u"part"_s].toObject();
    auto steps = body[u"features"_s].toArray();
    for (auto &&step : steps) {
        auto changed = step.toObject();
        if (changed[u"type"_s].toString() != u"extrude"_s)
            continue;
        changed.remove(u"formulas"_s);
        auto params = changed[u"params"_s].toObject();
        params[u"distance"_s] = 0.005;
        changed[u"params"_s] = params;
        step = changed;
    }
    body[u"features"_s] = steps;
    part[u"part"_s] = body;
    return own.write(QJsonDocument(part).toJson()) > 0;
}

// A space library with one part, the built-in disc magnet as a bin that Ana shares.
QString spaceOfAna(const QDir &folder) {
    const QDir space(folder.filePath(u"space"_s));
    QDir().mkpath(space.filePath(u"library"_s));
    QFile file(u"" HACKCAD_DATA "/library/disc-magnet.json"_s);
    QFile shared(space.filePath(u"library/gridfinity-bin.json"_s));
    if (!file.open(QIODevice::ReadOnly) || !shared.open(QIODevice::WriteOnly))
        return {};
    auto part = QJsonDocument::fromJson(file.readAll()).object();
    part[u"id"_s] = u"gridfinity-bin"_s;
    part[u"name"_s] = u"Gridfinity bin"_s;
    auto metadata = part[u"metadata"_s].toObject();
    metadata[u"owner"_s] = u"Ana"_s;
    part[u"metadata"_s] = metadata;
    shared.write(QJsonDocument(part).toJson());
    return space.path();
}

void openState(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>(); // the member's own library: none
    opened.settings->setProfileFolder(opened.folder->path());
    if (state == SHARED)
        opened.settings->setSpaceFolder(spaceOfAna(QDir(opened.folder->path())));
    if (state == NO_SHAPE && !addThinDisc(QDir(opened.folder->path())))
        return;
    opened.project->create(u"woodworking"_s);
    opened.types = std::make_unique<ProjectTypes>(*opened.settings);
    auto rail = std::make_unique<LibraryRail>(*opened.project, *opened.types, *opened.settings);
    rail->resize(300, 720);
    rail->showShelves({});
    if (!QTest::qWaitFor([&rail] { return !rail->isReading(); }, 20000))
        return;
    auto *search = rail->findChild<QLineEdit *>(u"SCR-LIB-01.E1"_s);
    if (state == EMPTY_SHELF) {
        rail->showShelves(u"electronics"_s);
        auto *shelves = rail->findChild<QTreeWidget *>(u"SCR-LIB-01.E2"_s);
        shelves->setCurrentItem(shelves->topLevelItem(0)); // Boards: nothing there yet
    } else if (state == BASES || state == BASE) {
        rail->openShelf(LibraryParts::ROUTER_SHELF);
    } else if (const auto part = shapeOf(state); !part.isEmpty()) {
        rail->setSketch(u"sketch-1"_s);
        search->setText(part);
    } else {
        search->setText(state == NO_MATCH ? u"nema 99"_s : state == SHARED ? u"Gridfinity bin"_s : u"screw M3"_s);
    }
    if (state == DETAILS || state == INSERT_AS || state == SHARED || state == BASE || !shapeOf(state).isEmpty()) { // a screw cuts its hole: Insert as is preset to Footprint
        const auto name = !shapeOf(state).isEmpty() ? shapeOf(state) : state == SHARED ? u"Gridfinity bin"_s
                          : state == BASE ? u"Router base Milwaukee"_s : u"Socket head cap screw (metric)"_s;
        auto *cards = rail->findChild<QListWidget *>(u"SCR-LIB-01.E3"_s);
        for (int i = 0; i < cards->count(); ++i)
            if (cards->item(i)->text().startsWith(name))
                emit cards->itemActivated(cards->item(i));
    }
    if (!QTest::qWaitFor([&rail] { return !rail->isDrawing(); }, 20000))
        return;
    if (!shapeOf(state).isEmpty()) {
        const auto hasShapes = [&rail] {
            const auto *top = rail->findChild<QAbstractButton *>(u"seenTop"_s);
            return top && top->isEnabled() && !top->icon().isNull();
        };
        if (!QTest::qWaitFor(hasShapes, 20000))
            return;
        auto *inner = rail->findChild<QCheckBox *>(u"innerEdges"_s);
        if (state == INNER) {
            inner->click(); // the pictures stay as they were until the new ones are there, and the buttons wait
            const auto *add = rail->findChild<QAbstractButton *>(u"addShape"_s);
            if (!add || !QTest::qWaitFor([add] { return add->isEnabled(); }, 20000))
                return;
        }
    }
    opened.window = std::move(rail);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-LIB-01"_s;
    screen.states = QStringList{DETAILS, NO_MATCH, EMPTY_SHELF, SHARED, SKETCH, INNER, NO_SHAPE, BASES, BASE};
    screen.pictureStates = QStringList{NO_MATCH, EMPTY_SHELF, INNER, NO_SHAPE, BASE};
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
