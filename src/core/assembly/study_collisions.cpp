#include "core/assembly/study_collisions.h"

#include "core/assembly/build_order.h"
#include "core/assembly/gear_pairs.h"
#include "core/assembly/instances.h"
#include "core/assembly/mates.h"
#include "core/assembly/meant.h"
#include "core/assembly/meetings.h"
#include "core/assembly/placed_parts.h"
#include "core/assembly/study_moving.h"
#include "core/kernel/kernel.h"
#include "core/stock/library.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace assembly {
namespace {

/** Closer than this at the end of a travel, and at any time, is worth knowing (C6). */
constexpr double CLOSE_AT_END = 20, CLOSE = 1;
/** Between two looks nothing moves farther than this, or than half of a thinner part (C1 asks for 2 mm). */
constexpr double WIDEST_LOOK = 1, FINEST_LOOK = 0.1;
/** The first contact is found this exactly (C2): in mm for the fastest point of either part, and in degrees. */
constexpr double EXACT_WAY = 0.05, EXACT_TURN = 0.05;
/** Two places that turn more than this against each other are looked at in between first. */
constexpr double MOST_TURN = 20;
/** Shapes that stand to each other as before are remembered for so many looks: moving parts seldom do. */
constexpr std::size_t REMEMBERED = 64;

/** A pair at one time. */
struct Look {
    double share = 0;
    double least = 0; ///< They are at least so far apart.
    std::optional<Meeting> meeting; ///< When their shapes were asked.
    bool meant = false;             ///< What they share is made to be so.

    bool hits() const { return meeting && meeting->gap && meeting->volume > LEAST_SHARED && !meant; }
    bool failed() const { return meeting && !meeting->gap; }
    double gap() const { return meeting && meeting->gap ? *meeting->gap : least; }
};

/** How close a pair came, and when. */
struct Closest {
    double distance = 0;
    Instant when;
    bool at_end = false;
    JointWay way = {}; ///< Whose end it is.
};

/** A pair that moves against each other. */
struct Followed {
    std::size_t a = 0, b = 0;
    double finest = WIDEST_LOOK;
    bool gone = false;   ///< It is not followed any more: it cannot be compared, or overlapped before.
    bool inside = false; ///< They share volume now.
    Look last;
    std::optional<Closest> closest;
};

/** A hit that was found. */
struct Hit {
    std::size_t pair = 0;
    Instant when;
    Look look;
};

class Checker {
  public:
    Checker(const core::Model &model, const StudyRun &run, const PlacedParts &parts, const std::vector<const PlacedBody *> &bodies, bool complete, const std::function<bool()> &stop,
            Collisions &result)
        : model_(model), run_(run), moving_(model, run, bodies), meant_(parts.plan), complete_(complete), stop_(stop), result_(result) {
        find_held();
    }

    /** Whether it got to the end; not when it was stopped. */
    bool look() {
        for (const auto &leg : run_.legs) {
            pairs_ = pairs_in(leg);
            if (!begin(leg) || !follow(leg))
                return false;
            settle(leg);
            if (found_first_)
                break;
        }
        collect();
        return true;
    }
    bool found_first() const { return found_first_; }

  private:
    // ---- Which pairs ----

    /** The pairs that a joint or the teeth of a link hold together (C5), at every place of their sub-assembly. */
    void find_held() {
        std::vector<std::tuple<std::string, std::string, std::string>> all; // the sub-assembly and two places in it
        for (const auto &mate : model_.mates)
            all.emplace_back(mate->parent, mate->still.place, mate->moving.place);
        for (const auto &link : model_.links) {
            if (link->kind == LinkKind::belt) // a belt does not bring its pulleys together
                continue;
            const auto driven = find_mate(model_, link->driven);
            for (const auto &driver : link->drivers)
                if (const auto mate = find_mate(model_, driver); mate && driven && mate != driven)
                    all.emplace_back(mate->parent, mate->moving.place, driven->moving.place);
        }
        std::map<std::string, std::vector<std::string>> around{{"", {""}}}; // the ways to each sub-assembly, with `/` at the end
        for (const auto &leaf : leaves(model_))
            for (auto cut = leaf.path.find('/'); cut != std::string::npos; cut = leaf.path.find('/', cut + 1)) {
                const auto before = cut == 0 ? std::string::npos : leaf.path.rfind('/', cut - 1);
                const auto id = leaf.path.substr(before == std::string::npos ? 0 : before + 1, cut - (before == std::string::npos ? 0 : before + 1));
                auto &ways = around[find(model_, id)->source];
                if (const auto way = leaf.path.substr(0, cut + 1); std::ranges::find(ways, way) == ways.end())
                    ways.push_back(way);
            }
        for (const auto &[parent, first, second] : all)
            for (const auto &way : around[parent])
                held_.emplace_back(way + first, way + second);
    }
    bool held_together(const PlacedBody &a, const PlacedBody &b) const {
        return a.path == b.path || std::ranges::any_of(held_, [&](const auto &one) {
                   return (is_in(a.path, one.first) && is_in(b.path, one.second)) || (is_in(b.path, one.first) && is_in(a.path, one.second));
               });
    }

