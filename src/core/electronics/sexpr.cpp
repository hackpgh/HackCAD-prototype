#include "core/electronics/sexpr.h"

#include "core/json.h"

#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics::sexpr {
namespace {

bool is_space(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v'; }

Refusal at_line(int line, const std::string &why) { return Refusal{"Line " + std::to_string(line) + ": " + why}; }

/** The value of a digit to base 16; 16 for another character. */
unsigned digit(char c) {
    if (c >= '0' && c <= '9')
        return static_cast<unsigned>(c - '0');
    if (c >= 'a' && c <= 'f')
        return static_cast<unsigned>(c - 'a') + 10;
    return c >= 'A' && c <= 'F' ? static_cast<unsigned>(c - 'A') + 10 : 16;
}

/** Digits to a base, as many as there are up to `most`. */
char from_digits(std::string_view text, std::size_t &at, unsigned base, int most) {
    unsigned value = 0;
    for (int i = 0; i < most && at < text.size() && digit(text[at]) < base; ++i)
        value = value * base + digit(text[at++]);
    return static_cast<char>(static_cast<unsigned char>(value & 0xFF));
}

/** A quoted text as it is meant: `\n`, `\"`, `\x41`, `\101`. */
std::string meant(std::string_view text) {
    std::string result;
    result.reserve(text.size());
    for (std::size_t i = 0; i < text.size();) {
        const char c = text[i++];
        if (c != '\\' || i >= text.size()) {
            result += c;
            continue;
        }
        const char next = text[i];
        if (next >= '0' && next <= '7') {
            result += from_digits(text, i, 8, 3);
            continue;
        }
        ++i;
        if (next == 'x') {
            result += from_digits(text, i, 16, 2);
            continue;
        }
        constexpr std::string_view LETTERS = "nrtabfv", MEANT = "\n\r\t\a\b\f\v";
        const auto known = LETTERS.find(next);
        result += known == std::string_view::npos ? next : MEANT[known];
    }
    return result;
}

} // namespace

std::optional<double> number_of(std::string_view word) {
    if (word.starts_with('+'))
        word.remove_prefix(1);
    double value = 0;
    const auto [stop, problem] = std::from_chars(word.data(), word.data() + word.size(), value);
    if (problem != std::errc() || stop != word.data() + word.size() || !std::isfinite(value))
        return std::nullopt;
    return value;
}

std::variant<Tree, Refusal> parse(std::string text) {
    if (text.size() > MOST_BYTES)
        return Refusal{"The file is larger than " + std::to_string(MOST_BYTES / 1'000'000) + " MB."};
    if (!json::is_utf8(text))
        return Refusal{"The file is not a text."};
    Tree tree;
    tree.text_ = std::move(text);
    const std::string_view all = tree.text_;
    auto &nodes = tree.all_;
    std::vector<std::uint32_t> open, last; // the lists around this place, and the newest thing in each
    int line = 1;
    std::size_t i = 0;
    const auto add = [&](Tree::Entry entry) {
        const auto index = static_cast<std::uint32_t>(nodes.size());
        entry.line = line;
        nodes.push_back(entry);
        if (!open.empty())
            (last.back() == 0 ? nodes[open.back()].child : nodes[last.back()].next) = index;
        if (!last.empty())
            last.back() = index;
        return index;
    };
    bool line_is_empty = true;
    while (i < all.size()) {
        const char c = all[i];
        if (is_space(c)) {
            if (c == '\n') {
                ++line;
                line_is_empty = true;
            }
            ++i;
            continue;
        }
        if (c == '#' && line_is_empty) { // a comment, to the end of the line
            while (i < all.size() && all[i] != '\n')
                ++i;
            continue;
        }
        line_is_empty = false;
        if (nodes.size() >= MOST_NODES)
            return at_line(line, "the file has more than " + std::to_string(MOST_NODES / 1'000'000) + " million entries.");
        if (!nodes.empty() && open.empty())
            return at_line(line, "something follows the end of the board.");
        if (c == '(') {
            if (open.size() >= DEEPEST)
                return at_line(line, "more than " + std::to_string(DEEPEST) + " brackets lie in each other.");
            open.push_back(add({.list = true}));
            last.push_back(0);
            ++i;
            continue;
        }
        if (open.empty())
            return at_line(line, "a KiCad file begins with a bracket.");
        if (c == ')') {
            if (nodes[open.back()].child == 0 || nodes[nodes[open.back()].child].list)
                return at_line(nodes[open.back()].line, "a bracket does not say what is in it.");
            open.pop_back();
            last.pop_back();
            ++i;
            continue;
        }
        Tree::Entry entry;
        if (c == '"') {
            const auto from = ++i;
            bool other_way = false;
            while (i < all.size() && all[i] != '"' && all[i] != '\n') {
                if (all[i] == '\\') {
                    other_way = true;
                    if (++i >= all.size() || all[i] == '\n')
                        break;
                }
                ++i;
            }
            if (i >= all.size() || all[i] != '"')
                return at_line(line, "a text has no end.");
            const auto inside = all.substr(from, i - from);
            ++i;
            entry.from = static_cast<std::uint32_t>(from);
            entry.size = static_cast<std::uint32_t>(inside.size());
            if (other_way) {
                auto said = meant(inside);
                if (!json::is_utf8(said))
                    return at_line(line, "a text has characters that are none.");
                entry.from = static_cast<std::uint32_t>(tree.unquoted_.size());
                entry.size = Tree::UNQUOTED;
                tree.unquoted_.push_back(std::move(said));
            }
        } else {
            const auto from = i;
            while (i < all.size() && !is_space(all[i]) && all[i] != '(' && all[i] != ')' && all[i] != '"')
                ++i;
            entry.from = static_cast<std::uint32_t>(from);
            entry.size = static_cast<std::uint32_t>(i - from);
        }
        add(entry);
    }
    if (nodes.empty())
        return Refusal{"Line 1: The file is empty."};
    if (!open.empty())
        return at_line(line, "the file ends here, but the bracket opened in line " + std::to_string(nodes[open.back()].line) + " is not closed. It was not saved completely.");
    return tree;
}

bool Node::is_list() const { return tree_->all_[index_].list; }

std::string_view Node::text() const {
    const auto *entry = &tree_->all_[index_];
    if (entry->list) {
        if (entry->child == 0)
            return {};
        entry = &tree_->all_[entry->child];
    }
    if (entry->size == Tree::UNQUOTED)
        return tree_->unquoted_[entry->from];
    return std::string_view(tree_->text_).substr(entry->from, entry->size);
}

int Node::line() const { return tree_->all_[index_].line; }

std::vector<Node> Node::rest() const {
    std::vector<Node> result;
    const auto &all = tree_->all_;
    if (!is_list() || all[index_].child == 0)
        return result;
    for (auto next = all[all[index_].child].next; next != 0; next = all[next].next)
        result.push_back(Node(*tree_, next));
    return result;
}

std::optional<Node> Node::at(std::size_t place) const {
    const auto &all = tree_->all_;
    if (!is_list() || all[index_].child == 0)
        return std::nullopt;
    auto next = all[all[index_].child].next;
    for (; next != 0 && place > 0; --place)
        next = all[next].next;
    return next == 0 ? std::nullopt : std::optional(Node(*tree_, next));
}

std::optional<Node> Node::find(std::string_view name) const {
    const auto &all = tree_->all_;
    if (!is_list() || all[index_].child == 0)
        return std::nullopt;
    for (auto next = all[all[index_].child].next; next != 0; next = all[next].next)
        if (const Node node(*tree_, next); node.is_list() && node.text() == name)
            return node;
    return std::nullopt;
}

std::string Node::word(std::size_t place) const {
    const auto found = at(place);
    return found && !found->is_list() ? std::string(found->text()) : std::string();
}

std::optional<double> Node::number(std::size_t place) const {
    const auto found = at(place);
    return found && !found->is_list() ? number_of(found->text()) : std::nullopt;
}

} // namespace core::electronics::sexpr
