#include "core/sketch/standing.h"

#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

namespace sketch {
namespace {

constexpr std::size_t NAMED = 3; // R-SKT-021 C4

} // namespace

std::string word_of(Quantity what, const Words &words) {
    const char *key = "position";
    switch (what) {
    case Quantity::width: key = "width"; break;
    case Quantity::height: key = "height"; break;
    case Quantity::length: key = "size.length"; break;
    case Quantity::diameter: key = "size.diameter"; break;
    case Quantity::radius: key = "size.radius"; break;
    case Quantity::angle: key = "size.angle"; break;
    case Quantity::position: break;
    case Quantity::horizontal_position: key = "position.horizontal"; break;
    case Quantity::vertical_position: key = "position.vertical"; break;
    }
    return fill(words, key, {});
}

std::string standing(const Report &report, const std::vector<Figure> &figures, const Names &names, const Words &words) {
    if (report.analysis.state == State::conflict)
        return fill(words, "disagree", {});
    const auto &missing = report.missing;
    if (figures.empty() || !report.analysis.reason.empty())
        return {};
    if (missing.empty())
        return fill(words, "defined", {});
    std::string said;
    for (std::size_t i = 0; i < missing.size() && i < NAMED; ++i) {
        const auto &one = missing[i];
        const auto &figure = figures[one.figure];
        auto word = word_of(one.what, words);
        const bool twice = std::count_if(missing.begin(), missing.end(), [&](const Missing &other) { return other.what == one.what; }) > 1;
        if (figures.size() > 1 || twice) {
            const bool whole = one.entity.empty() || figure.form == Figure::Form::single;
            const auto item = figures.size() == 1 && one.entity.empty() ? std::string() : whole ? figure.name : names.of(one.entity);
            if (!item.empty())
                word = fill(words, "of_item", {{"a", item}, {"b", word}});
        }
        said = i == 0 ? word : fill(words, "comma", {{"a", said}, {"b", word}});
    }
    if (missing.size() > NAMED)
        said = fill(words, "more", {{"a", said}, {"n", std::to_string(missing.size() - NAMED)}});
    return missing.size() == 1 ? fill(words, "free.one", {{"a", said}}) : fill(words, "free.many", {{"n", std::to_string(missing.size())}, {"a", said}});
}

} // namespace sketch
