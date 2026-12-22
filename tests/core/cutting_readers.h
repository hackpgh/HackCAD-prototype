// Readers of DXF and SVG files for the tests of cutting files (R-XCH-010, R-XCH-011). They share nothing with the writers: they read
// the text as a program that opens the file would, and say what is wrong with it.
#pragma once

#include <cctype>
#include <cstddef>
#include <cstdlib>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace readers {

// One object of a DXF file: its type and its group codes in order.
struct DxfObject {
    std::string type;
    std::vector<std::pair<int, std::string>> groups;

    // The values of a code, in order.
    std::vector<std::string> all(int code) const {
        std::vector<std::string> result;
        for (const auto &[c, value] : groups)
            if (c == code)
                result.push_back(value);
        return result;
    }
    std::string text(int code) const {
        const auto found = all(code);
        if (found.empty())
            throw std::runtime_error(type + " has no group " + std::to_string(code));
        return found.front();
    }
    double number(int code) const { return std::strtod(text(code).c_str(), nullptr); }
    bool has(int code) const { return !all(code).empty(); }
};

// A polyline with its vertices.
struct DxfPolyline {
    std::string layer;
    bool closed = false;
    std::vector<std::pair<double, double>> points;
};

struct Dxf {
    std::vector<std::string> problems;                      // Empty for a file that reads without an error.
    std::map<std::string, std::vector<std::string>> header; // By variable: its values.
    std::map<std::string, std::vector<DxfObject>> tables;   // By table: its entries.
    std::vector<DxfObject> entities;                        // Except vertices and the end of a polyline.
    std::vector<DxfPolyline> polylines;
    std::vector<DxfObject> blocks, objects;
    std::vector<double> zs;                                 // Every z of the entities.

    // How many entities of a type are on a layer.
    int count(const std::string &layer, const std::string &type) const {
        int result = 0;
        for (const auto &entity : entities)
            if (entity.type == type && entity.has(8) && entity.text(8) == layer)
                ++result;
        return result;
    }
    const DxfObject *layer(const std::string &name) const {
        const auto found = tables.find("LAYER");
        if (found != tables.end())
            for (const auto &entry : found->second)
                if (entry.has(2) && entry.text(2) == name)
                    return &entry;
        return nullptr;
    }
};

inline std::string trimmed(const std::string &text) {
    const auto first = text.find_first_not_of(" \t");
    if (first == std::string::npos)
        return {};
    return text.substr(first, text.find_last_not_of(" \t") - first + 1);
}

