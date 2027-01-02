#include "core/cam/gcode_template.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace core::cam {
namespace {

/** The blocks of a template (R-CAM-025 C1); the last one is only there for a machine that can tap. */
constexpr std::array<std::string_view, 7> BLOCKS{"start", "end", "spindle_start", "spindle_stop", "bit_change", "probe", "spindle_reverse"};

/** The places that are filled in, by their names (C3). */
struct Place {
    std::string_view name;
    std::string Places::*text;
};
constexpr std::array<Place, 9> PLACES{{{"tool_number", &Places::tool_number},
                                       {"tool_name", &Places::tool_name},
                                       {"spindle_speed", &Places::spindle_speed},
                                       {"safe_height", &Places::safe_height},
                                       {"program_name", &Places::program_name},
                                       {"units", &Places::units},
                                       {"wait_time", &Places::wait_time},
                                       {"probe_depth", &Places::probe_depth},
                                       {"probe_feed", &Places::probe_feed}}};

/** What HackCAD itself writes, and all that a template may have for a controller that nobody named (C5). */
constexpr std::array<std::string_view, 15> GENERIC{"G0", "G1", "G2", "G3", "G4", "G17", "G20", "G21", "G54", "G90", "G94", "M0", "M2", "M3", "M5"};

/**
 * What Grbl 1.1 takes besides those: its own list, https://github.com/gnea/grbl/wiki/Grbl-v1.1-Commands (checked 2026-12-31). It has no M6 and
 * no canned cycles. M7 is left out, for it is only there when somebody built Grbl with it.
 */
constexpr std::array<std::string_view, 32> GRBL{"G10",   "G18",   "G19", "G28", "G28.1", "G30", "G30.1", "G38.2", "G38.3", "G38.4", "G38.5", "G40",
                                                "G43.1", "G49",   "G53", "G55", "G56",   "G57", "G58",   "G59",   "G61",   "G80",   "G91",   "G91.1",
                                                "G92",   "G92.1", "G93", "M1",  "M4",    "M8",  "M9",    "M30"};

/**
 * What other controllers take besides, by https://linuxcnc.org/docs/stable/html/gcode/g-code.html and m-code.html (checked 2026-12-31), and
 * that starts no spindle: a change of bit, mist, the length of a tool, how corners are taken, the zero as it was, a spindle that is told its
 * turns a minute, and how far a canned cycle goes back.
 */
constexpr std::array<std::string_view, 9> BESIDES{"G43", "G64", "G92.2", "G92.3", "G97", "G98", "G99", "M6", "M7"};

/** Commands that turn, stretch or move everything after them, or read arcs another way: what HackCAD writes would no longer mean what it says. */
constexpr std::array<std::string_view, 6> NEVER{"G16", "G51", "G52", "G68", "G90.1", "G95"};
/** And those that move the machine to a place that is not of the job, or move the zero: only a bit change needs them. */
constexpr std::array<std::string_view, 12> ONLY_AT_A_CHANGE{"G10", "G28", "G28.1", "G30", "G30.1", "G43", "G43.1", "G53", "G92", "G92.1", "G92.2", "G92.3"};

/**
 * Grbl takes these out of what it is sent and obeys them there and then, in a comment too: hold, go on and report.
 * https://github.com/gnea/grbl/wiki/Grbl-v1.1-Commands (checked 2026-12-31).
 */
constexpr std::string_view AT_ONCE = "!~?";

template <typename List, typename One> bool holds(const List &list, const One &one) { return std::ranges::find(list, one) != list.end(); }

std::string_view text_of(const Template &dialect, std::string_view name) {
    const auto found = dialect.blocks.find(name);
    return found == dialect.blocks.end() ? std::string_view() : std::string_view(found->second);
}

bool is_offset(std::string_view command) { return holds(std::array<std::string_view, 6>{"G54", "G55", "G56", "G57", "G58", "G59"}, command); }

/** What stands for the safe height when a block is looked at: no member types it by chance. */
constexpr double SAMPLE_HEIGHT = 432.1875;

/** A block as it may look in a file; a name is `_`, which can only be read in a comment. */
std::vector<std::string> sample_of(const Template &dialect, std::string_view block) {
    return filled(dialect, block, {.tool_number = "1", .tool_name = "_", .spindle_speed = "10000", .safe_height = "432.1875", .program_name = "_", .units = "mm", .wait_time = "3", .probe_depth = "-3.0625", .probe_feed = "51"});
}

/** What is said of a command that the controller does not know. */
std::string stranger(const Template &dialect) { return dialect.controller == "grbl" ? "Grbl does not know" : "not every controller knows"; }

/** Looks at the blocks of a machine, one after the other, and stops at the first thing that is wrong. */
class Checker {
  public:
    explicit Checker(const Machine &machine) : machine_(machine), dialect_(machine.dialect) {}

