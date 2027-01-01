/**
 * @file
 * The notation that KiCad writes its files in: words, numbers and quoted texts in brackets inside brackets (R-ELEC-020). A file comes
 * from anywhere, so every function takes any bytes, needs no stack for brackets inside brackets, and stops at the limits below. Written
 * after the public description at https://dev-docs.kicad.org/en/components/sexpr/ (checked 2026-12-31).
 */
#pragma once

#include "core/refusal.h"

#include <cstddef>
#include <cstdint>
#include <deque>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace core::electronics::sexpr {

/**
 * The largest file, the most words and lists in it, and how deep lists may lie in each other. A demo board of KiCad has 83 MB and 11.6
 * million words and lists; 20 million need about 0.5 GB for the time of reading.
 */
inline constexpr std::size_t MOST_BYTES = 100'000'000, MOST_NODES = 20'000'000, DEEPEST = 64;

class Tree;

/** A word, a text or a list of a file that was read. It points into its Tree, which has to stay. */
class Node {
  public:
    /** Whether it is a list. */
    [[nodiscard]] bool is_list() const;
    /** The word or text itself; of a list its first word, which says what it is. */
    [[nodiscard]] std::string_view text() const;
    /** The line it begins on, from 1. */
    [[nodiscard]] int line() const;
    /** What follows the first word of a list. */
    [[nodiscard]] std::vector<Node> rest() const;
    /** The entry of a list after its first word, from 0; nothing when there is none. */
    [[nodiscard]] std::optional<Node> at(std::size_t place) const;
    /** The first list inside that begins with a word. */
    [[nodiscard]] std::optional<Node> find(std::string_view name) const;
    /** The text of an entry; empty when there is none, or it is a list. */
    [[nodiscard]] std::string word(std::size_t place = 0) const;
    /** An entry as a number; nothing when it is none, or is not finite. */
    [[nodiscard]] std::optional<double> number(std::size_t place = 0) const;

  private:
    friend class Tree;
    friend std::variant<Tree, Refusal> parse(std::string text);
    Node(const Tree &tree, std::uint32_t index) : tree_(&tree), index_(index) {}
    const Tree *tree_;
    std::uint32_t index_;
};

/** A file that was read. It may be moved, but the nodes of it have to be asked for again then. */
class Tree {
  public:
    [[nodiscard]] Node root() const { return {*this, 0}; }

  private:
    friend class Node;
    friend std::variant<Tree, Refusal> parse(std::string text);
    /** Lists are chains: `child` is the first thing inside, `next` the one after; 0 is none. */
    struct Entry {
        std::uint32_t from = 0, size = 0; ///< Of the word in `text_`, or in `unquoted_` when `size` is UNQUOTED.
        std::uint32_t child = 0, next = 0;
        int line = 0;
        bool list = false;
    };
    static constexpr std::uint32_t UNQUOTED = 0xFFFFFFFF;
    std::string text_;
    std::deque<std::string> unquoted_; ///< Texts that had characters written in another way.
    std::deque<Entry> all_; ///< Not a vector: that needs three times the memory while it grows.
};

/** Reads a whole file; refused with the line of the first problem (R-ELEC-020 C8). */
std::variant<Tree, Refusal> parse(std::string text);

/** A number as the files have it; nothing for everything else, and for what is not finite. */
std::optional<double> number_of(std::string_view word);

} // namespace core::electronics::sexpr
