#include "core/exchange/names.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <functional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace core::exchange {
namespace {

/** The same for names that differ only in small and capital letters: on a Mac and in Windows they are one file. */
std::string folded(std::string name) {
    std::transform(name.begin(), name.end(), name.begin(),
                   [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; });
    return name;
}

/** Names that Windows keeps for its devices, with any ending. */
bool is_device(const std::string &name) {
    const auto low = folded(name.substr(0, name.find('.')));
    static constexpr std::array<std::string_view, 4> PLAIN{"con", "prn", "aux", "nul"};
    if (std::find(PLAIN.begin(), PLAIN.end(), low) != PLAIN.end())
        return true;
    return low.size() == 4 && (low.starts_with("com") || low.starts_with("lpt")) && low[3] >= '1' && low[3] <= '9';
}

} // namespace

std::string safe_name(const std::string &name) {
    std::string result;
    for (const char c : name)
        result += static_cast<unsigned char>(c) < 0x20 || c == 0x7F || std::string_view("<>:\"/\\|?*").find(c) != std::string_view::npos
                      ? '-'
                      : c;
    result.erase(0, result.find_first_not_of(' '));
    // Windows drops a space or a full stop at the end of a name.
    while (!result.empty() && (result.back() == ' ' || result.back() == '.'))
        result.pop_back();
    if (result.empty())
        return "untitled";
    return is_device(result) ? result + "-" : result;
}

std::vector<std::string> file_names(const std::vector<std::string> &names, const std::string &extension,
                                    const std::function<bool(const std::string &)> &is_taken) {
    std::vector<std::string> safe;
    std::set<std::string> wanted, used;
    for (const auto &name : names) {
        safe.push_back(safe_name(name));
        wanted.insert(folded(safe.back()));
    }
    const auto ending = "." + extension;
    std::vector<std::string> result;
    for (const auto &name : safe) {
        auto chosen = name;
        for (int number = 2;
             used.contains(folded(chosen)) || (number > 2 && wanted.contains(folded(chosen))) || (is_taken && is_taken(chosen + ending));
             ++number)
            chosen = name + "-" + std::to_string(number);
        used.insert(folded(chosen));
        result.push_back(chosen + ending);
    }
    return result;
}

} // namespace core::exchange
