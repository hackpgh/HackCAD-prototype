// What a benchmark program leaves for tools/benchmarks.py, which compares it with the same case of the version before
// (R-APP-909 C1, C2): `<build>/benchmarks/<case>.json`.
#pragma once

#include <filesystem>
#include <fstream>
#include <optional>
#include <string>

#include "../core/timing.h"

namespace bench {

/**
 * Writes the result of one case. `budget_ms` is the limit of the definition, on the computer it was measured on; the file
 * holds it multiplied by timing::slower(), so that a slower computer is held to the same measure. A case without a budget
 * is only compared with the version before.
 */
inline void record(const std::string &name, double median_ms, double p95_ms, std::optional<double> budget_ms = std::nullopt) {
    std::filesystem::create_directories(HACKCAD_BENCHMARK_FOLDER);
    std::ofstream file(std::filesystem::path(HACKCAD_BENCHMARK_FOLDER) / (name + ".json"));
    file << "{\"benchmark\": \"" << name << "\", \"median_ms\": " << median_ms << ", \"p95_ms\": " << p95_ms;
    if (budget_ms)
        file << ", \"budget_ms\": " << *budget_ms * timing::slower();
    file << "}\n";
}

} // namespace bench
