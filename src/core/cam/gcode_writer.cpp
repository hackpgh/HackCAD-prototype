#include "core/cam/gcode_writer.h"

#include "core/cam/gcode_header.h"
#include "core/cam/height_spot.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace core::cam {
namespace {

using cutting::Point;
using std::numbers::pi;

/** An arc that bends less than this from a straight line is written as one: a controller cannot tell them apart, in mm. */
constexpr double LEAST_BEND = 0.002;
/** One that is smaller is written in straight pieces, for its middle cannot be rounded well enough, in mm. */
constexpr double LEAST_RADIUS = 0.05;

/** Turns lengths of a setup into the numbers of a file: whole steps of the last decimal, so that no language has a say in how they look. */
class Numbering {
  public:
    explicit Numbering(const Machine &machine) : inch_(machine.units == "in") {
        for (std::size_t i = 0; i < factors_.size(); ++i)
            factors_[i] = machine.axes[i].direction * machine.axes[i].scale;
    }

    std::int64_t count(double mm) const { return std::llround(mm * size()); }
    std::int64_t count(std::size_t axis, double mm) const { return count(mm * factors_[axis]); }
    /** A feed never gets over what was worked out. */
    std::int64_t feed(double mm) const { return std::max<std::int64_t>(1, static_cast<std::int64_t>(std::floor(mm * size() + 1e-6))); }
    double mm(std::int64_t count) const { return static_cast<double>(count) / size(); }
    double factor(std::size_t axis) const { return factors_[axis]; }
    bool even() const { return std::abs(factors_[0]) == std::abs(factors_[1]); }
    bool mirrored() const { return factors_[0] * factors_[1] < 0; }

    // trace: R-CAM-024.C3
    std::string text(std::int64_t count) const {
        const auto places = static_cast<std::size_t>(inch_ ? 4 : 3);
        auto digits = std::to_string(count < 0 ? -count : count);
        if (digits.size() <= places)
            digits.insert(0, places + 1 - digits.size(), '0');
        digits.insert(digits.size() - places, 1, '.');
        return count < 0 ? "-" + digits : digits;
    }

  private:
    double size() const { return inch_ ? 10000 / 25.4 : 1000; }
    bool inch_;
    std::array<double, 3> factors_{};
};

class Writer {
  public:
    Writer(const Course &course, const FilePart &part) : course_(course), part_(part), numbers_(course.machine), raise_(raise_of(course, part.setup)), safe_(safe_height(course.program, part.setup)) {}

    std::string write(const std::vector<std::string> &heading) {
        for (const auto &one : heading)
            line(one);
        const auto &first = course_.steps[part_.first];
        modes();
        block("start", first);
        modes();
        begin(first);
        for (std::size_t i = part_.first; i < part_.last; ++i) {
            const auto &step = course_.steps[i];
            if (i > part_.first)
                between(course_.steps[i - 1], step, i);
            take(step);
        }
        end();
        return text_;
    }

  private:
    void line(std::string_view text) {
        text_ += text;
        text_ += '\n';
    }

    void block(std::string_view name, const Step &step) {
        for (const auto &one : filled(course_.machine.dialect, name, places_for(course_, course_.operation(step), height())))
            if (!one.empty())
                line(one);
    }

    std::string height() const { return numbers_.text(numbers_.count(2, safe_ + raise_)); }

    // trace: R-CAM-024.C1, R-CAM-024.C2, R-CAM-024.C23
    void modes() {
        line(course_.machine.units == "in" ? "G20" : "G21");
        // Before G90, so that a program that took it for G91 is put right by the next line.
        if (knows(course_.machine.dialect, "G91.1"))
            line("G91.1");
        line("G90 G17 G94");
        line(offset_of(course_.machine.dialect));
    }

    /** To the height for going sideways. An air cut gets there at its feed too, for it is there to find out which way up is. */
    void up() {
        if (course_.air_cut && at_[2] == numbers_.count(2, safe_ + raise_))
            return;
        line(course_.air_cut ? "G1 Z" + height() + feed_word(course_.steps[part_.first].speed) : "G0 Z" + height());
        at_[2] = numbers_.count(2, safe_ + raise_);
    }

    void wait(double seconds = SPINDLE_WAIT) { line("G4 P" + std::to_string(static_cast<int>(seconds))); }