    std::optional<std::string> run() {
        for (const auto &[name, block] : dialect_.blocks) {
            if (!holds(BLOCKS, name))
                return "the block `" + name + "` is unknown";
            if (auto problem = places(name, block))
                return problem;
        }
        for (const auto name : BLOCKS)
            if (auto problem = lines(name))
                return problem;
        return whole();
    }

  private:
    static std::string where(std::string_view name, std::size_t line) { return "the block `" + std::string(name) + "`, line " + std::to_string(line) + ", "; }

    /** A named place that nobody fills in, or a brace that is not closed. */
    static std::optional<std::string> places(std::string_view name, std::string_view text) {
        const auto all = lines_of(text);
        for (std::size_t i = 0; i < all.size(); ++i) {
            const std::string_view line = all[i];
            for (std::size_t at = 0; (at = line.find_first_of("{}", at)) != std::string_view::npos; ++at) {
                if (line[at] == '}')
                    return where(name, i + 1) + "has a } without a {";
                const auto end = line.find_first_of("{}", at + 1);
                if (end == std::string_view::npos || line[end] != '}')
                    return where(name, i + 1) + "has a { without a }";
                const auto place = line.substr(at + 1, end - at - 1);
                if (std::ranges::find(PLACES, place, &Place::name) == PLACES.end())
                    return where(name, i + 1) + "has an unknown place {" + std::string(place) + "}";
                if (place.starts_with("probe_") && name != "probe")
                    return where(name, i + 1) + "has {" + std::string(place) + "}, which only the block `probe` may have";
                at = end;
            }
        }
        return {};
    }

    /** Each line as a controller gets it. A name outside of a comment cannot be read there, and is found that way. */
    std::optional<std::string> lines(std::string_view name) const {
        if (!has_block(dialect_, name))
            return {};
        const auto all = sample_of(dialect_, name);
        for (std::size_t i = 0; i < all.size(); ++i) {
            const auto line = read_line(all[i]);
            auto problem = line.problem;
            if (problem.empty() && all[i].size() > LONGEST_LINE)
                problem = "is longer than " + std::to_string(LONGEST_LINE) + " characters";
            if (problem.empty())
                problem = commands(name, line, all, i);
            if (!problem.empty())
                return where(name, i + 1) + problem;
        }
        return {};
    }

    std::string commands(std::string_view name, const GLine &line, const std::vector<std::string> &all, std::size_t at) const {
        for (const auto &word : line.words) {
            if (word.text == "G91" && !goes_back(all, at))
                return "has G91, and no G90 after it in the same block";
            if ((word.text == "G20" || word.text == "G21") && word.text != (machine_.units == "in" ? "G20" : "G21"))
                return "has " + word.text + ", which changes the units: this machine is set to " + (machine_.units == "in" ? "inches" : "millimetres");
            if ((word.letter == 'G' || word.letter == 'M') && !knows(dialect_, word.text))
                return "has " + word.text + ", which " + stranger(dialect_) + (understands(word.text) ? ". Leave it out, or name it in `commands` when you know that your controller or sending program takes it" : ". Leave it out");
            if (holds(NEVER, word.text))
                return "has " + word.text + ", which changes what the moves of the job mean";
            // trace: R-CAM-025.C11
            if ((word.letter == 'G' || word.letter == 'M') && !understands(word.text))
                return "has " + word.text + ". HackCAD does not know whether it starts the spindle, so no block may have it";
            if ((word.text == "M2" || word.text == "M30") && name != "end")
                return "has " + word.text + ", which ends the program there";
            if (word.text == "M3" && name != "spindle_start")
                return "has M3, which starts the spindle: only the block `spindle_start` may do that";
            if (word.text == "M4" && name != "spindle_reverse")
                return "has M4, which turns the spindle backwards: only the block `spindle_reverse` may do that";
            if (name != "bit_change" && name != "probe")
                if (auto problem = moves(word); !problem.empty())
                    return problem;
        }
        return {};
    }

