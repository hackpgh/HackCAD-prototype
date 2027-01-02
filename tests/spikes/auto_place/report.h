// The table of the spike and what it says of the targets (R-ELEC-019 C3 to C6).
#pragma once

#include "spikes/auto_place/boards.h"
#include "spikes/auto_place/connect.h"
#include "spikes/auto_place/measure.h"
#include "spikes/auto_place/place.h"
#include "spikes/auto_place/walk.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace auto_place {

// C5, written down before the first run.
inline constexpr std::size_t SEEDS = 10, GOOD_SEEDS = 8, LEAST_WITHOUT = 9, MOST_JUMPERS = 1;
inline constexpr double MOST_SECONDS = 2;

struct Row {
    std::string board;
    Method method = Method::as_is;
    std::uint64_t seed = 0;
    Count count;
    std::size_t connections = 0, first = 0, without = 0, jumpers = 0, open = 0;
    std::size_t faults = 0; // Of the design check, and of the walk over the copper.
    double seconds = 0;     // Of the placement alone.
};

struct Run {
    Row row;
    Places places;
    core::Model model; // Connected.
};
Run run(const Board &board, Method method, const Weights &weights, std::uint64_t seed, std::size_t steps = STEPS);

// Every method with the seeds 1 to 10 on every board, in that order; `done` sees each run.
std::vector<Row> full_run(const std::vector<Board> &boards, const Weights &weights, std::size_t steps, const std::function<void(const Run &)> &done);

// One line for each row; the run time is the last column, and can be left out.
std::string csv(const std::vector<Row> &rows, bool times = true);

// Whether a placement is better than another: more connections without a jumper, then fewer crossings, then shorter airwires.
bool better(const Row &one, const Row &other);

struct Verdict {
    std::string board, target, value;
    Method method = Method::as_is;
    bool met = false;
};
// The targets of C5 from the rows alone; that of the connections is for the night light only.
std::vector<Verdict> verdicts(const std::vector<Row> &rows);

// Both as Markdown tables.
std::string summary(const std::vector<Row> &rows);

} // namespace auto_place
