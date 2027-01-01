// A machine that goes where a file of the air-cut test sends it, also when it is set up wrong: where the bit really is, and when.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace tried_machine {

using Place = std::array<double, 3>; ///< In real mm from the place where the zero was set.

/** What is wrong with a machine. */
struct Wrong {
    std::array<double, 3> times{1, 1, 1}; ///< How far each axis goes for each mm it is told, negative the wrong way.
    double feed = 1;                      ///< How much faster it goes than it is told.
};

/** A movement, or a wait when `from` is `to`. */
struct Going {
    Place from, to;
    double begins = 0, seconds = 0;
    bool waits = false; ///< A G4: it goes on by itself.
    int stop = 0;       ///< Which M0 of the file it is, counted from 1; it lasts until somebody presses resume.
    bool stands() const { return from == to; }
    double speed() const { return std::hypot(to[0] - from[0], to[1] - from[1], to[2] - from[2]) / seconds * 60; } ///< In mm/min.
};

/** Runs a file from the zero on. An arc counts as its whole circle, by the four outermost places. */
inline std::vector<Going> run(const std::string &text, const Wrong &wrong) {
    std::vector<Going> all;
    std::istringstream lines(text);
    Place told{}, real{};
    double unit = 1, feed = 0, now = 0;
    int count = 0;
    const auto go = [&](Place to, double seconds) {
        all.push_back({.from = real, .to = to, .begins = now, .seconds = seconds});
        now += seconds;
        real = to;
    };
    for (std::string line; std::getline(lines, line);) {
        line = line.substr(0, std::min(line.find('('), line.find(';')));
        std::istringstream words(line);
        std::map<char, double> has;
        int motion = -1;
        bool waits = false, stops = false;
        for (std::string word; words >> word;) {
            const double value = std::strtod(word.c_str() + 1, nullptr);
            if (word == "G20" || word == "G21")
                unit = word == "G20" ? 25.4 : 1;
            else if (word == "G4")
                waits = true;
            else if (word == "M0")
                stops = true;
            else if (word[0] == 'G' && value <= 3)
                motion = static_cast<int>(value);
            else if (word[0] != 'G')
                has[word[0]] = value;
        }
        if (has.contains('F'))
            feed = has['F'] * unit * wrong.feed;
        if (stops) {
            go(real, 0);
            all.back().stop = ++count;
            continue;
        }
        if (waits) {
            go(real, has['P']);
            all.back().waits = true;
            continue;
        }
        if (motion < 0)
            continue;
        const auto place = [&] {
            Place result{};
            for (std::size_t i = 0; i < 3; ++i)
                result[i] = told[i] * wrong.times[i];
            return result;
        };
        if (motion >= 2) {
            const Place centre{told[0] + has['I'] * unit, told[1] + has['J'] * unit, told[2]};
            const double radius = std::hypot(has['I'], has['J']) * unit;
            for (const auto &[x, y] : {std::array{-1, 0}, std::array{0, 1}, std::array{1, 0}, std::array{0, -1}, std::array{-1, 0}}) {
                told = {centre[0] + x * radius, centre[1] + y * radius, centre[2]};
                go(place(), 1);
            }
            for (std::size_t i = 0; i < 2; ++i)
                if (const char letter = "XYZ"[i]; has.contains(letter))
                    told[i] = has[letter] * unit;
            go(place(), 1);
            continue;
        }
        for (std::size_t i = 0; i < 3; ++i)
            if (const char letter = "XYZ"[i]; has.contains(letter))
                told[i] = has[letter] * unit;
        const auto to = place();
        const double way = std::hypot(to[0] - real[0], to[1] - real[1], to[2] - real[2]);
        go(to, motion == 0 ? way / 5000 * 60 : way / feed * 60);
    }
    return all;
}

/** The farthest that it gets along an axis, as the lowest and the highest place, until `seconds`. */
inline std::array<double, 2> reach(const std::vector<Going> &all, std::size_t axis, double seconds = 1e9) {
    std::array<double, 2> result{0, 0};
    for (const auto &one : all)
        if (one.begins < seconds)
            result = {std::min(result[0], one.to[axis]), std::max(result[1], one.to[axis])};
    return result;
}

/** When it holds at a stop for somebody to press resume. */
inline double at_stop(const std::vector<Going> &all, int stop) {
    const auto found = std::ranges::find(all, stop, &Going::stop);
    return found == all.end() ? -1 : found->begins;
}

/** What a machine that is right does, in the words that somebody at it has to find in this order, whoever tells them. */
inline std::vector<std::string> told(const std::vector<Going> &all) {
    std::vector<std::string> words;
    const auto add = [&words](const std::string &one) {
        if (words.empty() || words.back() != one)
            words.push_back(one);
    };
    constexpr const char *WAYS[3][2]{{"X goes left ", "X goes right "}, {"Y goes to the front ", "Y goes back "}, {"Z goes down ", "Z goes up "}};
    bool round = false;
    for (const auto &one : all) {
        std::size_t axes = 0, axis = 0;
        for (std::size_t i = 0; i < 3; ++i)
            if (std::abs(one.to[i] - one.from[i]) > 0.001)
                ++axes, axis = i;
        if (one.stop > 0)
            add("stop " + std::to_string(one.stop));
        else if (one.stands() || axes == 0)
            continue;
        else if (axis < 2 && std::abs(one.to[2] - 10) < 0.001) // at its lowest: four long sides, and then the circle
            add(axes == 1 && !round ? "square" : "circle"), round = round || axes == 2;
        else if (axes == 2)
            add("front-left corner");
        else
            add(WAYS[axis][one.to[axis] > one.from[axis] ? 1 : 0] + std::to_string(std::lround(std::abs(one.to[axis] - one.from[axis]))) + " mm");
    }
    return words;
}

/** The first of the words that a text does not have after the ones before it; empty when it tells all in this order. */
inline std::string untold(const std::string &text, const std::vector<std::string> &words) {
    std::size_t at = 0;
    for (const auto &one : words) {
        at = text.find(one, at);
        if (at == std::string::npos)
            return one;
        at += one.size();
    }
    return {};
}

} // namespace tried_machine
