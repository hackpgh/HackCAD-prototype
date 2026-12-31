#include "core/csv.h"

#include <algorithm>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace core::csv {

std::string field(std::string text) {
    std::ranges::replace_if(text, [](char one) { return one == '\r' || one == '\n' || one == '\t'; }, ' ');
    const auto first = text.find_first_not_of(' ');
    if (first != std::string::npos && std::string_view("=+-@").find(text[first]) != std::string_view::npos)
        text.insert(0, "'");
    if (text.find_first_of(",\"") == std::string::npos)
        return text;
    std::string quoted = "\"";
    for (const char one : text)
        quoted += one == '"' ? std::string("\"\"") : std::string(1, one);
    return quoted + '"';
}

std::string line(const std::vector<std::string> &fields) {
    std::string result;
    for (std::size_t i = 0; i < fields.size(); ++i)
        result += (i == 0 ? "" : ",") + fields[i];
    return result + "\r\n";
}

} // namespace core::csv
