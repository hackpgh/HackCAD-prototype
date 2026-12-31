#include "core/cam/choice.h"
#include "core/cam/hole_path.h"
#include "core/cam/hole_place.h"
#include "core/cam/made.h"
#include "core/cam/work_parts.h"
#include "core/features/hole_sizes.h"
#include "core/stock/library.h"
#include "core/tolerance/tolerance.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <limits>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace core::cam {
namespace {

using cutting::Point;

/** Two lengths of a hole that differ less are the same, in mm. */
constexpr double SAME = 0.005;

bool is_drilling(const std::string &type) { return type == "drill" || type == "peck_drill"; }

/** The steps of a hole that take its middle away before a tap or a cone comes. */
bool opens(const std::string &type) { return is_drilling(type) || type == "bore" || type == "pocket"; }

/** The thread of the step that made a hole; null when it makes none. */
const features::HoleSize *thread_of(const Steps &steps, const attach::Body &body, std::uint32_t face) {
    const auto *step = maker(steps, body, face).step;
    return step && step->type == "hole" && setting(*step, "kind") == "tapped" ? features::hole_size(setting(*step, "size")) : nullptr;
}

/** Below this the tip of the bit never goes. */
double lowest_in(const Workpiece &piece, const Operation &operation) { return piece.blank_bottom - number_in(operation.settings, "below").value_or(BELOW); }

/** Where the tip of a bit ends in a hole. */
struct Tip {
    std::optional<double> z = {}; ///< Nothing when the bit has to be known first, or with a problem.
    std::string problem = {};
};

/** The same as the model has it: the panel shows it and the path goes there. */
std::optional<double> tip_of_model(const RoundHole &hole, const std::string &type, const attach::Body &body, const Bit *bit, const Steps &steps, double lowest) {
    if (type == "spot") {
        if (!bit || !bit->angle || *bit->angle <= 0 || *bit->angle >= 180)
            return {};
        const Cone end{.angle = *bit->angle, .tip = bit->mm(bit->tip_width.value_or(0)) / 2, .radius = bit->width() / 2};
        return std::max(hole.mouth - std::max(end.depth_for(2 * std::min(hole.radius / 2, end.radius)), SCRATCH), hole.through ? lowest : hole.bottom);
    }
    if (type == "tap") {
        // The hole is drilled three turns deeper than its thread; the tap stays one turn above its floor.
        const auto *size = thread_of(steps, body, hole.face);
        const auto pitch = size ? std::optional(size->pitch) : bit && bit->pitch ? std::optional(bit->mm(*bit->pitch)) : std::nullopt;
        return pitch ? std::optional(hole.bottom + *pitch) : std::nullopt;
    }
    if (type == "bore" || (bit && bit->type == "flat"))
        return hole.bottom;
    const double point = bit && bit->angle ? point_length(bit->width(), *bit->angle) : 0;
    return bit ? std::max(hole.apex, hole.bottom - point) : hole.apex;
}

// trace: R-CAM-040.C1, R-CAM-040.C5
/** Where the tip ends by what somebody typed or the model says. */
Tip tip_in(const RoundHole &hole, const Operation &operation, const Workpiece &piece, const attach::Body &body, const Bit *bit, const Steps &steps, Units units) {
    const double lowest = lowest_in(piece, operation);
    const bool marks = operation.type == "spot", through = hole.through;
    const auto model = through && !marks ? std::optional(lowest) : tip_of_model(hole, operation.type, body, bit, steps, lowest);
    const auto typed = number_in(operation.settings, "depth");
    if (!typed || !model)
        return {.z = typed ? std::optional(piece.top - *typed) : model};
    const double to = *model, wanted = piece.top - *typed;
    const auto from_blank = [&](double z) { return stock::length_text(piece.blank_top - z, units) + " "; };
    if (wanted < to - 1e-6 && !(through && wanted >= piece.bottom - 1e-6))
        return {.problem = marks ? "The mark for the drill goes only " + from_blank(to) + "deep from the top of the blank. Deeper it would be wider than the drill can take away."
                                 : "The hole is only " + from_blank(hole.bottom) + "deep from the top of the blank. Deeper the bit would cut into what has to stay."};
    if (wanted >= hole.top - 1e-6)
        return {.problem = "At this depth the bit does not reach the hole. It begins " + from_blank(hole.top) + "below the top of the blank."};
    return {.z = through && !marks && wanted <= hole.bottom + 1e-6 ? to : std::max(to, wanted)};
}

/** One operation that makes holes. */
class HoleWork {
  public:
    HoleWork(const Shop &shop, const Operation &operation, const Workpiece &piece, const Chosen &chosen, const Bit &bit, Toolpath &result)
        : shop_(shop), operation_(operation), piece_(piece), chosen_(chosen), bit_(bit), result_(result), reader_(piece), steps_(steps_of(shop.model)),
          lowest_(lowest_in(piece, operation)) {}

