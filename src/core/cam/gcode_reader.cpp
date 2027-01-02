#include "core/cam/gcode_reader.h"

#include "core/stock/library.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <numbers>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace core::cam {
namespace {

using cutting::Point;
using std::numbers::pi;

struct Place {
    Point at = {};
    double z = 0;
};
double apart(const Place &a, const Place &b) { return std::hypot(a.at.x - b.at.x, a.at.y - b.at.y, a.z - b.z); }

/** A line or an arc, which may get deeper on its way. */
struct Curve {
    Place from, to;
    Point centre = {};
    double sweep = 0; ///< 0 for a line.

    double radius() const { return cutting::apart(from.at, centre); }
    double length() const { return sweep != 0 ? std::hypot(std::abs(sweep) * radius(), to.z - from.z) : apart(from, to); }

    Place place(double part) const {
        const double z = from.z + (to.z - from.z) * part;
        if (sweep == 0)
            return {from.at + (to.at - from.at) * part, z};
        const auto out = from.at - centre;
        const double c = std::cos(sweep * part), s = std::sin(sweep * part);
        return {{centre.x + out.x * c - out.y * s, centre.y + out.x * s + out.y * c}, z};
    }

    /** How far along the curve its nearest place is, not much before `least`: an arc may come by the same place twice. */
    double part_of(const Place &place, double least) const {
        if (sweep == 0) {
            const double dx = to.at.x - from.at.x, dy = to.at.y - from.at.y, dz = to.z - from.z, all = dx * dx + dy * dy + dz * dz;
            return all > 0 ? std::clamp(((place.at.x - from.at.x) * dx + (place.at.y - from.at.y) * dy + (place.z - from.z) * dz) / all, 0.0, 1.0) : 0;
        }
        const auto a = from.at - centre, b = place.at - centre;
        const double turn = std::atan2(a.x * b.y - a.y * b.x, a.x * b.x + a.y * b.y) / sweep, whole = 2 * pi / std::abs(sweep);
        const double slack = 3 * READ_BACK / std::max(radius() * std::abs(sweep), 1e-9);
        return std::clamp(turn + whole * std::ceil((least - slack - turn) / whole), 0.0, 1.0);
    }
};

class Reader {
  public:
    Reader(const Course &course, const FilePart &part)
        : course_(course), part_(part), raise_(raise_of(course, part.setup)), safe_(safe_height(course.program, part.setup)), slow_(blank_top(course.program, part.setup) + OVER_BLANK), next_(part.first), mounted_(part.first) {
        const double unit = course.machine.units == "in" ? 25.4 : 1;
        for (std::size_t i = 0; i < size_.size(); ++i)
            size_[i] = unit / (course.machine.axes[i].direction * course.machine.axes[i].scale);
        unit_ = unit;
    }

    std::optional<Fault> read(std::string_view text) {
        const auto lines = lines_of(text);
        for (std::size_t i = 0; i < lines.size();) {
            line_ = i + 1;
            if (const auto length = change_at(lines, i)) {
                if (auto wrong = change(lines, i, length); !wrong.empty())
                    return Fault{line_, wrong};
                i += length;
                continue;
            }
            if (auto wrong = take(lines[i]); !wrong.empty())
                return Fault{line_, wrong};
            ++i;
        }
        if (!ended_)
            return Fault{line_, "the end of the program is missing"};
        return {};
    }

  private:
    enum class Spindle { off, forward, backward };
    static constexpr const char *NO_WAIT = "the air-cut test does not wait after a short move, so nobody could stop it";

    const Planned &operation(std::size_t step) const { return course_.operation(course_.steps[step]); }

