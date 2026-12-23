/**
 * @file
 * The views of the table of variants: `variants` for the Variants tab (SCR-PARAM-03), `batch_files` for the names of a batch export
 * (DLG-PARAM-04), and `variant_shapes`, which builds every variant apart from the window (R-PRM-015 C5).
 */
#include "core/params/variants.h"

#include "core/eval/evaluator.h"
#include "core/eval/key.h"
#include "core/eval/plan.h"
#include "core/history/stoppable.h"
#include "core/params/edits.h"
#include "core/params/expression.h"
#include "core/params/names.h"
#include "core/params/parameters.h"
#include "core/params/views.h"
#include "core/session.h"

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::params {
namespace {

json::Value ids_of(const std::vector<std::string> &ids) {
    json::Array result;
    for (const auto &id : ids)
        result.push_back({id});
    return {std::move(result)};
}

/** A parameter as a column or a candidate: ID, name, kind and the part it belongs to. */
json::Object column_of(const Model &model, const Parameter &parameter) {
    return {{"id", {parameter.id}},
            {"name", {parameter.name}},
            {"kind", {std::string(name_of(parameter.kind))}},
            {"group", {parameter.group}},
            {"part", {parameter.scope == PROJECT ? std::string() : Names(model).part_name(parameter.scope)}}};
}

/** The view `variants`: the columns, the parameters that can be ticked, the rows with their values, and the row on show. */
json::Value read_variants(const Session &session, const json::Value &) {
    const auto model = session.document().snapshot();
    const auto table = table_of(*model);
    const auto display = display_of(*model);
    json::Array columns, offered, rows;
    for (const auto &column : table.columns)
        columns.push_back({column_of(*model, *model->parameters[place(*model, column)])});
    for (const auto *parameter : candidates(*model)) {
        auto one = column_of(*model, *parameter);
        one.emplace("varied", json::Value{std::find(table.columns.begin(), table.columns.end(), parameter->id) != table.columns.end()});
        offered.push_back({std::move(one)});
    }
    for (const auto &row : table.rows) {
        const auto built = variant_model(*model, table, row);
        json::Array values;
        std::string problem;
        for (const auto &column : table.columns) {
            const auto &parameter = *built.parameters[place(built, column)];
            const auto formula = row.values.find(column);
            json::Object value{{"parameter", {column}}, {"formula", {formula == row.values.end() ? parameter.formula : formula->second}}};
            if (const auto *quantity = std::get_if<Quantity>(&parameter.value))
                value.emplace("shown", json::Value{show(*quantity, display).text});
            else if (problem.empty())
                problem = parameter.name + ": " + std::get<Problem>(parameter.value).reason;
            values.push_back({std::move(value)});
        }
        rows.push_back({json::Object{{"id", {row.id}},
                                     {"name", {row.name}},
                                     {"quantity", {static_cast<double>(row.quantity)}},
                                     {"values", {std::move(values)}},
                                     {"problem", {problem}}}});
    }
    const auto *current = current_row(*model, table);
    return {json::Object{{"columns", {std::move(columns)}},
                         {"candidates", {std::move(offered)}},
                         {"rows", {std::move(rows)}},
                         {"current", {current ? current->id : std::string()}},
                         {"parts", ids_of(varied_parts(*model, table))}}};
}

/** "A and B", "A, B and C". */
std::string together(const std::vector<std::string> &names) {
    std::string result;
    for (std::size_t i = 0; i < names.size(); ++i)
        result += (i == 0 ? "" : i + 1 == names.size() ? " and " : ", ") + names[i];
    return result;
}

/** The view `batch_files`: the name of each file, the parts that are not varied, and why the files cannot be written (R-PRM-016 C6). */
json::Value read_batch_files(const Session &session, const json::Value &args) {
    const auto model = session.document().snapshot();
    const auto table = table_of(*model);
    const auto varied = varied_parts(*model, table);
    json::Array files, others;
    std::vector<std::string> problems;
    std::vector<std::pair<std::string, std::string>> named; // file name, who has it
    const auto note = [&](const std::string &problem) {
        if (!problem.empty() && std::find(problems.begin(), problems.end(), problem) == problems.end())
            problems.push_back(problem);
    };
    const auto &pattern = text_of(args, "pattern");
    for (const auto &row : table.rows) {
        const auto built = variant_model(*model, table, row);
        const auto resolved = resolve_name(built, pattern, row.name);
        note(resolved.problem);
        named.emplace_back(resolved.name, row.name);
        files.push_back({json::Object{{"name", {resolved.name}}, {"variant", {row.id}}, {"who", {row.name}}}});
    }
    std::map<std::string, std::string> wanted; // part ID, pattern
    if (const auto *include = args.member("include"))
        for (const auto &one : *include->as<json::Array>())
            wanted.emplace(text_of(one, "part"), text_of(one, "pattern"));
    const Names names(*model);
    for (const auto &part : model->parts) {
        if (std::find(varied.begin(), varied.end(), part->id) != varied.end())
            continue;
        auto start = lower_name(part->name);
        std::replace(start.begin(), start.end(), ' ', '-');
        others.push_back({json::Object{{"part", {part->id}}, {"name", {part->name}}, {"pattern", {start}}}});
        const auto chosen = wanted.find(part->id);
        if (chosen == wanted.end())
            continue;
        const auto resolved = resolve_name(*model, chosen->second, {});
        note(resolved.problem);
        named.emplace_back(resolved.name, part->name);
        files.push_back({json::Object{{"name", {resolved.name}}, {"part", {part->id}}, {"who", {part->name}}}});
    }
    if (problems.empty()) { // equal names, in any capitals, as a folder on a Mac or on Windows has them
        std::map<std::string, std::vector<std::string>> by_name;
        std::vector<std::string> order;
        for (const auto &[name, who] : named) {
            auto &list = by_name[lower_name(name)];
            if (list.empty())
                order.push_back(lower_name(name));
            list.push_back(who);
        }
        for (const auto &name : order)
            if (by_name[name].size() > 1)
                note(together(by_name[name]) + " would overwrite each other");
    }
    if (table.rows.empty())
        note("There are no variants to export");
    std::string problem;
    for (const auto &one : problems)
        problem += (problem.empty() ? "" : "\n") + one;
    return {json::Object{{"files", {std::move(files)}}, {"others", {std::move(others)}}, {"parts", ids_of(varied)}, {"problem", {problem}}}};
}

/** The reason of the first step of a body that failed. */
std::string first_reason(const eval::BodyReport &body) {
    for (const auto &step : body.steps)
        if (step.failure)
            return step.failure->reason;
    return body.failed.empty() ? std::string() : "The step " + body.failed + " failed";
}

/** The view `variant_shapes` read apart: each variant built, through the shared cache, with the shapes of its varied parts. */
json::Value read_variant_shapes(const Model &model, const json::Value &args, const std::function<bool()> &stop) {
    const auto table = table_of(model);
    std::set<std::string> wanted;
    if (const auto *ids = args.member("variants"))
        for (const auto &id : *ids->as<json::Array>())
            wanted.insert(*id.as<std::string>());
    const auto varied = varied_parts(model, table);
    json::Array variants;
    for (const auto &row : table.rows) {
        if (!wanted.empty() && !wanted.contains(row.id))
            continue;
        if (stop && stop())
            return {};
        json::Object entry{{"id", {row.id}}, {"name", {row.name}}};
        json::Array bodies;
        std::string reason;
        bool rebuilt = false;
        if (auto problem = variant_problem(model, table, row))
            reason = *problem;
        else {
            std::atomic<bool> halt = false;
            const auto built = eval::evaluate(eval::plan_of(variant_model(model, table, row)), history::stoppable_how(halt, stop, false));
            if (!built || (stop && stop()))
                return {};
            rebuilt = built->evaluated > 0;
            for (const auto &body : built->bodies) {
                const bool shown = varied.empty() || std::find(varied.begin(), varied.end(), body.part) != varied.end();
                if (!shown || !body.merged_into.empty())
                    continue;
                if (!body.up_to_date && reason.empty())
                    reason = first_reason(body); // also of a body that has no shape at all
                if (!body.key)
                    continue;
                bodies.push_back({json::Object{{"body", {body.id}}, {"shape", {eval::text_of(*body.key)}}, {"failed", {!body.up_to_date}}}});
            }
        }
        entry.emplace("ok", json::Value{reason.empty()});
        entry.emplace("reason", json::Value{reason});
        entry.emplace("rebuilt", json::Value{rebuilt});
        entry.emplace("bodies", json::Value{std::move(bodies)});
        variants.push_back({std::move(entry)});
    }
    return {json::Object{{"variants", {std::move(variants)}}}};
}

json::Value read_variant_shapes_here(const Session &session, const json::Value &args) {
    return read_variant_shapes(*session.document().snapshot(), args, {});
}

} // namespace

std::vector<NamedView> variant_views() {
    return {{.name = "variants", .read = &read_variants, .needs_bodies = false},
            {.name = "batch_files", .read = &read_batch_files, .needs_bodies = false},
            {.name = "variant_shapes", .read = &read_variant_shapes_here, .needs_bodies = false}};
}

std::vector<ApartView> variant_apart_views() { return {{"variant_shapes", &read_variant_shapes}}; }

} // namespace core::params
