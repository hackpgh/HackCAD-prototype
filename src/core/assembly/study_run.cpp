#include "core/assembly/study_run.h"

#include "core/assembly/interference.h"
#include "core/assembly/mates.h"
#include "core/assembly/motion_links.h"
#include "core/assembly/placing.h"
#include "core/assembly/solver.h"
#include "core/assembly/study_stage.h"
#include "core/eval/key.h"
#include "core/json.h"
#include "core/stock/library.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iterator>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace assembly {
namespace {

using Way = StudyStage::Way;
using Wish = StudyStage::Wish;

/** A moment at least this often, in seconds and degrees (R-MOT-008 C1). */
constexpr double LONGEST = 0.1, WIDEST = 2;
/** A test of travel takes this long from one end to the other, or for a full turn; and the parts rest between two movements. */
constexpr double TRAVEL_TIME = 2, TURN_TIME = 6, PAUSE = 0.25;
/** A part that spins along with the travel of another goes no further than this from moment to moment; never half a turn. */
constexpr double SPIN = 20, MOST_SPIN = 150;
constexpr std::size_t MOST_FOR_SPIN = 1000;

std::size_t at_least(double count) { return static_cast<std::size_t>(std::ceil(count - 1e-9)); }

StudyRun failed(std::string why) {
    StudyRun run;
    run.problem = std::move(why);
    return run;
}

/** Where wishes stand at a moment of a movement that goes evenly from `from` to `to`. */
struct Glide {
    Way way;
    double from = 0, to = 0;
};

class Runner {
  public:
    Runner(const core::Model &model, const MotionStudy &study, const std::function<bool()> &stop) : model_(model), study_(study), stop_(stop), stage_(model) {}

    std::optional<StudyRun> run() {
        if (!stage_.trouble().empty()) {
            result_.problem = "The joints contradict each other, so nothing can be tested. " + stage_.trouble();
            return std::move(result_);
        }
        if (study_.kind == StudyKind::turn)
            turn();
        else if (study_.kind == StudyKind::travel)
            travel();
        else if (study_.kind == StudyKind::custom)
            custom();
        if (stopped_)
            return std::nullopt;
        if (too_much_)
            return failed("This is more movement than can be tested in one go. Give the joints limits, or test fewer of them in a custom study.");
        finish();
        return std::move(result_);
    }

  private:
    void keep(double time) {
        result_.times.push_back(time);
        stage_.keep();
    }
    double now() const { return result_.times.empty() ? 0 : result_.times.back(); }

    /** Begins a movement with all parts at rest. */
    Leg &begin(const std::string &name) {
        stage_.rest();
        keep(result_.times.empty() ? 0 : now() + PAUSE);
        const auto first = result_.times.size() - 1;
        return result_.legs.emplace_back(Leg{.name = name, .first = first, .last = first, .ends = {}});
    }

    bool goes_on(std::size_t more) {
        too_much_ = too_much_ || result_.times.size() + more > MOST_MOMENTS || (result_.times.size() + more) * stage_.bodies() > MOST_PLACES;
        stopped_ = stopped_ || stop_();
        return !too_much_ && !stopped_;
    }

    /** Moves evenly for a time, in so many steps, while others are held. Whether it got to the end. */
    bool glide(const std::vector<Glide> &all, const std::vector<Wish> &held, double seconds, std::size_t steps) {
        if (!goes_on(steps))
            return false;
        const double start = now();
        for (std::size_t i = 1; i <= steps; ++i) {
            if (stopped_ = stopped_ || stop_(); stopped_)
                return false;
            auto wishes = held;
            const double part = static_cast<double>(i) / static_cast<double>(steps);
            for (const auto &one : all)
                wishes.push_back({one.way, i == steps ? one.to : one.from + (one.to - one.from) * part});
            const auto before = stage_.value(all.front().way);
            const auto missed = stage_.bring(wishes);
            if (!missed) {
                keep(start + seconds * part);
                continue;
            }
            // The last valid place, at the time at which the joint gets there (R-MOT-008 C8, C9).
            const auto its = std::ranges::find(all, missed->way, &Glide::way);
            double share = 0;
            if (its != all.end()) {
                const double was = its == all.begin() ? before : its->from + (its->to - its->from) * (part - 1 / static_cast<double>(steps));
                const double way = (its->to - its->from) / static_cast<double>(steps);
                share = way == 0 ? 0 : std::clamp((missed->value - was) / way, 0.0, 1.0);
            }
            const double at = start + seconds * (static_cast<double>(i - 1) + share) / static_cast<double>(steps);
            if (at > now() + 1e-9)
                keep(at);
            result_.halts.push_back({.moment = result_.times.size() - 1, .way = stage_.named(missed->way), .value = missed->value, .words = missed->words});
            return false;
        }
        return true;
    }