    void cut() {
        if (operation_.type == "countersink")
            return cones();
        auto found = reader_.round(chosen_.faces);
        if (!found.problem.empty())
            return fail(std::move(found.problem));
        if (operation_.type == "spot")
            spot(found.holes);
        else if (operation_.type == "tap")
            tap_all(found.holes);
        else if (operation_.type == "bore" || bit_.type == "flat")
            bore_all(found.holes);
        else
            drill_all(found.holes);
    }

  private:
    // trace: R-CAM-013.C3, R-CAM-013.C7, R-CAM-013.C8
    void drill_all(const std::vector<RoundHole> &holes) {
        if (bit_.type != "drill")
            return fail("Only a drill or a flat bit can make this hole. " + bit_.name + " is a " + word_for(BIT_TYPES, bit_.type) + " bit.");
        std::vector<Down> places;
        const double radius = bit_.width() / 2;
        const double point = bit_.angle ? point_length(bit_.width(), *bit_.angle) : 0;
        if (!bit_.angle)
            warn("Nobody said what angle the point of this drill has. The floor of the hole can be higher at its edge than drawn.");
        for (const auto &hole : holes) {
            if (auto problem = wrong_size(hole); !problem.empty())
                return fail(std::move(problem));
            const auto to = depth_of(hole);
            if (!to || !reaches(*to, hole.at, hole.top, radius, radius, 0))
                return;
            if (const double full = *to + point; point > 0 && full > hole.bottom + 0.01)
                warn(hole.through ? "The point of the drill is " + length(point) + " long, so the hole stays narrower at its lower edge. Let the drill go " + length(point + piece_.blank_bottom - hole.bottom) + " below the work, with a board under it."
                                  : "The hole has its full width down to " + length(piece_.blank_top - full) + " from the top of the blank. Below that is the point of the drill.");
            places.push_back({hole.at, *to});
        }
        begin();
        result_.numbers = of_drill(result_.numbers, bit_, typed_in(operation_.settings), shop_.limits);
        const double peck = *result_.numbers.depth;
        result_.numbers.depth = std::min(peck, piece_.blank_top - lowest_of(places));
        places = in_turn(std::move(places));
        auto hash = key("drill", places);
        hash.add(rounded(peck));
        take(places, shop_.store.get(hash.key(), [&] { return drill(places, piece_.blank_top, peck, shop_.stop); }), [&](const Down &) { return radius; });
    }

    /** What is wrong with the size of a drill for a hole; empty when it is right, or when somebody said that it is good enough. */
    std::string wrong_size(const RoundHole &hole) {
        const double difference = difference_of(bit_, 2 * hole.radius);
        const auto narrowest = number_in(operation_.need, "narrowest");
        if (difference < 0 && narrowest && bit_.width() >= *narrowest - 1e-6) { // a bore comes after it
            const double most = number_in(operation_.need, "hole").value_or(2 * (hole.radius - SPRING));
            return bit_.width() <= most + SAME ? std::string() : "This drill is " + length(bit_.width()) + " wide and leaves too little for the bore. It must be at most " + length(most) + " wide.";
        }
        const auto said = difference_text(bit_, 2 * hole.radius, shop_.model.units);
        if (std::abs(difference) > std::max(DRILL_DIFFERENCE, number_in(operation_.settings, "acceptedDifference").value_or(0)) + 1e-6)
            return said + " Choose the right drill, cut the hole with a flat bit that is narrower than it, or accept the difference.";
        if (std::abs(difference) > SAME)
            warn(said);
        return {};
    }

