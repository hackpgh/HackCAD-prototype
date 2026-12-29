#include "core/assembly/instances.h"

#include "core/eval/model_steps.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <initializer_list>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace assembly {
namespace {

/** A text member; `otherwise` when it is missing. */
std::string text_or(const json::Value &value, const char *name, const char *otherwise) {
    const auto *given = value.member(name);
    return given ? *given->as<std::string>() : std::string(otherwise);
}

/** The members of an object that are not among the known ones. */
json::Object others(const json::Value &value, std::initializer_list<std::string_view> known) {
    json::Object rest;
    for (const auto &[name, member] : *value.as<json::Object>())
        if (std::ranges::find(known, name) == known.end())
            rest.emplace(name, member);
    return rest;
}

/** The instances that belong to each sub-assembly, in the order of the project; those of the project itself under no name. */
using Members = std::map<std::string, std::vector<std::shared_ptr<const Instance>>, std::less<>>;
Members members_of(const core::Model &model) {
    Members all;
    for (const auto &one : model.instances)
        all[one->parent].push_back(one);
    return all;
}

const std::vector<std::shared_ptr<const Instance>> &in(const Members &all, const std::string &parent) {
    static const std::vector<std::shared_ptr<const Instance>> NONE;
    const auto found = all.find(parent);
    return found == all.end() ? NONE : found->second;
}

void gather(const core::Model &model, const Members &members, const std::string &parent, const Leaf &around, std::vector<Leaf> &all) {
    for (const auto &one : in(members, parent)) {
        Leaf leaf{.path = around.path.empty() ? one->id : around.path + "/" + one->id,
                  .instance = one,
                  .at = kernel::then(motion_of(one->at), around.at),
                  .missing = is_missing(model, *one),
                  .hidden = around.hidden || one->hidden,
                  .reference = around.reference || one->mode == "reference"};
        if (one->kind == "assembly" && !leaf.missing)
            gather(model, members, one->source, leaf, all);
        else
            all.push_back(std::move(leaf));
    }
}

/** What a sub-assembly comes to: how many parts it places. */
struct Size {
    double leaves = 0;
    std::size_t height = 0; ///< How many sub-assemblies lie in one another, with this one.
};

/** Works out the size of a sub-assembly once; the ID of one that contains itself in `turning` when there is one. */
Size size_of(const Members &members, const std::string &parent, std::map<std::string, Size> &known, std::set<std::string> &open, std::string &turning) {
    if (const auto found = known.find(parent); found != known.end())
        return found->second;
    if (!open.insert(parent).second) {
        turning = parent;
        return {};
    }
    Size size{.leaves = 0, .height = 1};
    if (open.size() > DEEPEST + 1) { // no further: a file may come from anybody; the assembly of the project is open too
        open.erase(parent);
        return {.leaves = 0, .height = DEEPEST + 2};
    }
    for (const auto &one : in(members, parent)) {
        if (!turning.empty())
            break;
        const auto inner = one->kind == "assembly" ? size_of(members, one->source, known, open, turning) : Size{.leaves = 1, .height = 0};
        size.leaves += inner.leaves;
        size.height = std::max(size.height, inner.height + 1);
    }
    open.erase(parent);
    known.emplace(parent, size);
    return size;
}

} // namespace

kernel::Motion motion_of(const At &at) {
    kernel::Motion motion;
    std::copy_n(at.begin(), 9, motion.turn.begin());
    motion.shift = {at[9], at[10], at[11]};
    return motion;
}

At at_of(const kernel::Motion &motion) {
    auto m = motion.turn;
    const auto dot = [&m](std::size_t a, std::size_t b) { return m[3 * a] * m[3 * b] + m[3 * a + 1] * m[3 * b + 1] + m[3 * a + 2] * m[3 * b + 2]; };
    for (std::size_t row = 0; row < 3; ++row) {
        for (std::size_t other = 0; other < row; ++other)
            if (const double share = dot(row, other); std::abs(share) > 1e-14)
                for (std::size_t i = 0; i < 3; ++i)
                    m[3 * row + i] -= share * m[3 * other + i];
        if (const double length = std::sqrt(dot(row, row)); std::abs(length - 1) > 1e-14 && length > 0)
            for (std::size_t i = 0; i < 3; ++i)
                m[3 * row + i] /= length;
    }
    At at{};
    std::copy(m.begin(), m.end(), at.begin());
    at[9] = motion.shift.x;
    at[10] = motion.shift.y;
    at[11] = motion.shift.z;
    for (double &number : at)
        number += 0.0; // a zero without a sign, so that the same place has the same text
    return at;
}