    /** In how many steps a movement is made, so that nothing turns too far in one. */
    std::size_t steps_for(const Way &way, double distance, double seconds, bool spins_finely) const {
        double spin = 0;
        for (const auto &[other, carried] : stage_.with(way))
            if (stage_.turns(other))
                spin = std::max(spin, std::abs(carried.per * distance));
        const double own = stage_.turns(way) ? std::abs(distance) : 0;
        const double finely = spins_finely ? std::min(spin / WIDEST, 3000.0) : std::min(spin / SPIN, static_cast<double>(MOST_FOR_SPIN));
        return std::max({std::size_t{1}, at_least(seconds / LONGEST), at_least(seconds * 30), at_least(own / WIDEST), at_least(finely), at_least(spin / MOST_SPIN)});
    }

    // ---- One turn of a motor ----

    void turn() {
        const auto drive = std::ranges::find_if(model_.drives, [&](const auto &one) { return one->mate == study_.mate; });
        const auto mate = find_mate(model_, study_.mate);
        const auto freedom = mate ? drive_freedom(mate->type) : std::nullopt;
        const auto way = freedom ? stage_.find({study_.mate, std::string(solver::freedoms(mate->type)[*freedom])}) : std::nullopt;
        if (!way || drive == model_.drives.end()) {
            result_.problem = mate ? words(model_, *mate) + " has no motor any more, so there is no turn to test." : "The joint of this study is gone.";
            return;
        }
        const double speed = (*drive)->speed;
        if (std::abs(speed) < 1e-6) {
            result_.problem = "The speed of the motor is 0, so nothing moves. Give it a speed first.";
            return;
        }
        driven_ = {*way};
        const double from = stage_.at_rest(*way);
        if (!stage_.turns(*way)) { // a motor that pushes: its way there and back is its turn
            const auto range = range_of(*way);
            if (!std::isfinite(range.lowest) || !std::isfinite(range.highest)) {
                result_.problem = stage_.words(*way) + " is moved by a motor and has no limits, so there is no end to test to. Give it limits first.";
                return;
            }
            auto &leg = begin(stage_.words(*way));
            const auto [first, second] = speed > 0 ? std::pair(range.highest, range.lowest) : std::pair(range.lowest, range.highest);
            there_and_back(leg, {{*way, {first, second, from}}}, {}, std::abs(speed), {{true, true, false}});
            return;
        }
        auto &leg = begin(stage_.words(*way));
        const double seconds = 60 / std::abs(speed), to = from + (speed > 0 ? 360 : -360);
        // Whole steps for a hundredth of the turn, so that a quarter of it is a moment of its own.
        const auto steps = (steps_for(*way, 360, seconds, true) + 19) / 20 * 20;
        glide({{*way, from, to}}, {}, seconds, steps);
        leg.last = result_.times.size() - 1;
    }

    // ---- All joints to their limits ----

    /** A movement that stands for all that goes with it, and its ends. */
    struct Tested {
        Way way;
        std::vector<double> targets; ///< One after another; the last is where it stood.
        std::vector<bool> is_end;    ///< Which of them is a limit.
    };

    /** What a movement may reach, with all that goes along. */
    solver::Range range_of(const Way &way) const {
        solver::Range all;
        for (const auto &[other, carried] : stage_.with(way)) {
            const auto its = stage_.range(other);
            auto one = solver::Range{(its.lowest - carried.offset) / carried.per, (its.highest - carried.offset) / carried.per};
            if (carried.per < 0)
                std::swap(one.lowest, one.highest);
            all.lowest = std::max(all.lowest, one.lowest);
            all.highest = std::min(all.highest, one.highest);
        }
        return all;
    }

    /** Whether it can be moved a little while the chosen ones stay: else it goes with them in a closed loop. */
    bool is_free_beside(const std::vector<Tested> &chosen, const Way &way) {
        if (chosen.empty())
            return true;
        const auto range = range_of(way);
        const double little = std::min(0.5, (range.highest - range.lowest) / 4), stands = stage_.at_rest(way);
        bool is_free = false;
        for (const double by : {little, -little}) {
            auto wishes = at_rest(chosen);
            wishes.push_back({way, stands + by});
            stage_.rest();
            const bool missed = stage_.bring(wishes).has_value();
            is_free = is_free || !missed;
        }
        stage_.rest();
        return is_free;
    }
    std::vector<Wish> at_rest(const std::vector<Tested> &all) const {
        std::vector<Wish> wishes;
        for (const auto &one : all)
            wishes.push_back({one.way, stage_.at_rest(one.way)});
        return wishes;
    }

