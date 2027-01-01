#include "core/artwork/colour.h"

#include "core/artwork/numbers.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace core::artwork {

namespace {

const char *const SPACE = " \t\r\n";

/** The names of CSS Color 4, section 6.1. */
const std::map<std::string_view, unsigned> NAMES{
    {"aliceblue", 0xf0f8ff}, {"antiquewhite", 0xfaebd7}, {"aqua", 0x00ffff}, {"aquamarine", 0x7fffd4}, {"azure", 0xf0ffff}, {"beige", 0xf5f5dc}, {"bisque", 0xffe4c4}, {"black", 0x000000},
    {"blanchedalmond", 0xffebcd}, {"blue", 0x0000ff}, {"blueviolet", 0x8a2be2}, {"brown", 0xa52a2a}, {"burlywood", 0xdeb887}, {"cadetblue", 0x5f9ea0}, {"chartreuse", 0x7fff00}, {"chocolate", 0xd2691e},
    {"coral", 0xff7f50}, {"cornflowerblue", 0x6495ed}, {"cornsilk", 0xfff8dc}, {"crimson", 0xdc143c}, {"cyan", 0x00ffff}, {"darkblue", 0x00008b}, {"darkcyan", 0x008b8b}, {"darkgoldenrod", 0xb8860b},
    {"darkgray", 0xa9a9a9}, {"darkgreen", 0x006400}, {"darkgrey", 0xa9a9a9}, {"darkkhaki", 0xbdb76b}, {"darkmagenta", 0x8b008b}, {"darkolivegreen", 0x556b2f}, {"darkorange", 0xff8c00}, {"darkorchid", 0x9932cc},
    {"darkred", 0x8b0000}, {"darksalmon", 0xe9967a}, {"darkseagreen", 0x8fbc8f}, {"darkslateblue", 0x483d8b}, {"darkslategray", 0x2f4f4f}, {"darkslategrey", 0x2f4f4f}, {"darkturquoise", 0x00ced1}, {"darkviolet", 0x9400d3},
    {"deeppink", 0xff1493}, {"deepskyblue", 0x00bfff}, {"dimgray", 0x696969}, {"dimgrey", 0x696969}, {"dodgerblue", 0x1e90ff}, {"firebrick", 0xb22222}, {"floralwhite", 0xfffaf0}, {"forestgreen", 0x228b22},
    {"fuchsia", 0xff00ff}, {"gainsboro", 0xdcdcdc}, {"ghostwhite", 0xf8f8ff}, {"gold", 0xffd700}, {"goldenrod", 0xdaa520}, {"gray", 0x808080}, {"green", 0x008000}, {"greenyellow", 0xadff2f},
    {"grey", 0x808080}, {"honeydew", 0xf0fff0}, {"hotpink", 0xff69b4}, {"indianred", 0xcd5c5c}, {"indigo", 0x4b0082}, {"ivory", 0xfffff0}, {"khaki", 0xf0e68c}, {"lavender", 0xe6e6fa},
    {"lavenderblush", 0xfff0f5}, {"lawngreen", 0x7cfc00}, {"lemonchiffon", 0xfffacd}, {"lightblue", 0xadd8e6}, {"lightcoral", 0xf08080}, {"lightcyan", 0xe0ffff}, {"lightgoldenrodyellow", 0xfafad2}, {"lightgray", 0xd3d3d3},
    {"lightgreen", 0x90ee90}, {"lightgrey", 0xd3d3d3}, {"lightpink", 0xffb6c1}, {"lightsalmon", 0xffa07a}, {"lightseagreen", 0x20b2aa}, {"lightskyblue", 0x87cefa}, {"lightslategray", 0x778899}, {"lightslategrey", 0x778899},
    {"lightsteelblue", 0xb0c4de}, {"lightyellow", 0xffffe0}, {"lime", 0x00ff00}, {"limegreen", 0x32cd32}, {"linen", 0xfaf0e6}, {"magenta", 0xff00ff}, {"maroon", 0x800000}, {"mediumaquamarine", 0x66cdaa},
    {"mediumblue", 0x0000cd}, {"mediumorchid", 0xba55d3}, {"mediumpurple", 0x9370db}, {"mediumseagreen", 0x3cb371}, {"mediumslateblue", 0x7b68ee}, {"mediumspringgreen", 0x00fa9a}, {"mediumturquoise", 0x48d1cc}, {"mediumvioletred", 0xc71585},
    {"midnightblue", 0x191970}, {"mintcream", 0xf5fffa}, {"mistyrose", 0xffe4e1}, {"moccasin", 0xffe4b5}, {"navajowhite", 0xffdead}, {"navy", 0x000080}, {"oldlace", 0xfdf5e6}, {"olive", 0x808000},
    {"olivedrab", 0x6b8e23}, {"orange", 0xffa500}, {"orangered", 0xff4500}, {"orchid", 0xda70d6}, {"palegoldenrod", 0xeee8aa}, {"palegreen", 0x98fb98}, {"paleturquoise", 0xafeeee}, {"palevioletred", 0xdb7093},
    {"papayawhip", 0xffefd5}, {"peachpuff", 0xffdab9}, {"peru", 0xcd853f}, {"pink", 0xffc0cb}, {"plum", 0xdda0dd}, {"powderblue", 0xb0e0e6}, {"purple", 0x800080}, {"rebeccapurple", 0x663399},
    {"red", 0xff0000}, {"rosybrown", 0xbc8f8f}, {"royalblue", 0x4169e1}, {"saddlebrown", 0x8b4513}, {"salmon", 0xfa8072}, {"sandybrown", 0xf4a460}, {"seagreen", 0x2e8b57}, {"seashell", 0xfff5ee},
    {"sienna", 0xa0522d}, {"silver", 0xc0c0c0}, {"skyblue", 0x87ceeb}, {"slateblue", 0x6a5acd}, {"slategray", 0x708090}, {"slategrey", 0x708090}, {"snow", 0xfffafa}, {"springgreen", 0x00ff7f},
    {"steelblue", 0x4682b4}, {"tan", 0xd2b48c}, {"teal", 0x008080}, {"thistle", 0xd8bfd8}, {"tomato", 0xff6347}, {"turquoise", 0x40e0d0}, {"violet", 0xee82ee}, {"wheat", 0xf5deb3},
    {"white", 0xffffff}, {"whitesmoke", 0xf5f5f5}, {"yellow", 0xffff00}, {"yellowgreen", 0x9acd32}};

/** From three parts of 0 to 255. */
Colour mixed(double red, double green, double blue, double alpha) {
    const auto part = [](double value) { return static_cast<unsigned>(std::lround(std::clamp(value, 0.0, 255.0))); };
    return {part(red) << 16U | part(green) << 8U | part(blue), std::clamp(alpha, 0.0, 1.0)};
}

std::optional<Colour> from_digits(std::string_view digits) {
    const bool brief = digits.size() == 3 || digits.size() == 4;
    if (!brief && digits.size() != 6 && digits.size() != 8)
        return std::nullopt;
    std::array<double, 4> parts{0, 0, 0, 255};
    const std::size_t each = brief ? 1 : 2;
    for (std::size_t i = 0; i < digits.size(); i += each) {
        int value = 0;
        for (const char c : digits.substr(i, each)) {
            const int digit = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
            if (digit < 0)
                return std::nullopt;
            value = 16 * value + digit;
        }
        parts.at(i / each) = brief ? 17 * value : value;
    }
    return mixed(parts[0], parts[1], parts[2], parts[3] / 255);
}

/** The three or four numbers between the brackets, with commas or without. */
std::optional<Colour> from_numbers(std::string_view text, bool is_hsl) {
    std::vector<double> parts;
    while (true) {
        text.remove_prefix(std::min(text.find_first_not_of(" \t\r\n,/"), text.size()));
        if (text.empty())
            break;
        auto value = take_number(text);
        if (!value || parts.size() == 4)
            return std::nullopt;
        const bool percent = text.starts_with('%');
        if (percent)
            text.remove_prefix(1);
        else if (is_hsl && parts.empty() && text.starts_with("deg"))
            text.remove_prefix(3);
        if (!text.empty() && std::string_view(" \t\r\n,/").find(text.front()) == std::string_view::npos)
            return std::nullopt;
        if (percent)
            *value *= parts.size() == 3 || is_hsl ? 0.01 : 2.55;
        else if (is_hsl && (parts.size() == 1 || parts.size() == 2))
            *value *= 0.01;
        parts.push_back(*value);
    }
    if (parts.size() < 3)
        return std::nullopt;
    const double alpha = parts.size() == 4 ? parts[3] : 1;
    if (!is_hsl)
        return mixed(parts[0], parts[1], parts[2], alpha);
    const double strong = std::clamp(parts[1], 0.0, 1.0), light = std::clamp(parts[2], 0.0, 1.0);
    const auto part = [&](double from) { // as section 7.1 of CSS Color 4 works it out
        const double at = std::fmod(std::fmod(from + parts[0] / 30, 12) + 12, 12);
        return 255 * (light - strong * std::min(light, 1 - light) * std::max(-1.0, std::min({at - 3, 9 - at, 1.0})));
    };
    return mixed(part(0), part(8), part(4), alpha);
}

} // namespace

