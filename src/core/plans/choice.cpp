#include "core/plans/choice.h"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace plans {
namespace {

std::vector<std::string> texts(const json::Object &kept, std::string_view name) {
    std::vector<std::string> result;
    if (const auto found = kept.find(name); found != kept.end())
        for (const auto &one : *found->second.as<json::Array>())
            result.push_back(*one.as<std::string>());
    return result;
}

/** Whether a key means a sheet: that of any of its equal parts does. */
bool means(const std::string &key, const Sheet &sheet) {
    if (sheet.bodies.empty())
        return key == sheet.kind;
    return key.starts_with(sheet.kind + ":") && std::ranges::find(sheet.bodies, key.substr(sheet.kind.size() + 1)) != sheet.bodies.end();
}

} // namespace

Choice choice_of(const core::Model &model) {
    Choice choice;
    if (!model.plan_set)
        return choice;
    if (const auto paper = model.plan_set->find("paper"); paper != model.plan_set->end())
        choice.paper = *paper->second.as<std::string>();
    choice.order = texts(*model.plan_set, "order");
    choice.left_out = texts(*model.plan_set, "leftOut");
    return choice;
}

void arrange(std::vector<Sheet> &sheets, const Choice &choice) {
    for (auto &sheet : sheets)
        sheet.chosen = std::ranges::none_of(choice.left_out, [&](const auto &key) { return means(key, sheet); });
    std::vector<std::string> usual; // the keys in the order of C1
    for (const auto &sheet : sheets)
        usual.push_back(sheet.key());
    std::vector<Sheet> result;
    for (const auto &key : choice.order) {
        const auto found = std::ranges::find_if(sheets, [&](const Sheet &sheet) { return means(key, sheet); });
        if (found == sheets.end())
            continue;
        result.push_back(std::move(*found));
        sheets.erase(found);
    }
    for (auto &sheet : sheets) {
        auto after = result.begin();
        for (auto before = std::ranges::find(usual, sheet.key()); before != usual.begin();) {
            const auto found = std::ranges::find(result, *--before, &Sheet::key);
            if (found == result.end())
                continue;
            after = found + 1;
            break;
        }
        result.insert(after, std::move(sheet));
    }
    sheets = std::move(result);
}

std::variant<core::Applied, core::Refusal> set_plan_set(const core::Model &before, const json::Value &args) {
    const auto kept = before.plan_set ? *before.plan_set : json::Object{};
    auto wanted = kept;
    for (const auto &[name, value] : *args.as<json::Object>())
        wanted.insert_or_assign(name, value);
    if (json::write({wanted}) == json::write({kept}))
        return core::Refusal{"The plan set is like that already."};
    core::Applied result{before, "Plan set"};
    result.model.plan_set = std::make_shared<const json::Object>(std::move(wanted));
    return result;
}

} // namespace plans