    double thinnest(std::size_t body) {
        const auto *solid = moving_.body(body).solid.get();
        const auto [found, is_new] = thin_.try_emplace(solid, 0);
        if (is_new) {
            const auto &box = moving_.box(body);
            found->second = std::min({box.high.x - box.low.x, box.high.y - box.low.y, box.high.z - box.low.z});
            if (const auto its = kernel::measure(solid->shape); its && its->surface > 0)
                found->second = std::min(found->second, 2 * its->volume / its->surface);
        }
        return found->second;
    }

    std::vector<Followed> pairs_in(const Leg &leg) {
        std::vector<Box> swept;
        for (std::size_t i = 0; i < moving_.count(); ++i)
            swept.push_back(moving_.swept(i, leg.first, leg.last));
        std::vector<Followed> all;
        for (std::size_t a = 0; a < moving_.count() && !stop_(); ++a)
            for (std::size_t b = a + 1; b < moving_.count(); ++b) {
                if (apart(swept[a], swept[b]) > CLOSE_AT_END + 1 || held_together(moving_.body(a), moving_.body(b)) || !moving_.move_against(a, b, leg.first, leg.last))
                    continue;
                followed_.emplace(a, b);
                all.push_back({.a = a, .b = b, .finest = std::clamp(std::min(thinnest(a), thinnest(b)) / 2, FINEST_LOOK, WIDEST_LOOK), .last = {}, .closest = {}});
            }
        return all;
    }

    // ---- Looking at a pair ----

    Look look_at(const Followed &pair, std::size_t moment, double share) const { return {.share = share, .least = moving_.least_gap(pair.a, pair.b, as_instant(moment, share)), .meeting = {}}; }
    static Instant as_instant(std::size_t moment, double share) { return share >= 1 ? Instant{moment + 1, 0} : Instant{moment, share}; }

    std::pair<PlacedBody, PlacedBody> standing(const Followed &pair, const Instant &when) const {
        auto a = moving_.body(pair.a), b = moving_.body(pair.b);
        a.at = moving_.at(pair.a, when);
        b.at = moving_.at(pair.b, when);
        return {std::move(a), std::move(b)};
    }

    /** Asks the shapes, once for each look. */
    void ask(const Followed &pair, std::size_t moment, Look &look) {
        if (look.meeting)
            return;
        if (++asked_ % REMEMBERED == 0)
            meetings_ = {};
        const auto [a, b] = standing(pair, as_instant(moment, look.share));
        look.meeting = meetings_.of(a, b);
        look.meant = look.meeting->volume > LEAST_SHARED && !why_meant(*look.meeting, meant_.between(a, b)).empty();
    }

    void note(Followed &pair, std::size_t moment, const Look &look) const {
        const double gap = look.gap();
        if (look.meeting && look.meeting->gap && !look.hits() && !look.meant && gap < CLOSE && (!pair.closest || gap < pair.closest->distance - 1e-6))
            pair.closest = Closest{.distance = gap, .when = as_instant(moment, look.share)};
    }

    /** The first hit from one look to a later one in which the pair moves steadily. The first look does not hit. */
    std::optional<Look> first_hit(Followed &pair, std::size_t moment, Look from, Look &to) {
        if (stop_()) {
            stopped_ = true;
            return std::nullopt;
        }
        const auto by = moving_.between(pair.a, pair.b, moment, from.share, to.share);
        const auto halves = [&]() -> std::optional<Look> {
            auto middle = look_at(pair, moment, (from.share + to.share) / 2);
            if (auto hit = first_hit(pair, moment, from, middle))
                return hit;
            if (stopped_ || pair.gone)
                return std::nullopt;
            return first_hit(pair, moment, std::move(middle), to);
        };
        if (by.turn > MOST_TURN)
            return halves();
        // They cannot meet when both gaps together are more than the way that any point goes; nor come closer than is worth knowing.
        const double known = pair.closest ? std::min(CLOSE, pair.closest->distance) : CLOSE;
        const auto stay_apart = [&] { return from.gap() + to.gap() > by.way + 2 * std::max(0.0, known - EXACT_WAY); };
        if (stay_apart())
            return std::nullopt;
        for (auto *look : {&from, &to}) {
            ask(pair, moment, *look);
            if (look->failed()) {
                pair.gone = true;
                return std::nullopt;
            }
            note(pair, moment, *look);
        }
        if (!to.hits() && stay_apart())
            return std::nullopt;
        if (by.way > pair.finest)
            return halves();
        if (to.hits())
            return narrowed(pair, moment, std::move(from), to);
        return std::nullopt;
    }

