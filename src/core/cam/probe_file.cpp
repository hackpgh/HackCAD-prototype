#include "core/cam/probe_file.h"

#include "core/cam/gcode_header.h"
#include "core/cam/gcode_template.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <initializer_list>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::cam {
namespace {

using cutting::Point;

constexpr double INCH = 25.4;

/** What stands for the depth and the feed when the block is looked at: no member types them by chance. */
constexpr const char *SAMPLE_DEPTH = "-3.0625", *SAMPLE_FEED = "51";

/** A length along an axis as the file has it. */
double in_file(const Machine &machine, std::size_t axis, double length) {
    return length * machine.axes.at(axis).direction * machine.axes.at(axis).scale / (machine.units == "in" ? INCH : 1);
}

/** And as it is in the setup, in mm. */
double in_setup(const Machine &machine, std::size_t axis, double value) {
    return value / (machine.axes.at(axis).direction * machine.axes.at(axis).scale) * (machine.units == "in" ? INCH : 1);
}

std::string number(double value, bool inch) {
    const std::int64_t count = std::llround(value * (inch ? 10000 : 1000));
    const std::size_t places = inch ? 4 : 3;
    auto digits = std::to_string(std::abs(count));
    if (digits.size() <= places)
        digits.insert(0, places + 1 - digits.size(), '0');
    digits.insert(digits.size() - places, 1, '.');
    return count < 0 ? "-" + digits : digits;
}

std::string length(const Machine &machine, std::size_t axis, double value) { return number(in_file(machine, axis, value), machine.units == "in"); }

double probe_feed(const Machine &machine) { return std::min(PROBE_FEED, machine.feed_z.value_or(PROBE_FEED)); }

Places places_of(const Probing &probing) {
    const auto &machine = probing.machine;
    return {.tool_number = "1",
            .tool_name = "probe",
            .spindle_speed = "0",
            .safe_height = length(machine, 2, probing.safe),
            .program_name = plain(probing.stem),
            .units = machine.units,
            .wait_time = "3",
            .probe_depth = length(machine, 2, -PROBE_DEPTH),
            .probe_feed = number(probe_feed(machine) / (machine.units == "in" ? INCH : 1), machine.units == "in")};
}

bool one_of(std::string_view command, std::initializer_list<std::string_view> list) { return std::ranges::find(list, command) != list.end(); }

/** What is wrong with the lines of a probing block, filled in with a depth and a feed that are known. */
std::string block_fault(const Machine &machine) {
    int probes = 0;
    for (const auto &text : filled(machine.dialect, "probe", {.tool_number = "1", .tool_name = "_", .spindle_speed = "0", .safe_height = "432.1875", .program_name = "_", .units = machine.units, .wait_time = "3", .probe_depth = SAMPLE_DEPTH, .probe_feed = SAMPLE_FEED})) {
        const auto line = read_line(text);
        if (!line.problem.empty())
            return "a line of it " + line.problem;
        const bool probing = line.has("G38.2"), waiting = line.has("G4");
        for (const auto &word : line.words) {
            const bool command = word.letter == 'G' || word.letter == 'M';
            if (command && !one_of(word.text, {"G38.2", "G90", "G94", "G4"}))
                return "it has " + word.text + ", and only G38.2, G90, G94 and G4 may be in it";
            if (!command && !(probing && (word.letter == 'Z' || word.letter == 'F')) && !(waiting && word.letter == 'P'))
                return "it has " + word.text + " where that does not belong";
        }
        if (!probing)
            continue;
        ++probes;
        if (waiting || line.number('Z') != std::strtod(SAMPLE_DEPTH, nullptr) || line.number('F') != std::strtod(SAMPLE_FEED, nullptr))
            return "its probing move is not G38.2 Z{probe_depth} F{probe_feed}";
    }
    return probes == 1 ? "" : "it needs one line G38.2 Z{probe_depth} F{probe_feed}, and no second one";
}

/** Goes through the file as the machine does, and knows nothing of how it was written but the points. */
class ProbeReader {
  public:
    explicit ProbeReader(const Probing &probing) : probing_(probing), machine_(probing.machine) {}

    std::optional<Fault> run(std::string_view text) {
        const auto lines = lines_of(text);
        for (std::size_t i = 0; i < lines.size(); ++i) {
            if (lines[i].size() > LONGEST_LINE)
                return Fault{i + 1, "it is longer than " + std::to_string(LONGEST_LINE) + " characters"};
            if (auto wrong = take(read_line(lines[i])); !wrong.empty())
                return Fault{i + 1, std::move(wrong)};
        }
        if (next_ != probing_.points.size())
            return Fault{lines.size(), "it ends after " + std::to_string(next_) + " of " + std::to_string(probing_.points.size()) + " points"};
        if (!ended_)
            return Fault{lines.size(), "the program has no end"};
        return {};
    }

  private:
    std::string take(const GLine &line) {
        if (!line.problem.empty())
            return "it " + line.problem;
        if (line.words.empty())
            return {};
        if (ended_)
            return "something comes after the end of the program";
        for (const auto &word : line.words)
            if (auto wrong = command(word); !wrong.empty())
                return wrong;
        const auto x = line.number('X'), y = line.number('Y'), z = line.number('Z');
        if (line.has("G38.2"))
            return probe(line, x || y, z);
        if (!x && !y && !z)
            return {};
        if (!line.has("G0"))
            return "a move does not say how";
        return go(x, y, z);
    }

