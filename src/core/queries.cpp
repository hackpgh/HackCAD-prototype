#include "core/queries.h"

#include "core/modules.h"

#include <functional>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace core {
namespace {

/** The view `project`. */
json::Value read_project(const Session &session, const json::Value &) {
    const auto model = session.document().snapshot();
    auto facts = facts_of(*model, builtin_profiles());
    return {json::Object{{"name", {session.name()}},
                         {"type", {std::move(facts.type)}},
                         {"usedType", {std::move(facts.used_type)}},
                         {"units", {std::move(facts.units)}},
                         {"precision", {std::move(facts.precision)}},
                         {"toolSets", write_tool_sets(*model)}}};
}

/** The view `outline`. */
json::Value read_outline(const Session &session, const json::Value &) { return outline_view(session); }

} // namespace

ProjectFacts facts_of(const Model &model, const Profiles &profiles) {
    return {model.type, type_of(profiles, model).id, std::string(name_of(model.units)),
            std::string(precision(display_of(model)))};
}

json::Value outline_view(const Session &session) {
    auto result = outline_of(*session.document().snapshot());
    result.emplace("name", json::Value{session.name()});
    return {std::move(result)};
}

std::vector<NamedView> project_views() { return {{"project", &read_project}, {"outline", &read_outline}}; }

const Views &views() {
    static const Views all = views_of(modules());
    return all;
}

const std::map<std::string, ApartView::second_type, std::less<>> &apart_views() {
    static const auto all = [] {
        std::map<std::string, ApartView::second_type, std::less<>> out;
        for (const auto &[name, read] : apart_views_of_modules())
            out.emplace(name, read);
        return out;
    }();
    return all;
}

} // namespace core
