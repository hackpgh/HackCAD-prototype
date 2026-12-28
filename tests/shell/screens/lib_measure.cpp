// Measure from my plate (DLG-LIB-03) as in the mockup, a round plate with everything measured, the bolt circle from edge to edge; with
// the hole size still missing (S1), with holes over the edge (S2), and a rectangular plate whose holes are given by X and Y.
#include "screen_states.h"

#include "library_rail.h"
#include "measure_plate_dialog.h"
#include "project.h"
#include "project_types.h"
#include "settings.h"

#include <QAbstractButton>
#include <QLineEdit>
#include <QPair>
#include <QTest>

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

const QString MISSING = u"hole size missing"_s, OUTSIDE = u"holes outside"_s, RECTANGULAR = u"rectangular, by place"_s;

// Keeps the rail, which lists the names that are taken, for as long as the dialog is there.
struct RailKeeper : QObject {
    std::unique_ptr<LibraryRail> rail;
    RailKeeper(std::unique_ptr<LibraryRail> kept, QObject *parent) : QObject(parent), rail(std::move(kept)) {}
};

QList<QPair<QString, QString>> measures(const QString &state) {
    if (state == RECTANGULAR)
        return {{u"width"_s, u"9 1/4 in"_s}, {u"height"_s, u"11 3/4 in"_s}, {u"corner"_s, u"3/4 in"_s}, {u"thickness"_s, u"3/8 in"_s},
                {u"hole"_s, u"3/16 in"_s}, {u"x1"_s, u"-2 in"_s}, {u"y1"_s, u"1 3/4 in"_s}, {u"x2"_s, u"2 in"_s}, {u"y2"_s, u"1 3/4 in"_s},
                {u"x3"_s, u"-2 in"_s}, {u"y3"_s, u"-1 3/4 in"_s}, {u"x4"_s, u"2 in"_s}};
    return {{u"diameter"_s, u"6 in"_s},
            {u"thickness"_s, u"1/4 in"_s},
            {u"hole"_s, state == MISSING ? QString() : u"3/16 in"_s},
            {u"opening"_s, u"1 1/4 in"_s},
            {u"circle"_s, state == OUTSIDE ? u"6 1/2 in"_s : state == MISSING ? QString() : u"5 11/16 in"_s}};
}

void openState(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>(); // the member's own library: none
    opened.settings->setProfileFolder(opened.folder->path());
    opened.project->create(u"woodworking"_s);
    opened.types = std::make_unique<ProjectTypes>(*opened.settings);
    auto rail = std::make_unique<LibraryRail>(*opened.project, *opened.types, *opened.settings);
    if (!QTest::qWaitFor([&rail] { return !rail->isReading() && rail->parts(); }, 20000))
        return;
    auto dialog = std::make_unique<MeasurePlateDialog>(*opened.project, *rail);
    new RailKeeper(std::move(rail), dialog.get());
    const auto tick = [&dialog](const QString &name) { dialog->findChild<QAbstractButton *>(name)->setChecked(true); };
    if (state == RECTANGULAR) {
        tick(u"plateRectangular"_s);
        tick(u"holesByPlace"_s);
    }
    if (state.isEmpty())
        tick(u"edgeToEdge"_s);
    for (const auto &[measure, text] : measures(state))
        dialog->findChild<QLineEdit *>(measure)->setText(text);
    opened.window = std::move(dialog);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"DLG-LIB-03"_s;
    screen.states = QStringList{MISSING, OUTSIDE, RECTANGULAR};
    screen.pictureStates = screen.states;
    screen.open = openState;
    return screen;
}());

} // namespace
