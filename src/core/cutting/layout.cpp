#include "core/cutting/layout.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

namespace core::cutting {
namespace {

Operation operation_of(const Flat &flat, const std::vector<Operation> &operations, std::size_t contour) {
    return contour < operations.size() ? operations[contour] : proposed(flat, contour);
}

} // namespace

Check check(const Flat &flat, const std::vector<Operation> &operations, double kerf) {
    Check result;
    std::vector<Operation> all;
    for (std::size_t i = 0; i < flat.contours.size(); ++i)
        all.push_back(operation_of(flat, operations, i));
    for (std::size_t i = 0; i < flat.contours.size(); ++i) {
        const auto &contour = flat.contours[i];
        const bool cut = all[i] == Operation::cut && (contour.role == Role::outline || contour.role == Role::hole);
        result.kerfed.push_back(cut ? kerfed(contour, kerf) : Kerfed{.contour = contour, .vanished = false, .crosses = false, .width = 0});
        if (all[i] == Operation::leave_out)
            continue;
        ++(contour.closed ? result.closed : result.open);
        if (result.kerfed.back().troubled())
            result.troubles.push_back({.contour = i, .vanished = result.kerfed.back().vanished, .width = result.kerfed.back().width});
    }
    for (const auto &gap : flat.gaps)
        if (all[gap.first] != Operation::leave_out && all[gap.second] != Operation::leave_out)
            result.gaps.push_back(gap);
    result.overlaps = overlaps(flat, all);
    return result;
}

Laid lay_out(const Flat &flat, const std::vector<Operation> &operations, const Check &checked) {
    Laid result;
    Box box;
    for (std::size_t i = 0; i < flat.contours.size(); ++i) {
        const auto operation = operation_of(flat, operations, i);
        if (operation == Operation::leave_out)
            continue;
        result.contours.push_back(checked.kerfed[i].contour);
        result.operations.push_back(operation);
        for (const auto &piece : result.contours.back().pieces)
            box.add(box_of(piece));
    }
    if (box.empty())
        return result;
    for (auto &contour : result.contours)
        for (auto &piece : contour.pieces)
            piece = moved(piece, Point{} - box.low);
    result.width = box.width();
    result.height = box.height();
    return result;
}

std::string decimal(double value) {
    if (std::abs(value) < 5e-7)
        return "0";
    std::array<char, 40> digits{};
    const auto end = std::to_chars(digits.data(), digits.data() + digits.size(), value, std::chars_format::fixed, 6).ptr;
    std::string text(digits.data(), end);
    text.erase(text.find_last_not_of('0') + 1);
    if (text.back() == '.')
        text.pop_back();
    return text;
}

} // namespace core::cutting
