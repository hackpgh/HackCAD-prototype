/**
 * @file
 * Numbers in the text of drawing files, with a point whatever the language of the computer.
 */
#pragma once

#include <cmath>
#include <cstdint>
#include <optional>
#include <string_view>

namespace core::artwork {

/** Takes a number such as -1.5e3 from the start of a text; nothing, and the text as it was, when there is none. */
inline std::optional<double> take_number(std::string_view &text) {
    std::size_t at = 0;
    const auto is_digit = [&] { return at < text.size() && text[at] >= '0' && text[at] <= '9'; };
    const bool minus = !text.empty() && text[0] == '-';
    if (!text.empty() && (text[0] == '-' || text[0] == '+'))
        ++at;
    std::uint64_t digits = 0;
    int tens = 0;
    bool any = false;
    const auto take = [&](int each) {
        for (; is_digit(); ++at) {
            any = true;
            if (digits < 100'000'000'000'000'000U) {
                digits = digits * 10 + static_cast<std::uint64_t>(text[at] - '0');
                tens += each;
            } else
                tens += each + 1;
        }
    };
    take(0);
    if (at < text.size() && text[at] == '.') {
        ++at;
        take(-1);
    }
    if (!any)
        return std::nullopt;
    if (at < text.size() && (text[at] == 'e' || text[at] == 'E')) {
        const auto before = at++;
        const bool down = at < text.size() && text[at] == '-';
        if (at < text.size() && (text[at] == '-' || text[at] == '+'))
            ++at;
        if (is_digit()) {
            int power = 0;
            for (; is_digit(); ++at)
                power = power < 1000 ? power * 10 + (text[at] - '0') : power;
            tens += down ? -power : power;
        } else
            at = before; // the e of a unit such as em
    }
    text.remove_prefix(at);
    const double size = std::pow(10.0, std::abs(tens));
    const double value = tens < 0 ? static_cast<double>(digits) / size : static_cast<double>(digits) * size;
    if (!std::isfinite(value))
        return std::nullopt;
    return minus ? -value : value;
}

/** The number a whole text is, with spaces round it. */
inline std::optional<double> whole_number(std::string_view text) {
    while (!text.empty() && (text.front() == ' ' || text.front() == '\t'))
        text.remove_prefix(1);
    const auto value = take_number(text);
    return value && text.find_first_not_of(" \t\r") == std::string_view::npos ? value : std::nullopt;
}

} // namespace core::artwork