std::optional<Colour> colour_of(std::string_view text) {
    std::string lower(text);
    std::ranges::transform(lower, lower.begin(), [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c + 32) : c; });
    std::string_view rest = lower;
    if (const auto profile = rest.find("icc-color("); profile != std::string_view::npos) // the same colour once more, for printers
        rest = rest.substr(0, profile);
    rest.remove_prefix(std::min(rest.find_first_not_of(SPACE), rest.size()));
    rest = rest.substr(0, rest.find_last_not_of(SPACE) + 1);
    if (rest.starts_with('#'))
        return from_digits(rest.substr(1));
    if (rest == "transparent")
        return Colour{0, 0};
    if (const auto name = NAMES.find(rest); name != NAMES.end())
        return Colour{name->second, 1};
    const auto open = rest.find('(');
    if (open == std::string_view::npos || !rest.ends_with(')'))
        return std::nullopt;
    const auto kind = rest.substr(0, open), inside = rest.substr(open + 1, rest.size() - open - 2);
    const bool is_hsl = kind == "hsl" || kind == "hsla";
    return is_hsl || kind == "rgb" || kind == "rgba" ? from_numbers(inside, is_hsl) : std::nullopt;
}

std::string text_of(const Colour &colour) {
    std::string text = "#";
    for (int shift = 20; shift >= 0; shift -= 4)
        text += "0123456789abcdef"[colour.rgb >> static_cast<unsigned>(shift) & 15U];
    return text;
}

double alpha_of(std::string_view text) {
    text.remove_prefix(std::min(text.find_first_not_of(SPACE), text.size()));
    const auto value = take_number(text);
    return value ? std::clamp(*value / (text.starts_with('%') ? 100 : 1), 0.0, 1.0) : 1;
}

} // namespace core::artwork
