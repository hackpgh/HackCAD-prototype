/**
 * @file
 * Ghosts through the C interface (R-FEAT-008): asked for with a command, computed beside the rebuild, taken once.
 */
#include "hackcad/hc_api.h"

#include "core/context.h"
#include "core/eval/evaluator.h"
#include "core/eval/preview.h"
#include "core/hc_support.h"
#include "core/schema.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>

using hc_support::fail;
using hc_support::no_document;
using hc_support::OwnedMesh;
using hc_support::run;

namespace {

json::Value number(std::uint64_t value) { return {static_cast<double>(value)}; }

/** A ghost as hc_take_preview() describes it. */
json::Value describe(const eval::Ghost &ghost) {
    json::Object result{{"schema", number(static_cast<std::uint64_t>(schema::version()))},
                        {"number", number(ghost.number)},
                        {"feature", json::Value{ghost.step}},
                        {"body", json::Value{ghost.body}},
                        {"state", json::Value{std::string(ghost.failure ? "failed" : "built")}},
                        {"removes", json::Value{ghost.removes}},
                        {"evaluated", number(ghost.evaluated)},
                        {"milliseconds", number(static_cast<std::uint64_t>(ghost.time.count()))}};
    if (!ghost.check.empty())
        result.emplace("check", json::Value{ghost.check});
    if (const auto about = ghost.about.empty() ? std::nullopt : json::parse(ghost.about))
        if (const auto *marks = about->as<json::Object>()) // `artwork` or `inlay`
            result.insert(marks->begin(), marks->end());
    if (ghost.failure) {
        result.emplace("reason", json::Value{ghost.failure->reason});
        result.emplace("advice", json::Value{eval::advice(*ghost.failure)});
        if (ghost.failure->part != 0) // SCR-MODEL-07 S2, S3: the tool marks it
            result.emplace("element", number(ghost.failure->part));
    }
    return {std::move(result)};
}

} // namespace

void hc_support::preview_events(hc_context &context, json::Array &events) {
    auto ready = context.previewer.take();
    if (!ready)
        return;
    events.push_back(json::Value{json::Object{{"schema", number(static_cast<std::uint64_t>(schema::version()))},
                                              {"type", json::Value{std::string("preview_ready")}},
                                              {"number", number(ready->number)}}});
    context.ghost = std::move(ready);
}

hc_status hc_request_preview(hc_context *context, const char *command, uint64_t *number) {
    if (!context || !command)
        return fail(HC_BAD_ARGUMENT, "hc_request_preview needs a context and a command.");
    if (!context->session)
        return no_document();
    return run([&] {
        const auto &document = context->session->document();
        const auto after = document.preview(command);
        if (const auto *refusal = std::get_if<core::Refusal>(&after))
            return fail(HC_BAD_COMMAND, refusal->reason.c_str());
        const auto &model = *std::get<std::shared_ptr<const core::Model>>(after);
        auto plan = eval::preview_plan(model, eval::changed_feature(*document.snapshot(), model));
        if (!plan)
            return fail(HC_NOTHING_TO_DO, "The command makes no step that has a shape.");
        const auto asked = context->previewer.request(std::move(*plan));
        context->ghost.reset(); // that of an older one is of no use now
        if (number)
            *number = asked;
        return HC_OK;
    });
}

hc_status hc_take_preview(hc_context *context, const char **result, const hc_mesh **mesh) {
    if (result)
        *result = nullptr;
    if (mesh)
        *mesh = nullptr;
    if (!context || !result || !mesh)
        return fail(HC_BAD_ARGUMENT, "hc_take_preview needs a context and places for the result and the mesh.");
    return run([&] {
        auto ghost = std::exchange(context->ghost, std::nullopt);
        if (!ghost)
            ghost = context->previewer.take();
        if (!ghost)
            return fail(HC_NOT_FOUND, "No preview is ready.");
        context->preview = json::write(describe(*ghost));
        *result = context->preview.c_str();
        if (ghost->mesh)
            *mesh = new OwnedMesh(*ghost->mesh);
        return HC_OK;
    });
}

hc_status hc_cancel_preview(hc_context *context) {
    if (!context)
        return fail(HC_BAD_ARGUMENT, "hc_cancel_preview needs a context.");
    return run([&] {
        context->previewer.cancel();
        context->ghost.reset();
        return HC_OK;
    });
}
