#include "core/exchange/import_commands.h"

#include "core/command_support.h"
#include "core/eval/model_imports.h"
#include "core/eval/plan.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace core::exchange {
namespace {

using namespace command_support;

/** How far a turn may be from one that keeps every length: files write their directions with few digits. */
constexpr double ROUNDED = 1e-5;

/** Why twelve numbers are not a turn and a shift; nothing when they are. */
std::optional<Refusal> not_a_place(const json::Value &at) {
    const auto *list = at.as<json::Array>();
    std::array<double, 12> m{};
    if (!list || list->size() != m.size())
        return Refusal{"`at` is the nine numbers of a turn, by rows, and the three of a shift."};
    for (std::size_t i = 0; i < m.size(); ++i)
        m[i] = *(*list)[i].as<double>();
    for (std::size_t a = 0; a < 3; ++a)
        for (std::size_t b = a; b < 3; ++b) {
            const double dot = m[3 * a] * m[3 * b] + m[3 * a + 1] * m[3 * b + 1] + m[3 * a + 2] * m[3 * b + 2];
            if (!(std::abs(dot - (a == b ? 1 : 0)) <= ROUNDED))
                return Refusal{"`at` does not keep the size of the body."};
        }
    const double turn = m[0] * (m[4] * m[8] - m[5] * m[7]) - m[1] * (m[3] * m[8] - m[5] * m[6]) + m[2] * (m[3] * m[7] - m[4] * m[6]);
    if (turn < 0)
        return Refusal{"`at` mirrors the body."};
    for (std::size_t i = 9; i < 12; ++i)
        if (!(std::abs(m[i]) <= 1e6))
            return Refusal{"`at` is more than a kilometre away."};
    return {};
}

/** Brings in the parts of a file, each with a step for each of its bodies (R-XCH-006 C2 to C4). */
Outcome import(const Model &before, const json::Value &args) {
    const auto &file = text(args, "file");
    const auto &as = text(args, "as");
    Applied result{before, file};
    auto &model = result.model;
    const auto &shapes = *args.member("shapes")->as<json::Object>();
    for (const auto &[hash, shape] : shapes)
        model.geometry.insert_or_assign(hash, std::make_shared<const std::string>(*shape.as<std::string>()));
    project_commands::PartNames names(before);
    for (const auto &given : *args.member("parts")->as<json::Array>()) {
        if (given.member("bodies")->as<json::Array>()->empty())
            return Refusal{"A part of a file has at least one body."};
        const auto name = names.take(text(given, "name"));
        const auto place = model.parts.size();
        model.parts.push_back(std::make_shared<const Part>(Part{"part-" + next_number(model, "part"), name, {}}));
        Part part = *model.parts[place];
        for (const auto &body : *given.member("bodies")->as<json::Array>()) {
            if (!model.geometry.contains(text(body, "data")))
                return Refusal{"`shapes` does not have the shape of a body: " + text(body, "data")};
            if (auto wrong = not_a_place(*body.member("at")))
                return *wrong;
            if (text(body, "kind") == "mesh" && as != "reference")
                return Refusal{"A mesh has no exact faces to change: it is brought in as a reference."};
            const auto number = next_number(model, "import");
            Feature feature{"import-" + number, "import", "Import " + number, *body.as<json::Object>()};
            feature.params.insert_or_assign("file", json::Value{file});
            feature.params.insert_or_assign("as", json::Value{as});
            part.features.push_back(std::make_shared<const Feature>(std::move(feature)));
        }
        model.parts[place] = std::make_shared<const Part>(std::move(part));
    }
    if (model.parts.size() == before.parts.size())
        return Refusal{"`parts` is empty."};
    return result;
}

/** Puts a reference at another place (R-XCH-008 C5). */
Outcome move_reference(const Model &before, const json::Value &args) {
    const auto &id = text(args, "feature");
    if (auto wrong = not_of_type(before, id, "import", "an import"))
        return *wrong;
    const auto feature = attach::feature_of(before, id);
    if (feature && text(json::Value{feature->params}, "as") != "reference")
        return Refusal{"`args.feature` is not a reference: " + id};
    if (auto wrong = not_a_place(*args.member("at")))
        return *wrong;
    return with_feature(before, id, [&](Applied &, auto &features, std::size_t i) {
        project_commands::replace(features[i], [&](Feature &moved) { moved.params.insert_or_assign("at", *args.member("at")); });
    });
}

} // namespace

std::vector<Command> commands() { return {{"import", &import}, {"move_reference", &move_reference}}; }

json::Value read_imports(const Session &session, const json::Value & /*args*/) {
    const auto model = session.document().snapshot();
    json::Array bodies;
    for (const auto &body : eval::plan_of(*model).bodies) {
        if (body.steps.empty() || body.steps.front().type != "import" || !body.merged_into.empty())
            continue;
        const auto feature = attach::feature_of(*model, body.id);
        json::Object one{{"id", {body.id}},
                         {"part", {body.part}},
                         {"reference", {eval::model_imports::is_reference(body)}},
                         {"mesh", {eval::model_imports::is_mesh(body)}}};
        if (feature)
            for (const char *name : {"file", "colour", "at"})
                if (const auto found = feature->params.find(name); found != feature->params.end())
                    one.emplace(name, found->second);
        bodies.push_back({std::move(one)});
    }
    return {json::Object{{"bodies", {std::move(bodies)}}}};
}

} // namespace core::exchange
