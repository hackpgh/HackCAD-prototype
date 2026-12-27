// The turned table leg of R-WOOD-013 TC-1, made with the commands of a project, for the tests and pictures of the turning profile and
// of its template: a square blank stock_cut-1 of 2 1/4 in with the profile sketch-1, whose first drawn line is line-2.
#pragma once

#include "cabinet_table.h"
#include "project.h"
#include "settings.h"
#include "start_window.h"
#include "viewport.h"
#include "waiting.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QString>
#include <QTest>

#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

namespace table_leg {

using namespace Qt::StringLiterals;
using joinery_table::INCH;
using joinery_table::run;

using Places = std::vector<std::pair<double, double>>; // from the centre line and from the top end, in inches
inline const Places LEG{{0, 5}, {1, 5}, {1, 5.5}, {0.75, 6.5}, {0.9375, 7.5}, {0.5625, 17}, {0.6875, 18.25}, {0, 18.25}};
inline const std::vector<std::size_t> STATIONS{2, 3, 4, 5, 6}; // in LEG

inline QJsonObject side() { return {{u"feature"_s, u"stock_cut-1"_s}, {u"path"_s, u"stock_cut-1/region(line-1,line-2,line-3,line-4)/end"_s}}; }

inline bool blank(Project &project, double thick = 2.25) {
    return cabinet_table::use(project, cabinet_table::stock(u"turning-square"_s, u"Turning square"_s, u"board"_s, {thick, 7.25, 96})) &&
           run(project, u"add_stock_cut"_s, {{u"length"_s, u"18 1/4 in"_s}, {u"width"_s, u"%1 in"_s.arg(thick)}, {u"name"_s, u"Leg"_s}}) &&
           project.waitForRebuild();
}

inline bool start(Project &project) { return run(project, u"start_turning"_s, {{u"face"_s, side()}}) && project.waitForRebuild(); }

inline bool draw(Project &project, const Places &places) {
    for (std::size_t i = 0; i + 1 < places.size(); ++i) {
        const auto at = [&](std::size_t n) { return QJsonArray{places[n].first * INCH, -places[n].second * INCH}; };
        QJsonObject args{{u"feature"_s, u"sketch-1"_s}, {u"shape"_s, u"line"_s}, {u"points"_s, QJsonArray{at(i), at(i + 1)}}, {u"reach"_s, 0.01}, {u"automatic"_s, false}};
        if (i > 0)
            args.insert(u"from"_s, QJsonObject{{u"entity"_s, u"line-%1"_s.arg(i + 1)}, {u"at"_s, u"end"_s}});
        if (!run(project, u"draw_shape"_s, args))
            return false;
    }
    return true;
}

// Gives the place its diameter and its station, as the tool Dimension does.
inline bool size(Project &project, const Places &places, std::size_t place, bool station = true) {
    const QJsonObject point{{u"entity"_s, u"line-%1"_s.arg(place + 1)}, {u"at"_s, u"end"_s}};
    return run(project, u"add_rule"_s,
               {{u"feature"_s, u"sketch-1"_s}, {u"type"_s, u"turning_diameter"_s}, {u"items"_s, QJsonArray{point, QJsonObject{{u"entity"_s, u"line-1"_s}}}},
                {u"value"_s, 2 * places[place].first * INCH}}) &&
           (!station || run(project, u"add_rule"_s,
                            {{u"feature"_s, u"sketch-1"_s}, {u"type"_s, u"vertical_distance"_s},
                             {u"items"_s, QJsonArray{point, QJsonObject{{u"entity"_s, u"line-1"_s}, {u"at"_s, u"start"_s}}}}, {u"value"_s, places[place].second * INCH}}));
}

// The blank with the whole profile.
inline bool profile(Project &project) {
    if (!blank(project) || !start(project) || !draw(project, LEG))
        return false;
    for (const auto place : STATIONS)
        if (!size(project, LEG, place))
            return false;
    return true;
}

// The leg, turned below the square of 5 in.
inline bool turned(Project &project) {
    return profile(project) && run(project, u"add_turning"_s, {{u"sketch"_s, u"sketch-1"_s}, {u"square"_s, u"5 in"_s}}) && project.waitForRebuild();
}

// The whole window with what `make` makes in it, for a picture; null when that does not work.
inline std::unique_ptr<StartWindow> open(Project &project, Settings &settings, bool (*make)(Project &)) {
    project.create(Project::Start{u"woodworking"_s, u"table leg"_s, {}, {}});
    auto window = std::make_unique<StartWindow>(project, settings);
    window->resize(1440, 900);
    window->show();
    if (!make(project))
        return nullptr;
    settleLayout();
    if (!QTest::qWaitFor([&] { return window->viewport().scene().find("stock_cut-1") != nullptr; }, 20000))
        return nullptr;
    window->viewport().zoomToFit();
    settleLayout();
    return window;
}

} // namespace table_leg
