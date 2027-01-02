#include "core/assembly/study_views.h"

#include "core/assembly/button_press.h"
#include "core/assembly/interference_json.h"
#include "core/assembly/lists.h"
#include "core/assembly/mates.h"
#include "core/assembly/motion_links.h"
#include "core/assembly/motion_study.h"
#include "core/assembly/solver.h"
#include "core/assembly/study_collisions.h"
#include "core/assembly/study_run.h"
#include "core/params/views.h"
#include "core/session.h"
#include "core/stock/library.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace assembly {
namespace {

using core::Model;

/** A study is shown in no more pictures than this, with the ends of its movements among them. */
constexpr std::size_t MOST_SHOWN = 1500;

double rounded(double number, double places) { return std::round(number * places) / places; }

/** What a value counts in when it is shown, and how much of it is one of that. */
void put_unit(json::Object &all, const Model &model, bool turns) {
    const bool inches = !turns && model.units != core::Units::mm;
    all.emplace("unit", json::Value{std::string(turns ? "\xC2\xB0" : inches ? " in" : " mm")});
    all.emplace("per", json::Value{inches ? 25.4 : 1.0});
}

/** The study that the arguments name; views of one that is gone say so as a problem. */
std::shared_ptr<const MotionStudy> asked(const Model &model, const json::Value &args) { return find_study(model, *args.member("study")->as<std::string>()); }

constexpr const char *GONE = "This motion study is gone.";

/** The values of the parameters, so that an earlier result can say what it was run with. */
json::Value parameters_json(const Model &model) {
    json::Array list;
    for (const auto &one : model.parameters)
        if (const auto *value = std::get_if<core::params::Quantity>(&one->value))
            list.push_back({json::Object{{"id", {one->id}}, {"name", {one->name}}, {"value", {core::params::show(*value, {.units = model.units}).text}}}});
    return {std::move(list)};
}

json::Value studies_view(const core::Session &session, const json::Value & /*args*/) {
    const auto &model = *session.document().snapshot();
    json::Array studies;
    for (const auto &one : model.studies) {
        auto its = *to_json(*one).as<json::Object>();
        its.insert_or_assign("name", json::Value{study_name(model, *one)});
        its.insert_or_assign("collisions", json::Value{one->collisions});
        its.insert_or_assign("references", json::Value{one->references});
        its.emplace("key", json::Value{study_key(model, *one)});
        for (const auto &[name, value] : one->unknown)
            its.erase(name);
        studies.push_back({std::move(its)});
    }
    json::Array ways;
    for (const auto &mate : model.mates) {
        const auto &names = solver::freedoms(mate->type);
        for (std::size_t i = 0; i < names.size(); ++i) {
            const JointWay way{.mate = mate->id, .freedom = std::string(names[i])};
            auto its = way_json(way);
            its.emplace("name", json::Value{way_words(model, way)});
            its.emplace("value", json::Value{mate->values[i]});
            if (mate->limits[i].lowest)
                its.emplace("lowest", json::Value{mate->limits[i].lowest->value});
            if (mate->limits[i].highest)
                its.emplace("highest", json::Value{mate->limits[i].highest->value});
            put_unit(its, model, solver::is_turn(names[i]));
            ways.push_back({std::move(its)});
        }
    }
    json::Array motors;
    for (const auto &drive : model.drives)
        if (const auto mate = find_mate(model, drive->mate))
            motors.push_back({json::Object{{"mate", {mate->id}}, {"name", {words(model, *mate)}}}});
    return {json::Object{{"studies", {std::move(studies)}}, {"ways", {std::move(ways)}}, {"motors", {std::move(motors)}}}};
}

json::Value key_view(const core::Session &session, const json::Value &args) {
    const auto &model = *session.document().snapshot();
    const auto study = asked(model, args);
    return {json::Object{{"key", {study ? study_key(model, *study) : std::string()}}}};
}

/** Which moments are shown: evenly spread, with the ends of every movement and where it was stopped. */
std::vector<std::size_t> shown_moments(const StudyRun &run) {
    const auto count = run.times.size();
    const auto every = count / MOST_SHOWN + 1;
    std::vector<bool> is_shown(count, false);
    for (std::size_t i = 0; i < count; i += every)
        is_shown[i] = true;
    for (const auto &leg : run.legs)
        is_shown[leg.first] = is_shown[leg.last] = true;
    for (const auto &halt : run.halts)
        is_shown[halt.moment] = true;
    std::vector<std::size_t> all;
    for (std::size_t i = 0; i < count; ++i)
        if (is_shown[i])
            all.push_back(i);
    return all;
}

json::Value track_json(const Model &model, const Track &track, const std::vector<std::size_t> &shown) {
    auto its = way_json(track.way);
    its.emplace("name", json::Value{track.name});
    its.emplace("driven", json::Value{track.driven});
    its.emplace("range", json::Value{track.range});
    its.emplace("lowest", json::Value{track.lowest});
    its.emplace("highest", json::Value{track.highest});
    its.emplace("lowestWords", json::Value{value_words(model, track.way.freedom, rounded(track.lowest, 10))});
    its.emplace("highestWords", json::Value{value_words(model, track.way.freedom, rounded(track.highest, 10))});
    put_unit(its, model, track.turns);
    json::Array values;
    for (const auto moment : shown)
        values.push_back({rounded(track.values[moment], 1e5)});
    its.emplace("values", json::Value{std::move(values)});
    return {std::move(its)};
}

json::Value motion_study(const Model &model, const json::Value &args, const std::function<bool()> &stop) {
    const auto study = asked(model, args);
    StudyRun run;
    if (!study)
        run.problem = GONE;
    else if (auto made = run_study(model, *study, stop))
        run = std::move(*made);
    else
        return {};
    const auto shown = shown_moments(run);
    json::Array times, frames, tracks, plots, legs, halts;
    for (const auto moment : shown) {
        times.push_back({rounded(run.times[moment], 1e6)});
        json::Array places;
        for (const auto &place : run.places[moment])
            for (const double number : at_of(place))
                places.push_back({rounded(number, 1e7)});
        frames.push_back({std::move(places)});
    }
    const auto frame_of = [&](std::size_t moment) { return json::Value{static_cast<double>(std::ranges::lower_bound(shown, moment) - shown.begin())}; };
    for (const auto &track : run.tracks)
        tracks.push_back(track_json(model, track, shown));
    for (const auto plot : run.plots)
        plots.push_back({static_cast<double>(plot)});
    for (const auto &leg : run.legs)
        legs.push_back({json::Object{{"name", {leg.name}}, {"first", frame_of(leg.first)}, {"last", frame_of(leg.last)}}});
    for (const auto &halt : run.halts) {
        auto its = way_json(halt.way);
        its.emplace("frame", frame_of(halt.moment));
        its.emplace("time", json::Value{run.times[halt.moment]});
        its.emplace("value", json::Value{halt.value});
        its.emplace("words", json::Value{halt.words});
        halts.push_back({std::move(its)});
    }
    return {json::Object{{"problem", {run.problem}},
                         {"key", {study ? study_key(model, *study) : std::string()}},
                         {"times", {std::move(times)}},
                         {"moved", texts(run.moved)},
                         {"frames", {std::move(frames)}},
                         {"tracks", {std::move(tracks)}},
                         {"plots", {std::move(plots)}},
                         {"legs", {std::move(legs)}},
                         {"halts", {std::move(halts)}},
                         {"notes", texts(run.notes)},
                         {"parameters", parameters_json(model)}}};
}

void put_happening(json::Object &its, const Happening &when) {
    its.emplace("time", json::Value{when.time});
    json::Array values;
    for (const auto &one : when.values) {
        auto value = way_json(one.way);
        value.emplace("name", json::Value{one.name});
        value.emplace("value", json::Value{one.value});
        value.emplace("words", json::Value{one.words});
        values.push_back({std::move(value)});
    }
    its.emplace("values", json::Value{std::move(values)});
    its.emplace("stand", stand_json(when.stand));
}

std::string name_of(Verdict verdict) {
    return verdict == Verdict::clear ? "clear" : verdict == Verdict::partly ? "partly" : verdict == Verdict::collides ? "collides" : "unchecked";
}

json::Value motion_collisions(const Model &model, const json::Value &args, const std::function<bool()> &stop) {
    const auto study = asked(model, args);
    Collisions found;
    if (study) {
        const auto run = run_study(model, *study, stop);
        if (!run)
            return {};
        found = study_collisions(model, *study, *run, flag(args, "complete"), stop);
        if (stop())
            return {};
    } else {
        found.headline = std::string("Not checked: ") + GONE;
    }
    json::Array contacts, clearances;
    for (const auto &one : found.contacts) {
        auto its = overlap_json(one.shared);
        put_happening(its, one.when);
        json::Array again;
        for (const double time : one.again)
            again.push_back({time});
        its.emplace("again", json::Value{std::move(again)});
        its.emplace("words", json::Value{one.words});
        contacts.push_back({std::move(its)});
    }
    for (const auto &one : found.clearances) {
        auto its = pair_json(one.pair);
        its.emplace("mm", json::Value{one.distance});
        its.emplace("size", stock::shown_length(one.distance, model.units));
        its.emplace("atEnd", json::Value{one.at_end});
        put_happening(its, one.when);
        its.emplace("words", json::Value{one.words});
        clearances.push_back({std::move(its)});
    }
    return {json::Object{{"verdict", {name_of(found.verdict)}},
                         {"headline", {found.headline}},
                         {"contacts", {std::move(contacts)}},
                         {"already", overlaps_json(found.already)},
                         {"clearances", {std::move(clearances)}},
                         {"unchecked", unchecked_json(found.unchecked)},
                         {"notes", texts(found.notes)},
                         {"bodies", {static_cast<double>(found.bodies)}},
                         {"pairs", {static_cast<double>(found.pairs)}},
                         {"until", {found.until}},
                         {"key", {study ? study_key(model, *study) : std::string()}}}};
}

std::string name_of(PressEnd end) {
    switch (end) {
    case PressEnd::reaches:
        return "reaches";
    case PressEnd::falls_short:
        return "short";
    case PressEnd::binds:
        return "binds";
    case PressEnd::held_down:
        return "held";
    case PressEnd::unchecked:
        break;
    }
    return "unchecked";
}

json::Value button_presses(const Model &model, const json::Value &args, const std::function<bool()> &stop) {
    const auto study = asked(model, args);
    Presses found;
    if (!study)
        found.headline = std::string("Not checked: ") + GONE;
    else if (auto made = press_buttons(model, study->references, stop))
        found = std::move(*made);
    else
        return {};
    json::Array switches;
    for (const auto &one : found.switches)
        switches.push_back({json::Object{{"id", {one.id}},
                                         {"name", {one.name}},
                                         {"cap", {one.cap}},
                                         {"capName", {one.cap_name}},
                                         {"on", {one.on}},
                                         {"onName", {one.on_name}},
                                         {"end", {name_of(one.end)}},
                                         {"travel", {one.travel}},
                                         {"way", {one.way}},
                                         {"missing", {one.missing}},
                                         {"outcome", {one.outcome}},
                                         {"words", {one.words}}}});
    return {json::Object{{"headline", {found.headline}},
                         {"good", {found.good}},
                         {"switches", {std::move(switches)}},
                         {"unchecked", unchecked_json(found.unchecked)},
                         {"key", {study ? study_key(model, *study) : std::string()}}}};
}

/** The same view for hc_query(), which waits for it. */
template <auto view> json::Value now(const core::Session &session, const json::Value &args) {
    return view(*session.document().snapshot(), args, [] { return false; });
}

} // namespace

std::vector<core::NamedView> study_views() {
    return {{"studies", &studies_view},
            {"study_key", &key_view},
            {"motion_study", &now<&motion_study>, true},
            {"motion_collisions", &now<&motion_collisions>, true},
            {"button_presses", &now<&button_presses>, true}};
}

std::vector<core::ApartView> study_apart_views() {
    return {{"motion_study", &motion_study}, {"motion_collisions", &motion_collisions}, {"button_presses", &button_presses}};
}

} // namespace assembly