    // trace: R-CAM-013.C4, R-CAM-013.C9
    void bore_all(const std::vector<RoundHole> &holes) {
        if (bit_.type != "flat")
            return fail("Only a flat bit can cut this. " + bit_.name + " is a " + word_for(BIT_TYPES, bit_.type) + " bit.");
        begin();
        if (auto problem = depth_problem(shop_, bit_, result_.numbers); !problem.empty())
            return fail(std::move(problem));
        const double radius = bit_.width() / 2, stepover = number_in(operation_.settings, "stepover").value_or(USUAL_STEPOVER) / 100 * bit_.width();
        const Cutter cutter{.radius = radius, .centre_cutting = bit_.centre_cutting};
        std::vector<std::pair<double, std::vector<Down>>> sizes; // one path for the holes of one size
        for (const auto &hole : holes) {
            const double wide = middle_of_limits(steps_, hole);
            if (wide / 2 - radius <= SPRING)
                return fail("This bit is " + length(bit_.width()) + " wide and the hole " + length(2 * hole.radius) + ". It has to be at least " + length(2 * SPRING) + " narrower, for the last round takes off a little. Use a smaller bit.");
            const auto to = depth_of(hole);
            if (!to || !reaches(*to, hole.at, hole.top, hole.radius, hole.radius, 0))
                return;
            const auto same = std::ranges::find_if(sizes, [&](const auto &one) { return std::abs(one.first - wide) < 1e-5; });
            auto &places = same == sizes.end() ? sizes.emplace_back(wide, std::vector<Down>{}).second : same->second;
            places.push_back({hole.at, *to});
        }
        std::ranges::sort(sizes, {}, &std::pair<double, std::vector<Down>>::first);
        for (auto &[wide, all] : sizes) {
            const auto places = in_turn(std::move(all));
            const double to_wall = wide / 2, per_pass = *result_.numbers.depth;
            auto hash = key("bore", places);
            add(hash, cutter, {.top = to_wall, .floor = stepover, .per_pass = per_pass});
            const auto path = shop_.store.get(hash.key(), [&] { return bore(places, to_wall, cutter, piece_.blank_top, per_pass, stepover, shop_.stop); });
            if (!path->problem.empty())
                return fail("No safe path. There is no room in this hole for the bit to go down in a slope. Use a smaller bit, or one that cuts straight down and is marked so in the tool library.");
            take(places, path, [&](const Down &) { return to_wall; });
        }
    }

    /** The width that a hole is cut to: between the largest and the smallest that its fit allows. */
    double middle_of_limits(const Steps &steps, const RoundHole &hole) const {
        const double drawn = 2 * hole.radius;
        const auto *step = maker(steps, *piece_.body, hole.face).step;
        const auto tolerance = step ? tolerance::of(*step, "diameter", drawn) : std::nullopt;
        return tolerance && tolerance->known ? drawn + (tolerance->upper + tolerance->lower) / 2 : drawn;
    }

    /** The end of a pointed bit; nothing and a problem when its angle is not known. */
    std::optional<Cone> cone() {
        if (!bit_.angle || *bit_.angle <= 0 || *bit_.angle >= 180) {
            fail("Nobody said what angle this bit has. Type it in the tool library.");
            return {};
        }
        return Cone{.angle = *bit_.angle, .tip = bit_.mm(bit_.tip_width.value_or(0)) / 2, .radius = bit_.width() / 2, .centre_cutting = bit_.centre_cutting || bit_.type == "drill"};
    }

    void spot(const std::vector<RoundHole> &holes) {
        if (bit_.type != "drill" && bit_.type != "v_bit")
            return fail("Only a drill or a V-bit can mark a hole. " + bit_.name + " is a " + word_for(BIT_TYPES, bit_.type) + " bit.");
        const auto end = cone();
        if (!end)
            return;
        std::vector<Sink> places;
        std::vector<Down> downs;
        for (const auto &hole : holes) {
            // Half as wide as the hole, so that nothing of the mark is left after the drill.
            const double wide = std::min(hole.radius / 2, end->radius);
            const auto to = depth_of(hole);
            if (!to || !reaches(*to, hole.at, hole.mouth, end->radius, end->tip, end->slope()))
                return;
            // A mark that must not get so deep is narrower too, and still a cone.
            places.push_back({.at = hole.at, .radius = std::min(wide, end->width_at(hole.mouth - *to) / 2), .surface = hole.mouth, .tip = *to});
            downs.push_back({hole.at, *to});
        }
        sink_all(places, downs, *end);
    }