    // trace: R-CAM-030.C1
    /** A slow move at the beginning of an air cut, and time or a stop for whoever watches it. */
    void first_move(const AirMove &move) {
        std::string where;
        if (move.axis < 2) { // the first way sideways has to name both
            at_[move.axis] = numbers_.count(move.axis, move.to);
            at_[1] = at_[1].value_or(numbers_.count(1, 0));
            where = " X" + numbers_.text(*at_[0]) + " Y" + numbers_.text(*at_[1]);
        } else {
            at_[2] = numbers_.count(2, move.to);
            where = " Z" + numbers_.text(*at_[2]);
        }
        line("G1" + where + feed_word(std::min(move.feed / 60, course_.steps[part_.first].speed)));
        if (move.wait > 0)
            wait(move.wait);
        if (move.stop > 0)
            line(air_stop(move.stop));
    }

    // trace: R-CAM-024.C10, R-CAM-026.C11, R-CAM-027.C2, R-CAM-027.C3
    void spindle_on(const Step &step) {
        speed_ = std::round(course_.operation(step).path.numbers.speed);
        backwards_ = false;
        if (course_.dry_run) {
            if (course_.by_hand() && !course_.air_cut) // that one has its own stops
                line(left_off());
            return;
        }
        if (course_.by_hand()) {
            line(on_by_hand(speed_));
            wait();
            return;
        }
        block("spindle_start", step);
        double waited = 0;
        for (const auto &one : filled(course_.machine.dialect, "spindle_start", places_for(course_, course_.operation(step), height())))
            if (const auto read = read_line(one); read.has("G4"))
                waited += read.number('P').value_or(0);
        if (waited < SPINDLE_WAIT)
            wait();
    }

    // trace: R-CAM-026.C2
    void spindle_off(const Step &step) {
        if (!course_.by_hand())
            block("spindle_stop", step);
        else if (!course_.dry_run)
            line(off_by_hand());
    }

    // trace: R-CAM-024.C6, R-CAM-026.C5
    /** From a place that nobody knows to over the first cut. */
    void begin(const Step &step) {
        at_ = {};
        feed_ = 0;
        if (course_.air_cut)
            for (const auto &move : AIR_BEGINNING)
                first_move(move);
        up();
        spindle_on(step);
        const bool goes = step.move.motion == Motion::rapid && cutting::apart(step.from, step.move.to) > 0;
        const auto to = goes ? step.move.to : step.from;
        at_[0] = numbers_.count(0, to.x);
        at_[1] = numbers_.count(1, to.y);
        line((course_.air_cut ? "G1 X" : "G0 X") + numbers_.text(*at_[0]) + " Y" + numbers_.text(*at_[1]) + (course_.air_cut ? feed_word(step.speed) : std::string()));
    }

    void between(const Step &before, const Step &step, std::size_t place) {
        if (!same_bit(course_, before, step)) {
            up();
            spindle_off(before);
            wait();
            // trace: R-CAM-037.C21
            if (!measures_bits(course_.machine) && followed_in(course_, place, part_.last)) {
                std::vector<std::string> words;
                say(words, plain(course_.same_spot));
                for (const auto &one : words)
                    line(one);
            }
            block("bit_change", step);
            modes();
            begin(step);
            return;
        }
        // trace: R-CAM-013.C6
        const bool rises = step.move.z > before.move.z, still = cutting::apart(step.from, step.move.to) < 1e-9;
        const auto &operation = course_.operation(step);
        if (operation.type == "tap" && !course_.dry_run && step.move.motion == Motion::plunge && before.move.motion == Motion::plunge && rises && still && !backwards_) {
            block("spindle_reverse", step);
            backwards_ = true;
            return;
        }
        const bool faster = !course_.dry_run && before.operation != step.operation && std::round(operation.path.numbers.speed) != speed_;
        if (faster || (backwards_ && !(rises && still))) {
            up();
            if (backwards_)
                spindle_off(before);
            spindle_on(step);
        }
    }

    // trace: R-CAM-024.C12
    void end() {
        const auto &last = course_.steps[part_.last - 1];
        up();
        spindle_off(last);
        block("end", last);
    }

