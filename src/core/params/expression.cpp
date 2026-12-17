#include "core/params/expression.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::params {
namespace {

constexpr double INCH = 25.4;

/**
 * The most brackets inside each other, and the most signs in a row. No real formula has so many; each bracket takes a
 * piece of the stack, which is small on some systems and threads.
 */
constexpr std::size_t DEEPEST = 100;

/** A formula as characters, with where each starts in the text, for positions that count characters. */
struct Characters {
    std::u32string text;            ///< Simplified: other spaces, minus signs and quotes become the plain ones.
    std::vector<std::size_t> bytes; ///< Where each character starts in the original; one more for the end.
    std::string_view original;
};

/** One character, with what keyboards and web pages put in the place of simple ones made simple. */
char32_t simple(char32_t c) {
    switch (c) {
    case U'\t': case U'\n': case U'\r': case 0xA0: case 0x202F: return U' ';
    case 0x2212: case 0x2013: return U'-';
    case 0x201D: case 0x2033: return U'"';
    case 0x2019: case 0x2032: return U'\'';
    case 0xD7: return U'*';
    case 0xF7: return U'/';
    default: return c;
    }
}

/** Decodes UTF-8; a byte that is not part of a character counts as one character of its own. */
Characters characters(std::string_view text) {
    Characters result{{}, {}, text};
    for (std::size_t i = 0; i < text.size();) {
        const auto byte = static_cast<unsigned char>(text[i]);
        const std::size_t length = byte < 0x80 ? 1 : (byte >> 5) == 6 ? 2 : (byte >> 4) == 14 ? 3 : (byte >> 3) == 30 ? 4 : 1;
        char32_t c = length == 1 ? byte : byte & (0x3F >> (length - 1));
        bool whole = i + length <= text.size();
        for (std::size_t k = 1; whole && k < length; ++k) {
            const auto next = static_cast<unsigned char>(text[i + k]);
            whole = (next & 0xC0) == 0x80;
            c = (c << 6) | (next & 0x3F);
        }
        result.bytes.push_back(i);
        result.text.push_back(whole ? simple(c) : byte);
        i += whole ? length : 1;
    }
    result.bytes.push_back(text.size());
    return result;
}

bool is_digit(char32_t c) { return c >= U'0' && c <= U'9'; }
bool is_letter(char32_t c) { return (c >= U'a' && c <= U'z') || (c >= U'A' && c <= U'Z'); }
bool is_name_part(char32_t c) { return is_letter(c) || is_digit(c) || c == U'_'; }
char32_t lowered(char32_t c) { return c >= U'A' && c <= U'Z' ? c - U'A' + U'a' : c; }

/** A unit after a number. */
struct Unit {
    std::u32string_view word;
    Kind kind;
    double millimetres; ///< Or degrees.
};
constexpr std::array<Unit, 10> UNITS{{{U"mm", Kind::length, 1},     {U"cm", Kind::length, 10},
                                      {U"m", Kind::length, 1000},   {U"in", Kind::length, INCH},
                                      {U"\"", Kind::length, INCH},  {U"ft", Kind::length, 12 * INCH},
                                      {U"'", Kind::length, 12 * INCH}, {U"mil", Kind::length, INCH / 1000},
                                      {U"deg", Kind::angle, 1},     {U"°", Kind::angle, 1}}};

enum class Type { number, name, op, end };

/** A piece of a formula. */
struct Token {
    Type type = Type::end;
    std::size_t first = 0, last = 0; ///< Characters [first, last), the unit included.
    double value = 0;
    const Unit *unit = nullptr; ///< Of a number; null for a plain one.
    char32_t op = 0;            ///< + - * / ( )
    std::u32string name = {};
};

/** The text before a character, without spaces around it and without a leading =. */
std::string before(const Characters &chars, std::size_t at) {
    std::string text(chars.original.substr(0, chars.bytes[at]));
    const auto first = text.find_first_not_of(" =");
    const auto last = text.find_last_not_of(' ');
    return first == std::string::npos ? "" : text.substr(first, last - first + 1);
}

/** The problem of a character that does not fit. */
Problem not_understood(const Characters &chars, std::size_t at) {
    const auto text = before(chars, at);
    return {text.empty() ? "I don't understand how this begins" : "I don't understand this after '" + text + "'", at + 1};
}

/** Whether all of a field is a number like `1-3/8`, maybe with a unit: then the - joins, and does not subtract. */
bool is_dashed_mixed(const std::u32string &text, std::size_t from) {
    auto i = from;
    const auto digits = [&] {
        const auto start = i;
        while (i < text.size() && is_digit(text[i]))
            ++i;
        return i > start;
    };
    if (!digits() || i >= text.size() || text[i++] != U'-' || !digits() || i >= text.size() || text[i++] != U'/' || !digits())
        return false;
    while (i < text.size() && text[i] == U' ')
        ++i;
    const auto rest = std::u32string_view(text).substr(i);
    return rest.empty() || std::any_of(UNITS.begin(), UNITS.end(), [&](const Unit &unit) {
        return rest.size() == unit.word.size() && std::equal(rest.begin(), rest.end(), unit.word.begin(),
                                                             [](char32_t a, char32_t b) { return lowered(a) == b; });
    });
}

/** Cuts a formula into tokens; a problem when a character fits nowhere. */
class Lexer {
  public:
    explicit Lexer(std::string_view formula) : chars_(characters(formula)) {
        auto &text = chars_.text;
        std::size_t i = 0;
        while (i < text.size() && text[i] == U' ')
            ++i;
        if (i < text.size() && text[i] == U'=')
            text[i] = U' ';
        while (i < text.size() && text[i] == U' ')
            ++i;
        if (is_dashed_mixed(text, i))
            *std::find(text.begin() + static_cast<std::ptrdiff_t>(i), text.end(), U'-') = U' ';
    }