    /** The other blocks stay where they are and go up at the most (C4). */
    static std::string moves(const GWord &word) {
        if (holds(std::array{'X', 'Y', 'I', 'J', 'A', 'B', 'C'}, word.letter))
            return "moves along " + std::string(1, word.letter) + ". This block may only go up to {safe_height}";
        if (word.letter == 'Z' && std::abs(word.value - SAMPLE_HEIGHT) > 1e-9)
            return "moves Z to a place of its own. This block may only go to {safe_height}";
        if (holds(std::array<std::string_view, 3>{"G1", "G2", "G3"}, word.text))
            return "has " + word.text + ". This block may only go up with G0";
        if (holds(ONLY_AT_A_CHANGE, word.text))
            return "has " + word.text + ", which moves the machine or its zero away from the job";
        return {};
    }

    static bool goes_back(const std::vector<std::string> &all, std::size_t at) {
        for (std::size_t i = at + 1; i < all.size(); ++i)
            if (read_line(all[i]).has("G90"))
                return true;
        return false;
    }

    bool any(std::string_view name, std::string_view command) const {
        return std::ranges::any_of(sample_of(dialect_, name), [&](const std::string &line) { return read_line(line).has(command); });
    }

    /** What the blocks have to do together. */
    std::optional<std::string> whole() const {
        for (const auto *name : {"start", "end"})
            if (!has_block(dialect_, name))
                return "the block `" + std::string(name) + "` is empty";
        std::string last;
        for (const auto &line : sample_of(dialect_, "end"))
            for (const auto &word : read_line(line).words)
                last = word.text;
        if (last != "M2" && last != "M30")
            return "the block `end` does not finish with M2 or M30, the end of the program";
        if (machine_.control == "gcode") {
            if (!any("spindle_start", "M3") || !contains("spindle_start", "S{spindle_speed}"))
                return "the block `spindle_start` does not start the spindle with M3 S{spindle_speed}";
            if (!any("spindle_stop", "M5"))
                return "the block `spindle_stop` does not stop the spindle with M5";
        }
        if (has_block(dialect_, "spindle_reverse") && (!any("spindle_reverse", "M4") || !contains("spindle_reverse", "S{spindle_speed}")))
            return "the block `spindle_reverse` does not turn the spindle backwards with M4 S{spindle_speed}";
        if (machine_.file_mode == "setup" && has_block(dialect_, "bit_change") && !any("bit_change", "M0") && !any("bit_change", "M6"))
            return "the block `bit_change` does not stop the machine: without M0, nobody can change the bit";
        return {};
    }

    bool contains(std::string_view name, std::string_view text) const { return text_of(dialect_, name).find(text) != std::string_view::npos; }

