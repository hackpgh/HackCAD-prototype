#include "core/units.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>

namespace core {
namespace {

constexpr double INCH = 25.4;
constexpr double EXACT = 1e-9;  ///< Two lengths in mm that are closer than this count as the same.
constexpr double LONGEST = 1e6; ///< In mm, as `length` in hc_schema.json.

constexpr std::pair<Units, std::string_view> NAMES[] = {
    {Units::mm, "mm"}, {Units::inch_fractions, "in_fractions"}, {Units::inch_decimals, "in_decimals"}};

/** Rounds to a whole number, halves away from zero; also halves that a computer cannot store exactly, such as 1.005. */
double nearest(double value) { return std::floor(value + 0.5 + 1e-6); }

/** A whole number as text, without a minus sign. */
std::string digits(double whole) { return std::to_string(static_cast<unsigned long long>(whole)); }

/** A length of at least 0 with a number of places after a decimal point. */
ShownLength decimals(double length, double unit, int places, bool trim) {
    const auto scale = std::pow(10.0, places);
    const auto steps = nearest(length / unit * scale);
    const auto whole = std::floor(steps / scale);
    auto part = digits(steps - whole * scale);
    part.insert(0, static_cast<std::size_t>(places) - std::min(part.size(), static_cast<std::size_t>(places)), '0');
    if (trim)
        part.erase(part.find_last_not_of('0') + 1);
    return {digits(whole) + (part.empty() ? "" : "." + part), std::abs(steps * unit / scale - length) > EXACT};
}

/** A length of at least 0 as an inch fraction in lowest terms. */
ShownLength fraction(double length) {
    constexpr int PARTS = 32;
    const auto steps = nearest(length / INCH * PARTS);
    const auto whole = std::floor(steps / PARTS);
    auto above = static_cast<int>(steps - whole * PARTS), below = PARTS;
    while (above && above % 2 == 0) {
        above /= 2;
        below /= 2;
    }
    auto text = whole || !above ? digits(whole) : "";
    if (above)
        text += (text.empty() ? "" : " ") + std::to_string(above) + "/" + std::to_string(below);
    return {std::move(text), std::abs(steps * INCH / PARTS - length) > EXACT};
}

/** Shows a length of any sign with a function for those of at least 0. */
template <typename Show> ShownLength signed_length(double length, Show show) {
    if (!(std::abs(length) <= 1e12)) // also what is no number; nothing in a document is
        return {"?", true};
    auto shown = show(std::abs(length));
    if (length < 0 && shown.text.find_first_of("123456789") != std::string::npos)
        shown.text.insert(0, "-");
    return shown;
}

/** Whether a byte is an ASCII digit. */
bool is_digit(char c) { return c >= '0' && c <= '9'; }

/** The same text with what keyboards and web pages put in the place of simple characters. */
std::string simple(std::string_view text) {
    static constexpr std::pair<std::string_view, char> OTHERS[] = {
        {"\xC2\xA0", ' '},       {"\xE2\x80\xAF", ' '},                            // spaces that do not break
        {"\xE2\x80\x9D", '"'},   {"\xE2\x80\xB3", '"'},                            // a curly quote, double prime
        {"\xE2\x80\x99", '\''},  {"\xE2\x80\xB2", '\''}, {"\xE2\x88\x92", '-'}}; // the same for feet, a minus sign
    std::string result;
    while (!text.empty()) {
        const auto found = std::find_if(std::begin(OTHERS), std::end(OTHERS),
                                        [&](const auto &other) { return text.starts_with(other.first); });
        const bool space = text.front() == '\t' || text.front() == '\n' || text.front() == '\r';
        result += found != std::end(OTHERS) ? found->second : space ? ' ' : text.front();
        text.remove_prefix(found != std::end(OTHERS) ? found->first.size() : 1);
    }
    return result;
}

/** Takes one length apart, from the left. */
class Reader {
  public:
    explicit Reader(std::string_view text) : rest_(text) {}

