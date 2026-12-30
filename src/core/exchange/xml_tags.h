/**
 * @file
 * Reading the tags of XML, as 3MF files have them: what the reader of three_mf.cpp (R-XCH-008) and the checks of written files (R-XCH-004
 * V1) share, and SVG files (R-FEAT-027).
 */
#pragma once

#include <algorithm>
#include <cstddef>
#include <string_view>

namespace core::exchange {

/** Goes through the tags of an XML text. Entities stay as they are, and nothing outside the text is ever read. */
class Tags {
  public:
    explicit Tags(std::string_view text) : rest_(text), size_(text.size()) {}

    /** Steps to the next tag that opens or closes an element; false at the end, or at damage. */
    bool next() {
        while (true) {
            const auto start = rest_.find('<');
            if (start == std::string_view::npos)
                return false;
            rest_.remove_prefix(start);
            const auto over = [&](std::string_view from, std::string_view to) {
                if (!rest_.starts_with(from))
                    return false;
                const auto end = rest_.find(to, from.size());
                rest_.remove_prefix(end == std::string_view::npos ? rest_.size() : end + to.size());
                return true;
            };
            if (!over("<!--", "-->") && !over("<![CDATA[", "]]>") && !over("<?", "?>") && !over("<!", ">"))
                break;
        }
        std::size_t end = 1;
        for (char quote = 0; end < rest_.size() && (quote || rest_[end] != '>'); ++end)
            if (quote)
                quote = rest_[end] == quote ? '\0' : quote;
            else if (rest_[end] == '"' || rest_[end] == '\'')
                quote = rest_[end];
        if (end >= rest_.size()) {
            damaged_ = true;
            return false;
        }
        tag_ = rest_.substr(1, end - 1);
        rest_.remove_prefix(end + 1);
        whole_ = tag_.ends_with('/');
        closes_ = tag_.starts_with('/');
        if (closes_)
            tag_.remove_prefix(1);
        const auto length = tag_.find_first_of(" \t\r\n/");
        name_ = without_prefix(tag_.substr(0, length));
        tag_.remove_prefix(length == std::string_view::npos ? tag_.size() : length);
        return true;
    }
    /** Without the prefix of its namespace. */
    std::string_view name() const { return name_; }
    bool closes() const { return closes_; }
    /** Whether an element opens and closes with this tag. */
    bool is_whole() const { return whole_; }
    /** All attributes, as they are written. */
    std::string_view attributes() const { return tag_; }
    /** What comes after this tag. */
    std::string_view rest() const { return rest_; }
    bool damaged() const { return damaged_; }
    double done() const { return 1 - static_cast<double>(rest_.size()) / static_cast<double>(std::max<std::size_t>(size_, 1)); }

    /** The value of an attribute, whatever its prefix; empty when it is not there. */
    std::string_view value(std::string_view wanted) const {
        auto rest = tag_;
        while (true) {
            const auto start = rest.find_first_not_of(" \t\r\n/");
            const auto equals = rest.find('=');
            if (start == std::string_view::npos || equals == std::string_view::npos || equals < start)
                return {};
            auto name = rest.substr(start, equals - start);
            name = without_prefix(name.substr(0, name.find_first_of(" \t\r\n")));
            rest.remove_prefix(equals + 1);
            const auto open = rest.find_first_of("\"'");
            const auto close = open == std::string_view::npos ? open : rest.find(rest[open], open + 1);
            if (close == std::string_view::npos)
                return {};
            if (name == wanted)
                return rest.substr(open + 1, close - open - 1);
            rest.remove_prefix(close + 1);
        }
    }

  private:
    static std::string_view without_prefix(std::string_view name) {
        const auto colon = name.find(':');
        return colon == std::string_view::npos ? name : name.substr(colon + 1);
    }
    std::string_view rest_, tag_, name_;
    std::size_t size_;
    bool closes_ = false, whole_ = false, damaged_ = false;
};

} // namespace core::exchange