    const Characters &chars() const { return chars_; }

    /** All tokens up to the end, or up to the first that cannot be read; then the problem. */
    std::pair<std::vector<Token>, std::optional<Problem>> tokens() {
        std::vector<Token> result;
        const auto &text = chars_.text;
        std::size_t i = 0;
        while (true) {
            while (i < text.size() && text[i] == U' ')
                ++i;
            if (i == text.size()) {
                result.push_back({Type::end, i, i});
                return {std::move(result), std::nullopt};
            }
            const auto c = text[i];
            Token token{Type::op, i, i + 1};
            if (is_digit(c) || (c == U'.' && i + 1 < text.size() && is_digit(text[i + 1]))) {
                if (auto problem = number(i, token))
                    return {std::move(result), problem};
            } else if (is_letter(c)) {
                token.type = Type::name;
                while (i < text.size() && is_name_part(text[i]))
                    token.name.push_back(text[i++]);
                if (i + 1 < text.size() && text[i] == U'.' && is_letter(text[i + 1])) { // `printer.slip` is one name
                    token.name.push_back(text[i++]);
                    while (i < text.size() && is_name_part(text[i]))
                        token.name.push_back(text[i++]);
                }
                token.last = i;
            } else if (std::u32string_view(U"+-*/()").find(c) != std::u32string_view::npos) {
                token.op = c;
                ++i;
            } else {
                return {std::move(result), not_understood(chars_, i)};
            }
            result.push_back(std::move(token));
        }
    }

  private:
    /** Whether a unit stands at i, after spaces. */
    bool unit_at(std::size_t i) const {
        const auto &text = chars_.text;
        while (i < text.size() && text[i] == U' ')
            ++i;
        return std::any_of(UNITS.begin(), UNITS.end(), [&](const Unit &unit) {
            const auto end = i + unit.word.size();
            return end <= text.size() && !(is_letter(unit.word[0]) && end < text.size() && is_name_part(text[end])) &&
                   std::equal(unit.word.begin(), unit.word.end(), text.begin() + static_cast<std::ptrdiff_t>(i),
                              [](char32_t a, char32_t b) { return a == lowered(b); });
        });
    }

