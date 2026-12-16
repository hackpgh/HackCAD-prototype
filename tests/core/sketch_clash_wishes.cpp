// All 440 wishes of tests/core/clash_wishes.h, one after the other (#177): a line for each, with how long it took and how
// often it solved, then the sum. Not run by ctest: it takes about 45 s on a recent Mac.
//   sketch_clash_wishes            all sketches
//   sketch_clash_wishes 3          only sketch 3
//   sketch_clash_wishes 3 13       only its wish 13
#include "core/sketch/clash.h"
#include "core/sketch/fits.h"
#include "core/sketch/solver.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdio>
#include <functional>
#include <string>
#include <variant>
#include <vector>

#include "clash_wishes.h"

namespace {

std::string millimetres(double size) {
    std::array<char, 40> text{};
    std::snprintf(text.data(), text.size(), "%g mm", size);
    return text.data();
}

int number(const char *text) {
    int out = 0;
    for (; *text >= '0' && *text <= '9'; ++text)
        out = out * 10 + (*text - '0');
    return out;
}

} // namespace

int main(int argc, char **argv) {
    const int only = argc > 1 ? number(argv[1]) : -1, one = argc > 2 ? number(argv[2]) : -1;
    std::vector<double> clashes;
    double fitting = 0;
    std::size_t solves = 0, ways = 0, wishes_tried = 0;
    std::printf("sketch\twish\tms\tsolves\tlargest\twish\toutcome\tways\n");
    for (int k = 0; k < wishes::SKETCHES; ++k) {
        if (only >= 0 && k != only)
            continue;
        const auto s = wishes::sketch(k);
        const auto all = wishes::all(s, k);
        for (int i = 0; i < wishes::EACH; ++i) {
            if (one >= 0 && i != one)
                continue;
            sketch::effort() = {};
            const auto from = std::chrono::steady_clock::now();
            const auto made = sketch::add_rule(s, all[static_cast<std::size_t>(i)], millimetres);
            const auto ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - from).count();
            const auto effort = sketch::effort();
            ++wishes_tried;
            solves += effort.solves;
            std::printf("%d\t%d\t%.1f\t%zu\t%zu\t%s\t", k, i, ms, effort.solves, effort.largest, wishes::text(all[static_cast<std::size_t>(i)]).c_str());
            if (const auto *clash = std::get_if<sketch::Clash>(&made)) {
                clashes.push_back(ms);
                ways += clash->ways.size();
                std::printf("clash %zu\t%zu\t", clash->rules.size(), clash->ways.size());
                for (const auto &way : clash->ways) {
                    for (std::size_t j = 0; j < way.rules.size(); ++j)
                        std::printf("%s%s", j ? "+" : "", way.rules[j].c_str());
                    std::printf(" ");
                }
            } else {
                fitting = std::max(fitting, ms);
                std::printf("fits");
            }
            std::printf("\n");
            std::fflush(stdout);
        }
    }
    std::sort(clashes.begin(), clashes.end(), std::greater<>());
    double sum = 0;
    for (const double ms : clashes)
        sum += ms;
    const auto over = [&](double ms) { return std::count_if(clashes.begin(), clashes.end(), [&](double one) { return one > ms; }); };
    std::printf("# %zu wishes, %zu clashes in %.0f ms with %zu ways out; over 0.5 s %td, over 1 s %td, over 3 s %td; the slowest %.0f ms; "
                "%zu solves; a fitting wish at most %.0f ms\n",
                wishes_tried, clashes.size(), sum, ways, over(500), over(1000), over(3000), clashes.empty() ? 0.0 : clashes.front(), solves, fitting);
}