    /** Brings the time of a contact in until it is exact (C2). */
    Look narrowed(const Followed &pair, std::size_t moment, Look from, Look to) {
        for (int i = 0; i < 60; ++i) {
            const auto by = moving_.between(pair.a, pair.b, moment, from.share, to.share);
            if (by.way <= EXACT_WAY && by.turn <= EXACT_TURN)
                break;
            auto middle = look_at(pair, moment, (from.share + to.share) / 2);
            ask(pair, moment, middle);
            (middle.hits() || middle.failed() ? to : from) = std::move(middle);
        }
        return to;
    }

    void give_up(Followed &pair) {
        pair.gone = true;
        auto one = not_compared(moving_.body(pair.a), moving_.body(pair.b));
        if (std::ranges::none_of(result_.unchecked, [&](const Unchecked &other) { return other.name == one.name; }))
            result_.unchecked.push_back(std::move(one));
    }

    // ---- Following them ----

    /** Looks at all pairs before they move; false when it was stopped. */
    bool begin(const Leg &leg) {
        for (std::size_t i = 0; i < pairs_.size(); ++i) {
            if (stop_())
                return false;
            auto &pair = pairs_[i];
            pair.last = look_at(pair, leg.first, 0);
            if (pair.last.least > 0)
                continue;
            ask(pair, leg.first, pair.last);
            if (pair.last.failed()) {
                give_up(pair);
            } else if (pair.last.hits()) {
                pair.gone = true;
                const auto [a, b] = standing(pair, {leg.first, 0});
                if (std::ranges::none_of(result_.already, [&](const Overlap &one) { return one.first == a.id() && one.second == b.id(); }))
                    result_.already.push_back(overlap_of(boxed(a, pair.a), boxed(b, pair.b), *pair.last.meeting));
            }
        }
        return true;
    }
    PlacedBody boxed(PlacedBody body, std::size_t i) const {
        std::vector<Vec3> all;
        for (const auto &corner : corners(moving_.box(i)))
            all.push_back(kernel::applied(body.at, corner));
        body.box = box_around(all);
        return body;
    }

    bool follow(const Leg &leg) {
        for (auto moment = leg.first; moment < leg.last; ++moment) {
            std::vector<Hit> hits;
            std::vector<std::optional<Closest>> before;
            for (auto &pair : pairs_)
                before.push_back(pair.closest);
            for (std::size_t i = 0; i < pairs_.size(); ++i) {
                auto hit = step(pairs_[i], moment);
                if (stopped_)
                    return false;
                if (hit)
                    hits.push_back({.pair = i, .when = as_instant(moment, hit->share), .look = std::move(*hit)});
            }
            result_.until = run_.times[moment + 1];
            std::ranges::stable_sort(hits, {}, [&](const Hit &hit) { return moving_.time(hit.when); });
            if (!complete_ && !hits.empty()) { // what comes after the first contact was not looked at, or does not come to be
                const double first = moving_.time(hits.front().when);
                std::erase_if(hits, [&](const Hit &hit) { return moving_.time(hit.when) > first + 1e-3; });
                for (std::size_t i = 0; i < pairs_.size(); ++i)
                    if (pairs_[i].closest && moving_.time(pairs_[i].closest->when) > first)
                        pairs_[i].closest = before[i];
                result_.until = first;
                found_first_ = true;
            }
            for (const auto &hit : hits)
                tell(hit, leg);
            if (found_first_)
                return true;
        }
        return true;
    }

    /** One pair from a moment to the next. */
    std::optional<Look> step(Followed &pair, std::size_t moment) {
        pair.last.share = 0;
        if (pair.gone)
            return std::nullopt;
        auto next = look_at(pair, moment, 1);
        if (moving_.between(pair.a, pair.b, moment, 0, 1).way <= 1e-9) {
            next.meeting = pair.last.meeting;
            next.meant = pair.last.meant;
            pair.last = std::move(next);
            return std::nullopt;
        }
        std::optional<Look> hit;
        if (pair.inside) {
            if (next.least <= 0)
                ask(pair, moment, next);
            if (next.failed())
                pair.gone = true;
            pair.inside = next.hits();
        } else {
            hit = first_hit(pair, moment, pair.last, next);
            if (hit) { // it may have gone through already
                ask(pair, moment, next);
                pair.inside = next.hits();
            }
        }
        if (pair.gone)
            give_up(pair);
        pair.last = std::move(next);
        return hit;
    }

