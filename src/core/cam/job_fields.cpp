#include "core/cam/job_fields.h"

#include "core/cam/order.h"
#include "core/cam/proposals.h"
#include "core/cam/remaining.h"
#include "core/drawing/change_sheet.h"
#include "core/json_fields.h"
#include "core/project_commands.h"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::cam {

using drawing::field_in;
using drawing::text_in;
using project_commands::next_number;

Reach reach_in(const json::Value &args) {
    const auto *travel = args.member("travel");
    return travel ? Reach{.x = field_in<double>(*travel, "x"), .y = field_in<double>(*travel, "y")} : Reach{};
}

std::optional<Refusal> check_blank(const Model &model, const Job &job, const Reach &reach) {
    const auto placed = place(model, job.body, job.blank);
    if (!placed.problem.empty())
        return Refusal{placed.problem};
    if (const auto fit = fit_of(*placed.blank, reach, job.machine.name, model.units); fit.state == Fit::State::large)
        return Refusal{fit.text};
    if (auto problem = zero_problem(*placed.blank, job.zero))
        return Refusal{*std::move(problem)};
    return {};
}

void take_job(Job &job, const json::Value &args) {
    if (auto name = field_in<std::string>(args, "name"))
        job.name = *std::move(name);
    if (const auto *machine = args.member("machine"))
        job.machine = {.id = text_in(*machine, "id"), .name = text_in(*machine, "name")};
    if (auto body = field_in<std::string>(args, "body"))
        job.body = *std::move(body);
    if (const auto *blank = args.member("blank"))
        job.blank = blank_of(*blank);
    if (const auto *zero = args.member("zero"))
        job.zero = zero_of(*zero);
    if (auto material = field_in<std::string>(args, "material"))
        job.material = *std::move(material);
}

void take_holding(Setup &setup, const json::Value &args) {
    if (const auto *holding = args.member("workholding"))
        setup.holding = holding->as<std::monostate>() ? Workholding{} : workholding_of(*holding);
}

Setup new_setup(Model &model, const Job &job) { return {.id = "setup-" + next_number(model, "setup"), .name = setup_name(job.setups.size())}; }

void put_in_order(std::vector<Operation> &operations, Operation one) {
    const auto place = place_for(operations, one);
    operations.insert(operations.begin() + static_cast<std::ptrdiff_t>(place), std::move(one));
}

// trace: R-CAM-009.C1, R-CAM-009.C2
std::size_t take_from_model(const Model &before, Model &after, Job &job, std::size_t place, const std::function<bool(const Operation &)> &wanted) {
    const auto piece = workpiece_in(before, job, job.setups[place]);
    if (!piece)
        return 0;
    auto found = proposals(before, job, job.setups[place], *piece).operations;
    if (wanted)
        std::erase_if(found, [&](const Operation &one) { return !wanted(one); });
    for (auto &one : found) {
        one.id = "operation-" + next_number(after, "operation");
        put_in_order(job.setups[place].operations, std::move(one));
    }
    return found.size();
}

} // namespace core::cam
