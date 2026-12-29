#include "core/cam/material.h"

#include "core/stock/library.h"

#include <algorithm>
#include <array>
#include <memory>
#include <string>
#include <string_view>
#include <utility>

namespace core::cam {
namespace {

/** What the stocks of the library call their material (data/stock), and what that is for a bit. */
constexpr std::array<std::pair<std::string_view, std::string_view>, 13> KNOWN{{{"plywood", "plywood"},
                                                                               {"mdf", "mdf"},
                                                                               {"softwood", "softwood"},
                                                                               {"cherry", "hardwood"},
                                                                               {"maple", "hardwood"},
                                                                               {"oak", "hardwood"},
                                                                               {"walnut", "hardwood"},
                                                                               {"hardwood", "hardwood"},
                                                                               {"aluminium", "aluminium"},
                                                                               {"aluminum", "aluminium"},
                                                                               {"brass", "brass"},
                                                                               {"steel", "steel"},
                                                                               {"stainless", "steel"}}};

const eval::Step *first_step(const eval::Plan &plan, const Job &job) {
    const auto *body = eval::body_in(plan, job.body);
    return body && !body->steps.empty() ? &body->steps.front() : nullptr;
}

const Source *stock_of(const Model &model, const eval::Plan &plan, const Job &job) {
    if (job.blank.item)
        return job.blank.item.get();
    if (const auto *step = first_step(plan, job); step && (step->type == "board" || step->references.contains("bought")))
        return nullptr; // the stock of the project is not what it is made of
    if (const auto *body = eval::body_in(plan, job.body))
        for (const auto &part : model.parts)
            if (part->id == body->part && part->stock)
                return part->stock.get();
    return model.stock.get();
}

} // namespace

std::string material_named(std::string_view name) {
    std::string lower(name);
    std::ranges::transform(lower, lower.begin(), [](char one) { return one >= 'A' && one <= 'Z' ? static_cast<char>(one - 'A' + 'a') : one; });
    for (const auto &[part, material] : KNOWN)
        if (lower.find(part) != std::string::npos)
            return std::string(material);
    return {};
}

Material material_of(const Model &model, const eval::Plan &plan, const Job &job) {
    Material result;
    if (const auto *stock = stock_of(model, plan, job)) {
        const auto entry = stock::entry_of(*stock);
        result = {.id = material_named(entry.material), .sheet = entry.form == "sheet", .stock = entry.name};
    }
    else if (const auto *step = first_step(plan, job); step && step->type == "board") // trace: R-CAM-007.C16
        result.id = "circuit_board";
    if (!job.material.empty())
        result = {.id = job.material, .sheet = result.sheet || job.material == "plywood" || job.material == "mdf"};
    return result;
}

} // namespace core::cam