kernel::Motion back(const kernel::Motion &motion) {
    const auto &m = motion.turn;
    kernel::Motion result{.turn = {m[0], m[3], m[6], m[1], m[4], m[7], m[2], m[5], m[8]}, .shift = {}};
    const auto moved = kernel::turned_by(result, motion.shift);
    result.shift = {-moved.x, -moved.y, -moved.z};
    return result;
}

json::Value to_json(const Instance &instance) {
    auto known = instance.unknown;
    known.insert_or_assign("id", json::Value{instance.id});
    known.insert_or_assign("name", json::Value{instance.name});
    auto source = instance.source_unknown;
    source.insert_or_assign("kind", json::Value{instance.kind});
    source.insert_or_assign("id", json::Value{instance.source});
    known.insert_or_assign("source", json::Value{std::move(source)});
    json::Array at;
    for (const double number : instance.at)
        at.push_back({number});
    known.insert_or_assign("at", json::Value{std::move(at)});
    known.insert_or_assign("mode", json::Value{instance.mode});
    if (!instance.parent.empty())
        known.insert_or_assign("parent", json::Value{instance.parent});
    if (instance.hidden)
        known.insert_or_assign("hidden", json::Value{true});
    if (instance.grounded)
        known.insert_or_assign("grounded", json::Value{true});
    if (instance.loose)
        known.insert_or_assign("loose", json::Value{true});
    return {std::move(known)};
}

json::Value to_json(const SubAssembly &group) {
    auto known = group.unknown;
    known.insert_or_assign("id", json::Value{group.id});
    known.insert_or_assign("name", json::Value{group.name});
    return {std::move(known)};
}

Instance instance_of(const json::Value &value) {
    const auto &source = *value.member("source");
    Instance one{.id = text_or(value, "id", ""),
                 .name = text_or(value, "name", ""),
                 .parent = text_or(value, "parent", ""),
                 .kind = text_or(source, "kind", ""),
                 .source = text_or(source, "id", ""),
                 .at = HERE,
                 .mode = text_or(value, "mode", "part"),
                 .hidden = false,
                 .grounded = false,
                 .loose = false,
                 .source_unknown = others(source, {"kind", "id"}),
                 .unknown = others(value, {"id", "name", "parent", "source", "at", "mode", "hidden", "grounded", "loose"})};
    if (const auto at = eval::model_steps::numbers_of(value.member("at"), one.at.size()); !at.empty())
        std::copy(at.begin(), at.end(), one.at.begin());
    if (const auto *hidden = value.member("hidden"))
        one.hidden = *hidden->as<bool>();
    if (const auto *grounded = value.member("grounded"))
        one.grounded = *grounded->as<bool>();
    if (const auto *loose = value.member("loose"))
        one.loose = *loose->as<bool>();
    return one;
}

SubAssembly sub_assembly_of(const json::Value &value) {
    return {.id = text_or(value, "id", ""), .name = text_or(value, "name", ""), .unknown = others(value, {"id", "name"})};
}

std::shared_ptr<const Instance> find(const core::Model &model, std::string_view id) {
    const auto found = std::ranges::find_if(model.instances, [id](const auto &one) { return one->id == id; });
    return found == model.instances.end() ? nullptr : *found;
}

std::shared_ptr<const SubAssembly> find_group(const core::Model &model, std::string_view id) {
    const auto found = std::ranges::find_if(model.assemblies, [id](const auto &one) { return one->id == id; });
    return found == model.assemblies.end() ? nullptr : *found;
}

std::vector<std::string> chain(const core::Model &model, const std::string &from, const std::string &to) {
    const auto members = members_of(model);
    std::set<std::string> seen;
    std::vector<std::string> way;
    const std::function<bool(const std::string &)> look = [&](const std::string &at) {
        if (!seen.insert(at).second)
            return false;
        way.push_back(at);
        if (at == to)
            return true;
        for (const auto &one : in(members, at))
            if (one->kind == "assembly" && look(one->source))
                return true;
        way.pop_back();
        return false;
    };
    look(from);
    return way;
}