    const Machine &machine_;
    const Template &dialect_;
};

/** The letters behind the common marks above and below them; nothing for a sign that has no plain one. */
std::string_view plain_letter(std::uint32_t code) {
    struct Range {
        std::uint32_t first, last;
        std::string_view letter;
    };
    static constexpr std::array<Range, 41> RANGES{{{0xC0, 0xC3, "A"}, {0xC4, 0xC4, "Ae"}, {0xC5, 0xC5, "A"}, {0xC6, 0xC6, "Ae"}, {0xC7, 0xC7, "C"}, {0xC8, 0xCB, "E"},
                                                   {0xCC, 0xCF, "I"}, {0xD1, 0xD1, "N"}, {0xD2, 0xD5, "O"}, {0xD6, 0xD6, "Oe"}, {0xD7, 0xD7, "x"}, {0xD8, 0xD8, "O"},
                                                   {0xD9, 0xDB, "U"}, {0xDC, 0xDC, "Ue"}, {0xDD, 0xDD, "Y"}, {0xDF, 0xDF, "ss"}, {0xE0, 0xE3, "a"}, {0xE4, 0xE4, "ae"},
                                                   {0xE5, 0xE5, "a"}, {0xE6, 0xE6, "ae"}, {0xE7, 0xE7, "c"}, {0xE8, 0xEB, "e"}, {0xEC, 0xEF, "i"}, {0xF1, 0xF1, "n"},
                                                   {0xF2, 0xF5, "o"}, {0xF6, 0xF6, "oe"}, {0xF8, 0xF8, "o"}, {0xF9, 0xFB, "u"}, {0xFC, 0xFC, "ue"}, {0xFD, 0xFD, "y"},
                                                   {0xFF, 0xFF, "y"}, {0xB0, 0xB0, " deg"}, {0xB1, 0xB1, "+-"}, {0xB5, 0xB5, "u"}, {0xBC, 0xBC, "1/4"}, {0xBD, 0xBD, "1/2"},
                                                   {0xBE, 0xBE, "3/4"}, {0x2010, 0x2015, "-"}, {0x2018, 0x2019, "'"}, {0x201C, 0x201D, "\""}, {0x2033, 0x2033, "\""}}};
    const auto found = std::ranges::find_if(RANGES, [&](const Range &one) { return code >= one.first && code <= one.last; });
    return found == RANGES.end() ? std::string_view("_") : found->letter;
}

/** The sign that starts at a byte, and how many bytes it takes; a byte that starts none stands for itself. */
std::pair<std::uint32_t, std::size_t> sign_at(std::string_view text, std::size_t at) {
    const auto byte = [&](std::size_t i) { return static_cast<std::uint32_t>(static_cast<unsigned char>(text[i])); };
    const std::uint32_t first = byte(at);
    const std::size_t length = first >= 0xF0 ? 4 : first >= 0xE0 ? 3 : first >= 0xC0 ? 2 : 1;
    if (length == 1 || at + length > text.size())
        return {first < 0x80 ? first : 0xFFFD, 1};
    std::uint32_t code = first & (0xFFU >> (length + 1));
    for (std::size_t i = 1; i < length; ++i) {
        if ((byte(at + i) & 0xC0U) != 0x80U)
            return {0xFFFD, 1};
        code = code << 6U | (byte(at + i) & 0x3FU);
    }
    return {code, length};
}

} // namespace

std::optional<double> GLine::number(char letter) const {
    const auto found = std::ranges::find(words, letter, &GWord::letter);
    return found == words.end() ? std::nullopt : std::optional(found->value);
}

bool GLine::has(std::string_view command) const { return std::ranges::find(words, command, &GWord::text) != words.end(); }

GLine read_line(std::string_view line) {
    GLine result;
    const auto fail = [&](std::string why) {
        result.problem = std::move(why);
        return result;
    };
    if (std::ranges::any_of(line, [](unsigned char sign) { return sign >= 0x7F || (sign < 0x20 && sign != '\t'); }))
        return fail("has a character that a controller may not read");
    if (const auto at = line.find_first_of(AT_ONCE); at != std::string_view::npos)
        return fail("has a " + std::string(1, line[at]) + ", which Grbl obeys at once wherever it stands");
    for (std::size_t i = 0; i < line.size();) {
        const char sign = line[i];
        if (sign == ' ' || sign == '\t') {
            ++i;
        } else if (sign == ';') {
            result.comment += line.substr(i + 1);
            break;
        } else if (sign == '(') {
            const auto end = line.find_first_of("()", i + 1);
            if (end == std::string_view::npos || line[end] != ')')
                return fail("has a ( without a )");
            result.comment += line.substr(i + 1, end - i - 1);
            i = end + 1;
        } else {
            const char letter = sign >= 'a' && sign <= 'z' ? static_cast<char>(sign - 'a' + 'A') : sign;
            std::size_t from = i + 1;
            while (from < line.size() && line[from] == ' ')
                ++from;
            const auto end = std::min(line.find_first_not_of("+-.0123456789", from), line.size());
            double value = 0;
            const char *begin = line.data() + from + (from < end && line[from] == '+' ? 1 : 0);
            const auto [stop, error] = std::from_chars(begin, line.data() + end, value, std::chars_format::fixed);
            if (letter < 'A' || letter > 'Z' || error != std::errc() || stop != line.data() + end)
                return fail("has `" + std::string(line.substr(i, std::min(line.find(' ', i), line.size()) - i)) + "`, which is no G-code");
            auto text = std::string(line.substr(from, end - from));
            if (letter == 'G' || letter == 'M') {
                text.erase(0, std::min(text.find_first_not_of('0'), text.size()));
                if (text.empty() || text.front() == '.')
                    text.insert(0, "0");
            }
            result.words.push_back({letter, value, letter + text});
            i = end;
        }
    }
    return result;
}

