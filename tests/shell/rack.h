// A base and a top with three dividers in dados between them, made with the commands of a project, for the tests and pictures of the
// tool Test fit. The dividers stand on end, so that their length is the one of the extrude: they are extrude-3 to 5, their joints at
// the base joint-1 to 3 and those at the top joint-4 to 6.
#pragma once

#include "joinery_table.h"
#include "project.h"
#include "settings.h"
#include "start_window.h"
#include "viewport.h"
#include "waiting.h"

#include <QJsonObject>
#include <QString>
#include <QTest>

#include <memory>

namespace rack {

using namespace Qt::StringLiterals;

inline bool parts(Project &project) {
    using joinery_table::board;
    return board(project, 1, u"Base"_s, {0, 0, 0}, {30, 10, 0.75}) && board(project, 2, u"Top"_s, {0, 0, 20.75}, {30, 10, 0.75}) &&
           board(project, 3, u"Divider 1"_s, {6, 0, 0.75}, {0.75, 10, 20}) && board(project, 4, u"Divider 2"_s, {14, 0, 0.75}, {0.75, 10, 20}) &&
           board(project, 5, u"Divider 3"_s, {22, 0, 0.75}, {0.75, 10, 20}) && project.waitForRebuild();
}

inline bool joints(Project &project) {
    for (const auto &board : {u"extrude-1"_s, u"extrude-2"_s})
        for (const auto &divider : {u"extrude-3"_s, u"extrude-4"_s, u"extrude-5"_s})
            if (!joinery_table::run(project, u"add_joint"_s, {{u"kind"_s, u"dado"_s}, {u"first"_s, board}, {u"second"_s, divider}}) || !project.waitForRebuild())
                return false;
    return true;
}

// Gives a divider another length, in inches; 20 fits.
inline bool make(Project &project, const QString &divider, double inches) {
    return joinery_table::run(project, u"edit_extrude"_s, {{u"feature"_s, divider}, {u"distance"_s, inches * joinery_table::INCH}}) && project.waitForRebuild();
}

// The whole window with the rack in it, for a picture; null when that does not work.
inline std::unique_ptr<StartWindow> open(Project &project, Settings &settings, bool joined = true) {
    project.create(Project::Start{u"woodworking"_s, u"rack"_s, {}, {}});
    auto window = std::make_unique<StartWindow>(project, settings);
    window->resize(1440, 900);
    window->show();
    if (!parts(project) || (joined && !joints(project)))
        return nullptr;
    settleLayout();
    if (!QTest::qWaitFor([&] { return window->viewport().scene().find("extrude-5") != nullptr; }, 20000))
        return nullptr;
    window->viewport().zoomToFit();
    settleLayout();
    return window;
}

} // namespace rack
