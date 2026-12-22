/**
 * @file
 * Finding library parts (R-LIB-002 C2 to C4): by name, size, tag and standard, on all shelves at once.
 */
#pragma once

#include "core/library/part.h"

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace library {

/**
 * A text as search compares it: small letters, without spaces and hyphens, `×` as `x` (C2). Letters beyond ASCII stay as
 * they are.
 */
std::string folded(std::string_view text);

/** The parts of a library, ready to be searched many times; the library must live longer and not change. */
class Search {
  public:
    explicit Search(const Library &library);

    /**
     * The parts that have every word of a text in their name, a size, a tag or their standard, as indexes into
     * Library::parts: those whose name is the text first, then those whose name starts with it, then the others (C3); in
     * each, those on `shown` shelves first, and otherwise in the order of the library. An empty text finds every part.
     */
    std::vector<std::size_t> find(std::string_view text, const std::vector<std::string> &shown) const;

  private:
    struct Entry {
        std::string name;     ///< folded()
        std::string haystack; ///< Everything that is searched, folded, with `|` between.
        std::string shelf;
    };
    std::vector<Entry> entries_;
};

} // namespace library
