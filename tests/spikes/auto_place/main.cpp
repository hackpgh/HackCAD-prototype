// Runs the auto-placement spike by hand (R-ELEC-019); README.md says how.
#include "spikes/auto_place/picture.h"
#include "spikes/auto_place/report.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <format>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace {

using namespace auto_place;

void save_text(const std::filesystem::path &file, const std::string &text) { std::ofstream(file, std::ios::binary) << text; }

struct Try {
    Method method = Method::improved;
    Weights weights;
    std::size_t steps = STEPS;
    std::uint64_t seeds = 3;
};

// What was tried to choose the weights, in the order of the table: the start as it is and the sets of the first round, then those of the
// second round, which also varies the price of an overlap and the number of steps, with more seeds.
std::vector<Try> tries() {
    std::vector<Try> result{{.method = Method::as_is, .weights = {}}};
    for (const double crossing : {0.0, 5.0, 10.0, 20.0, 40.0})
        for (const double gap : {1.0, 2.5})
            for (const double role : {0.0, 0.5})
                result.push_back({.weights = {.crossing = crossing, .role = role, .gap = gap, .overlap = 100}, .steps = 60000});
    for (const std::size_t steps : {std::size_t(60000), std::size_t(240000)})
        for (const double overlap : {0.0, 20.0, 100.0})
            for (const double crossing : {0.0, 5.0, 20.0})
                for (const double gap : {1.0, 2.5})
                    result.push_back({.weights = {.crossing = crossing, .role = 0.5, .gap = gap, .overlap = overlap}, .steps = steps, .seeds = 10});
    return result;
}

// Adds up the runs on the practice boards. A placement with a fault cannot be built, so that its connections count as none.
void try_weights(const std::filesystem::path &out, std::size_t share, std::size_t shares) {
    std::vector<Board> boards;
    for (const auto number : PRACTICE)
        boards.push_back(made(number));
    std::string table, lines;
    const auto all = tries();
    for (std::size_t i = share; i < all.size(); i += shares) {
        const auto &[method, weights, steps, seeds] = all[i];
        std::size_t connections = 0, without = 0, sound = 0, built = 0, crossings = 0;
        double length = 0, longest = 0;
        for (const auto &board : boards)
            for (std::uint64_t seed = 1; seed <= seeds; ++seed) {
                const auto row = run(board, method, weights, seed, steps).row;
                const bool good = row.count.clashes + row.count.overlaps + row.count.outside == 0;
                lines += std::format("{:02},", i) + csv({row}).substr(csv({}).size());
                connections += row.connections;
                without += row.without;
                sound += good ? 1 : 0;
                built += good ? row.without : 0;
                crossings += row.count.crossings;
                length += row.count.length;
                longest = std::max(longest, row.seconds);
            }
        const auto runs = double(boards.size() * seeds);
        table += std::format("| {:02} | {} | {} | {} | {} | {} | {} | {} of {} | {:.1f} % | {:.1f} % | {:.1f} | {:.0f} | {:.2f} |\n", i, name_of(method), weights.crossing,
                             weights.gap, weights.role, weights.overlap, steps, sound, boards.size() * seeds, 100 * double(built) / double(connections),
                             100 * double(without) / double(connections), double(crossings) / runs, length / runs, longest);
        save_text(out / std::format("weights-{}.md", share), table);
        save_text(out / std::format("weights-{}.csv", share), lines);
    }
}

void run_boards(const std::filesystem::path &out, const std::vector<Board> &boards, const Weights &weights, bool pictures) {
    std::map<std::string, Run> best, worst;
    const auto rows = full_run(boards, weights, STEPS, [&](const Run &one) {
        std::cerr << csv({one.row}).substr(csv({}).size());
        const auto &name = one.row.board;
        if (!best.contains(name) || better(one.row, best.at(name).row))
            best.insert_or_assign(name, one);
        if (!worst.contains(name) || better(worst.at(name).row, one.row))
            worst.insert_or_assign(name, one);
    });
    save_text(out / "runs.csv", csv(rows));
    save_text(out / "runs-without-time.csv", csv(rows, false));
    auto text = summary(rows);
    for (std::size_t i = 0; pictures && i < boards.size(); ++i)
        for (const auto &[word, all] : {std::pair{"best", &best}, std::pair{"worst", &worst}}) {
            const auto &one = all->at(boards[i].name);
            save_text(out / std::format("auto-placement-{}-{}.svg", i == 0 ? "night-light" : "handheld", word), picture(boards[i], one));
            text += std::format("\n{} of {}: {}, seed {}\n", word, one.row.board, name_of(one.row.method), one.row.seed);
        }
    save_text(out / "summary.md", text);
}

} // namespace

int main(int count, char **words) {
    const std::vector<std::string> args(words + 1, words + count);
    try {
        if (args.size() == 4 && args[0] == "weights")
            try_weights(args[1], std::stoul(args[2]), std::stoul(args[3]));
        else if (args.size() == 2 && args[0] == "full")
            run_boards(args[1], {night_light(), handheld()}, {}, true);
        else if ((args.size() == 2 && args[0] == "check") || (args.size() == 3 && args[0] == "edges")) {
            Weights weights;
            if (args[0] == "edges")
                weights.role = std::stod(args[2]);
            auto boards = args[0] == "edges" ? std::vector{night_light(), handheld()} : std::vector{whole_handheld()};
            for (const auto number : CHECK)
                boards.push_back(made(number));
            run_boards(args[1], boards, weights, false);
        } else {
            std::cerr << "auto_place_spike full OUT | check OUT | edges OUT ROLE | weights OUT SHARE SHARES\n";
            return 2;
        }
    } catch (const std::exception &fault) {
        std::cerr << fault.what() << "\n";
        return 1;
    }
    return 0;
}