    // trace: R-CAM-014.C1
    void cones() {
        if (bit_.type != "countersink" && bit_.type != "v_bit")
            return fail("Only a countersink or a V-bit can cut this. " + bit_.name + " is a " + word_for(BIT_TYPES, bit_.type) + " bit.");
        auto end = cone();
        auto found = end ? reader_.cones(chosen_.faces) : HolesFound<ConeHole>{};
        if (!found.problem.empty())
            return fail(std::move(found.problem));
        const auto open = opened_before();
        std::vector<Sink> places;
        std::vector<Down> downs;
        bool all_open = true;
        for (const auto &hole : found.holes) {
            if (*bit_.angle < hole.angle - 0.01)
                return fail("Its cone is steeper than the screw head and would cut below it.");
            if (bit_.width() < 2 * hole.radius - SAME)
                return fail("The countersink is " + length(2 * hole.radius) + " wide and this bit only " + length(bit_.width()) + ". Use a wider one.");
            if (*bit_.angle > hole.angle + 0.01) {
                const double less = (hole.radius - hole.under) / Cone{.angle = hole.angle}.slope() - (hole.radius - hole.under) / end->slope();
                warn("This bit has " + stock::decimals(*bit_.angle) + "\xC2\xB0 and the countersink " + stock::decimals(std::round(hole.angle * 100) / 100) + "\xC2\xB0. The screw head stands out by about " + length(std::round(less * 100) / 100) + ".");
            }
            const double tip = hole.surface - end->depth_for(2 * hole.radius);
            if (tip < hole.lowest.value_or(lowest_) - 1e-6)
                return fail(hole.lowest ? "The tip of this bit would go through the floor of the hole. The hole is not deep enough for this countersink."
                                        : "The tip of this bit would go " + length(piece_.blank_bottom - tip) + " below the work. Allow that, with a board under it, or use a flatter countersink.");
            if (!reaches(tip, hole.at, hole.surface, end->radius, end->tip, end->slope()))
                return;
            all_open = all_open && hole.under > end->tip && is_open(open, hole.at);
            places.push_back({.at = hole.at, .radius = hole.radius, .surface = hole.surface, .tip = tip});
            downs.push_back({hole.at, tip});
        }
        // The middle of the bit cuts nothing where a hole is already.
        end->centre_cutting = end->centre_cutting || all_open;
        if (!end->centre_cutting)
            warn("The holes are not drilled before, so the bit goes round and round on its way down.");
        sink_all(places, downs, *end);
    }

    void sink_all(const std::vector<Sink> &places, const std::vector<Down> &downs, const Cone &end) {
        begin();
        result_.numbers.depth = piece_.blank_top - lowest_of(downs);
        std::vector<Sink> turn;
        for (const auto &next : in_turn(downs))
            turn.push_back(*std::ranges::find_if(places, [&](const Sink &one) { return one.at.x == next.at.x && one.at.y == next.at.y; }));
        auto hash = key("sink", downs);
        for (const auto &one : turn)
            hash.add(rounded(one.radius)).add(rounded(one.surface));
        for (const double value : {end.angle, end.tip, end.radius, end.centre_cutting ? 1.0 : 0.0})
            hash.add(rounded(value));
        take(downs, shop_.store.get(hash.key(), [&] { return sink(turn, end, piece_.blank_top, shop_.stop); }), [&](const Down &next) {
            return std::ranges::find_if(places, [&](const Sink &one) { return one.at.x == next.at.x && one.at.y == next.at.y; })->radius;
        });
    }

