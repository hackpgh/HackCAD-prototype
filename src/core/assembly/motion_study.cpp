#include "core/assembly/motion_study.h"

#include "core/assembly/lists.h"
#include "core/assembly/mates.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <iterator>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <utility>

namespace assembly {
namespace {

constexpr std::array<std::string_view, 4> KINDS{"turn", "travel", "press", "custom"};

JointWay way_of(const json::Value &value) { return {.mate = *value.member("mate")->as<std::string>(), .freedom = *value.member("freedom")->as<std::string>()}; }

bool is_there(const core::Model &model, const JointWay &way) {
    const auto mate = find_mate(model, way.mate);
    return mate && freedom_named(mate->type, way.freedom);
}

/** Calls `change` for each ID of a joint in a study. */
template <typename Change> void each_mate(MotionStudy &study, const Change &change) {
    if (!study.mate.empty())
        change(study.mate);
    for (auto &plot : study.plots)
        change(plot.mate);
    for (auto &row : study.rows)
        change(row.way.mate);
}

} // namespace

json::Object way_json(const JointWay &way) { return {{"mate", {way.mate}}, {"freedom", {way.freedom}}}; }

std::string_view name_of(StudyKind kind) { return KINDS[static_cast<std::size_t>(kind)]; }
StudyKind study_kind_named(std::string_view name) { return static_cast<StudyKind>(std::distance(KINDS.begin(), std::ranges::find(KINDS, name))); }

json::Value to_json(const MotionStudy &study) {
    auto known = study.unknown;
    known.insert_or_assign("id", json::Value{study.id});
    known.insert_or_assign("kind", json::Value{std::string(name_of(study.kind))});
    if (!study.name.empty())
        known.insert_or_assign("name", json::Value{study.name});
    if (!study.mate.empty())
        known.insert_or_assign("mate", json::Value{study.mate});
    if (!study.plots.empty()) {
        json::Array plots;
        for (const auto &plot : study.plots)
            plots.push_back({way_json(plot)});
        known.insert_or_assign("plots", json::Value{std::move(plots)});
    }
    known.insert_or_assign("collisions", json::Value{study.collisions});
    known.insert_or_assign("references", json::Value{study.references});
    if (!study.rows.empty()) {
        json::Array rows;
        for (const auto &row : study.rows) {
            auto one = way_json(row.way);
            json::Array keys;
            for (const auto &key : row.keys)
                keys.push_back({json::Object{{"time", {key.time}}, {"value", {key.value}}}});
            one.emplace("keys", json::Value{std::move(keys)});
            rows.push_back({std::move(one)});
        }
        known.insert_or_assign("rows", json::Value{std::move(rows)});
    }
    return {std::move(known)};
}

MotionStudy motion_study_of(const json::Value &value) {
    MotionStudy study;
    for (const auto &[name, text] : {std::pair("id", &study.id), std::pair("name", &study.name), std::pair("mate", &study.mate)})
        if (const auto *given = value.member(name))
            *text = *given->as<std::string>();
    study.kind = study_kind_named(*value.member("kind")->as<std::string>());
    if (const auto *plots = value.member("plots"))
        for (const auto &plot : *plots->as<json::Array>())
            study.plots.push_back(way_of(plot));
    for (const auto &[name, wanted] : {std::pair("collisions", &study.collisions), std::pair("references", &study.references)})
        if (const auto *given = value.member(name))
            *wanted = *given->as<bool>();
    if (const auto *rows = value.member("rows"))
        for (const auto &row : *rows->as<json::Array>()) {
            StudyRow one{.way = way_of(row)};
            for (const auto &key : *row.member("keys")->as<json::Array>())
                one.keys.push_back({.time = *key.member("time")->as<double>(), .value = *key.member("value")->as<double>()});
            study.rows.push_back(std::move(one));
        }
    if (const auto *all = value.as<json::Object>())
        study.unknown = *all;
    for (const char *name : {"id", "name", "kind", "mate", "plots", "collisions", "references", "rows"})
        study.unknown.erase(name);
    return study;
}

std::shared_ptr<const MotionStudy> find_study(const core::Model &model, std::string_view id) {
    const auto found = std::ranges::find_if(model.studies, [&](const auto &one) { return one->id == id; });
    return found == model.studies.end() ? nullptr : *found;
}

std::string study_name(const core::Model &model, const MotionStudy &study) {
    if (!study.name.empty())
        return study.name;
    switch (study.kind) {
    case StudyKind::turn:
        if (const auto mate = find_mate(model, study.mate))
            return "One turn of " + pair_words(model, *mate);
        return "One turn of motor";
    case StudyKind::travel:
        return "Test full travel";
    case StudyKind::press:
        return "Press buttons";
    case StudyKind::custom:
        break;
    }
    return "Custom";
}

std::string way_words(const core::Model &model, const JointWay &way) {
    const auto mate = find_mate(model, way.mate);
    if (!mate)
        return way.mate;
    const auto parts = pair_words(model, *mate);
    if (solver::freedoms(mate->type).size() == 1)
        return parts;
    auto movement = way.freedom;
    std::ranges::replace(movement, '_', ' ');
    return parts + ", " + movement;
}

void settle_studies(const core::Model &before, core::Model &after) {
    if (after.studies.empty() || before.mates == after.mates)
        return;
    std::erase_if(after.studies, [&](auto &kept) {
        const bool whole = (kept->mate.empty() || find_mate(after, kept->mate)) && std::ranges::all_of(kept->plots, [&](const auto &plot) { return is_there(after, plot); }) &&
                           std::ranges::all_of(kept->rows, [&](const auto &row) { return is_there(after, row.way); });
        if (whole)
            return false;
        auto study = *kept;
        std::erase_if(study.plots, [&](const auto &plot) { return !is_there(after, plot); });
        std::erase_if(study.rows, [&](const auto &row) { return !is_there(after, row.way); });
        const bool nothing_left = (study.kind == StudyKind::custom && study.rows.empty()) || (!study.mate.empty() && !find_mate(after, study.mate));
        kept = std::make_shared<const MotionStudy>(std::move(study));
        return nothing_left;
    });
}

void rename_in_studies(core::Model &model, const std::map<std::string, std::string> &became) {
    for (auto &kept : model.studies) {
        auto study = *kept;
        bool other = false;
        each_mate(study, [&](std::string &id) {
            if (const auto now = became.find(id); now != became.end() && !find_mate(model, id)) {
                id = now->second;
                other = true;
            }
        });
        if (other)
            kept = std::make_shared<const MotionStudy>(std::move(study));
    }
}

} // namespace assembly
