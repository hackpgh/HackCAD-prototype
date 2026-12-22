/**
 * @file
 * How the views of the history evaluate a model apart from the rebuild (R-HIST-011, R-APP-017): without meshes, through the
 * shared cache, stopping as soon as `stop` says so.
 */
#pragma once

#include "core/eval/evaluator.h"
#include "core/naming/names.h"

#include <atomic>
#include <functional>
#include <string>
#include <utility>

namespace core::history {

/**
 * The way to evaluate that looks at `stop` after every step and sets `halt` when it says to stop. `steps` keeps the shape after
 * each step; `unkept` names a step whose result is not kept in the cache. `halt` and `stop` must outlive the evaluation.
 */
inline eval::How stoppable_how(std::atomic<bool> &halt, const std::function<bool()> &stop, bool steps, std::string unkept = {}) {
    return eval::How{.cache = eval::shared_cache(),
                     .types = eval::registry(),
                     .meshes = false,
                     .last_good = nullptr,
                     .stop = &halt,
                     .finished = [&halt, &stop](const eval::Body &, const eval::StepReport &) { halt = stop && stop(); },
                     .resolve = &naming::resolve,
                     .renew = false,
                     .steps = steps,
                     .unkept = std::move(unkept)};
}

} // namespace core::history