    // trace: R-CAM-013.C5, R-CAM-013.C6
    void tap_all(const std::vector<RoundHole> &holes) {
        if (bit_.type != "tap")
            return fail("Only a tap can cut a thread. " + bit_.name + " is a " + word_for(BIT_TYPES, bit_.type) + " bit.");
        const auto open = opened_before();
        std::optional<double> pitch;
        std::vector<Down> places;
        for (const auto &hole : holes) {
            const auto *size = thread_of(steps_, *piece_.body, hole.face);
            const auto asked = size ? std::optional(size->pitch) : bit_.pitch ? std::optional(bit_.mm(*bit_.pitch)) : std::nullopt;
            if (!asked)
                return fail("Nobody said how far this tap goes in with every turn. Type its pitch in the tool library.");
            if (size && std::abs(size->nominal - bit_.width()) > DRILL_DIFFERENCE)
                return fail("The thread is " + features::thread_name(*size) + " and this tap is " + length(bit_.width()) + " wide.");
            if (bit_.pitch && std::abs(bit_.mm(*bit_.pitch) - *asked) > SAME)
                return fail("The thread has a pitch of " + length(*asked) + " and this tap one of " + length(bit_.mm(*bit_.pitch)) + ". It would tear the thread.");
            if (!bit_.pitch)
                warn("Nobody said what pitch this tap has. The thread needs one of " + length(*asked) + ": look at the tap before you use it.");
            if (pitch && std::abs(*pitch - *asked) > 1e-6)
                return fail("These holes have threads of different pitches. Give each size an operation of its own.");
            if (2 * hole.radius >= bit_.width() - 1e-6)
                return fail("The hole is as wide as the tap. There is nothing left to cut a thread into.");
            if (!is_open(open, hole.at))
                return fail("No hole is drilled here before the tap comes. A tap breaks in solid material: add a drilling operation before this one.");
            pitch = asked;
            const auto to = depth_of(hole);
            if (!to || !reaches(*to, hole.at, hole.top, bit_.width() / 2, bit_.width() / 2, 0))
                return;
            places.push_back({hole.at, *to});
        }
        begin();
        auto &numbers = result_.numbers;
        if (numbers.usual_speed)
            return fail("Nobody published how fast this tap turns" + (shop_.material.id.empty() ? std::string() : " in " + word_for(MATERIALS, shop_.material.id)) + ". Type the spindle speed.");
        numbers = of_tap(numbers, *pitch, shop_.limits);
        if (shop_.limits.lowest && numbers.speed < *shop_.limits.lowest - 1e-6)
            return fail("At the slowest speed of this machine, " + stock::decimals(*shop_.limits.lowest) + " rpm, the tap goes in faster than the machine can move down.");
        numbers.depth = piece_.blank_top - lowest_of(places);
        places = in_turn(std::move(places));
        take(places, shop_.store.get(key("tap", places).key(), [&] { return tap(places, piece_.blank_top, shop_.stop); }), [&](const Down &) { return bit_.width() / 2; });
    }

    /** The walls that an operation before this one takes the middle away of, in any setup. */
    std::set<std::uint32_t> opened_before() const {
        std::set<std::uint32_t> result;
        for (const auto &setup : shop_.job.setups)
            for (const auto &one : setup.operations) {
                if (one.id == operation_.id)
                    return result;
                if (!one.on || !opens(one.type) || one.geometry.empty())
                    continue;
                const auto target = target_of(*piece_.body, one.geometry);
                if (target.problem.empty())
                    result.insert(target.chosen.faces.begin(), target.chosen.faces.end());
            }
        return result;
    }
    bool is_open(const std::set<std::uint32_t> &open, Point at) const {
        return std::ranges::any_of(reader_.on_axis(at), [&](std::uint32_t face) { return open.contains(face); });
    }

    /** Where the tip ends in a hole; nothing and a problem when what somebody typed cannot be. */
    std::optional<double> depth_of(const RoundHole &hole) {
        auto end = tip_in(hole, operation_, piece_, *piece_.body, &bit_, steps_, shop_.model.units);
        if (!end.problem.empty())
            fail(std::move(end.problem));
        return end.z;
    }

    /** Whether the bit is long enough for a hole and gets to it; else what is wrong. */
    bool reaches(double tip, Point at, double from, double radius, double narrow, double rise) {
        const double down = piece_.blank_top - tip, most = bit_.mm(bit_.cutting_length);
        if (down > most + 1e-6)
            fail("This bit cuts " + length(most) + " deep, and it would go " + length(down) + " down from the top of the blank. Use a longer one.");
        else if (tip < lowest_ - 1e-6)
            fail("The bit would go " + length(piece_.blank_bottom - tip) + " below the work.");
        else if (!reader_.is_free(at, tip, from, radius, narrow, rise))
            fail("This bit is too wide to get down to the hole without cutting into the part above it.");
        return result_.problem.empty();
    }

    /** Works the numbers out, and says what is under the work when somebody lets the bit go farther than usual. */
    void begin() {
        result_.numbers = numbers_of(shop_, operation_, bit_);
        if (piece_.blank_bottom - lowest_ > BELOW + 1e-6)
            warn("The bit goes up to " + length(piece_.blank_bottom - lowest_) + " below the work. Put a board of at least that thickness under it.");
    }