// Reads a DXF file in ASCII: pairs of lines, sections, tables, entities, and in AutoCAD 2000 unique handles below $HANDSEED.
inline Dxf read_dxf(const std::string &text) {
    Dxf dxf;
    std::vector<std::string> lines;
    std::size_t start = 0;
    while (start < text.size()) {
        auto end = text.find('\n', start);
        if (end == std::string::npos)
            end = text.size();
        std::string line = text.substr(start, end - start);
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        lines.push_back(line);
        start = end + 1;
    }
    if (lines.size() % 2 != 0) {
        dxf.problems.push_back("an odd number of lines");
        return dxf;
    }
    std::vector<std::pair<int, std::string>> pairs;
    for (std::size_t i = 0; i < lines.size(); i += 2) {
        const auto code = trimmed(lines[i]);
        char *end = nullptr;
        const long number = std::strtol(code.c_str(), &end, 10);
        if (code.empty() || *end != '\0') {
            dxf.problems.push_back("line " + std::to_string(i + 1) + " is no group code: " + code);
            return dxf;
        }
        pairs.emplace_back(static_cast<int>(number), lines[i + 1]);
    }
    if (pairs.empty() || pairs.back() != std::pair<int, std::string>{0, "EOF"})
        dxf.problems.push_back("no EOF at the end");
    // Objects: each starts at a group 0.
    std::vector<DxfObject> objects;
    for (const auto &[code, value] : pairs) {
        if (code == 0)
            objects.push_back({value, {}});
        else if (objects.empty())
            dxf.problems.push_back("a group before the first object");
        else
            objects.back().groups.emplace_back(code, value);
    }
    std::string section, table;
    DxfPolyline *polyline = nullptr;
    std::set<std::string> handles;
    for (const auto &object : objects) {
        const bool header = object.type == "SECTION" && object.has(2) && object.text(2) == "HEADER"; // its 5 is $HANDSEED
        for (const int code : {5, 105})
            for (const auto &handle : header ? std::vector<std::string>{} : object.all(code))
                if (!handles.insert(handle).second)
                    dxf.problems.push_back("the handle " + handle + " twice");
        if (object.type == "SECTION") {
            if (!section.empty())
                dxf.problems.push_back("a section in " + section);
            section = object.has(2) ? object.text(2) : "?";
            // The header's variables follow `2 HEADER` in the same group list: there is no 0 between them.
            if (section == "HEADER") {
                std::string variable;
                for (const auto &[code, value] : object.groups)
                    if (code == 9)
                        variable = value;
                    else if (!variable.empty())
                        dxf.header[variable].push_back(trimmed(value));
            }
        } else if (object.type == "ENDSEC") {
            if (section.empty())
                dxf.problems.push_back("ENDSEC outside a section");
            section.clear();
        } else if (object.type == "EOF") {
            if (!section.empty())
                dxf.problems.push_back("EOF in " + section);
        } else if (section == "HEADER") {
            dxf.problems.push_back(object.type + " in the header");
        } else if (section == "TABLES") {
            if (object.type == "TABLE")
                table = object.has(2) ? object.text(2) : "?";
            else if (object.type == "ENDTAB")
                table.clear();
            else if (table.empty() || object.type != table)
                dxf.problems.push_back(object.type + " outside its table");
            else
                dxf.tables[table].push_back(object);
        } else if (section == "BLOCKS") {
            dxf.blocks.push_back(object);
        } else if (section == "ENTITIES") {
            for (const int code : {30, 31})
                for (const auto &z : object.all(code))
                    dxf.zs.push_back(std::strtod(z.c_str(), nullptr));
            if (object.type == "VERTEX") {
                if (!polyline)
                    dxf.problems.push_back("a VERTEX outside a POLYLINE");
                else
                    polyline->points.emplace_back(object.number(10), object.number(20));
            } else if (object.type == "SEQEND") {
                if (!polyline)
                    dxf.problems.push_back("a SEQEND outside a POLYLINE");
                polyline = nullptr;
            } else {
                if (polyline)
                    dxf.problems.push_back("a POLYLINE without SEQEND");
                dxf.entities.push_back(object);
                if (object.type == "POLYLINE") {
                    dxf.polylines.push_back({object.text(8), object.has(70) && (std::atoi(object.text(70).c_str()) & 1) != 0, {}});
                    polyline = &dxf.polylines.back();
                }
            }
        } else if (section == "OBJECTS") {
            dxf.objects.push_back(object);
        } else if (section != "CLASSES") {
            dxf.problems.push_back(object.type + " outside a section");
        }
    }
    const auto version = dxf.header["$ACADVER"];
    if (version.empty())
        dxf.problems.push_back("no $ACADVER");
    else if (version.front() == "AC1015") {
        if (dxf.header["$HANDSEED"].empty())
            dxf.problems.push_back("no $HANDSEED");
        else {
            const auto seed = std::strtoul(dxf.header["$HANDSEED"].front().c_str(), nullptr, 16);
            for (const auto &handle : handles)
                if (std::strtoul(handle.c_str(), nullptr, 16) >= seed)
                    dxf.problems.push_back("the handle " + handle + " is not below $HANDSEED");
        }
        for (const auto &entity : dxf.entities)
            if (!entity.has(5) || !entity.has(330) || entity.all(100).size() < 2)
                dxf.problems.push_back(entity.type + " without a handle, owner or subclass");
        for (const auto &entity : dxf.entities)
            if (entity.has(330) && !handles.contains(entity.text(330)))
                dxf.problems.push_back(entity.type + " is owned by " + entity.text(330) + ", which is not there");
    }
    for (const auto &entity : dxf.entities)
        if (!entity.has(8) || !dxf.layer(entity.text(8)))
            dxf.problems.push_back(entity.type + " on a layer the table does not have");
    return dxf;
}

// An element of an SVG file.
struct XmlElement {
    std::string name;
    std::map<std::string, std::string> attributes;
    std::vector<XmlElement> children;
    std::string text; // What is between its tags that is not an element, trimmed.

    std::string at(const std::string &name_of) const {
        const auto found = attributes.find(name_of);
        return found == attributes.end() ? std::string() : found->second;
    }
    // All elements below it, at any depth, with a name.
    void find(const std::string &wanted, std::vector<const XmlElement *> &out) const {
        for (const auto &child : children) {
            if (child.name == wanted)
                out.push_back(&child);
            child.find(wanted, out);
        }
    }
    std::vector<const XmlElement *> all(const std::string &wanted) const {
        std::vector<const XmlElement *> result;
        find(wanted, result);
        return result;
    }
};

// A strict reader of XML as an SVG file uses it: a declaration, elements, quoted attributes once each, tags that match, entities.
class XmlReader {
public:
    explicit XmlReader(std::string text) : text_(std::move(text)) {}

