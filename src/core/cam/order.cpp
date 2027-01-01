#include "core/cam/order.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <iterator>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace core::cam {
namespace {

constexpr int PINS = 0, OPENING = 3, OUTLINE = 9;
/** What is not here, an engraving for one, comes just before the outline. */
constexpr int OTHERS = 6;
constexpr std::array<std::pair<std::string_view, int>, 11> RANKS{{{"pin_holes", PINS},
                                                                  {"face", 1},
                                                                  {"pocket", 2},
                                                                  {"isolation", 3},
                                                                  {"drill", 4},
                                                                  {"peck_drill", 4},
                                                                  {"spot", 4},
                                                                  {"bore", 4},
                                                                  {"tap", 4},
                                                                  {"countersink", 5},
                                                                  {"outline", OUTLINE}}};

} // namespace

int rank_of(const Operation &operation) {
    if (operation.type == "contour") {
        const auto side = operation.settings.find("side");
        const auto *word = side == operation.settings.end() ? nullptr : side->second.as<std::string>();
        if (!word || *word != "inside")
            return OUTLINE;
        // What is held by tabs is cut when the holes are drilled: until then the blank holds the rest better (R-CAM-036 C5).
        const auto tabs = operation.settings.find("tabs");
        return tabs == operation.settings.end() || !tabs->second.as<json::Object>() ? OPENING : OTHERS;
    }
    const auto found = std::ranges::find(RANKS, operation.type, &std::pair<std::string_view, int>::first);
    return found == RANKS.end() ? OTHERS : found->second;
}

bool is_outline(const Operation &operation) { return rank_of(operation) == OUTLINE; }

std::size_t place_for(const std::vector<Operation> &operations, const Operation &one) {
    const int rank = rank_of(one);
    const auto before = std::find_if(operations.rbegin(), operations.rend(), [&](const Operation &other) { return rank_of(other) <= rank; });
    return static_cast<std::size_t>(operations.rend() - before);
}

// trace: R-CAM-009.C3
std::string order_problem(const std::vector<Operation> &operations, std::size_t place) {
    const int own = rank_of(operations.at(place));
    const auto here = operations.begin() + static_cast<std::ptrdiff_t>(place);
    const auto before = [&](int rank) { return std::any_of(operations.begin(), here, [&](const Operation &one) { return rank_of(one) == rank; }); };
    const auto after = [&](int rank) { return std::any_of(std::next(here), operations.end(), [&](const Operation &one) { return rank_of(one) == rank; }); };
    const auto others_after = std::any_of(std::next(here), operations.end(), [](const Operation &one) { return rank_of(one) != OUTLINE; });
    const auto others_before = std::any_of(operations.begin(), here, [](const Operation &one) { return rank_of(one) != PINS; });
    if (own == OUTLINE ? others_after : before(OUTLINE))
        return "The outline is cut last, while the blank still holds the part.";
    if (own == PINS ? others_before : after(PINS))
        return "Nothing can be cut before the pin holes. They hold the blank in place.";
    return {};
}

} // namespace core::cam