    eval::Hasher key(const char *kind, const std::vector<Down> &places) const {
        eval::Hasher hash;
        hash.add(kind).add(rounded(piece_.blank_top));
        for (const auto &one : places)
            hash.add(rounded(one.at.x)).add(rounded(one.at.y)).add(rounded(one.tip));
        return hash;
    }

    static double lowest_of(const std::vector<Down> &places) { return std::ranges::min_element(places, {}, &Down::tip)->tip; }

    void take(const std::vector<Down> &places, const std::shared_ptr<const Path> &path, const std::function<double(const Down &)> &radius_at) {
        if (!path->problem.empty())
            return fail("No safe path. " + path->problem);
        if (!take_path(result_, shop_, path))
            return;
        result_.floors.push_back(lowest_of(places));
        result_.depth = std::max(result_.depth, piece_.blank_top - lowest_of(places));
        for (const auto &one : places)
            result_.wanted.push_back({.kind = Wanted::Kind::hole, .z = one.tip, .at = one.at, .radius = radius_at(one)});
    }

    void fail(std::string problem) { result_.problem = std::move(problem); }
    void warn(std::string text) { cam::warn(result_, std::move(text)); }
    std::string length(double mm) const { return stock::length_text(mm, shop_.model.units); }

    const Shop &shop_;
    const Operation &operation_;
    const Workpiece &piece_;
    const Chosen &chosen_;
    const Bit &bit_;
    Toolpath &result_;
    HoleReader reader_;
    Steps steps_;
    double lowest_; ///< Below this the tip never goes.
};

} // namespace

bool is_hole_work(const std::string &type) { return is_drilling(type) || type == "spot" || type == "tap" || type == "bore" || type == "countersink"; }

// trace: R-CAM-006.C1
std::string ask_of_holes(Need &need, const Model &model, const Workpiece &piece, const Operation &operation, const Chosen &chosen, const Bit *bit) {
    const auto &type = operation.type;
    const HoleReader reader(piece);
    const auto ask = [](std::optional<double> &value, double other) { value = value.value_or(other); };
    double deepest = piece.blank_top;
    if (type == "countersink") {
        auto found = reader.cones(chosen.faces);
        if (!found.problem.empty())
            return std::move(found.problem);
        const auto &widest = *std::ranges::max_element(found.holes, {}, &ConeHole::radius);
        ask(need.head, 2 * widest.radius);
        ask(need.hole, 2 * widest.under);
        ask(need.angle, std::round(widest.angle * 1000) / 1000);
        for (const auto &hole : found.holes)
            deepest = std::min(deepest, hole.surface - (bit && bit->angle ? Cone{.angle = *bit->angle, .tip = bit->mm(bit->tip_width.value_or(0)) / 2} : Cone{.angle = hole.angle}).depth_for(2 * hole.radius));
        need.depth = piece.blank_top - deepest;
        return {};
    }
    auto found = reader.round(chosen.faces);
    if (!found.problem.empty())
        return std::move(found.problem);
    const auto &narrowest = *std::ranges::min_element(found.holes, {}, &RoundHole::radius);
    // A tap has the size of the thread; the hole that is drilled for it is narrower.
    const auto steps = steps_of(model);
    const auto *thread = type == "tap" ? thread_of(steps, *piece.body, narrowest.face) : nullptr;
    if (thread)
        ask(need.hole, thread->nominal);
    else if (type != "tap")
        ask(need.hole, 2 * narrowest.radius);
    if (type == "bore")
        ask(need.narrowest, 2 * (narrowest.radius - SPRING) - 0.01);
    for (const auto &hole : found.holes) {
        auto end = tip_in(hole, operation, piece, *piece.body, bit, steps, model.units);
        if (!end.problem.empty())
            return std::move(end.problem);
        deepest = std::min(deepest, end.z.value_or(type == "spot" ? hole.mouth : hole.bottom));
    }
    need.depth = piece.blank_top - deepest;
    return {};
}

void cut_holes(const Shop &shop, const Operation &operation, const Workpiece &piece, const Chosen &chosen, const Bit &bit, Toolpath &result) {
    HoleWork(shop, operation, piece, chosen, bit, result).cut();
}

} // namespace core::cam