    /** The number of lines of the block for a bit change that starts here; 0 when none does or none is due. */
    std::size_t change_at(const std::vector<std::string> &lines, std::size_t from) {
        skip_specks();
        if (next_ >= part_.last || part_of_step_ > 0 || operation(next_).bit.id == operation(mounted_).bit.id)
            return 0;
        const double units = (safe_ + raise_) / size_[2];
        // The height as this file has it: all that is not known here without the writer is how it is written.
        for (const auto &line : lines) {
            const auto one = read_line(line);
            if (one.has("G0") && one.words.size() == 2 && one.number('Z') && std::abs(*one.number('Z') - units) * std::abs(size_[2]) < READ_BACK) {
                height_ = std::ranges::find(one.words, 'Z', &GWord::letter)->text.substr(1);
                break;
            }
        }
        std::vector<std::string> block;
        for (const auto &line : filled(course_.machine.dialect, "bit_change", places_for(course_, operation(next_), height_)))
            if (!line.empty())
                block.push_back(line);
        return !block.empty() && from + block.size() <= lines.size() && std::equal(block.begin(), block.end(), lines.begin() + static_cast<std::ptrdiff_t>(from)) ? block.size() : 0;
    }

    // trace: R-CAM-026.C2, R-CAM-026.C6
    /** Nobody knows where the machine is after a bit change and what it was told. */
    std::string change(const std::vector<std::string> &lines, std::size_t from, std::size_t length) {
        if (!at_safe_height())
            return "the bit is changed below the height for going sideways";
        if (spindle_ != Spindle::off || (!course_.dry_run && waited_ < SPINDLE_WAIT))
            return "the bit is changed before the spindle stands still";
        for (std::size_t i = from; i < from + length; ++i)
            if (auto wrong = words_of(lines[i], true); !wrong.empty())
                return wrong;
        units_ = absolute_ = plane_ = feeds_ = offset_ = arcs_ = placed_ = false;
        motion_.reset();
        at_ = {};
        feed_.reset();
        waited_ = 0;
        mounted_ = next_;
        skipped_ = 0;
        return {};
    }

    /** What no line of a file may have. */
    std::string words_of(const std::string &line, bool at_change) const {
        const auto read = read_line(line);
        if (!read.problem.empty())
            return "it " + read.problem;
        if (line.size() > LONGEST_LINE)
            return "it is longer than " + std::to_string(LONGEST_LINE) + " characters";
        for (const auto &word : read.words) {
            const bool command = word.letter == 'G' || word.letter == 'M';
            if (command && !knows(course_.machine.dialect, word.text))
                return "the machine does not know " + word.text;
            // trace: R-CAM-025.C11, R-CAM-027.C2
            if (command && !understands(word.text))
                return "nobody knows whether " + word.text + " starts the spindle";
            if (at_change && (word.text == "M3" || word.text == "M4"))
                return "it starts the spindle in the block for the bit change";
            if (at_change)
                continue;
            if (command && (only_at_a_change(word.text) || word.text == "M6"))
                return word.text + " is only allowed at a bit change";
            if (!command && std::string_view("XYZIJFSP").find(word.letter) == std::string_view::npos)
                return "nothing in this file needs the word " + word.text;
        }
        return {};
    }

    std::string take(const std::string &line) {
        if (auto wrong = words_of(line, false); !wrong.empty())
            return wrong;
        const auto read = read_line(line);
        if (read.words.empty())
            return {};
        if (ended_)
            return "it comes after the end of the program";
        if (auto wrong = course_.air_cut && read.has("M0") ? air_hold(line) : by_hand(line); !wrong.empty())
            return wrong;
        for (const auto &word : read.words)
            if (auto wrong = set(word); !wrong.empty())
                return wrong;
        if (read.has("G4")) {
            const auto time = read.number('P');
            if (!time || *time < 0)
                return "a wait has no time";
            waited_ += *time;
            return moves(read) ? "a wait has a place" : std::string();
        }
        if (const auto feed = read.number('F')) {
            if (*feed <= 0)
                return "the feed is not over 0";
            feed_ = *feed * unit_;
        }
        if (moves(read)) {
            if (auto wrong = move(read); !wrong.empty())
                return wrong;
        }
        return read.has("M2") || read.has("M30") ? end() : std::string();
    }

    static bool moves(const GLine &line) {
        return std::ranges::any_of(line.words, [](const GWord &word) { return std::string_view("XYZIJ").find(word.letter) != std::string_view::npos; });
    }