    void take(const Step &step) {
        const auto &move = step.move;
        if (move.sweep == 0) {
            straight(move.motion == Motion::rapid, move.to, move.z, step.speed);
            return;
        }
        const double radius = cutting::apart(step.from, move.centre), sweep = std::abs(move.sweep);
        // trace: R-CAM-024.C17
        if (!numbers_.even() || radius < LEAST_RADIUS) {
            const double wide = radius * std::max(std::abs(numbers_.factor(0)), std::abs(numbers_.factor(1)));
            const double piece = wide > PIECES_BESIDE ? 2 * std::acos(1 - PIECES_BESIDE / wide) : pi / 2;
            pieces(step, static_cast<int>(std::ceil(sweep / std::min(piece, pi / 2) - 1e-9)), [&](const Step &one) { straight(false, one.move.to, one.move.z, one.speed); });
        } else {
            // One that nearly closes ends so near its start that a controller could take it for a whole circle, or for nothing.
            pieces(step, sweep > 1.5 * pi ? static_cast<int>(std::ceil(sweep / pi - 1e-9)) : 1, [&](const Step &one) { arc(one); });
        }
    }

    /** An arc in equal parts; a helix gets deeper with each of them. */
    template <class Take> static void pieces(const Step &step, int count, const Take &take) {
        const auto out = step.from - step.move.centre;
        auto one = step;
        for (int i = 1; i <= std::max(1, count); ++i) {
            const double part = static_cast<double>(i) / std::max(1, count), angle = step.move.sweep * part, c = std::cos(angle), s = std::sin(angle);
            one.move.sweep = step.move.sweep / std::max(1, count);
            one.move.to = i >= count ? step.move.to : Point{step.move.centre.x + out.x * c - out.y * s, step.move.centre.y + out.x * s + out.y * c};
            one.move.z = i >= count ? step.move.z : step.from_z + (step.move.z - step.from_z) * part;
            take(one);
            one.from = one.move.to;
            one.from_z = one.move.z;
        }
    }

    /** The words for the axes that are somewhere else afterwards. */
    std::string words(Point to, double z, bool flat) {
        const std::array<std::int64_t, 3> next{numbers_.count(0, to.x), numbers_.count(1, to.y), numbers_.count(2, z + raise_)};
        std::string result;
        for (std::size_t i = 0; i < next.size(); ++i)
            if (at_[i] != next[i] || (flat && i < 2)) {
                result += std::string(" ") + "XYZ"[i] + numbers_.text(next[i]);
                at_[i] = next[i];
            }
        return result;
    }

    // trace: R-CAM-024.C11
    std::string feed_word(double speed) {
        const auto feed = numbers_.feed(speed * 60);
        if (feed == feed_)
            return {};
        feed_ = feed;
        return " F" + numbers_.text(feed);
    }

    void straight(bool rapid, Point to, double z, double speed) {
        if (const auto where = words(to, z, false); !where.empty())
            line((rapid ? "G0" : "G1") + where + (rapid ? std::string() : feed_word(speed)));
    }

    // trace: R-CAM-024.C15, R-CAM-024.C16
    void arc(const Step &step) {
        const auto &move = step.move;
        const Point from{numbers_.mm(*at_[0]), numbers_.mm(*at_[1])};
        const Point to{numbers_.mm(numbers_.count(0, move.to.x)), numbers_.mm(numbers_.count(1, move.to.y))};
        Point centre{move.centre.x * numbers_.factor(0), move.centre.y * numbers_.factor(1)};
        const double radius = cutting::apart(from, centre), chord = cutting::apart(from, to);
        if (chord < 1e-9 || radius * (1 - std::cos(std::min(std::abs(move.sweep) / 2, pi / 2))) < LEAST_BEND) {
            straight(false, move.to, move.z, step.speed);
            return;
        }
        // As far from the one end as from the other after rounding, or a controller refuses the arc.
        const Point middle = (from + to) * 0.5, along = (to - from) * (1 / chord);
        const double off = (centre.x - middle.x) * along.x + (centre.y - middle.y) * along.y;
        centre = centre - along * off;
        const bool left = (move.sweep > 0) != numbers_.mirrored();
        const auto beside = " I" + numbers_.text(numbers_.count(centre.x - from.x)) + " J" + numbers_.text(numbers_.count(centre.y - from.y));
        line((left ? "G3" : "G2") + words(move.to, move.z, true) + beside + feed_word(step.speed));
    }

    const Course &course_;
    const FilePart &part_;
    Numbering numbers_;
    double raise_, safe_;
    std::string text_;
    std::array<std::optional<std::int64_t>, 3> at_ = {};
    std::int64_t feed_ = 0;
    double speed_ = 0;
    bool backwards_ = false;
};

} // namespace

std::string write_gcode(const Course &course, const FilePart &part, const std::vector<std::string> &heading) { return Writer(course, part).write(heading); }

} // namespace core::cam