    std::string command(const GWord &word) {
        if (word.letter == 'M') {
            if (one_of(word.text, {"M2", "M30"}))
                ended_ = true;
            return one_of(word.text, {"M0", "M1", "M2", "M5", "M9", "M30"}) ? "" : word.text + " has nothing to do in a file that only measures";
        }
        if (word.letter != 'G')
            return word.letter == 'S' && word.value > 0 ? "a speed of the spindle is in it" : "";
        if (word.text == (machine_.units == "in" ? "G20" : "G21")) {
            units_ = true;
            return {};
        }
        if (word.text == "G90") {
            absolute_ = true;
            return {};
        }
        return one_of(word.text, {"G0", "G4", "G17", "G38.2", "G40", "G49", "G80", "G91.1", "G94"}) || word.text == offset_of(machine_.dialect) ? "" : word.text + " has nothing to do in a file that only measures";
    }

    std::string go(std::optional<double> x, std::optional<double> y, std::optional<double> z) {
        if (!units_ || !absolute_)
            return "it moves before its units and G90 are set";
        if (z) {
            if (x || y)
                return "it goes sideways and down in one move";
            if (std::abs(in_setup(machine_, 2, *z) - probing_.safe) > READ_BACK)
                return "it goes to another height than the safe one";
            high_ = true;
            return {};
        }
        if (!high_)
            return "it goes sideways below the safe height";
        if (x)
            x_ = in_setup(machine_, 0, *x);
        if (y)
            y_ = in_setup(machine_, 1, *y);
        return {};
    }

    std::string probe(const GLine &line, bool sideways, std::optional<double> z) {
        if (sideways || !z)
            return "a probing move has to go straight down";
        if (!high_ || !x_ || !y_)
            return "a probing move does not begin over its point";
        if (std::abs(in_setup(machine_, 2, *z) + PROBE_DEPTH) > READ_BACK)
            return "a probing move does not end 3 mm below the zero";
        const double feed = line.number('F').value_or(0) * (machine_.units == "in" ? INCH : 1);
        if (!(feed > 0 && feed <= PROBE_FEED + 0.01))
            return "a probing move is too fast, or has no feed";
        if (next_ >= probing_.points.size() || cutting::apart({*x_, *y_}, probing_.points[next_]) > READ_BACK)
            return "a probing move is not at point " + std::to_string(next_ + 1);
        ++next_;
        high_ = false;
        return {};
    }

    const Probing &probing_;
    const Machine &machine_;
    std::optional<double> x_, y_;
    bool high_ = false, units_ = false, absolute_ = false, ended_ = false;
    std::size_t next_ = 0;
};

} // namespace

std::string no_probe(const Machine &machine) {
    if (!machine.probe)
        return machine.name + " has no probe, so the points are measured by hand.";
    if (!has_block(machine.dialect, "probe"))
        return "The template of " + machine.name + " has no block for its probe, so the points are measured by hand.";
    if (const auto problem = template_problem(machine))
        return "The template of " + machine.name + " cannot be used: " + *problem + ". The points are measured by hand.";
    if (const auto fault = block_fault(machine); !fault.empty())
        return "The block for the probe of " + machine.name + " cannot be used: " + fault + ". The points are measured by hand.";
    return {};
}

std::variant<NamedText, std::string> probe_file(const Probing &probing) {
    const auto &machine = probing.machine;
    if (auto reason = no_probe(machine); !reason.empty())
        return reason;
    if (const auto blocking = blockers(machine); !blocking.empty())
        return machine.name + " is not ready: " + short_text(blocking) + ". Finish its setup first.";
    if (probing.points.empty() || !std::isfinite(probing.safe) || probing.safe <= 0)
        return "There is nothing to measure.";
    if (*machine.travel[2] < probing.safe + PROBE_DEPTH)
        return machine.name + " cannot move far enough along Z to measure from a safe height. Measure the points by hand.";
    NamedText file{.name = file_slug(probing.stem) + "-PROBE." + machine.dialect.extension, .text = {}};
    const auto add = [&](const std::string &line) {
        if (!line.empty())
            file.text += line + "\n";
    };
    const auto places = places_of(probing);
    const auto block = [&](std::string_view name) { std::ranges::for_each(filled(machine.dialect, name, places), add); };
    const auto modes = [&] {
        add(machine.units == "in" ? "G20" : "G21");
        add("G90 G17 G94");
        add(offset_of(machine.dialect));
    };
    std::vector<std::string> heading;
    for (const auto &one : probing.heading)
        say(heading, plain(one));
    std::ranges::for_each(heading, add);
    modes();
    block("start");
    modes();
    const auto up = "G0 Z" + places.safe_height;
    add(up);
    for (const auto &point : probing.points) {
        add("G0 X" + length(machine, 0, point.x) + " Y" + length(machine, 1, point.y));
        block("probe");
        add(up);
    }
    block("end");
    if (const auto fault = read_probe_file(probing, file.text))
        return "The probing file was not made. Its line " + std::to_string(fault->line) + " is not right: " + fault->text + ".";
    return file;
}

std::optional<Fault> read_probe_file(const Probing &probing, std::string_view text) { return ProbeReader(probing).run(text); }

} // namespace core::cam
