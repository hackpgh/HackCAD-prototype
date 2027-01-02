#include "core/assembly/study_commands.h"

#include "core/assembly/lists.h"
#include "core/assembly/mates.h"
#include "core/assembly/motion_links.h"
#include "core/assembly/motion_study.h"
#include "core/command_support.h"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace assembly {
namespace {

using namespace core::command_support;
using core::Applied;
using core::Model;
using core::Refusal;

/** More than this is not for people to read, or to wait for. Our own limits. */
constexpr std::size_t MOST_PLOTS = 6, MOST_ROWS = 50, MOST_KEYS = 200;

/** What is wrong with a movement that a study names; nothing when the joint has it. */
std::optional<Refusal> wrong_way(const Model &model, const JointWay &way, const char *field) {
    const auto mate = find_mate(model, way.mate);
    if (!mate)
        return core::project_commands::unknown(field, way.mate);
    if (!freedom_named(mate->type, way.freedom))
        return Refusal{"A " + said(mate->type) + " joint has no movement called " + way.freedom + "."};
    return std::nullopt;
}

std::optional<Refusal> wrong_rows(const Model &model, const MotionStudy &study) {
    if (study.rows.size() > MOST_ROWS)
        return Refusal{"A study moves at most " + std::to_string(MOST_ROWS) + " joints."};
    for (std::size_t i = 0; i < study.rows.size(); ++i) {
        const auto &row = study.rows[i];
        if (auto wrong = wrong_way(model, row.way, "rows"))
            return wrong;
        if (std::ranges::count(study.rows, row.way, &StudyRow::way) > 1)
            return Refusal{words(model, *find_mate(model, row.way.mate)) + " is in the table twice. Give it one row."};
        if (row.keys.empty())
            return Refusal{"Give " + words(model, *find_mate(model, row.way.mate)) + " at least one value."};
        if (row.keys.size() > MOST_KEYS)
            return Refusal{"A joint has at most " + std::to_string(MOST_KEYS) + " values over time."};
        if (std::ranges::adjacent_find(row.keys, std::ranges::greater_equal{}, &StudyKey::time) != row.keys.end())
            return Refusal{"The times of " + words(model, *find_mate(model, row.way.mate)) + " have to rise from one value to the next."};
    }
    return std::nullopt;
}

/** Takes over what the arguments say. */
std::optional<Refusal> read(const Model &model, const json::Value &args, MotionStudy &study) {
    auto given = study.unknown; // as the stored form has it: both are read in one way
    for (const auto &[name, value] : *args.as<json::Object>())
        given.insert_or_assign(name, value);
    given.insert_or_assign("id", json::Value{study.id});
    given.insert_or_assign("kind", json::Value{std::string(name_of(study.kind))});
    const auto said = motion_study_of({std::move(given)});
    if (args.member("name"))
        study.name = said.name;
    if (args.member("plots"))
        study.plots = said.plots;
    if (args.member("rows"))
        study.rows = said.rows;
    if (args.member("collisions"))
        study.collisions = said.collisions;
    if (args.member("references"))
        study.references = said.references;
    if (study.plots.size() > MOST_PLOTS)
        return Refusal{"At most " + std::to_string(MOST_PLOTS) + " curves are shown at once. Take one away first."};
    for (const auto &plot : study.plots)
        if (auto wrong = wrong_way(model, plot, "plots"))
            return wrong;
    if (study.kind != StudyKind::custom && !study.rows.empty())
        return Refusal{"Only a custom study has values over time."};
    if (study.kind == StudyKind::custom && study.rows.empty())
        return Refusal{"Give at least one joint a value over time."};
    return wrong_rows(model, study);
}

Outcome add_study(const Model &before, const json::Value &args) {
    MotionStudy study{.kind = study_kind_named(text(args, "kind"))};
    if (study.kind == StudyKind::turn) {
        if (const auto *mate = args.member("mate"))
            study.mate = *mate->as<std::string>();
        else if (!before.drives.empty())
            study.mate = before.drives.front()->mate;
        else
            return Refusal{"No joint has a motor yet. Put a motor on one first."};
        const auto mate = find_mate(before, study.mate);
        if (!mate)
            return core::project_commands::unknown("mate", study.mate);
        const auto drive = driven_by(before, study.mate);
        if (!drive || drive->mate != study.mate)
            return Refusal{words(before, *mate) + " has no motor of its own."};
    }
    if (auto wrong = read(before, args, study))
        return std::move(*wrong);
    Applied result{before, study_name(before, study)};
    study.id = "study-" + next_number(result.model, "study");
    result.model.studies.push_back(std::make_shared<const MotionStudy>(std::move(study)));
    return result;
}

Outcome edit_study(const Model &before, const json::Value &args) {
    const auto &id = text(args, "study");
    const auto was = find_study(before, id);
    if (!was)
        return core::project_commands::unknown("study", id);
    auto study = *was;
    if (auto wrong = read(before, args, study))
        return std::move(*wrong);
    Applied result{before, study_name(before, study)};
    *std::ranges::find(result.model.studies, was) = std::make_shared<const MotionStudy>(std::move(study));
    return result;
}

Outcome delete_studies(const Model &before, const json::Value &args) {
    Applied result{before, {}};
    if (const auto wrong = take_out(result.model.studies, args, "studies"))
        return core::project_commands::unknown("studies", *wrong);
    const auto first = find_study(before, *args.member("studies")->as<json::Array>()->front().as<std::string>());
    result.name = counted(args, "studies", study_name(before, *first), " studies");
    return result;
}

} // namespace

std::vector<core::Command> study_commands() { return {{"add_study", &add_study}, {"edit_study", &edit_study}, {"delete_studies", &delete_studies}}; }

} // namespace assembly