    /** One joint stands for those linked to it: one with limits rather than another, as people read its ends. */
    Way speaker(const std::vector<std::pair<Way, solver::Carried>> &group) const {
        const auto rank = [&](const Way &way) {
            const auto range = stage_.range(way);
            return (std::isfinite(range.lowest) ? 1 : 0) + (std::isfinite(range.highest) ? 1 : 0);
        };
        auto best = group.front().first;
        for (const auto &[way, carried] : group)
            if (rank(way) > rank(best))
                best = way;
        return best;
    }

    /** What is moved one after another, motors first: for each group of linked joints one of them. */
    std::vector<Tested> choose() {
        std::vector<Way> order = stage_.ways();
        const auto has_motor = [&](const Way &way) {
            const auto with = stage_.with(way);
            return std::ranges::any_of(with, [&](const auto &one) {
                return std::ranges::any_of(model_.drives, [&](const auto &drive) { return drive->mate == stage_.named(one.first).mate; });
            });
        };
        const auto has_limits = [&](const Way &way) {
            const auto range = range_of(way);
            return std::isfinite(range.lowest) && std::isfinite(range.highest);
        };
        std::ranges::stable_sort(order, std::ranges::greater{}, [&](const Way &way) { return (has_motor(way) ? 2 : 0) + (has_limits(way) ? 1 : 0); });
        std::vector<Tested> chosen;
        std::vector<Way> seen;
        for (const auto &first : order) {
            if (std::ranges::find(seen, first) != seen.end())
                continue;
            const auto group = stage_.with(first);
            for (const auto &[way, carried] : group)
                seen.push_back(way);
            const auto way = speaker(group);
            if (!is_free_beside(chosen, way)) {
                along_.push_back(stage_.words(way));
                continue;
            }
            auto tested = ends_of(way);
            if (!tested)
                continue;
            if (group.size() > 1) {
                std::string others;
                for (const auto &[other, carried] : group)
                    if (other != way)
                        others += (others.empty() ? "" : ", ") + stage_.words(other);
                result_.notes.push_back(stage_.words(way) + " moves together with " + others + ", so they are tested once.");
            }
            chosen.push_back(std::move(*tested));
        }
        // In the order of the project.
        std::ranges::stable_sort(chosen, {}, [&](const Tested &one) { return std::ranges::find(stage_.ways(), one.way) - stage_.ways().begin(); });
        return chosen;
    }

    /** Where a movement goes in the test; nothing, and a note, for one that has no end to go to (R-MOT-010 C2, C3). */
    std::optional<Tested> ends_of(const Way &way) {
        const auto range = range_of(way);
        const double stands = stage_.at_rest(way);
        const bool low = std::isfinite(range.lowest), high = std::isfinite(range.highest);
        if (low && high) {
            if (range.highest - range.lowest < 1e-6)
                return std::nullopt;
            return Tested{way, {range.lowest, range.highest, stands}, {true, true, false}};
        }
        if (stage_.named(way).freedom == "turn") {
            if (!low && !high)
                return Tested{way, {stands + 360}, {false}};
            const double end = low ? range.lowest : range.highest, round = low ? end + 360 : end - 360;
            return Tested{way, {end, round, stands}, {true, false, false}};
        }
        result_.notes.push_back(stage_.words(way) + " is left out: " + (low || high ? "it has only one limit." : "no limits."));
        return std::nullopt;
    }