    // trace: R-CAM-030.C1
    /** Whoever measures at an air cut has the hands near the bit: it holds where it was told to and says what comes next. */
    std::string air_hold(const std::string &line) {
        if (begun_ == 0 || next_ >= part_.last) // before anything moves, or after everything
            return {};
        if (stop_due_ == 0)
            return "the air-cut test holds where nobody expects it";
        if (line != air_stop(stop_due_))
            return "a stop of the air-cut test does not say what comes next";
        if (waited_ < AIR_BEGINNING[begun_ - 1].wait)
            return NO_WAIT;
        stop_due_ = 0;
        return {};
    }

    /** What a member does at a stop, because the machine cannot switch its spindle. */
    std::string by_hand(const std::string &line) {
        if (!course_.by_hand() || course_.dry_run || !line.starts_with("M0"))
            return {};
        constexpr std::string_view ON = "M0 (Switch the spindle on at ";
        if (line == off_by_hand()) {
            turn(Spindle::off);
        } else if (line.starts_with(ON)) {
            if (!at_safe_height())
                return "somebody has to switch the spindle on below the height for going sideways";
            speed_ = std::atoi(line.c_str() + ON.size());
            turn(Spindle::forward);
        }
        return {};
    }

    void turn(Spindle how) {
        spindle_ = how;
        waited_ = 0;
    }

    std::string set(const GWord &word) {
        const auto &text = word.text;
        const bool inch = course_.machine.units == "in";
        if (text == "G20" || text == "G21") {
            if ((text == "G20") != inch)
                return "it changes the units";
            units_ = true;
        } else if (text == "G90" || text == "G91") {
            absolute_ = text == "G90";
        } else if (text == "G91.1") {
            arcs_ = true;
        } else if (text == "G17" || text == "G18" || text == "G19") {
            plane_ = text == "G17";
        } else if (text == "G93" || text == "G94") {
            feeds_ = text == "G94";
        } else if (text.size() == 3 && text >= "G54" && text <= "G59") {
            offset_ = text == offset_of(course_.machine.dialect);
        } else if (text == "G0" || text == "G1" || text == "G2" || text == "G3") {
            motion_ = text[1] - '0';
        } else if (word.letter == 'S') {
            speed_ = word.value;
        } else if (text == "M3" || text == "M4") {
            // trace: R-CAM-027.C2
            if (course_.dry_run)
                return "it starts the spindle in a dry run";
            if (course_.by_hand())
                return "it starts a spindle that this machine cannot start";
            turn(text == "M3" ? Spindle::forward : Spindle::backward);
        } else if (text == "M5" && !course_.by_hand()) { // it does nothing to a spindle that somebody switches
            turn(Spindle::off);
        }
        return {};
    }

    // trace: R-CAM-024.C12
    std::string end() {
        ended_ = true;
        skip_specks();
        if (next_ < part_.last)
            return "the file ends before the job does";
        if (!at_safe_height())
            return "the file ends below the height for going sideways";
        return spindle_ == Spindle::off ? std::string() : "the file ends with the spindle on";
    }

    bool at_safe_height() const { return at_[2] && *at_[2] > safe_ - READ_BACK; }

