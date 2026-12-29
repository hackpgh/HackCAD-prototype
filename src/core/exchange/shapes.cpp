#include "core/exchange/shapes.h"

#include "core/assembly/instances.h"
#include "core/attach/attachment.h"
#include "core/bodies.h"
#include "core/eval/model_imports.h"
#include "core/eval/plan.h"
#include "core/exchange/references.h"
#include "core/naming/names.h"

#include <algorithm>
#include <array>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace core::exchange {

const std::array<Quality, 3> &qualities() {
    static constexpr std::array<Quality, 3> ALL{Quality{.id = "draft", .distance = 0.25, .angle = 30},
                                                Quality{.id = "normal", .distance = 0.1, .angle = 15},
                                                Quality{.id = "fine", .distance = 0.02, .angle = 5}};
    return ALL;
}

const Quality *find_quality(std::string_view id) {
    const auto &all = qualities();
    const auto *const found = std::find_if(all.data(), all.data() + all.size(), [id](const Quality &one) { return one.id == id; });
    return found == all.data() + all.size() ? nullptr : found;
}

namespace {

const std::string &text_in(const Feature &feature, const char *name) {
    static const std::string NONE;
    const auto found = feature.params.find(name);
    const auto *text = found == feature.params.end() ? nullptr : found->second.as<std::string>();
    return text ? *text : NONE;
}

/** The colour that the file gave a body. */
std::string colour_of(const Model &model, const std::string &body) {
    const auto feature = attach::feature_of(model, body);
    return feature && feature->type == "import" ? text_in(*feature, "colour") : std::string();
}

/** The tapped holes whose thread is recorded and not cut (R-FEAT-017). */
std::vector<std::string> shown_only(const Model &model) {
    std::vector<std::string> result;
    for (const auto &part : model.parts)
        for (const auto &feature : part->features)
            if (feature->type == "hole" && text_in(*feature, "kind") == "tapped" && text_in(*feature, "thread") != "modelled")
                result.push_back(feature->id);
    return result;
}

/** The walls of these holes that a body still has, copies of them too, each once. */
std::vector<std::string> shown_threads(const eval::Solid &solid, const std::vector<std::string> &tapped) {
    std::vector<std::string> result;
    for (const auto &names : solid.faces)
        for (const auto &name : names) {
            if (!name.ends_with("/bore"))
                continue;
            const auto ids = naming::ids_in(name);
            if (std::any_of(tapped.begin(), tapped.end(), [&](const auto &id) { return std::find(ids.begin(), ids.end(), id) != ids.end(); }))
                result.push_back(name);
        }
    std::sort(result.begin(), result.end());
    result.erase(std::unique(result.begin(), result.end()), result.end());
    return result;
}

/** The bodies of an assembly at their places (R-ASM-003 C6): each one shape of its source, whole, whatever the view shows of it. */
void add_placed(const Model &model, const eval::Results &built, const std::vector<std::string> &ids, bool by_hand, std::vector<Source> &all) {
    std::map<std::string, Source, std::less<>> known; // each source once, however often it is placed
    for (const auto &id : ids) {
        const auto place = assembly::placed_in(id);
        const auto at = place ? assembly::stands(model, place->path) : std::nullopt;
        if (!at)
            continue;
        auto found = known.find(place->body);
        if (found == known.end()) {
            auto of = sources(model, built, {place->body}, by_hand);
            if (of.empty())
                continue;
            found = known.emplace(place->body, std::move(of.front())).first;
        }
        Source one = found->second;
        one.id = id;
        if (const auto instance = assembly::find(model, std::string_view(place->path).substr(place->path.rfind('/') + 1)))
            one.name = instance->name;
        one.data = "placed " + place->body;
        one.at = *at;
        if (one.solid) {
            const auto placed = assembly::placed(*one.solid, *at);
            one.solid = placed ? *placed : nullptr;
            if (!placed)
                one.problem = placed.failure().reason;
        }
        all.push_back(std::move(one));
    }
}

} // namespace

std::vector<Source> sources(const Model &model, const eval::Results &built, const std::vector<std::string> &ids, bool by_hand) {
    std::vector<Source> result;
    const auto left = by_hand ? std::vector<std::string>{} : left_out(model);
    const auto plan = eval::plan_of(model);
    const auto tapped = shown_only(model);
    const auto named = [](const std::vector<std::string> &list, const std::string &id) { return std::find(list.begin(), list.end(), id) != list.end(); };
    for (const auto &body : built.bodies) {
        if (!body.merged_into.empty() || !named(ids, body.id) || named(left, body.id))
            continue;
        Source one{.id = body.id,
                   .name = body_name(model, body.id, body.name, body.part),
                   .solid = {},
                   .problem = {},
                   .part = body_name(model, body.id, {}, body.part),
                   .colour = colour_of(model, body.id),
                   .data = {},
                   .at = {},
                   .threads = {}};
        const auto *planned = eval::body_in(plan, body.id);
        if (const auto same = planned ? eval::model_imports::unchanged(*planned) : std::nullopt) {
            one.data = same->data;
            one.at = same->at;
        }
        if (body.up_to_date && body.solid) {
            one.solid = body.solid;
            one.threads = shown_threads(*body.solid, tapped);
        } else
            one.problem = body.failed.empty() ? "It has no shape." : "The step " + body.failed + " failed.";
        result.push_back(one);
    }
    add_placed(model, built, ids, by_hand, result);
    return result;
}

Ready make_ready(const Source &source, const Quality &quality) {
    Ready result{.id = source.id, .name = source.name, .problem = source.problem, .checked = {}};
    if (!source.solid)
        return result;
    // The quick mesher first; a face that it leaves open may close with the other.
    for (const bool quick : {true, false}) {
        const auto made = kernel::accurate_mesh(source.solid->shape, quality.distance, quality.angle, quick);
        result.problem = made ? "" : made.failure().reason;
        result.checked = made ? check_facets(made->mesh) : CheckedFacets{};
        if (made && result.checked.open.empty())
            break;
    }
    return result;
}

std::vector<const Ready *> closed(const std::vector<Ready> &bodies) {
    std::vector<const Ready *> result;
    for (const auto &body : bodies)
        if (body.problem.empty() && body.checked.open.empty())
            result.push_back(&body);
    return result;
}

} // namespace core::exchange