    /** Reads a number from i: decimals, or a whole number with a fraction after a space, then a unit if there is one. */
    std::optional<Problem> number(std::size_t &i, Token &token) {
        const auto &text = chars_.text;
        token.type = Type::number;
        double whole = 0, below = 1;
        bool point = false;
        for (; i < text.size(); ++i) {
            if (is_digit(text[i])) {
                whole = whole * 10 + (text[i] - U'0');
                if (point)
                    below *= 10;
            } else if ((text[i] == U'.' || text[i] == U',') && !point && i + 1 < text.size() && is_digit(text[i + 1])) {
                point = true;
            } else {
                break;
            }
        }
        token.value = whole / below;
        if (!point) { // `1 3/8`: a space, a fraction with nothing between its parts, and no digit after it
            auto j = i;
            while (j < text.size() && text[j] == U' ')
                ++j;
            auto k = j;
            double upper = 0, lower = 0;
            while (k < text.size() && is_digit(text[k]))
                upper = upper * 10 + (text[k++] - U'0');
            const auto slash = k;
            if (j > i && k > j && k + 1 < text.size() && text[k] == U'/' && is_digit(text[k + 1])) {
                ++k;
                while (k < text.size() && is_digit(text[k]))
                    lower = lower * 10 + (text[k++] - U'0');
                if (k == text.size() || (text[k] != U'.' && text[k] != U',')) {
                    if (lower == 0)
                        return Problem{"This divides by zero", slash + 1};
                    token.value += upper / lower;
                    i = k;
                }
            }
        }
        if (!point && i + 1 < text.size() && text[i] == U'/' && is_digit(text[i + 1])) { // `1/2 in`: a fraction that the unit is of
            auto k = i + 1;
            double lower = 0;
            while (k < text.size() && is_digit(text[k]))
                lower = lower * 10 + (text[k++] - U'0');
            if (lower != 0 && (k == text.size() || (text[k] != U'.' && text[k] != U',')) && unit_at(k)) {
                token.value /= lower;
                i = k;
            }
        }
        token.last = i;
        auto j = i;
        while (j < text.size() && text[j] == U' ')
            ++j;
        for (const auto &unit : UNITS) {
            const auto end = j + unit.word.size();
            if (end > text.size() || (is_letter(unit.word[0]) && end < text.size() && is_name_part(text[end])))
                continue;
            if (std::equal(unit.word.begin(), unit.word.end(), text.begin() + static_cast<std::ptrdiff_t>(j),
                           [](char32_t a, char32_t b) { return a == lowered(b); })) {
                token.unit = &unit;
                i = token.last = end;
                break;
            }
        }
        return std::nullopt;
    }

    Characters chars_;
};

/** The sentence for two kinds that an operator cannot join. */
std::string cannot(char32_t op, Kind a, Kind b) {
    if (a == Kind::yes_no || b == Kind::yes_no)
        return "This calculates with yes or no";
    if (op == U'*' && a == Kind::length && b == Kind::length)
        return "This multiplies two lengths, which gives an area";
    const auto first = std::string(spoken(a)), second = std::string(spoken(b));
    if (op == U'+')
        return "This adds " + first + " and " + second;
    if (op == U'-')
        return "This subtracts " + second + " from " + first;
    if (op == U'*')
        return "This multiplies " + first + " by " + second;
    return "This divides " + first + " by " + second;
}

/** Works out tokens. */
class Parser {
  public:
    Parser(const Characters &chars, const std::vector<Token> &tokens, double unit, const Lookup &lookup)
        : chars_(chars), tokens_(tokens), unit_(unit), lookup_(lookup) {}

    Result all() {
        if (tokens_.front().type == Type::end)
            return Problem{"There is nothing typed", 0};
        auto result = sum();
        if (std::holds_alternative<Quantity>(result) && next().type != Type::end)
            return not_understood(chars_, next().first);
        return result;
    }

  private:
    const Token &next() const { return tokens_[at_]; }
    bool is(char32_t op) const { return next().type == Type::op && next().op == op; }

    Result sum() {
        auto left = product();
        while (std::holds_alternative<Quantity>(left) && (is(U'+') || is(U'-'))) {
            const auto &op = tokens_[at_++];
            auto right = product();
            if (std::holds_alternative<Problem>(right))
                return right;
            left = join(op, std::get<Quantity>(left), std::get<Quantity>(right));
        }
        return left;
    }

    Result product() {
        auto left = unary();
        while (std::holds_alternative<Quantity>(left) && (is(U'*') || is(U'/'))) {
            const auto &op = tokens_[at_++];
            auto right = unary();
            if (std::holds_alternative<Problem>(right))
                return right;
            left = join(op, std::get<Quantity>(left), std::get<Quantity>(right));
        }
        return left;
    }