    std::string move(const GLine &line) {
        if (!units_ || !absolute_ || !plane_ || !feeds_ || !offset_)
            return "it moves before the units, G90, G17, G94 and the work offset are set";
        if (!motion_)
            return "it moves, and nothing says how";
        auto to = at_;
        // trace: R-CAM-030.C1
        if (stop_due_ > 0)
            return "the air-cut test moves on before somebody pressed resume";
        if (auto wrong = course_.air_cut ? too_fast(line) : std::string(); !wrong.empty())
            return wrong;
        for (std::size_t i = 0; i < to.size(); ++i)
            if (const auto value = line.number("XYZ"[i]))
                to[i] = *value * size_[i] - (i == 2 ? raise_ : 0);
        const bool sideways = line.number('X') || line.number('Y');
        // trace: R-CAM-024.C6
        if (!at_[2] && (*motion_ != arriving() || sideways || !to[2] || std::abs(*to[2] - (course_.air_cut ? AIR_FIRST : safe_)) > READ_BACK))
            return "the first move does not go straight up to the height for going sideways";
        if (*motion_ < 2 && (line.number('I') || line.number('J')))
            return "a straight move has a centre";
        if (sideways && (!to[0] || !to[1]))
            return "it goes sideways from a place that nobody knows";
        const auto before = at_;
        at_ = to;
        if (*motion_ != 0 && !feed_)
            return "it cuts without a feed"; // trace: R-CAM-024.C11
        if (course_.air_cut && begun_ < AIR_BEGINNING.size())
            return begin(to);
        if (!before[2])
            return {};
        if (*motion_ == 0) {
            // trace: R-CAM-024.C7, R-CAM-024.C8
            if (sideways && std::min(*before[2], *to[2]) < safe_ - READ_BACK)
                return "it goes sideways below the height for that as fast as the machine can";
            if (*to[2] < *before[2] && *to[2] < slow_ - READ_BACK)
                return "it goes down as fast as the machine can closer than " + stock::decimals(OVER_BLANK) + " mm to the blank";
        }
        if (!placed_)
            return first_place(before, to, sideways);
        Curve way{.from = {{*before[0], *before[1]}, *before[2]}, .to = {{*to[0], *to[1]}, *to[2]}};
        if (*motion_ > 1)
            if (auto wrong = bend(way, line); !wrong.empty())
                return wrong;
        return follow(way);
    }

    /** How it gets from an unknown place to the first cut: as fast as it can, or in an air cut at the feed of that. */
    int arriving() const { return course_.air_cut ? 1 : 0; }

    // trace: R-CAM-030.C1
    /** An air cut begins with each axis alone, a short way and slowly, and waits or holds after it, so that somebody can stop it. */
    std::string begin(const std::array<std::optional<double>, 3> &to) {
        const auto &now = AIR_BEGINNING[begun_];
        if (begun_ > 0 && waited_ < AIR_BEGINNING[begun_ - 1].wait)
            return NO_WAIT;
        std::array<std::optional<double>, 3> places; // where the moves up to this one lead
        for (std::size_t i = 0; i <= begun_; ++i) {
            if (AIR_BEGINNING[i].axis < 2 && !places[0])
                places[0] = places[1] = 0;
            places[AIR_BEGINNING[i].axis] = AIR_BEGINNING[i].to;
        }
        for (std::size_t i = 0; i < to.size(); ++i)
            if (to[i].has_value() != places[i].has_value() || (to[i] && std::abs(*to[i] - *places[i]) > READ_BACK))
                return "the air-cut test does not begin with its short moves";
        if (*motion_ != 1 || *feed_ > now.feed + 1e-4)
            return "a short move at the beginning of the air-cut test is too fast";
        waited_ = 0;
        stop_due_ = now.stop;
        ++begun_;
        return {};
    }

    /** An air cut never lets the machine go as fast as it can, not even to where it is already told to be from a place that is not known. */
    std::string too_fast(const GLine &line) const {
        if (*motion_ != 0)
            return feed_ && *feed_ > course_.steps[part_.first].speed * 60 + 1e-4 ? "it goes faster than the air-cut test may" : std::string();
        const auto height = line.number('Z');
        const bool stays = !line.number('X') && !line.number('Y') && height && at_[2] && std::abs(*height * size_[2] - *at_[2]) < READ_BACK;
        return stays ? std::string() : "it goes as fast as the machine can in an air-cut test";
    }

    /** From wherever the machine is to over the first cut. */
    std::string first_place(const std::array<std::optional<double>, 3> &before, const std::array<std::optional<double>, 3> &to, bool sideways) {
        if (!sideways)
            return *motion_ == arriving() && std::abs(*to[2] - safe_) < READ_BACK ? std::string() : "it goes down before it is over the first cut";
        if (*motion_ != arriving() || std::abs(*to[2] - *before[2]) > READ_BACK)
            return "the way to the first cut is not one at the height for going sideways";
        skip_specks();
        if (next_ >= part_.last || operation(next_).bit.id != operation(mounted_).bit.id)
            return "it goes on with the wrong bit";
        const auto &step = course_.steps[next_];
        const Place here{{*to[0], *to[1]}, *to[2]};
        placed_ = true;
        skipped_ = 0;
        if (step.move.motion == Motion::rapid && apart(here, {step.move.to, step.move.z}) <= READ_BACK)
            ++next_;
        else if (apart(here, {step.from, step.from_z}) > READ_BACK)
            return "it does not go to the first cut";
        return {};
    }