    /** Reads all of it. */
    std::variant<double, NotALength> read(Units units) {
        skip_spaces();
        if (rest_.empty())
            return NotALength{"There is nothing typed."};
        if (rest_.front() == '=' || rest_.front() == '(')
            return expression();
        const bool negative = rest_.front() == '-';
        if (negative || rest_.front() == '+') {
            rest_.remove_prefix(1);
            skip_spaces();
        }
        if (auto problem = number())
            return std::move(*problem);
        skip_spaces();
        if (is_operator())
            return expression();
        // What a length in this unit is multiplied with and divided by to give mm, as whole numbers, so that the result is
        // the closest number there is to the true one.
        auto factor = units == Units::mm ? std::pair{1.0, 1.0} : std::pair{254.0, 10.0};
        if (!rest_.empty()) {
            const auto word = unit();
            if (word == "mm")
                factor = {1, 1};
            else if (word == "cm")
                factor = {10, 1};
            else if (word == "m")
                factor = {1000, 1};
            else if (word == "in" || word == "\"")
                factor = {254, 10};
            else if (word == "ft" || word == "'")
                factor = {3048, 10};
            else
                return is_digit(rest_.front())
                           ? NotALength{"`" + next_word() + "` can't be read."}
                           : NotALength{"`" + next_word() + "` is not a unit. Use mm, cm, m, in, \", ft or '."};
            rest_.remove_prefix(word.size());
            skip_spaces();
            if (is_operator())
                return expression();
            if (!rest_.empty())
                return NotALength{"`" + next_word() + "` can't be read."};
        }
        const auto length = above_ * factor.first / (below_ * factor.second);
        if (!(length <= LONGEST))
            return NotALength{"`" + trimmed(whole_) + "` is longer than 1 km."};
        return negative ? -length : length;
    }

  private:
    /** Reads a number, a fraction or a mixed number into above_ and below_. */
    std::optional<NotALength> number() {
        const auto first = take([](char c) { return is_digit(c) || c == '.' || c == ','; });
        const auto signs = std::count_if(first.begin(), first.end(), [](char c) { return !is_digit(c); });
        if (first.empty() || (signs == 1 && first.size() == 1))
            return NotALength{"`" + std::string(first) + next_word() + "` can't be read."};
        if (signs > 1)
            return NotALength{"`" + std::string(first) + "` can't be read. Use one decimal point or comma."};
        const auto sign = first.find_first_of(".,");
        above_ = value(first.substr(0, sign));
        if (sign != std::string_view::npos) {
            for (const char c : first.substr(sign + 1)) {
                if (below_ >= 1e15) // more places than a number can have
                    break;
                above_ = above_ * 10 + (c - '0');
                below_ *= 10;
            }
            return {};
        }
        // `1 3/8` or `1-3/8`, but not `1 - 3/8`
        auto after = rest_;
        while (!after.empty() && after.front() == ' ')
            after.remove_prefix(1);
        if (after.size() == rest_.size() && after.starts_with('-'))
            after.remove_prefix(1);
        if (after.size() < rest_.size()) {
            const auto there = rest_;
            rest_ = after;
            const auto upper = take(is_digit);
            if (!upper.empty() && rest_.size() > 1 && rest_.front() == '/' && is_digit(rest_[1]))
                return divide(upper, above_);
            rest_ = there;
        } else if (rest_.size() > 1 && rest_.front() == '/' && is_digit(rest_[1])) {
            return divide(first, 0);
        }
        return {};
    }

    /** Reads the lower part of a fraction, and adds the whole number before it. */
    std::optional<NotALength> divide(std::string_view upper, double whole) {
        rest_.remove_prefix(1);
        const auto lower = take(is_digit);
        below_ = value(lower);
        if (!below_)
            return NotALength{"`" + std::string(upper) + "/" + std::string(lower) + "` divides by zero."};
        above_ = whole * below_ + value(upper);
        return {};
    }

    /** The number that digits make. */
    static double value(std::string_view digits) {
        double result = 0;
        for (const char c : digits)
            result = result * 10 + (c - '0');
        return result;
    }

