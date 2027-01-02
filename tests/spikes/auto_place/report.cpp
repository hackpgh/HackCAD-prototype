#include "spikes/auto_place/report.h"

#include "core/electronics/layout.h"
#include "core/electronics/rules.h"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <format>
#include <functional>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace auto_place {
namespace {

std::vector<std::string> boards_of(const std::vector<Row> &rows) {
    std::vector<std::string> result;
    for (const auto &row : rows)
        if (std::ranges::find(result, row.board) == result.end())
            result.push_back(row.board);
    return result;
}

std::vector<Row> rows_of(const std::vector<Row> &rows, const std::string &board, Method method) {
    std::vector<Row> result;
    std::ranges::copy_if(rows, std::back_inserter(result), [&](const Row &row) { return row.board == board && row.method == method; });
    return result;
}

// The least, the middle and the most of a value.
std::string spread(const std::vector<Row> &rows, const std::function<double(const Row &)> &value, int digits = 0) {
    std::vector<double> all;
    for (const auto &row : rows)
        all.push_back(value(row));
    std::ranges::sort(all);
    const double middle = (all[(all.size() - 1) / 2] + all[all.size() / 2]) / 2;
    return std::format("{:.{}f} / {:.{}f} / {:.{}f}", all.front(), digits, middle, middle == double(long(middle)) ? digits : std::max(digits, 1), all.back(), digits);
}

} // namespace

Run run(const Board &board, Method method, const Weights &weights, std::uint64_t seed, std::size_t steps) {
    const auto before = std::chrono::steady_clock::now();
    auto places = place(board.bench, method, weights, seed, steps);
    const std::chrono::duration<double> time = std::chrono::steady_clock::now() - before;
    auto made = connect(board.model, board.bench, places);
    const auto walked = walk(made.model, core::electronics::rules_of(made.model.layouts.back()->board).clearance);
    if (walked.joined + made.open != made.connections)
        throw std::runtime_error(std::format("{}: the copper joins {} connections, but {} of {} are said to be open", board.name, walked.joined, made.open, made.connections));
    Row row{.board = board.name, .method = method, .seed = seed, .count = count(board.bench, places), .connections = made.connections, .first = made.first,
            .without = made.without(), .jumpers = made.jumpers, .open = made.open, .faults = made.faults + walked.shorts + walked.close + walked.outside,
            .seconds = time.count()};
    return {.row = std::move(row), .places = std::move(places), .model = std::move(made.model)};
}

std::vector<Row> full_run(const std::vector<Board> &boards, const Weights &weights, std::size_t steps, const std::function<void(const Run &)> &done) {
    std::vector<Row> rows;
    for (const auto &board : boards)
        for (const auto method : METHODS)
            for (std::uint64_t seed = 1; seed <= SEEDS; ++seed) {
                const auto one = run(board, method, weights, seed, steps);
                done(one);
                rows.push_back(one.row);
            }
    return rows;
}

std::string csv(const std::vector<Row> &rows, bool times) {
    std::string result = "board,method,seed,airwire_mm,crossings,connections,first_pass,without_jumper,jumpers,open,overlaps,pad_clashes,outside,moved_fixed,faults,from_edge_mm";
    result += times ? ",seconds\n" : "\n";
    for (const auto &row : rows) {
        result += std::format("\"{}\",{},{},{:.6f},{},{},{},{},{},{},{},{},{},{},{},{:.1f}", row.board, name_of(row.method), row.seed, row.count.length, row.count.crossings,
                              row.connections, row.first, row.without, row.jumpers, row.open, row.count.overlaps, row.count.clashes, row.count.outside, row.count.moved, row.faults,
                              row.count.inside);
        result += times ? std::format(",{:.3f}\n", row.seconds) : "\n";
    }
    return result;
}

bool better(const Row &one, const Row &other) {
    return std::tuple(other.without, one.count.crossings, one.count.length) < std::tuple(one.without, other.count.crossings, other.count.length);
}

std::vector<Verdict> verdicts(const std::vector<Row> &rows) {
    std::vector<Verdict> result;
    for (const auto &board : boards_of(rows))
        for (const auto method : METHODS) {
            const auto own = rows_of(rows, board, method);
            if (own.empty())
                continue;
            const auto add = [&](const std::string &target, const std::string &value, bool met) {
                result.push_back({.board = board, .target = target, .value = value, .method = method, .met = met});
            };
            if (board == "night light") {
                const auto good = std::size_t(std::ranges::count_if(own, [](const Row &row) { return row.without >= LEAST_WITHOUT && row.jumpers <= MOST_JUMPERS; }));
                add(std::format("at least {} of 10 connections without a jumper and at most {} jumper, in {} of {} seeds", LEAST_WITHOUT, MOST_JUMPERS, GOOD_SEEDS, SEEDS),
                    std::format("{} of {} seeds", good, own.size()), good >= GOOD_SEEDS);
            }
            std::size_t overlaps = 0, moved = 0;
            double longest = 0;
            for (const auto &row : own) {
                overlaps += row.count.overlaps;
                moved += row.count.moved;
                longest = std::max(longest, row.seconds);
            }
            add("no overlapping parts", std::to_string(overlaps), overlaps == 0);
            add("no moved fixed parts", std::to_string(moved), moved == 0);
            add(std::format("at most {:.0f} s for a placement", MOST_SECONDS), std::format("longest {:.2f} s", longest), longest <= MOST_SECONDS);
        }
    return result;
}

std::string summary(const std::vector<Row> &rows) {
    std::string result = "| Board | Method | Airwire, mm | Crossings | Made in the first pass | Made without a jumper | Jumpers | Left open | Too close pads | Faults | Switch or connector from the edge, mm |\n"
                         "|---|---|---|---|---|---|---|---|---|---|---|\n";
    for (const auto &board : boards_of(rows))
        for (const auto method : METHODS) {
            const auto own = rows_of(rows, board, method);
            if (own.empty())
                continue;
            const auto of = [&](auto value) { return spread(own, [&](const Row &row) { return double(value(row)); }); };
            result += std::format("| {} ({}) | {} | {} | {} | {} | {} | {} | {} | {} | {} | {} |\n", board, own.front().connections, name_of(method),
                                  of([](const Row &row) { return row.count.length; }), of([](const Row &row) { return row.count.crossings; }),
                                  of([](const Row &row) { return row.first; }), of([](const Row &row) { return row.without; }), of([](const Row &row) { return row.jumpers; }),
                                  of([](const Row &row) { return row.open; }), of([](const Row &row) { return row.count.clashes; }), of([](const Row &row) { return row.faults; }),
                                  of([](const Row &row) { return row.count.inside; }));
        }
    result += "\n| Board | Method | Target | Measured | Verdict |\n|---|---|---|---|---|\n";
    for (const auto &one : verdicts(rows))
        result += std::format("| {} | {} | {} | {} | {} |\n", one.board, name_of(one.method), one.target, one.value, one.met ? "met" : "**not met**");
    return result;
}

} // namespace auto_place