    // trace: R-CAM-024.C16
    std::string bend(Curve &way, const GLine &line) const {
        const auto i = line.number('I'), j = line.number('J');
        if ((!i && !j) || (!line.number('X') && !line.number('Y')))
            return "an arc has no centre or no end";
        // trace: R-CAM-024.C23
        if (!arcs_ && knows(course_.machine.dialect, "G91.1"))
            return "nothing says before this arc from where its centre counts";
        way.centre = {way.from.at.x + i.value_or(0) * size_[0], way.from.at.y + j.value_or(0) * size_[1]};
        const double radius = way.radius(), other = cutting::apart(way.to.at, way.centre), off = std::abs(radius - other);
        // Grbl refuses such an arc: https://github.com/gnea/grbl/blob/master/grbl/gcode.c (checked 2026-12-31).
        if (off > 0.5 || (off > 0.005 && off > 0.001 * radius))
            return "an arc ends farther from its centre than it starts";
        const auto a = way.from.at - way.centre, b = way.to.at - way.centre;
        const bool left = (*motion_ == 3) != (size_[0] * size_[1] < 0);
        double turn = std::atan2(a.x * b.y - a.y * b.x, a.x * b.x + a.y * b.y);
        if (left && turn <= 1e-9)
            turn += 2 * pi;
        if (!left && turn >= -1e-9)
            turn -= 2 * pi;
        way.sweep = turn;
        return {};
    }

    static Curve curve_of(const Step &step) { return {.from = {step.from, step.from_z}, .to = {step.move.to, step.move.z}, .centre = step.move.centre, .sweep = step.move.sweep}; }

    /** Goes past steps that are too short to be written, up to the next bit. */
    void skip_specks() {
        for (; next_ < part_.last && part_of_step_ == 0 && operation(next_).bit.id == operation(mounted_).bit.id && speck(next_); ++next_)
            ++skipped_;
    }
    bool speck(std::size_t step) const {
        if (!placed_ || !at_[0] || !at_[1] || !at_[2])
            return false;
        const Place here{{*at_[0], *at_[1]}, *at_[2]};
        const auto way = curve_of(course_.steps[step]);
        for (const double part : {0.0, 0.25, 0.5, 0.75, 1.0})
            if (apart(way.place(part), here) > READ_BACK)
                return false;
        return true;
    }

    // trace: R-CAM-024.C18, R-CAM-024.C19
    /** The next step, or a piece of it; a file may leave out steps that are shorter than what is compared. */
    std::string follow(const Curve &way) {
        // Straight up between two operations, which no step says.
        if (*motion_ == 0 && cutting::apart(way.from.at, way.to.at) < READ_BACK && std::abs(way.to.z - safe_) < READ_BACK && std::abs(way.from.z - safe_) < READ_BACK)
            return {};
        // Rounding may have made a move out of a step that looked too short for one.
        next_ -= skipped_;
        skipped_ = 0;
        for (; next_ < part_.last; ++next_) {
            if (operation(next_).bit.id != operation(mounted_).bit.id)
                return "it goes on without the bit change";
            const auto why = along(way, course_.steps[next_]);
            if (why.empty())
                return {};
            const auto step = curve_of(course_.steps[next_]);
            const bool tiny = part_of_step_ == 0 && step.length() <= READ_BACK && apart(step.from, way.from) <= READ_BACK;
            if (!tiny)
                return why;
        }
        return "it goes on after the last cut";
    }

