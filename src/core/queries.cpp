#include "core/queries.h"

#include "core/attach/repair.h"
#include "core/attach/views.h"
#include "core/params/reuse.h"
#include "core/params/sets.h"
#include "core/params/views.h"
#include "core/schema.h"
#include "core/sketch/dimension_commands.h"
#include "core/sketch/views.h"

#include <functional>
#include <map>
#include <string>
#include <utility>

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

const std::map<std::string, View, std::less<>> &views() {
    static const std::map<std::string, View, std::less<>> all = [] {
        std::map<std::string, View, std::less<>> result;
        for (const auto &[name, read] : {std::pair{"project", &read_project}, {"outline", &read_outline},
                                        {"parameters", &params::read_parameters}, {"expression", &params::read_expression},
                                        {"parameter_set", &params::read_set}, {"parameter_paste", &params::read_paste},
                                        {"shared_size", &params::read_shared_size},
                                        {"sketch", &attach::read_sketch}, {"sketch_face", &attach::read_sketch_face},
                                        {"sketch_projection", &attach::read_projection},
                                        {"repair", &attach::read_repair},
                                        {"sketch_shape", &sketch_views::read_shape},
                                        {"sketch_edit", &sketch_views::read_edit},
                                        {"sketch_state", &sketch_views::read_state},
                                        {"sketch_rules", &sketch_views::read_rules},
                                        {"sketch_fits", &sketch_views::read_fits},
                                        {"sketch_rule", &sketch_views::read_rule},
                                        {"sketch_clash", &sketch_views::read_clash},
                                        {"sketch_dimension", &sketch_views::read_dimension}})
            result.emplace(name, View{schema::definition(std::string("query:") + name), read});
        return result;
    }();
    return all;
}

} // namespace core
