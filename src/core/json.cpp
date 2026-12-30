#include "core/json.h"

#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <locale>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <variant>

namespace json {
namespace {

/** The deepest nesting that is read; deeper text could use up the stack. */
constexpr int DEEPEST = 64;

/** Reads a text from front to back. Every function returns nothing at the first thing that is not JSON. */
class Reader {
  public:
    /** A reader at the start of the text. */
    explicit Reader(std::string_view text) : text_(text) {}

    /** The whole text as one value. */
    std::optional<Value> document() {
        auto result = value(0);
        skip_space();
        return at_ == text_.size() ? std::move(result) : std::nullopt;
    }

  private:
    /** The next character, or 0 at the end. */
    char peek() const { return at_ < text_.size() ? text_[at_] : '\0'; }

    /** Steps over a word if it comes next. */
    bool take(std::string_view word) {
        if (text_.substr(at_, word.size()) != word)
            return false;
        at_ += word.size();
        return true;
    }

    /** Steps over spaces and line ends, then over a word if it comes next. */
    bool take_next(std::string_view word) {
        skip_space();
        return take(word);
    }

    /** Steps over spaces and line ends. */
    void skip_space() {
        while (at_ < text_.size() && std::string_view(" \t\r\n").find(text_[at_]) != std::string_view::npos)
            ++at_;
    }

    /** Any value, `depth` levels down. */
    std::optional<Value> value(int depth) {
        skip_space();
        if (depth > DEEPEST)
            return std::nullopt;
        if (take("null"))
            return Value{};
        if (take("true"))
            return Value{true};
        if (take("false"))
            return Value{false};
        if (take("["))
            return array(depth);
        if (take("{"))
            return object(depth);
        if (take("\"")) {
            auto read = string();
            return read ? std::optional(Value{std::move(*read)}) : std::nullopt;
        }
        return number();
    }

    /** The rest of an array after its bracket. */
    std::optional<Value> array(int depth) {
        Array items;
        if (take_next("]"))
            return Value{std::move(items)};
        do {
            auto item = value(depth + 1);
            if (!item)
                return std::nullopt;
            items.push_back(std::move(*item));
        } while (take_next(","));
        return take("]") ? std::optional(Value{std::move(items)}) : std::nullopt;
    }

    /** The rest of an object after its brace. */
    std::optional<Value> object(int depth) {
        Object members;
        if (take_next("}"))
            return Value{std::move(members)};
        do {
            auto name = take_next("\"") ? string() : std::nullopt;
            auto item = name && take_next(":") ? value(depth + 1) : std::nullopt;
            if (!item || !members.emplace(std::move(*name), std::move(*item)).second)
                return std::nullopt;
        } while (take_next(","));
        return take("}") ? std::optional(Value{std::move(members)}) : std::nullopt;
    }

    /** Steps over digits and says whether there were any. */
    bool digits() {
        const auto start = at_;
        while (peek() >= '0' && peek() <= '9')
            ++at_;
        return at_ > start;
    }

    /** A number in the form JSON allows. */
    std::optional<Value> number() {
        const auto start = at_;
        take("-");
        if (!take("0") && !digits())
            return std::nullopt;
        if (take(".") && !digits())
            return std::nullopt;
        if (take("e") || take("E")) {
            if (!take("-"))
                take("+");
            if (!digits())
                return std::nullopt;
        }
        // Not strtod: it reads 1.5 as 1 where the language of the computer writes 1,5. Not from_chars: Apple's
        // library had none for double until recently.
        std::istringstream stream{std::string(text_.substr(start, at_ - start))};
        stream.imbue(std::locale::classic());
        double result = 0;
        stream >> result;
        // Some libraries call a number below 1e-307 a failure; it is as good as 0, and json::write writes it.
        if (!std::isfinite(result) || (stream.fail() && std::abs(result) > 1))
            return std::nullopt;
        return Value{result};
    }

    /** Four hexadecimal digits. */
    std::optional<std::uint32_t> hex() {
        std::uint32_t result = 0;
        for (int i = 0; i < 4; ++i, ++at_) {
            const auto digit = std::string_view("0123456789abcdef").find(peek() >= 'A' && peek() <= 'F'
                                                                             ? static_cast<char>(peek() - 'A' + 'a')
                                                                             : peek());
            if (digit == std::string_view::npos)
                return std::nullopt;
            result = result * 16 + static_cast<std::uint32_t>(digit);
        }
        return result;
    }

    /** The character after `\u`, which may need a second `\u`, added to a text as UTF-8. */
    bool unicode(std::string &out) {
        auto code = hex();
        if (code && *code >= 0xD800 && *code < 0xDC00) {
            const auto low = take("\\u") ? hex() : std::nullopt;
            if (!low || *low < 0xDC00 || *low > 0xDFFF)
                return false;
            code = 0x10000 + ((*code - 0xD800) << 10) + (*low - 0xDC00);
        } else if (!code || (*code >= 0xDC00 && *code <= 0xDFFF)) {
            return false;
        }
        const auto add = [&](std::uint32_t byte) { out += static_cast<char>(static_cast<unsigned char>(byte)); };
        if (*code < 0x80) {
            add(*code);
            return true;
        }
        const int extra = *code < 0x800 ? 1 : *code < 0x10000 ? 2 : 3;
        add((0xFF00u >> (extra + 1) & 0xFFu) | *code >> (6 * extra)); // as many ones as there are bytes
        for (int i = extra - 1; i >= 0; --i)
            add(0x80 | (*code >> (6 * i) & 0x3F));
        return true;
    }