    std::string along(const Curve &way, const Step &step) {
        const bool rapid = step.move.motion == Motion::rapid;
        if (rapid != (*motion_ == 0))
            return rapid ? "it cuts where the simulation went through the air" : "it goes as fast as the machine can where the simulation cuts";
        const auto wanted = curve_of(step);
        const int count = 2 + static_cast<int>(std::ceil(std::abs(way.sweep) * 8)) + static_cast<int>(std::ceil(std::abs(wanted.sweep) * 4));
        double part = part_of_step_;
        for (int i = 0; i <= count; ++i) {
            const auto here = way.place(static_cast<double>(i) / count);
            const double now = wanted.part_of(here, part);
            if (const double off = apart(wanted.place(now), here); off > READ_BACK)
                return "it is " + stock::decimals(std::ceil(off * 1000) / 1000) + " mm beside the simulated move";
            if ((part - now) * wanted.length() > 3 * READ_BACK)
                return "it goes back on its way";
            part = std::max(part, now);
            if (!rapid && below_the_copper(step, here))
                return "it goes deeper under the measured copper than this cut is";
        }
        if (!rapid)
            if (const double feed = step.speed * 60; *feed_ > feed + 1e-4 || *feed_ < feed - 0.01)
                return "its feed is " + stock::decimals(*feed_) + " mm/min and not " + stock::decimals(feed);
        if (auto wrong = spindle_for(way, step); !wrong.empty())
            return wrong;
        const bool done = (1 - part) * wanted.length() <= 3 * READ_BACK && apart(way.to, wanted.to) <= READ_BACK;
        part_of_step_ = done ? 0 : part;
        next_ += done ? 1 : 0;
        return {};
    }

    // trace: R-CAM-037.C8
    /** Whether a cut that follows the height map is too deep under the height that was measured there, whatever the toolpath says. */
    bool below_the_copper(const Step &step, const Place &here) const {
        const auto &path = course_.operation(step).path;
        return path.level && !path.wanted.empty() && here.z < path.level->at(here.at) + path.wanted.front().z - LEVEL_GIVES - READ_BACK;
    }

    // trace: R-CAM-024.C10
    std::string spindle_for(const Curve &way, const Step &step) const {
        if (course_.dry_run || std::min(way.from.z, way.to.z) > safe_ - READ_BACK)
            return {};
        if (step.move.motion == Motion::rapid && way.to.z > way.from.z)
            return {}; // out of the work, as after a thread
        const auto &operation = course_.operation(step);
        const bool out = operation.type == "tap" && step.move.motion == Motion::plunge && way.to.z > way.from.z;
        if (spindle_ == Spindle::off)
            return "the spindle is off";
        if (out != (spindle_ == Spindle::backward))
            return "the spindle turns the wrong way";
        if (std::abs(speed_ - std::round(operation.path.numbers.speed)) > 0.5)
            return "the spindle does not have the speed of " + plain(operation.name);
        return !out && waited_ < SPINDLE_WAIT ? "the spindle had no time to get to its speed" : std::string();
    }

    const Course &course_;
    const FilePart &part_;
    double raise_, safe_, slow_, unit_ = 1;
    std::array<double, 3> size_{}; ///< What one of the file is on each axis of the setup, in mm.
    std::size_t line_ = 0, next_, mounted_, skipped_ = 0; ///< `skipped_`: steps before `next_` that were too short for a move.
    double part_of_step_ = 0;
    std::string height_;

    bool units_ = false, absolute_ = false, plane_ = false, feeds_ = false, offset_ = false, arcs_ = false, placed_ = false, ended_ = false;
    std::optional<int> motion_ = {};
    std::array<std::optional<double>, 3> at_ = {}; ///< In the coordinates of the setup, without the height of a dry run.
    std::optional<double> feed_ = {};              ///< In mm/min.
    Spindle spindle_ = Spindle::off;
    double speed_ = 0, waited_ = 0;
    std::size_t begun_ = 0; ///< How many moves of the beginning of an air cut are done.
    int stop_due_ = 0; ///< The stop that has to come before the next move; 0 for none.
};

} // namespace

std::optional<Fault> read_back(const Course &course, const FilePart &part, std::string_view text) { return Reader(course, part).read(text); }

} // namespace core::cam