    struct Course {
        Way way;
        std::vector<double> targets;
    };
    /** Goes from target to target. What is stopped goes on from there to the next one. `speed` in mm or degrees in a second; 0 for our own. */
    void there_and_back(Leg &leg, const std::vector<Course> &courses, const std::vector<Wish> &held, double speed, const std::vector<std::vector<bool>> &is_end = {}) {
        std::size_t most = 0;
        for (const auto &one : courses)
            most = std::max(most, one.targets.size());
        for (std::size_t i = 0; i < most; ++i) {
            std::vector<Glide> glides;
            double seconds = 0;
            for (const auto &one : courses) {
                const double to = one.targets[std::min(i, one.targets.size() - 1)], from = stage_.value(one.way);
                glides.push_back({one.way, from, to});
                seconds = std::max(seconds, time_for(one, std::abs(to - from), speed));
            }
            std::size_t steps = 1;
            for (const auto &one : glides)
                steps = std::max(steps, steps_for(one.way, one.to - one.from, seconds, false));
            if (seconds < 1e-9)
                mark(leg, courses, is_end, i);
            else if (glide(glides, held, seconds, steps))
                mark(leg, courses, is_end, i);
            leg.last = result_.times.size() - 1;
            if (stopped_ || too_much_)
                return;
        }
    }
    double time_for(const Course &course, double distance, double speed) const {
        if (speed > 0)
            return distance / speed;
        if (stage_.turns(course.way))
            return distance * TURN_TIME / 360;
        const auto [low, high] = std::ranges::minmax(course.targets);
        return high > low ? TRAVEL_TIME * distance / (high - low) : 0;
    }
    void mark(Leg &leg, const std::vector<Course> &courses, const std::vector<std::vector<bool>> &is_end, std::size_t i) {
        for (std::size_t k = 0; k < is_end.size(); ++k)
            if (i < is_end[k].size() && is_end[k][i])
                leg.ends.push_back({.moment = result_.times.size() - 1, .way = stage_.named(courses[k].way)});
    }

    void travel() {
        const auto chosen = choose();
        if (stopped_)
            return;
        if (!along_.empty()) {
            std::string all;
            for (const auto &one : along_)
                all += (all.empty() ? "" : ", ") + one;
            result_.notes.push_back(all + (along_.size() == 1 ? " follows" : " follow") + " the others in a closed loop, so there is nothing of its own to test.");
        }
        if (chosen.empty()) {
            result_.problem = stage_.ways().empty() ? "Nothing can move yet. Add a joint." : "No joint has an end to go to.";
            for (const auto &note : result_.notes)
                result_.problem += " " + note;
            return;
        }
        for (const auto &one : chosen) {
            driven_.push_back(one.way);
            std::vector<Tested> others;
            std::ranges::copy_if(chosen, std::back_inserter(others), [&](const Tested &other) { return other.way != one.way; });
            auto &leg = begin(stage_.words(one.way));
            there_and_back(leg, {{one.way, one.targets}}, at_rest(others), 0, {one.is_end});
            if (stopped_ || too_much_)
                return;
        }
        if (chosen.size() < 2)
            return;
        std::vector<Course> courses;
        std::vector<std::vector<bool>> is_end;
        for (const auto &one : chosen) {
            courses.push_back({one.way, one.targets});
            is_end.push_back(one.is_end);
        }
        auto &leg = begin("All together");
        there_and_back(leg, courses, {}, 0, is_end);
        result_.notes.emplace_back("All together go to their lowest and then to their highest values; other combinations are not tested.");
    }

    // ---- Values that a member gave ----

    static double value_at(const StudyRow &row, double time) {
        if (time <= row.keys.front().time)
            return row.keys.front().value;
        for (std::size_t i = 1; i < row.keys.size(); ++i)
            if (const auto &from = row.keys[i - 1], &to = row.keys[i]; time <= to.time)
                return from.value + (to.value - from.value) * (time - from.time) / (to.time - from.time);
        return row.keys.back().value;
    }

    void custom() {
        std::vector<Way> ways;
        std::vector<double> times{0};
        for (const auto &row : study_.rows) {
            const auto way = stage_.find(row.way);
            if (!way) {
                result_.problem = "A part of a joint in this study is gone.";
                return;
            }
            if (row.keys.empty()) { // only in a file that something else wrote
                result_.problem = stage_.words(*way) + " has no values in this study.";
                return;
            }
            ways.push_back(*way);
            for (const auto &key : row.keys)
                times.push_back(key.time);
        }
        driven_ = ways;
        std::ranges::sort(times);
        times.erase(std::ranges::unique(times, [](double a, double b) { return b - a < 1e-9; }).begin(), times.end());
        std::vector<Wish> start;
        for (std::size_t i = 0; i < ways.size(); ++i)
            start.push_back({ways[i], value_at(study_.rows[i], 0)});
        if (const auto missed = stage_.bring(start)) {
            result_.problem = "The parts cannot go to the first values. " + missed->words;
            return;
        }
        keep(0);
        result_.legs.push_back({.name = "Custom", .first = 0, .last = 0, .ends = {}});
        const double usual = std::clamp(times.back() / 600, 1.0 / 60, LONGEST);
        for (std::size_t k = 1; k < times.size(); ++k) {
            const double seconds = times[k] - times[k - 1];
            std::vector<Glide> glides;
            auto steps = at_least(seconds / usual);
            for (std::size_t i = 0; i < ways.size(); ++i) {
                glides.push_back({ways[i], value_at(study_.rows[i], times[k - 1]), value_at(study_.rows[i], times[k])});
                steps = std::max(steps, steps_for(ways[i], glides.back().to - glides.back().from, 0, false));
            }
            const bool arrived = glide(glides, {}, seconds, steps);
            result_.legs.back().last = result_.times.size() - 1;
            if (!arrived)
                return;
        }
        if (std::ranges::any_of(start, [&](const Wish &wish) { return std::abs(wish.value - stage_.at_rest(wish.way)) > 1e-4; }))
            result_.notes.emplace_back("The study begins at its first values; the way from where the parts stand now to there is not tested.");
    }

