/**
 * @file
 * Names in words.
 */
#include "core/naming/words.h"

#include "core/naming/names.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstddef>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace naming {
namespace {

/** What the last part of a name means. */
constexpr std::array<std::pair<std::string_view, std::string_view>, 18> ROLES{{
    {"start", "Bottom face"}, {"end", "Top face"}, {"top", "Top face"}, {"side", "Side"}, {"round", "Rounded edge"},
    {"bevel", "Bevelled edge"}, {"corner", "Rounded corner"}, {"inner", "Inner face"}, {"rim", "Rim"}, {"rib", "Rib"},
    {"bore", "Wall of the hole"}, {"head", "Head of the hole"}, {"bottom", "Bottom of the hole"}, {"cone", "Tip of the hole"},
    {"cut", "Cut face"}, {"flank", "Side of the thread"}, {"crest", "Crest of the thread"}, {"root", "Root of the thread"},
}};

std::string capital(std::string text) {
    if (!text.empty())
        text[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(text[0])));
    return text;
}

/** The parts of a path between the slashes outside brackets. */
std::vector<std::string> steps_of(std::string_view path) {
    std::vector<std::string> parts(1);
    int depth = 0;
    for (const char c : path) {
        depth += c == '(' ? 1 : c == ')' ? -1 : 0;
        if (c == '/' && depth == 0)
            parts.emplace_back();
        else
            parts.back() += c;
    }
    return parts;
}

/** The number at the end of an ID such as `line-3`; empty when there is none. */
std::string number_in(std::string_view id) {
    const auto dash = id.rfind('-');
    if (dash == std::string_view::npos || dash + 1 == id.size() || id.find('(') != std::string_view::npos)
        return "";
    const auto number = id.substr(dash + 1);
    return std::all_of(number.begin(), number.end(), [](unsigned char c) { return std::isdigit(c) != 0; }) ? std::string(number) : "";
}

std::string face(std::string_view path) {
    if (is_weak(path))
        return "Face without a name";
    const auto parts = steps_of(path);
    const auto &role = parts.back();
    const auto known = std::find_if(ROLES.begin(), ROLES.end(), [&](const auto &one) { return one.first == role; });
    auto text = known == ROLES.end() ? capital(role) : std::string(known->second);
    // Only a side is one of several as a rule; what it was drawn with tells it from the others.
    if (role == "side" && parts.size() > 1)
        if (const auto number = number_in(parts[parts.size() - 2]); !number.empty())
            text += " " + number;
    // The copy of a pattern stands behind the step that copied: pattern-9/2,1/extrude-7/line-3/side.
    if (parts.size() > 3 && parts[1].find(',') != std::string::npos)
        text += " of copy " + parts[1];
    return text;
}

} // namespace

std::string words(kernel::Part part, std::string_view path) {
    if (part == kernel::Part::face)
        return face(path);
    std::vector<std::string> faces;
    for (const auto &one : split(path))
        faces.push_back(face(one));
    // People say where a side ends at the top, not where the top ends at a side.
    std::stable_partition(faces.begin(), faces.end(), [](const auto &text) { return !text.starts_with("Side"); });
    std::string text = part == kernel::Part::edge ? "Edge between " : "Corner of ";
    for (std::size_t i = 0; i < faces.size(); ++i)
        text += (i == 0 ? "" : i + 1 == faces.size() ? " and " : ", ") + faces[i];
    return text;
}

std::string words_for_step(std::string_view id) {
    auto text = capital(std::string(id));
    std::replace(text.begin(), text.end(), '-', ' ');
    return text;
}

} // namespace naming