    /** How close the pairs are at the ends of the travel of each joint. */
    void settle(const Leg &leg) {
        for (auto &pair : pairs_) {
            if (pair.gone)
                continue;
            for (const auto &end : leg.ends) {
                if (found_first_ && run_.times[end.moment] > result_.until)
                    continue;
                auto look = look_at(pair, end.moment, 0);
                if (look.least >= CLOSE_AT_END)
                    continue;
                ask(pair, end.moment, look);
                if (look.failed() || look.hits() || look.meant || look.gap() >= CLOSE_AT_END)
                    continue;
                if (!pair.closest || look.gap() < pair.closest->distance + EXACT_WAY)
                    pair.closest = Closest{.distance = look.gap(), .when = {end.moment, 0}, .at_end = true, .way = end.way};
            }
            if (!pair.closest)
                continue;
            const auto [found, is_new] = closest_.try_emplace({pair.a, pair.b}, std::pair(*pair.closest, &leg));
            if (!is_new && pair.closest->distance < found->second.first.distance - 1e-6)
                found->second = {*pair.closest, &leg};
        }
    }

    // ---- What people read ----

    /** The joints that move in a leg by themselves, and where they are. */
    Happening happening(const Instant &when, const Leg &leg, const std::optional<JointWay> &only = {}) const {
        Happening all{.time = moving_.time(when), .values = {}, .stand = {}};
        for (const auto &track : run_.tracks) {
            const auto [low, high] = std::minmax_element(track.values.begin() + static_cast<std::ptrdiff_t>(leg.first), track.values.begin() + static_cast<std::ptrdiff_t>(leg.last) + 1);
            if (only ? track.way != *only : !track.driven || *high - *low < 1e-4)
                continue;
            const double from = track.values[when.moment], value = when.share <= 0 ? from : from + (track.values[when.moment + 1] - from) * when.share;
            all.values.push_back({.way = track.way, .name = track.name, .value = value, .words = value_words(model_, track.way.freedom, std::round(value * 10) / 10)});
        }
        for (std::size_t i = 0; i < run_.moved.size(); ++i)
            all.stand.emplace_back(run_.moved[i], at_of(moving_.instance_at(i, when)));
        return all;
    }
    static std::string seconds(double time) { return stock::decimals(std::round(time * 100) / 100) + " s"; }

    /** The one that moved farther first, as people say it. */
    bool other_way_round(std::size_t a, std::size_t b, const Instant &when, const Leg &leg) const {
        const auto way = [&](std::size_t i) {
            const auto from = moving_.at(i, {leg.first, 0}), now = moving_.at(i, when);
            double all = 0;
            for (const auto &corner : corners(moving_.box(i))) {
                const auto by = add(kernel::applied(now, corner), kernel::applied(from, corner), -1);
                all = std::max(all, std::sqrt(dot(by, by)));
            }
            return all;
        };
        return way(b) > way(a) + 1e-6;
    }

    void tell(const Hit &hit, const Leg &leg) {
        const auto &pair = pairs_[hit.pair];
        auto [a, b] = standing(pair, hit.when);
        a = boxed(std::move(a), pair.a);
        b = boxed(std::move(b), pair.b);
        // The mesh is in the axes of the first, so they are turned round only in words.
        auto shared = overlap_of(a, b, *hit.look.meeting);
        const auto known = std::ranges::find_if(result_.contacts, [&](const Collision &one) {
            return (one.shared.first == a.id() && one.shared.second == b.id()) || (one.shared.first == b.id() && one.shared.second == a.id());
        });
        if (known != result_.contacts.end()) {
            known->again.push_back(moving_.time(hit.when));
            return;
        }
        if (other_way_round(pair.a, pair.b, hit.when, leg)) {
            std::swap(shared.first, shared.second);
            std::swap(shared.first_name, shared.second_name);
        }
        Collision one{.shared = std::move(shared), .when = happening(hit.when, leg), .again = {}, .words = {}};
        one.words = one.shared.first_name + " hits " + one.shared.second_name + " at " + seconds(one.when.time);
        for (const auto &value : one.when.values)
            one.words += ", " + value.name + " at " + value.words;
        result_.contacts.push_back(std::move(one));
    }

