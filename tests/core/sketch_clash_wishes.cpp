// All 440 wishes of tests/core/clash_wishes.h, one after the other (#177): a line for each, with how long it took and how
// often it solved, then the sum. Each is asked twice, as the window does: for the card with its first way out (`first`), then
// for all the ways, which are looked for beside the window (`ms`); the first way must be the first of all. Not run by ctest: it
// takes about 70 s on a recent Mac.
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
    std::vector<double> clashes, firsts, lists;
    std::size_t wrong = 0;
    double fitting = 0;
    std::size_t solves = 0, ways = 0, wishes_tried = 0;
    std::printf("sketch\twish\tfirst\tms\tsolves\tlargest\twish\toutcome\tways\n");
    for (int k = 0; k < wishes::SKETCHES; ++k) {
        if (only >= 0 && k != only)
            continue;
        const auto s = wishes::sketch(k);
        const auto all = wishes::all(s, k);
        for (int i = 0; i < wishes::EACH; ++i) {
            if (one >= 0 && i != one)
                continue;
            auto card = all[static_cast<std::size_t>(i)];
            card.looking.most = 1;
            const auto start = std::chrono::steady_clock::now();
            const auto shown = sketch::add_rule(s, card, millimetres);
            const auto first = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
            sketch::effort() = {};
            const auto from = std::chrono::steady_clock::now();
            const auto made = sketch::add_rule(s, all[static_cast<std::size_t>(i)], millimetres);
            const auto ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - from).count();
            const auto effort = sketch::effort();
            ++wishes_tried;
            solves += effort.solves;
            std::printf("%d\t%d\t%.1f\t%.1f\t%zu\t%zu\t%s\t", k, i, first, ms, effort.solves, effort.largest, wishes::text(all[static_cast<std::size_t>(i)]).c_str());
            if (const auto *clash = std::get_if<sketch::Clash>(&made)) {
                clashes.push_back(ms);
                firsts.push_back(first);
                lists.push_back(first + ms);
                ways += clash->ways.size();
                const auto *early = std::get_if<sketch::Clash>(&shown);
                if (!early || early->rules != clash->rules || early->why != clash->why || early->ways.size() != std::min<std::size_t>(clash->ways.size(), 1) ||
                    (!early->ways.empty() && early->ways[0].rules != clash->ways[0].rules) || (clash->ways.size() > 1 && !early->more)) {
                    ++wrong;
                    std::printf("NOT THE SAME FIRST WAY\t");
                }
                std::printf("clash %zu\t%zu\t", clash->rules.size(), clash->ways.size());
                for (const auto &way : clash->ways) {
                    for (std::size_t j = 0; j < way.rules.size(); ++j)
                        std::printf("%s%s", j ? "+" : "", way.rules[j].c_str());
                    std::printf(" ");
                }
            } else {
                if (!std::holds_alternative<sketch::Ruled>(shown)) {
                    ++wrong;
                    std::printf("NOT THE SAME\t");
                }
                fitting = std::max(fitting, ms);
                std::printf("fits");
            }
            std::printf("\n");
            std::fflush(stdout);
        }
    }
    const auto median = [](std::vector<double> all) {
        std::sort(all.begin(), all.end());
        return all.empty() ? 0.0 : all.size() % 2 ? all[all.size() / 2] : (all[all.size() / 2 - 1] + all[all.size() / 2]) / 2;
    };
    const auto worst = [](const std::vector<double> &all) { return all.empty() ? 0.0 : *std::max_element(all.begin(), all.end()); };
    std::printf("# the card with its first way: median %.0f ms, the slowest %.0f ms, over 0.5 s %td; all the ways after the clash: median %.0f ms, "
                "the slowest %.0f ms; %zu not the same\n",
                median(firsts), worst(firsts), std::count_if(firsts.begin(), firsts.end(), [](double one) { return one > 500; }), median(lists),
                worst(lists), wrong);
    std::sort(clashes.begin(), clashes.end(), std::greater<>());
    double sum = 0;
    for (const double ms : clashes)
        sum += ms;
    const auto over = [&](double ms) { return std::count_if(clashes.begin(), clashes.end(), [&](double one) { return one > ms; }); };
    std::printf("# %zu wishes, %zu clashes in %.0f ms with %zu ways out; over 0.5 s %td, over 1 s %td, over 3 s %td; the slowest %.0f ms; "
                "%zu solves; a fitting wish at most %.0f ms\n",
                wishes_tried, clashes.size(), sum, ways, over(500), over(1000), over(3000), clashes.empty() ? 0.0 : clashes.front(), solves, fitting);
    return wrong > 0 ? 1 : 0;
}
