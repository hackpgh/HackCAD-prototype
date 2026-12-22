/**
 * @file
 * Search over a library: everything that is compared is folded once, so that a search of 5,000 parts takes no more than a
 * few milliseconds (R-LIB-002 C4).
 */
#include "core/library/search.h"

#include <algorithm>
#include <cstddef>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace library {

std::string folded(std::string_view text) {
    std::string result;
    result.reserve(text.size());
    for (std::size_t i = 0; i < text.size(); ++i) {
        const auto c = text[i];
        if (c == ' ' || c == '-' || c == '\t')
            continue;
        if (text.substr(i).starts_with("\xC3\x97")) { // ×
            result += 'x';
            ++i;
            continue;
        }
        result += c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
    }
    return result;
}

Search::Search(const Library &library) {
    entries_.reserve(library.parts.size());
    for (const auto &part : library.parts) {
        Entry entry{folded(part.name), {}, part.shelf};
        entry.haystack = entry.name + '|' + folded(part.standard);
        for (const auto &size : part.sizes)
            entry.haystack += '|' + folded(size.name);
        for (const auto &tag : part.tags)
            entry.haystack += '|' + folded(tag);
        entries_.push_back(std::move(entry));
    }
}

std::vector<std::size_t> Search::find(std::string_view text, const std::vector<std::string> &shown) const {
    std::vector<std::string> words;
    for (std::size_t at = 0; at < text.size();) {
        const auto end = std::min(text.find(' ', at), text.size());
        if (auto word = folded(text.substr(at, end - at)); !word.empty())
            words.push_back(std::move(word));
        at = end + 1;
    }
    const auto whole = folded(text);
    struct Found {
        int rank;
        std::size_t index;
    };
    std::vector<Found> found;
    for (std::size_t i = 0; i < entries_.size(); ++i) {
        const auto &entry = entries_[i];
        if (!std::all_of(words.begin(), words.end(), [&](const std::string &word) { return entry.haystack.find(word) != std::string::npos; }))
            continue;
        const int match = whole.empty() ? 2 : entry.name == whole ? 0 : entry.name.starts_with(whole) ? 1 : 2;
        const bool on_shelf = std::find(shown.begin(), shown.end(), entry.shelf) != shown.end();
        found.push_back({match * 2 + (on_shelf ? 0 : 1), i});
    }
    std::stable_sort(found.begin(), found.end(), [](const Found &a, const Found &b) { return a.rank < b.rank; });
    std::vector<std::size_t> result;
    result.reserve(found.size());
    for (const auto &hit : found)
        result.push_back(hit.index);
    return result;
}

} // namespace library
