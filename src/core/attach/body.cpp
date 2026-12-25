/**
 * @file
 * Bodies with the names of their parts.
 */
#include "core/attach/body.h"

#include "core/bodies.h"
#include "core/eval/evaluator.h"
#include "core/naming/stored.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::attach {

json::Value to_json(const PartName &name) {
    json::Object all{{"feature", {name.feature}}, {"path", {name.path}}};
    if (name.seen)
        all.emplace("seen", naming::to_json(*name.seen));
    return {std::move(all)};
}

std::optional<PartName> part_name_from(const json::Value *value) {
    const auto *feature = value ? value->member("feature") : nullptr, *path = value ? value->member("path") : nullptr;
    if (!feature || !path || !feature->as<std::string>() || !path->as<std::string>())
        return {};
    PartName name{*feature->as<std::string>(), *path->as<std::string>()};
    if (const auto *seen = value->member("seen"))
        if (auto read = naming::fingerprint_from(*seen))
            name.seen = std::make_shared<const naming::Fingerprint>(std::move(*read));
    return name;
}

std::shared_ptr<const naming::Fingerprint> Body::looks(kernel::Part kind, const std::vector<std::uint32_t> &numbers,
                                                       const std::string &path) const {
    auto seen = naming::fingerprint(index, kind, numbers, path);
    return seen ? std::make_shared<const naming::Fingerprint>(std::move(*seen)) : nullptr;
}

std::optional<PartName> Body::name_of(kernel::Part kind, std::uint32_t number, const std::string &feature) const {
    PartName name{feature, index.path(kind, number)};
    if (name.path.empty() || naming::is_weak(name.path))
        return {};
    if (index.find(kind, name.path).size() == 1)
        return name;
    name.seen = looks(kind, {number}, name.path);
    const auto again = find(kind, name);
    if (again.state != naming::Outcome::State::found || again.numbers != std::vector{number})
        return {};
    return name;
}

naming::Outcome Body::find(kernel::Part kind, const PartName &name, naming::Takes takes) const {
    naming::Reference reference{kind, name.path, {}, takes};
    if (name.seen)
        reference.seen = *name.seen;
    auto outcome = naming::resolve(index, reference);
    return outcome ? std::move(*outcome) : naming::Outcome{};
}

std::optional<std::uint32_t> Body::edge(const PartName &name) const {
    const auto outcome = find(kernel::Part::edge, name);
    return outcome.state == naming::Outcome::State::found && outcome.numbers.size() == 1 ? std::optional(outcome.numbers.front())
                                                                                         : std::nullopt;
}

std::shared_ptr<const Body> named(const kernel::Shape &shape, std::string part, const std::vector<std::string> &faces) {
    auto names = std::make_shared<naming::FaceNames>(kernel::face_count(shape));
    for (std::size_t i = 0; i < names->size(); ++i)
        (*names)[i] = {i < faces.size() && !faces[i].empty() ? faces[i] : "unnamed#" + std::to_string(i + 1)};
    auto index = naming::Index::of(shape, std::move(names));
    return index ? std::make_shared<const Body>(Body{std::move(part), std::move(*index)}) : nullptr;
}

namespace {

/** Gives bodies with their names, each worked out once, from what `made` says that a step made (null when nothing). */
Bodies kept_bodies(const Model &model, std::function<std::shared_ptr<const eval::Solid>(const std::string &)> made) {
    auto known = std::make_shared<std::map<std::string, std::shared_ptr<const Body>>>();
    return [&model, known, made = std::move(made)](const std::string &feature) -> std::shared_ptr<const Body> {
        const auto [entry, is_new] = known->try_emplace(feature);
        if (!is_new)
            return entry->second;
        const auto solid = made(feature);
        if (!solid)
            return nullptr;
        auto index = naming::Index::of(solid->shape, {solid, &solid->faces});
        if (!index)
            return nullptr;
        const auto *owner = part_of(model, feature);
        entry->second = std::make_shared<const Body>(Body{owner ? owner->name : std::string(), std::move(*index)});
        return entry->second;
    };
}

} // namespace

Bodies bodies_of(const Model &model) {
    return kept_bodies(model, [&model](const std::string &feature) {
        const auto made = solid(model, feature);
        return made && *made ? **made : nullptr;
    });
}

Bodies bodies_of(const Model &model, const eval::Results &results) {
    return kept_bodies(model, [&results](const std::string &feature) {
        const auto *made = results.body(feature);
        return made && made->up_to_date && made->solid && !made->solid->mesh ? made->solid : nullptr;
    });
}

const Part *part_of(const Model &model, std::string_view feature) {
    for (const auto &part : model.parts)
        for (const auto &one : part->features)
            if (one->id == feature)
                return part.get();
    return nullptr;
}

std::variant<ClickedFace, std::string> clicked_face(const Model &model, const std::string &body, double number) {
    const auto made = shape(model, body);
    if (!made)
        return "There is no body " + body + ".";
    if (!*made)
        return made->failure().reason;
    if (number != std::floor(number) || number < 1 || number > kernel::face_count(**made))
        return std::string("The body has no such face.");
    const auto face = static_cast<std::uint32_t>(number);
    const auto named = bodies_of(model)(body);
    auto name = named ? named->name_of(kernel::Part::face, face, body) : std::nullopt;
    if (!name)
        return std::string("HackCAD cannot keep track of this face yet.");
    return ClickedFace{**made, face, std::move(*name)};
}

} // namespace core::attach