    void collect() {
        for (const auto &[pair, found] : closest_) {
            const auto &[closest, leg] = found;
            const auto &a = moving_.body(pair.first), &b = moving_.body(pair.second);
            auto its = pair_of(a, b);
            if (std::ranges::any_of(result_.contacts, [&](const Collision &one) { return std::min(one.shared.first, one.shared.second) == std::min(its.first, its.second) && std::max(one.shared.first, one.shared.second) == std::max(its.first, its.second); }))
                continue;
            if (other_way_round(pair.first, pair.second, closest.when, *leg)) {
                std::swap(its.first, its.second);
                std::swap(its.first_name, its.second_name);
            }
            Clearance one{.pair = std::move(its), .distance = closest.distance, .at_end = closest.at_end, .when = happening(closest.when, *leg, closest.at_end ? std::optional(closest.way) : std::nullopt), .words = {}};
            const double shown = std::round(closest.distance * 100) / 100;
            one.words = one.pair.first_name + (shown <= 0 ? " touches " : " is " + stock::length_text(shown, model_.units) + " from ") + one.pair.second_name + " at " +
                        (one.when.values.size() == 1 ? one.when.values.front().words : seconds(one.when.time));
            result_.clearances.push_back(std::move(one));
        }
        std::ranges::stable_sort(result_.clearances, {}, &Clearance::distance);
        result_.pairs = followed_.size();
    }

    const core::Model &model_;
    const StudyRun &run_;
    MovingBodies moving_;
    MeantOverlaps meant_;
    bool complete_;
    const std::function<bool()> &stop_;
    Collisions &result_;
    Meetings meetings_;
    std::size_t asked_ = 0;
    std::vector<std::pair<std::string, std::string>> held_;
    std::map<const eval::Solid *, double> thin_;
    std::set<std::pair<std::size_t, std::size_t>> followed_; ///< In any leg.
    std::map<std::pair<std::size_t, std::size_t>, std::pair<Closest, const Leg *>> closest_;
    std::vector<Followed> pairs_;
    bool stopped_ = false, found_first_ = false;
};

std::string number(std::size_t count, const std::string &one, const std::string &many) { return count == 1 ? "1 " + one : std::to_string(count) + " " + many; }

/** What the whole came to. Only what was looked at from the start to the end, with all parts, has no collisions. */
void judge(Collisions &all, const StudyRun &run, bool complete) {
    if (!all.contacts.empty()) {
        all.verdict = Verdict::collides;
        all.headline = complete || all.contacts.size() > 1 ? number(all.contacts.size(), "collision", "collisions") : all.contacts.front().shared.first_name + " hits " + all.contacts.front().shared.second_name;
        if (!complete)
            all.notes.emplace_back("What comes after the first collision is not checked. Ask for the complete list to check all of the movement.");
        return;
    }
    if (all.bodies == 0) {
        all.headline = "Not checked: no part has a shape that can be compared.";
        return;
    }
    all.verdict = Verdict::partly;
    if (!all.already.empty())
        all.headline = "Not fully checked: " + number(all.already.size(), "pair of parts overlaps", "pairs of parts overlap") + " before anything moves.";
    else if (!all.unchecked.empty())
        all.headline = "No collisions among the parts that were checked. Not checked: " + std::to_string(all.unchecked.size()) + ".";
    else if (!run.halts.empty())
        all.headline = "No collisions up to where it stops.";
    else {
        all.verdict = Verdict::clear;
        all.headline = "No collisions";
    }
}

} // namespace

Collisions study_collisions(const core::Model &model, const MotionStudy &study, const StudyRun &run, bool complete, const std::function<bool()> &stop) {
    Collisions all;
    const auto stopped = [&] {
        all.verdict = Verdict::unchecked;
        all.headline = "Not checked: the check was stopped.";
        return std::move(all);
    };
    if (!run.problem.empty() || run.times.empty()) {
        all.headline = "Not checked: nothing could be moved.";
        return all;
    }
    const auto parts = placed_parts(model, stop);
    if (!parts)
        return stopped();
    const auto bodies = comparable(*parts, study.references, all.unchecked);
    all.bodies = bodies.size();
    Checker checker(model, run, *parts, bodies, complete, stop, all);
    if (!checker.look())
        return stopped();
    if (!study.references)
        if (const auto count = std::ranges::count_if(parts->bodies, &PlacedBody::reference); count > 0)
            all.notes.push_back(number(static_cast<std::size_t>(count), "reference part is", "reference parts are") + " not checked.");
    if (!model.mates.empty())
        all.notes.emplace_back("Parts that a joint connects are not compared with each other.");
    judge(all, run, complete);
    return all;
}

} // namespace assembly
