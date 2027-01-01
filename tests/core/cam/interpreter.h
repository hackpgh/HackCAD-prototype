/**
 * @file
 * Reads files for a machine as a controller does, and says what is wrong with them. It shares nothing with the writer or with the reader of
 * the program itself (R-CAM-024 C18): a mistake that both of those have shows here.
 */
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <numbers>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace interpreter {

struct Place {
    double x = 0, y = 0, z = 0;
};

/** A movement whose both ends are known, in mm as the machine counts them. */
struct Motion {
    enum class Kind { rapid, line, arc };
    Kind kind = Kind::rapid;
    Place from, to;
    double centre_x = 0, centre_y = 0;
    bool counterclockwise = false;
    double feed = 0; ///< In mm/min.
    double speed = 0; ///< Of the spindle, or 0 while it stands.
    int line = 0;
    int bit = 0; ///< How many bits were fitted in this file before.

    /** A place on the way, `part` from 0 to 1. */
    Place at(double part) const {
        const double z = from.z + (to.z - from.z) * part;
        if (kind != Kind::arc)
            return {from.x + (to.x - from.x) * part, from.y + (to.y - from.y) * part, z};
        const double begin = std::atan2(from.y - centre_y, from.x - centre_x);
        double turn = std::atan2(to.y - centre_y, to.x - centre_x) - begin;
        while (counterclockwise && turn <= 1e-9)
            turn += 2 * std::numbers::pi;
        while (!counterclockwise && turn >= -1e-9)
            turn -= 2 * std::numbers::pi;
        const double radius = std::hypot(from.x - centre_x, from.y - centre_y) * (1 - part) + std::hypot(to.x - centre_x, to.y - centre_y) * part;
        return {centre_x + radius * std::cos(begin + turn * part), centre_y + radius * std::sin(begin + turn * part), z};
    }
    double length() const {
        if (kind != Kind::arc)
            return std::hypot(to.x - from.x, to.y - from.y, to.z - from.z);
        double all = 0;
        for (int i = 0; i < 64; ++i) {
            const auto a = at(i / 64.0), b = at((i + 1) / 64.0);
            all += std::hypot(b.x - a.x, b.y - a.y, b.z - a.z);
        }
        return all;
    }
};

struct Stop {
    int line = 0;
    std::string words;       ///< The comment beside it.
    std::optional<double> z; ///< Where the bit is, when that is known.
};

/** What a file has to keep to; heights as the machine counts them, in mm. */
struct Rules {
    double safe = 0;       ///< Nothing goes sideways at a rapid below.
    double over = 0;       ///< No rapid ends below.
    double gently = 0;     ///< Every movement is a cut of at most this feed, also those from a place that is not known; 0 for a usual file.
    bool turns = true;     ///< The spindle has to turn for a cut.
    bool arcs = false;     ///< The file has to say from where the centre of an arc counts.
    bool by_hand = false;  ///< No command switches the spindle.
    double low = -1e9, high = 1e9;
    std::array<double, 3> factors{1, 1, 1}; ///< What the machine counts for each mm of X, Y and Z, negative when it counts the other way; taken out again of all that is read.
};

struct Reading {
    std::vector<std::string> faults;
    std::vector<std::string> comments; ///< Those before the first command.
    std::vector<Motion> motions;
    std::vector<Stop> stops;
    std::set<std::string> commands;
    std::optional<Place> first; ///< The first movement of all goes here; only its height counts.
    bool ended = false, turning = false;
    std::string all() const {
        std::string result;
        for (std::size_t i = 0; i < std::min<std::size_t>(faults.size(), 8); ++i)
            result += faults[i] + "\n";
        return result;
    }
};

class Machine {
  public:
    explicit Machine(const Rules &rules) : rules_(rules) {}

    Reading run(const std::string &text) {
        if (text.empty() || text.back() != '\n')
            fault("the last line does not end");
        std::istringstream lines(text);
        for (std::string line; std::getline(lines, line);) {
            ++number_;
            take(line);
        }
        if (!out_.ended)
            fault("no end of program");
        if (out_.turning)
            fault("the spindle still turns at the end");
        if (!z_ || *z_ < rules_.safe - NEAR)
            fault("the bit is not up at the end");
        return std::move(out_);
    }

  private:
    static constexpr double NEAR = 0.003;

    void fault(const std::string &text) { out_.faults.push_back("line " + std::to_string(number_) + ": " + text); }

    /** Splits a line into its words and its comment. */
    std::vector<std::pair<char, std::string>> words(const std::string &line, std::string &comment) {
        std::vector<std::pair<char, std::string>> result;
        for (std::size_t i = 0; i < line.size();) {
            const char c = line[i];
            if (c == ' ') {
                ++i;
            } else if (c == '(') {
                const auto close = line.find(')', i);
                if (close == std::string::npos) {
                    fault("a comment that does not end");
                    return result;
                }
                comment += line.substr(i + 1, close - i - 1);
                if (comment.find('(') != std::string::npos)
                    fault("a comment in a comment");
                i = close + 1;
            } else if (c >= 'A' && c <= 'Z') {
                std::size_t end = i + 1;
                while (end < line.size() && (std::string("+-.").find(line[end]) != std::string::npos || (line[end] >= '0' && line[end] <= '9')))
                    ++end;
                if (end == i + 1)
                    fault(std::string("no number after ") + c);
                result.emplace_back(c, line.substr(i + 1, end - i - 1));
                i = end;
            } else {
                fault(std::string("a character that is no G-code: ") + c);
                return result;
            }
        }
        return result;
    }

    /** A number with a point, read without the settings of the system. */
    double value(const std::string &text) {
        double whole = 0, part = 0, scale = 1;
        bool behind = false, minus = false;
        for (std::size_t i = 0; i < text.size(); ++i) {
            const char c = text[i];
            if (c == '-' && i == 0)
                minus = true;
            else if (c == '.' && !behind)
                behind = true;
            else if (c >= '0' && c <= '9' && behind)
                part += (c - '0') * (scale /= 10);
            else if (c >= '0' && c <= '9')
                whole = whole * 10 + (c - '0');
            else
                fault("no number: " + text);
        }
        return (minus ? -1 : 1) * (whole + part);
    }

    double factor(char axis) const { return rules_.factors[static_cast<std::size_t>(axis - 'X')]; }

    double length(const std::string &text) {
        if (!unit_)
            fault("a length before the units");
        const auto point = text.find('.');
        const std::size_t places = point == std::string::npos ? 0 : text.size() - point - 1;
        if (places != (unit_ == 25.4 ? 4 : 3))
            fault("a length with " + std::to_string(places) + " places: " + text);
        return value(text) * unit_.value_or(1);
    }

    void take(const std::string &line) {
        if (line.size() > 70)
            fault("longer than 70 characters");
        for (const char c : line)
            if (c < 32 || c > 126 || std::string("!~?%;").find(c) != std::string::npos)
                fault("a character that a controller may obey or refuse");
        std::string comment;
        const auto all = words(line, comment);
        if (all.empty()) {
            if (out_.commands.empty())
                out_.comments.push_back(comment);
            return;
        }
        if (out_.ended)
            fault("a command after the end");
        std::map<char, std::string> args;
        std::optional<int> motion, stop;
        bool wait = false;
        for (const auto &[letter, text] : all) {
            if (letter != 'G' && letter != 'M') {
                if (!args.emplace(letter, text).second)
                    fault(std::string("twice ") + letter);
                continue;
            }
            out_.commands.insert(letter + text);
            const auto code = letter + text;
            if (code == "G0" || code == "G1" || code == "G2" || code == "G3") {
                if (motion)
                    fault("two motions in a line");
                motion = code[1] - '0';
            } else if (code == "G4") {
                wait = true;
            } else if (code == "G20" || code == "G21") {
                const double unit = code == "G20" ? 25.4 : 1;
                if (unit_ && *unit_ != unit)
                    fault("the units change");
                unit_ = unit;
            } else if (code == "G17") {
                plane_ = true;
            } else if (code == "G90") {
                absolute_ = true;
            } else if (code == "G91.1") {
                arcs_ = true;
                absolute_ = false; // For a program that takes it for G91: a G90 has to come after it.
            } else if (code == "G94") {
                per_minute_ = true;
            } else if (code == "G54") {
                offset_ = true;
            } else if (code == "M3" || code == "M4") {
                if (rules_.by_hand)
                    fault("a command for a spindle that is switched by hand");
                const auto speed = args.find('S') != args.end() ? args['S'] : [&] {
                    for (const auto &[other, number] : all)
                        if (other == 'S')
                            return number;
                    return std::string();
                }();
                if (speed.empty() || value(speed) <= 0)
                    fault("a spindle without a speed");
                on(speed.empty() ? 0 : value(speed), code == "M4");
            } else if (code == "M5") {
                if (!rules_.by_hand)
                    off();
            } else if (code == "M0") {
                stop = 0;
            } else if (code == "M2") {
                out_.ended = true;
                if (!rules_.by_hand)
                    off();
            } else {
                fault("a command that is not known: " + code);
            }
        }
        if (wait) {
            if (!args.contains('P') || args.size() != 1)
                fault("a wait without a time");
            else
                waited_ += value(args['P']);
        } else if (stop) {
            halt(comment);
        } else if (motion) {
            move(*motion, args);
        } else if (args.contains('X') || args.contains('Y') || args.contains('Z')) {
            fault("a movement that does not say how");
        }
    }

    void on(double speed, bool backwards) {
        if (!backwards && z_ && *z_ < rules_.safe - NEAR)
            fault("the spindle starts below the safe height");
        out_.turning = true;
        speed_ = speed;
        waited_ = backwards ? 3 : 0; // A thread is backed out of at once.
    }
    void off() {
        out_.turning = false;
        speed_ = 0;
    }

    void halt(const std::string &comment) {
        out_.stops.push_back({number_, comment, z_});
        if (const std::string start = "Switch the spindle on at "; comment.starts_with(start))
            on(std::stod(comment.substr(start.size())), false);
        else if (comment.starts_with("Switch the spindle off"))
            off();
        else if (comment.starts_with("Fit bit") || comment.starts_with("TEST CHANGE")) {
            if (out_.turning)
                fault("a hand at a bit that turns");
            if (!z_ || *z_ < rules_.safe - NEAR)
                fault("a bit is changed below the safe height");
            if (waited_ < 3)
                fault("no wait until the spindle stands");
            // Whoever fits a bit may move the machine and touch it off: nothing is known any more.
            x_ = y_ = z_ = {};
            plane_ = absolute_ = per_minute_ = offset_ = arcs_ = false;
            feed_ = {};
            ++bit_;
        }
        waited_ = 0;
    }

    void move(int code, std::map<char, std::string> &args) {
        if (!unit_ || !plane_ || !absolute_ || !per_minute_ || !offset_)
            fault("a movement before units, plane, G90, G94 and the work offset");
        for (const auto &[letter, text] : args)
            if (std::string(code >= 2 ? "XYZIJF" : "XYZF").find(letter) == std::string::npos)
                fault(std::string("a word that this movement does not have: ") + letter);
        if (args.contains('F')) {
            if (code == 0)
                fault("a feed at a rapid");
            feed_ = length(args['F']);
            if (*feed_ <= 0)
                fault("no feed");
        }
        const auto next = [&](char letter, const std::optional<double> &now) { return args.contains(letter) ? std::optional(length(args[letter]) / factor(letter)) : now; };
        const auto x = next('X', x_), y = next('Y', y_), z = next('Z', z_);
        const bool sideways = args.contains('X') || args.contains('Y');
        if (!sideways && !args.contains('Z'))
            fault("a movement to nowhere");
        if (z && (*z < rules_.low - NEAR || *z > rules_.high + NEAR))
            fault("beyond the travel up and down: " + std::to_string(*z));
        if (!out_.first && z)
            out_.first = Place{0, 0, *z};
        if (rules_.gently > 0 && (code == 0 ? sideways || !z || !z_ || std::abs(*z - *z_) > NEAR : feed_.value_or(1e9) > rules_.gently + NEAR))
            fault("faster than the machine is known");
        if (!x_ || !y_ || !z_) {
            // Up first, alone, and from there over the first place.
            if (code != (rules_.gently > 0 ? 1 : 0))
                fault("a cut from a place that is not known");
            if (!z_ && (sideways || !z))
                fault("the first movement is not up alone");
            if (z && *z < rules_.safe - NEAR)
                fault("the first movement ends below the safe height");
            if (sideways && (!x || !y || args.contains('Z')))
                fault("the first way over the blank does not name both X and Y alone");
            x_ = x, y_ = y, z_ = z;
            return;
        }
        const Place from{*x_, *y_, *z_}, to{*x, *y, *z};
        Motion now{.kind = code == 0 ? Motion::Kind::rapid : code == 1 ? Motion::Kind::line : Motion::Kind::arc, .from = from, .to = to, .feed = feed_.value_or(0), .speed = speed_, .line = number_, .bit = bit_};
        if (code == 0) {
            if (sideways && (from.z < rules_.safe - NEAR || to.z < rules_.safe - NEAR))
                fault("sideways at a rapid below the safe height");
            if (to.z < rules_.over - NEAR && to.z < from.z)
                fault("a rapid down to " + std::to_string(to.z));
        } else {
            if (!feed_)
                fault("a cut without a feed");
            if (rules_.turns && (!out_.turning || waited_ < 3))
                fault("a cut before the spindle turns at its speed");
        }
        if (!rules_.turns && out_.turning)
            fault("the spindle turns in a dry run");
        if (code >= 2) {
            if (!args.contains('I') || !args.contains('J') || !sideways)
                fault("an arc without its centre or its end");
            if (rules_.arcs && !arcs_)
                fault("an arc, and nothing said from where its centre counts");
            now.centre_x = from.x + (args.contains('I') ? length(args['I']) / factor('X') : 0);
            now.centre_y = from.y + (args.contains('J') ? length(args['J']) / factor('Y') : 0);
            now.counterclockwise = (code == 3) == (rules_.factors[0] * rules_.factors[1] > 0);
            const double begin = std::hypot(from.x - now.centre_x, from.y - now.centre_y), end = std::hypot(to.x - now.centre_x, to.y - now.centre_y), off = std::abs(begin - end);
            // As Grbl 1.1 does (gcode.c, "arc target"): anything else is its error 33.
            if (off > 0.5 || (off > 0.005 && off > 0.001 * begin))
                fault("an arc whose ends are not as far from its centre");
            if (std::hypot(from.x - to.x, from.y - to.y) < 1e-9)
                fault("a circle that a controller could take for nothing");
        }
        out_.motions.push_back(now);
        x_ = x, y_ = y, z_ = z;
    }

    Rules rules_;
    Reading out_;
    int number_ = 0, bit_ = 0;
    std::optional<double> unit_, x_, y_, z_, feed_;
    bool plane_ = false, absolute_ = false, per_minute_ = false, offset_ = false, arcs_ = false;
    double speed_ = 0, waited_ = 0;
};

inline Reading read(const std::string &text, const Rules &rules) { return Machine(rules).run(text); }

} // namespace interpreter