    /** A value with any number of signs before it: a loop, so that signs take no stack. */
    Result unary() {
        const auto first = at_;
        bool minus = false;
        for (; is(U'-') || is(U'+'); ++at_) {
            if (at_ - first == DEEPEST)
                return too_many("signs in a row");
            minus = minus != is(U'-');
        }
        const auto after = at_;
        auto value = primary();
        if (auto *quantity = std::get_if<Quantity>(&value); quantity && after > first) {
            if (quantity->kind == Kind::yes_no)
                return Problem{"This calculates with yes or no", tokens_[after - 1].first + 1};
            if (minus)
                quantity->value = -quantity->value;
        }
        return value;
    }

    /** The problem of a formula with more than DEEPEST of something, at the first one too many. */
    Problem too_many(const std::string &what) const {
        return {"This has more than " + std::to_string(DEEPEST) + " " + what, next().first + 1};
    }

    Result primary() {
        const auto &token = next();
        if (token.type == Type::number) {
            ++at_;
            if (!token.unit)
                return Quantity{Kind::number, token.value, unit_};
            return Quantity{token.unit->kind, token.value * token.unit->millimetres, 1};
        }
        if (token.type == Type::name) {
            ++at_;
            std::string name(token.name.begin(), token.name.end());
            std::string lower;
            for (const auto c : name)
                lower += static_cast<char>(lowered(static_cast<char32_t>(c)));
            if (lower == "yes" || lower == "no")
                return Quantity{Kind::yes_no, lower == "yes" ? 1.0 : 0.0, 1};
            auto found = lookup_ ? lookup_(name) : std::nullopt;
            if (!found)
                return Problem{"There is no parameter called " + name, token.first + 1};
            if (auto *problem = std::get_if<Problem>(&*found))
                return Problem{problem->reason, token.first + 1};
            return *found;
        }
        if (is(U'(')) {
            if (open_ == DEEPEST)
                return too_many("brackets inside each other");
            ++open_;
            ++at_;
            auto inside = sum();
            if (std::holds_alternative<Problem>(inside))
                return inside;
            if (!is(U')'))
                return not_understood(chars_, next().first);
            --open_;
            ++at_;
            return inside;
        }
        return not_understood(chars_, token.first);
    }

    /** a op b, with the rules of kinds (R-PRM-002 C2, C3). */
    Result join(const Token &op, Quantity a, Quantity b) const {
        const auto where = op.first + 1;
        const auto refuse = [&] { return Problem{cannot(op.op, a.kind, b.kind), where}; };
        if (a.kind == Kind::yes_no || b.kind == Kind::yes_no)
            return refuse();
        if (op.op == U'+' || op.op == U'-') {
            // A plain number with a length is one in the unit it was typed in; with an angle it is degrees.
            if (a.kind == Kind::number && b.kind != Kind::number)
                a = {b.kind, b.kind == Kind::length ? a.value * a.unit : a.value, 1};
            if (b.kind == Kind::number && a.kind != Kind::number)
                b = {a.kind, a.kind == Kind::length ? b.value * b.unit : b.value, 1};
            if (a.kind != b.kind)
                return refuse();
            return Quantity{a.kind, op.op == U'+' ? a.value + b.value : a.value - b.value, a.unit};
        }
        if (op.op == U'*') {
            if (a.kind != Kind::number && b.kind != Kind::number)
                return refuse();
            const auto kind = a.kind == Kind::number ? b.kind : a.kind;
            return Quantity{kind, a.value * b.value, a.kind == Kind::number ? a.unit : b.unit};
        }
        if (b.value == 0)
            return Problem{"This divides by zero", where};
        if (b.kind == Kind::number)
            return Quantity{a.kind, a.value / b.value, a.unit};
        if (a.kind == b.kind)
            return Quantity{Kind::number, a.value / b.value, unit_};
        return refuse();
    }

    const Characters &chars_;
    const std::vector<Token> &tokens_;
    std::size_t at_ = 0;
    std::size_t open_ = 0; ///< Brackets around the next token.
    double unit_;
    const Lookup &lookup_;
};

} // namespace

std::string_view name_of(Kind kind) {
    switch (kind) {
    case Kind::length: return "length";
    case Kind::angle: return "angle";
    case Kind::number: return "number";
    case Kind::yes_no: return "yes_no";
    }
    return "number";
}

std::optional<Kind> kind_named(std::string_view name) {
    for (const auto kind : {Kind::length, Kind::angle, Kind::number, Kind::yes_no})
        if (name_of(kind) == name)
            return kind;
    return std::nullopt;
}