std::optional<core::Refusal> wrong_in(const core::Model &model) {
    const auto members = members_of(model);
    std::map<std::string, Size> known;
    std::set<std::string> open;
    std::string turning;
    const auto check = [&](const std::string &id) -> std::optional<core::Refusal> {
        const auto size = size_of(members, id, known, open, turning);
        if (!turning.empty()) {
            const auto found = find_group(model, turning);
            return core::Refusal{"The sub-assembly " + (found ? found->name : turning) + " contains itself."};
        }
        if (size.height > DEEPEST + (id.empty() ? 1 : 0))
            return core::Refusal{"More than " + std::to_string(DEEPEST) + " sub-assemblies lie in one another."};
        if (size.leaves > static_cast<double>(MOST_LEAVES))
            return core::Refusal{"The assembly would have more than " + std::to_string(MOST_LEAVES) + " parts."};
        return std::nullopt;
    };
    for (const auto &[parent, list] : members)
        if (!parent.empty() && !find_group(model, parent))
            return core::Refusal{"The instance " + list.front()->id + " belongs to a sub-assembly that is not there: " + parent};
    if (auto wrong = check({}))
        return wrong;
    for (const auto &group : model.assemblies)
        if (auto wrong = check(group->id))
            return wrong;
    return std::nullopt;
}

std::vector<Leaf> leaves(const core::Model &model) {
    std::vector<Leaf> all;
    if (!model.instances.empty() && !wrong_in(model))
        gather(model, members_of(model), {}, {}, all);
    return all;
}

std::optional<kernel::Motion> stands(const core::Model &model, const std::string &path) {
    kernel::Motion at;
    std::string parent;
    for (std::size_t from = 0; from < path.size();) {
        const auto to = std::min(path.find('/', from), path.size());
        const auto one = find(model, std::string_view(path).substr(from, to - from));
        if (!one || one->parent != parent)
            return std::nullopt;
        at = kernel::then(motion_of(one->at), at);
        if (to < path.size() && one->kind != "assembly")
            return std::nullopt;
        parent = one->source;
        from = to + 1;
    }
    return at;
}

bool is_missing(const core::Model &model, const Instance &instance) {
    if (instance.kind == "assembly")
        return !find_group(model, instance.source);
    return instance.kind != "part" || std::ranges::none_of(model.parts, [&](const auto &part) { return part->id == instance.source; });
}

std::vector<const eval::Body *> bodies_of(const eval::Plan &plan, std::string_view part) {
    std::vector<const eval::Body *> found;
    for (const auto &body : plan.bodies)
        if (body.part == part && body.merged_into.empty())
            found.push_back(&body);
    return found;
}

std::optional<Placed> placed_in(const std::string &name) {
    const auto at = name.find(':');
    if (!name.starts_with("inst-") || at == std::string::npos)
        return std::nullopt;
    return Placed{.path = name.substr(0, at), .body = name.substr(at + 1)};
}

std::string name_of(const std::string &path, const std::string &body) { return path + ":" + body; }

std::vector<std::string> all_placed(const core::Model &model) {
    std::vector<std::string> all;
    const auto plan = eval::plan_of(model);
    for (const auto &leaf : leaves(model))
        if (!leaf.missing && !leaf.reference)
            for (const auto *body : bodies_of(plan, leaf.instance->source))
                all.push_back(name_of(leaf.path, body->id));
    return all;
}

kernel::Result<std::shared_ptr<const eval::Solid>> placed(const eval::Solid &solid, const kernel::Motion &at) {
    const auto made = kernel::placed(solid.shape, at);
    if (!made)
        return made.failure();
    auto result = std::make_shared<eval::Solid>(solid);
    result->shape = made->shape;
    result->faces.assign(made->faces.size(), {});
    for (std::size_t face = 0; face < made->faces.size(); ++face)
        for (const auto &from : made->faces[face])
            if (from.number > 0 && from.number <= solid.faces.size())
                result->faces[face] = solid.faces[from.number - 1];
    return std::shared_ptr<const eval::Solid>(std::move(result));
}

} // namespace assembly