    /** Takes characters away as long as they fit. */
    template <typename Fits> std::string_view take(Fits fits) {
        const auto end = std::find_if_not(rest_.begin(), rest_.end(), fits);
        const auto result = rest_.substr(0, static_cast<std::size_t>(end - rest_.begin()));
        rest_.remove_prefix(result.size());
        return result;
    }

    /** The unit that comes next, in small letters: letters, or one mark. */
    std::string unit() const {
        std::string result;
        for (const char c : rest_) {
            const bool mark = c == '"' || c == '\'';
            const char lowered = c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
            if (mark ? !result.empty() : lowered < 'a' || lowered > 'z')
                break;
            result += lowered;
            if (mark)
                break;
        }
        return result;
    }

    /** What comes next, up to a space. */
    std::string next_word() const { return std::string(rest_.substr(0, rest_.find(' '))); }

    /** A text without the spaces around it. */
    static std::string trimmed(std::string_view text) {
        const auto first = text.find_first_not_of(' ');
        return first == std::string_view::npos ? "" : std::string(text.substr(first, text.find_last_not_of(' ') - first + 1));
    }

    /** Whether a formula goes on here. */
    bool is_operator() const { return !rest_.empty() && std::string_view("+-*/()^").find(rest_.front()) != std::string_view::npos; }

    /** The answer to a formula. */
    NotALength expression() const { return {"`" + trimmed(whole_) + "` is an expression and not a single length.", true}; }

    /** Skips spaces. */
    void skip_spaces() { take([](char c) { return c == ' '; }); }

    std::string_view rest_, whole_ = rest_;
    double above_ = 0, below_ = 1; ///< The number, as a fraction of whole numbers.
};

} // namespace

std::string_view name_of(Units units) {
    return std::find_if(std::begin(NAMES), std::end(NAMES), [&](const auto &each) { return each.first == units; })->second;
}

std::optional<Units> units_named(std::string_view name) {
    for (const auto &[units, text] : NAMES)
        if (text == name)
            return units;
    return {};
}

ShownLength show_length(double length, const Display &display) {
    return signed_length(length, [&](double size) {
        if (display.units == Units::inch_fractions)
            return fraction(size);
        if (display.units == Units::inch_decimals)
            return decimals(size, INCH, 3, false);
        return decimals(size, 1, display.machining ? 3 : 2, true);
    });
}

std::string show_mm(double length) {
    auto text = show_length(length, {}).text;
    if (text.find('.') == std::string::npos)
        text += ".0";
    return text;
}

std::string show_in_other_units(double length, const Display &display) {
    const auto millimetres = signed_length(length, [](double size) { return decimals(size, 1, 6, true); });
    const auto about = [](const ShownLength &shown, const char *unit) { return (shown.rounded ? "\xE2\x89\x88 " : "") + shown.text + unit; };
    if (display.units != Units::mm)
        return about(millimetres, " mm");
    const auto inches = about(show_length(length, {display.machining ? Units::inch_decimals : Units::inch_fractions}), " in");
    return show_length(length, display).rounded ? about(millimetres, " mm") + " \xC2\xB7 " + inches : inches;
}

std::string show_area(double area, const Display &display) {
    const bool metric = display.units == Units::mm;
    auto text = signed_length(area, [&](double size) { return decimals(size, metric ? 1 : INCH * INCH, 2, true); }).text;
    const auto point = std::min(text.find('.'), text.size());
    for (auto place = static_cast<std::ptrdiff_t>(point) - 3; place > 0; place -= 3)
        text.insert(static_cast<std::size_t>(place), 1, ',');
    return text + (metric ? " mm\xC2\xB2" : " in\xC2\xB2");
}

std::string_view precision(const Display &display) {
    if (display.units == Units::inch_fractions)
        return "1/32";
    return display.units == Units::inch_decimals || display.machining ? "0.001" : "0.01";
}

std::variant<double, NotALength> read_length(std::string_view text, Units units) { return Reader(simple(text)).read(units); }

} // namespace core