std::string_view spoken(Kind kind) {
    switch (kind) {
    case Kind::length: return "a length";
    case Kind::angle: return "an angle";
    case Kind::number: return "a plain number";
    case Kind::yes_no: return "yes or no";
    }
    return "a plain number";
}

double unit_of(Units units) { return units == Units::mm ? 1 : INCH; }

Result evaluate(std::string_view formula, Units typed, const Lookup &lookup) {
    Lexer lexer(formula);
    auto [tokens, problem] = lexer.tokens();
    if (problem) {
        // A mistake further on does not hide one before it, which the parser finds first.
        tokens.push_back({Type::end, problem->position - 1, problem->position - 1});
        auto early = Parser(lexer.chars(), tokens, unit_of(typed), lookup).all();
        if (auto *found = std::get_if<Problem>(&early); found && found->position && found->position < problem->position)
            return *found;
        return *problem;
    }
    return Parser(lexer.chars(), tokens, unit_of(typed), lookup).all();
}

Result as_kind(const Quantity &value, Kind field) {
    if (value.kind == field)
        return value;
    if (value.kind == Kind::number && field == Kind::length)
        return Quantity{Kind::length, value.value * value.unit, 1};
    if (value.kind == Kind::number && field == Kind::angle)
        return Quantity{Kind::angle, value.value, 1};
    return Problem{"This needs " + std::string(spoken(field)) + ", but the formula gives " + std::string(spoken(value.kind)), 0};
}

std::vector<std::string> names_in(std::string_view formula) {
    std::vector<std::string> result;
    for (const auto &token : Lexer(formula).tokens().first) {
        if (token.type != Type::name)
            continue;
        std::string name(token.name.begin(), token.name.end());
        std::string lower;
        for (const auto c : name)
            lower += static_cast<char>(lowered(static_cast<char32_t>(c)));
        if (lower != "yes" && lower != "no" && std::find(result.begin(), result.end(), name) == result.end())
            result.push_back(std::move(name));
    }
    return result;
}

bool is_single_number(std::string_view formula) {
    const auto [tokens, problem] = Lexer(formula).tokens();
    return !problem && tokens.size() == 2 && tokens[0].type == Type::number;
}

bool is_single_name(std::string_view formula) {
    const auto [tokens, problem] = Lexer(formula).tokens();
    return !problem && tokens.size() == 2 && tokens[0].type == Type::name;
}

std::vector<std::size_t> plain_numbers(std::string_view formula) {
    Lexer lexer(formula);
    std::vector<std::size_t> result;
    for (const auto &token : lexer.tokens().first)
        if (token.type == Type::number && !token.unit)
            result.push_back(lexer.chars().bytes[token.last]);
    return result;
}

std::string replace_names(std::string_view formula, const std::function<std::optional<std::string>(const std::string &)> &with) {
    Lexer lexer(formula);
    const auto &chars = lexer.chars();
    std::string result;
    std::size_t done = 0;
    for (const auto &token : lexer.tokens().first) {
        const auto text = token.type == Type::name ? with(std::string(token.name.begin(), token.name.end())) : std::nullopt;
        if (!text)
            continue;
        result += formula.substr(done, chars.bytes[token.first] - done);
        result += *text;
        done = chars.bytes[token.last];
    }
    return result + std::string(formula.substr(done));
}

std::optional<std::string> name_problem(std::string_view name) {
    if (name.empty())
        return "A name needs at least one letter";
    if (!is_letter(static_cast<unsigned char>(name.front())))
        return "A name starts with a letter A to Z";
    for (const char c : name)
        if (!is_name_part(static_cast<unsigned char>(c)))
            return "A name has only letters, digits and _, not " + (static_cast<unsigned char>(c) < 0x80 ? std::string(1, c) : std::string("other signs"));
    if (name.size() > 64)
        return "A name has at most 64 characters";
    std::string lower;
    for (const char c : name)
        lower += static_cast<char>(lowered(static_cast<unsigned char>(c)));
    if (lower == "yes" || lower == "no")
        return lower + " means yes or no and cannot be a name";
    for (const auto &unit : UNITS)
        if (std::u32string(unit.word) == std::u32string(lower.begin(), lower.end()))
            return lower + " is a unit and cannot be a name";
    return std::nullopt;
}

} // namespace core::params