    // ---- What came of it ----

    void finish() {
        if (!result_.problem.empty()) {
            result_ = failed(std::move(result_.problem));
            return;
        }
        std::tie(result_.moved, result_.places) = stage_.places();
        for (const auto &way : stage_.ways()) {
            Track track{.way = stage_.named(way), .name = stage_.words(way), .turns = stage_.turns(way), .driven = std::ranges::find(driven_, way) != driven_.end(), .values = stage_.values(way), .range = {}};
            if (track.values.empty())
                continue;
            const auto [low, high] = std::ranges::minmax(track.values);
            track.lowest = low;
            track.highest = high;
            track.range = range_words(model_, track.turns, low, high);
            result_.tracks.push_back(std::move(track));
        }
        pick_plots();
    }

    void pick_plots() {
        for (const auto &wanted : study_.plots)
            if (const auto found = std::ranges::find(result_.tracks, wanted, &Track::way); found != result_.tracks.end())
                result_.plots.push_back(static_cast<std::size_t>(found - result_.tracks.begin()));
        if (!result_.plots.empty())
            return;
        // What the motor moves tells more than the motor: a part on what the motor itself stands on, else any other that moves.
        const auto first = [&](const auto &fits) {
            const auto found = std::ranges::find_if(result_.tracks, [&](const Track &track) { return track.highest - track.lowest > 1e-4 && fits(track); });
            if (found != result_.tracks.end() && result_.plots.empty())
                result_.plots.push_back(static_cast<std::size_t>(found - result_.tracks.begin()));
        };
        if (const auto motor = study_.kind == StudyKind::turn ? find_mate(model_, study_.mate) : nullptr) {
            const auto stands_on = motor->moving.body() == still_in(model_, motor->parent) ? motor->moving.body() : motor->still.body();
            first([&](const Track &track) {
                const auto mate = find_mate(model_, track.way.mate);
                return !track.driven && mate->parent == motor->parent && (mate->still.body() == stands_on || mate->moving.body() == stands_on);
            });
            first([](const Track &track) { return !track.driven; });
        }
        first([](const Track &track) { return track.driven; });
        first([](const Track &) { return true; });
    }

    const core::Model &model_;
    const MotionStudy &study_;
    const std::function<bool()> &stop_;
    StudyStage stage_;
    StudyRun result_;
    std::vector<Way> driven_;
    std::vector<std::string> along_; ///< What goes with the others in a closed loop.
    bool stopped_ = false, too_much_ = false;
};

} // namespace

std::optional<StudyRun> run_study(const core::Model &model, const MotionStudy &study, const std::function<bool()> &stop) { return Runner(model, study, stop).run(); }

std::string range_words(const core::Model &model, bool turns, double lowest, double highest) {
    const double way = highest - lowest;
    if (way <= 1e-4)
        return "does not move";
    if (!turns)
        return "moves " + value_words(model, "travel", way);
    // Whole degrees, as people say them; finer for a small turn.
    return (way >= 360 - 1e-3 ? "turns " : "swings ") + value_words(model, "turn", way >= 10 ? std::round(way) : std::round(way * 10) / 10);
}

std::string study_key(const core::Model &model, const MotionStudy &study) {
    eval::Hasher all;
    all.add(interference_key(model)).add(static_cast<std::uint64_t>(model.units));
    const auto add = [&](const json::Value &value) { all.add(json::write(value)); };
    for (const auto &mate : model.mates)
        add(to_json(*mate));
    for (const auto &link : model.links)
        add(to_json(*link));
    for (const auto &drive : model.drives)
        add(to_json(*drive));
    for (const auto &placing : model.placings)
        add(to_json(*placing));
    auto asked = study; // its name and its curves change nothing of what was found
    asked.name.clear();
    asked.plots.clear();
    add(to_json(asked));
    return eval::text_of(all.key());
}

} // namespace assembly