std::vector<std::string> lines_of(std::string_view text) {
    std::vector<std::string> result;
    for (std::size_t from = 0; from < text.size();) {
        const auto end = std::min(text.find('\n', from), text.size());
        auto line = text.substr(from, end - from);
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ' || line.back() == '\t'))
            line.remove_suffix(1);
        result.emplace_back(line);
        from = end + 1;
    }
    return result;
}

// trace: R-CAM-026.C3
std::vector<std::string> filled(const Template &dialect, std::string_view block, const Places &places) {
    auto result = lines_of(text_of(dialect, block));
    for (auto &line : result) {
        // First what has a fixed length, then the names in the room that is left.
        for (const bool names : {false, true})
            for (const auto &place : PLACES) {
                if ((place.name == "tool_name" || place.name == "program_name") != names)
                    continue;
                const auto mark = "{" + std::string(place.name) + "}";
                for (std::size_t at = 0; (at = line.find(mark, at)) != std::string::npos;) {
                    auto text = places.*place.text;
                    if (const std::size_t rest = line.size() - mark.size(); names && rest + text.size() > LONGEST_LINE)
                        text.resize(rest < LONGEST_LINE ? LONGEST_LINE - rest : 0);
                    line.replace(at, mark.size(), text);
                    at += text.size();
                }
            }
    }
    return result;
}

bool has_block(const Template &dialect, std::string_view block) { return text_of(dialect, block).find_first_not_of(" \t\r\n") != std::string_view::npos; }

std::string offset_of(const Template &dialect) {
    std::string result = "G54";
    for (const auto &line : sample_of(dialect, "start"))
        for (const auto &word : read_line(line).words)
            if (is_offset(word.text))
                result = word.text;
    return result;
}

bool knows(const Template &dialect, std::string_view command) {
    return holds(GENERIC, command) || (dialect.controller == "grbl" && holds(GRBL, command)) ||
           std::ranges::any_of(dialect.commands, [&](const std::string &one) { return read_line(one).has(command); }); // a member may write m06
}

bool understands(std::string_view command) { return holds(GENERIC, command) || holds(GRBL, command) || holds(BESIDES, command); }

bool only_at_a_change(std::string_view command) { return holds(ONLY_AT_A_CHANGE, command); }

// trace: R-CAM-025.C2, R-CAM-025.C3, R-CAM-025.C4
std::optional<std::string> template_problem(const Machine &machine) {
    const auto &extension = machine.dialect.extension;
    if (extension.find_first_not_of(" \t\r\n") == std::string::npos)
        return "the file extension is missing";
    if (extension.size() > 8 || extension.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789") != std::string::npos)
        return "the file extension may only have letters and digits";
    return Checker(machine).run();
}

// trace: R-CAM-025.C8
std::string plain(std::string_view text) {
    std::string result;
    for (std::size_t i = 0; i < text.size();) {
        const auto [code, length] = sign_at(text, i);
        i += length;
        if (code >= 0x80)
            result += plain_letter(code);
        else if (code < 0x20 || code == 0x7F)
            result += ' ';
        else if (std::string_view("();%{}!~?").find(static_cast<char>(code)) != std::string_view::npos)
            result += ' ';
        else
            result += static_cast<char>(code);
    }
    std::string once; // a gap is one space wide
    for (const char sign : result)
        if (sign != ' ' || (!once.empty() && once.back() != ' '))
            once += sign;
    while (!once.empty() && once.back() == ' ')
        once.pop_back();
    return once;
}

} // namespace core::cam
