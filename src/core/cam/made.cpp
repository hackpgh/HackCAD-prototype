#include "core/cam/made.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace core::cam {
namespace {

/** A name of a face taken apart. */
Made made_by(const Steps &steps, std::string_view path) {
    Made made;
    int depth = 0;
    std::size_t from = 0;
    for (std::size_t i = 0; i <= path.size(); ++i) {
        const char c = i < path.size() ? path[i] : '/';
        depth += c == '(' ? 1 : c == ')' ? -1 : 0;
        if (c != '/' || depth)
            continue;
        const auto word = path.substr(from, i - from);
        if (const auto found = steps.find(word); found != steps.end())
            made.step = found->second;
        made.role = word;
        from = i + 1;
    }
    return made;
}

} // namespace

Steps steps_of(const Model &model) {
    Steps result;
    for (const auto &part : model.parts)
        for (const auto &step : part->features)
            result.emplace(step->id, step.get());
    return result;
}

Made maker(const Steps &steps, const attach::Body &body, std::uint32_t face) {
    for (const auto &path : body.index.faces().at(face - 1))
        if (auto made = made_by(steps, path); made.step)
            return made;
    return {};
}

// trace: R-CAM-031.C9
std::string uncut_reliefs(const Model &model, const std::string &id) {
    const auto body = attach::bodies_of(model)(id);
    if (!body)
        return {};
    const auto steps = steps_of(model);
    std::vector<std::string> names;
    for (std::uint32_t face = 1; face <= body->index.faces().size(); ++face)
        if (const auto made = maker(steps, *body, face); made.step && made.step->type == "carved_relief" && made.role == "carving" && std::ranges::find(names, made.step->name) == names.end())
            names.push_back(made.step->name);
    std::string all;
    for (const auto &name : names)
        all += (all.empty() ? "" : ", ") + name;
    return all.empty() ? all : all + (names.size() == 1 ? " stays" : " stay") + " uncut: HackCAD has no cuts for reliefs yet.";
}

std::string setting(const Feature &step, const char *name) {
    const auto found = step.params.find(name);
    const auto *word = found == step.params.end() ? nullptr : found->second.as<std::string>();
    return word ? *word : std::string();
}

} // namespace core::cam
