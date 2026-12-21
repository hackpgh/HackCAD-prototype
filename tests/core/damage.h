// Shapes kept as text (kernel::shape_text()), damaged as a broken disk or a careful hand would, and what HackCAD does
// with a shape of a project once it is read. crash_child does the reading, so that a crash ends that program only.
#pragma once

#include "core/kernel/anatomy.h"
#include "core/kernel/kernel.h"
#include "core/kernel/motion.h"
#include "core/kernel/step.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <random>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace damage {

// The words of a text with the white space after each.
inline std::vector<std::string> words(std::string_view text) {
    constexpr std::string_view SPACE = " \n";
    std::vector<std::string> result;
    for (std::size_t at = 0; at < text.size();) {
        const auto end = text.find_first_not_of(SPACE, text.find_first_of(SPACE, at));
        result.emplace_back(text.substr(at, end == std::string_view::npos ? end : end - at));
        at = end == std::string_view::npos ? text.size() : end;
    }
    return result;
}

// A text with one to three changes, the same for the same number everywhere.
inline std::string changed(const std::string &text, unsigned number) {
    static constexpr std::array NUMBERS{"0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "-1", "25", "26", "100", "65536", "100000000",
                                        "2147483647", "-2147483648", "99999999999999999999", "0.5", "1e-300", "1e300", "-1e300", "1e999",
                                        "nan", "inf", "*", "+1", "-1", "+2", "Fa", "Ed", "x"};
    std::mt19937 random(number); // its numbers are the same with every library; those of a distribution are not
    const auto below = [&](std::size_t count) { return random() % count; };
    if (number % 50 == 0)
        return text.substr(0, below(text.size()));
    auto all = words(text);
    for (auto changes = 1 + below(3); changes > 0; --changes) {
        const auto at = below(all.size()), other = below(all.size());
        const auto beside = at + below(std::min<std::size_t>(40, all.size() - at));
        switch (below(6)) {
        case 0:
        case 1: all[at] = std::string(NUMBERS[below(NUMBERS.size())]) + all[at].back(); break;
        case 2: all[at] = all[other]; break;
        case 3: std::swap(all[at], all[beside]); break;
        case 4: all[at].clear(); break;
        default: all[at] += all[beside]; break;
        }
        if (all[at].empty())
            all[at] = " ";
    }
    std::string result;
    for (const auto &word : all)
        result += word;
    return result;
}

// Does with a shape what an open project does: it is copied to a place, measured, drawn and kept again.
inline void use(const kernel::Shape &shape) {
    const auto copy = kernel::placed(shape, kernel::mirrored({5, 0, 0}, {1, 0, 0}));
    if (!copy)
        return;
    (void)kernel::measure(copy->shape);
    (void)kernel::tessellate(copy->shape, 0.5, 20);
    (void)kernel::anatomy(copy->shape);
    (void)kernel::bores(copy->shape);
    (void)kernel::shape_text(copy->shape);
}

// Reads a text both ways; whether either took it.
inline bool read(const std::string &text) {
    const auto valid = kernel::shape_from_text(text);
    if (valid)
        use(*valid);
    const auto kept = kernel::kept_shape(text);
    if (kept)
        use(kept->shape);
    return valid || kept;
}

} // namespace damage