    XmlElement read() {
        skip_space();
        if (text_.compare(at_, 5, "<?xml") == 0) {
            const auto end = text_.find("?>", at_);
            if (end == std::string::npos)
                throw std::runtime_error("the declaration does not end");
            at_ = end + 2;
        }
        skip_space();
        auto root = element();
        skip_space();
        if (at_ != text_.size())
            throw std::runtime_error("something after the root element");
        return root;
    }

private:
    void skip_space() {
        while (at_ < text_.size() && std::isspace(static_cast<unsigned char>(text_[at_])))
            ++at_;
    }
    std::string name() {
        const auto from = at_;
        while (at_ < text_.size() && (std::isalnum(static_cast<unsigned char>(text_[at_])) || text_[at_] == ':' || text_[at_] == '-' ||
                                      text_[at_] == '_' || text_[at_] == '.'))
            ++at_;
        if (from == at_)
            throw std::runtime_error("a name was expected at " + std::to_string(at_));
        return text_.substr(from, at_ - from);
    }
    void expect(char c) {
        if (at_ >= text_.size() || text_[at_] != c)
            throw std::runtime_error(std::string("'") + c + "' was expected at " + std::to_string(at_));
        ++at_;
    }
    static void check_text(const std::string &text) {
        for (std::size_t i = 0; i < text.size(); ++i)
            if (text[i] == '<' || (text[i] == '&' && text.find(';', i) == std::string::npos))
                throw std::runtime_error("an unescaped character in " + text);
    }
    XmlElement element() {
        expect('<');
        XmlElement result;
        result.name = name();
        for (;;) {
            skip_space();
            if (at_ < text_.size() && (text_[at_] == '/' || text_[at_] == '>'))
                break;
            const auto key = name();
            skip_space();
            expect('=');
            skip_space();
            const char quote = at_ < text_.size() ? text_[at_] : '\0';
            if (quote != '"' && quote != '\'')
                throw std::runtime_error("an attribute without quotes: " + key);
            const auto end = text_.find(quote, ++at_);
            if (end == std::string::npos)
                throw std::runtime_error("an attribute that does not end: " + key);
            auto value = text_.substr(at_, end - at_);
            check_text(value);
            if (!result.attributes.emplace(key, std::move(value)).second)
                throw std::runtime_error("the attribute " + key + " twice");
            at_ = end + 1;
        }
        if (text_[at_] == '/') {
            ++at_;
            expect('>');
            return result;
        }
        expect('>');
        for (;;) {
            const auto next = text_.find('<', at_);
            if (next == std::string::npos)
                throw std::runtime_error("<" + result.name + "> does not end");
            const auto between = text_.substr(at_, next - at_);
            check_text(between);
            result.text += trimmed(between);
            at_ = next;
            if (text_.compare(at_, 2, "</") == 0) {
                at_ += 2;
                if (name() != result.name)
                    throw std::runtime_error("</...> does not match <" + result.name + ">");
                skip_space();
                expect('>');
                return result;
            }
            result.children.push_back(element());
        }
    }

    std::string text_;
    std::size_t at_ = 0;
};

// One command of path data with its numbers, as absolute coordinates are written.
struct PathCommand {
    char letter;
    std::vector<double> numbers;
};

// Reads path data; throws when a command has the wrong count of numbers.
inline std::vector<PathCommand> read_path(const std::string &data) {
    std::vector<PathCommand> result;
    std::size_t at = 0;
    const auto skip = [&] {
        while (at < data.size() && (std::isspace(static_cast<unsigned char>(data[at])) || data[at] == ','))
            ++at;
    };
    for (skip(); at < data.size(); skip()) {
        if (std::isalpha(static_cast<unsigned char>(data[at]))) {
            result.push_back({data[at++], {}});
            continue;
        }
        if (result.empty())
            throw std::runtime_error("numbers before the first command");
        char *end = nullptr;
        const double number = std::strtod(data.c_str() + at, &end);
        if (end == data.c_str() + at)
            throw std::runtime_error("not a number at " + std::to_string(at) + " of " + data);
        result.back().numbers.push_back(number);
        at = static_cast<std::size_t>(end - data.c_str());
    }
    const std::map<char, std::size_t> counts{{'M', 2}, {'L', 2}, {'C', 6}, {'A', 7}, {'Z', 0}};
    for (const auto &command : result) {
        const auto count = counts.find(command.letter);
        if (count == counts.end())
            throw std::runtime_error(std::string("an unexpected command ") + command.letter);
        if (command.numbers.size() != count->second)
            throw std::runtime_error(std::string("the command ") + command.letter + " has " + std::to_string(command.numbers.size()) + " numbers");
    }
    return result;
}

} // namespace readers
