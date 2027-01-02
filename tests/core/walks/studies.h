// The changes of motion studies in the random walk, after all others: a study needs no joint to be stored.
#pragma once

#include "walk.h"

#include "core/assembly/motion_study.h"

#include <cstddef>
#include <optional>
#include <string>

namespace walks {

inline std::optional<std::string> studies(const Step &step) {
    static constexpr std::size_t FIRST = 661;
    if (step.number < FIRST || step.number > FIRST + 2)
        return std::nullopt;
    const std::string last = step.model.studies.empty() ? "study-0" : step.model.studies.back()->id;
    if (step.number == FIRST)
        return commands::make("add_study", R"({"kind":"travel"})");
    return step.number == FIRST + 1 ? commands::make("edit_study", R"({"study":")" + last + R"(","name":"Ends","references":false})")
                                    : commands::make("delete_studies", R"({"studies":[")" + last + R"("]})");
}

} // namespace walks