    /** The rest of a text after its first quote. */
    std::optional<std::string> string() {
        std::string result;
        while (at_ < text_.size()) {
            const char c = text_[at_++];
            if (c == '"')
                return result;
            if (static_cast<unsigned char>(c) < 0x20)
                return std::nullopt;
            if (c != '\\') {
                result += c;
                continue;
            }
            if (take("u")) {
                if (!unicode(result))
                    return std::nullopt;
                continue;
            }
            const auto escape = std::string_view("\"\\/bfnrt").find(peek());
            if (at_ == text_.size() || escape == std::string_view::npos)
                return std::nullopt;
            result += "\"\\/\b\f\n\r\t"[escape];
            ++at_;
        }
        return std::nullopt;
    }

    std::string_view text_;
    std::size_t at_ = 0;
};

/** Adds each kind of value to a text. */
class Writer {
  public:
    /** A writer for a value that is `depth` levels down. */
    explicit Writer(std::string &text, bool on_lines, std::size_t level = 0)
        : out(text), lines(on_lines), depth(level) {}

    /** Null. */
    void operator()(std::monostate) const { out += "null"; }
    /** True or false. */
    void operator()(bool value) const { out += value ? "true" : "false"; }

    /** The shortest digits that read back as the same number; with an exponent only if it is very large or small. */
    void operator()(double value) const {
        char digits[64];
        const double size = std::abs(value);
        const bool plain = size == 0 || (size >= 1e-6 && size < 1e21);
        const auto end = std::to_chars(digits, digits + sizeof digits, value,
                                       plain ? std::chars_format::fixed : std::chars_format::scientific);
        out.append(digits, end.ptr);
    }

    /** A text in quotes. */
    void operator()(const std::string &value) const {
        out += '"';
        for (const char c : value) {
            const auto code = static_cast<unsigned char>(c);
            if (c == '"' || c == '\\')
                (out += '\\') += c;
            else if (code < 0x20)
                ((out += "\\u00") += "0123456789abcdef"[code >> 4]) += "0123456789abcdef"[code & 15];
            else
                out += c;
        }
        out += '"';
    }

    /** An array. */
    void operator()(const Array &items) const {
        char before = '[';
        for (const auto &item : items) {
            start_item(before);
            std::visit(inner(), item.content);
            before = ',';
        }
        end(items.empty(), "[]", ']');
    }

    /** An object. */
    void operator()(const Object &members) const {
        char before = '{';
        for (const auto &[name, value] : members) {
            start_item(before);
            (*this)(name);
            out += lines ? ": " : ":";
            std::visit(inner(), value.content);
            before = ',';
        }
        end(members.empty(), "{}", '}');
    }

  private:
    /** The writer for what is inside. */
    Writer inner() const { return Writer(out, lines, depth + 1); }

    /** The bracket or comma before an item, and its line. */
    void start_item(char before) const {
        out += before;
        if (lines)
            out.append(1, '\n').append(2 * depth + 2, ' ');
    }

    /** The closing bracket. */
    void end(bool empty, const char *nothing, char bracket) const {
        if (empty) {
            out += nothing;
            return;
        }
        if (lines)
            out.append(1, '\n').append(2 * depth, ' ');
        out += bracket;
    }

    std::string &out;
    bool lines;
    std::size_t depth;
};

} // namespace

const Value *Value::member(std::string_view name) const {
    const auto *object = as<Object>();
    const auto found = object ? object->find(name) : Object::const_iterator();
    return object && found != object->end() ? &found->second : nullptr;
}

bool is_utf8(std::string_view text) {
    for (std::size_t i = 0; i < text.size();) {
        const std::uint32_t first = static_cast<unsigned char>(text[i++]);
        if (first < 0x80)
            continue;
        const int extra = first >= 0xC2 && first < 0xE0 ? 1 : first >= 0xE0 && first < 0xF0 ? 2 : first >= 0xF0 ? 3 : 0;
        if (extra == 0 || first > 0xF4)
            return false;
        std::uint32_t code = first & (0x3Fu >> extra);
        for (int n = 0; n < extra; ++n, ++i) {
            const std::uint32_t next = i < text.size() ? static_cast<unsigned char>(text[i]) : 0;
            if ((next & 0xC0) != 0x80)
                return false;
            code = code << 6 | (next & 0x3F);
        }
        if ((extra == 2 && code < 0x800) || (extra == 3 && code < 0x10000) || code > 0x10FFFF ||
            (code >= 0xD800 && code < 0xE000))
            return false;
    }
    return true;
}

std::optional<Value> parse(std::string_view text) {
    return is_utf8(text) ? Reader(text).document() : std::nullopt;
}

std::string write(const Value &value) {
    std::string result;
    std::visit(Writer(result, false), value.content);
    return result;
}

std::string write_lines(const Value &value) {
    std::string result;
    std::visit(Writer(result, true), value.content);
    return result += '\n';
}

} // namespace json
