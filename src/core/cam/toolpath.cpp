#include "core/cam/toolpath.h"

#include "core/attach/part_name.h"
#include "core/cam/depth.h"
#include "core/cam/isolate.h"
#include "core/cam/turn.h"
#include "core/cam/v_cut.h"
#include "core/cam/work_parts.h"
#include "core/stock/library.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <numbers>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace core::cam {
namespace {

using cutting::Piece;
using cutting::Point;

/** Corners tighter than this count as sharp: no bit gets into them. In mm. */
constexpr double SHARP = 0.05;
/** Where a neck is looked for with a round bit as wide as the room, it may be this much narrower than the room and still the room itself. */
constexpr double SAME_WIDTH = 0.02;

bool is_contour(const std::string &type) { return type == "contour" || type == "outline"; }

std::string no_safe_path(double widest, const Bit &bit, Units units) {
    return "No safe path. The widest place here is " + stock::length_text(widest, units) + " and this bit is " + stock::length_text(bit.width(), units) + ". Use a smaller bit.";
}

/** The ways beside the wanted walls, at a distance from them. */
std::vector<Ring> beside(const std::vector<Ring> &ways, const Floor &floor) {
    std::vector<Ring> result;
    for (const auto &way : ways)
        if (std::ranges::any_of(way, [&](const Piece &piece) {
                return std::ranges::any_of(floor.along, [&](const auto &wanted) { return piece.source == "ring-" + std::to_string(wanted.first); });
            }))
            result.push_back(way);
    return result;
}

/** Works out one floor after the other and collects what is to be said. */
class Work {
  public:
    Work(const Shop &shop, const Operation &operation, const Workpiece &piece, const Bit &bit, Toolpath &result)
        : shop_(shop), operation_(operation), piece_(piece), bit_(bit), result_(result), cutter_{.radius = bit.width() / 2, .centre_cutting = bit.centre_cutting} {}

    void pocket(const Floor &floor) {
        const double stepover = number_in(operation_.settings, "stepover").value_or(USUAL_STEPOVER) / 100 * bit_.width();
        const auto room = sorted(floor.room);
        if (const auto missed = missed_by(room, floor))
            return fail(no_safe_path(*missed, bit_, shop_.model.units));
        const auto deep = depths(floor);
        eval::Hasher hash;
        add(hash.add("pocket"), room.rings());
        add(hash, cutter_, deep);
        hash.add(rounded(stepover));
        take(floor, shop_.store.get(hash.key(), [&] { return clear(room, cutter_, deep, stepover, shop_.stop); }));
        result_.wanted.push_back({.kind = Wanted::Kind::room, .z = floor.z, .rings = floor.room.rings()});
    }

    // trace: R-CAM-010.C8
    /** How wide the middle of a floor is that the bit does not get to, although it finds a way beside the part where a slot is open. */
    std::optional<double> missed_by(const Space &room, const Floor &floor) const {
        const auto ways = room.inset(cutter_.radius);
        const Space reached(ways.value_or(std::vector<Ring>{}));
        if (!ways || ways->empty())
            return {}; // `take` says what is wrong
        for (const auto middle : floor.middles)
            if (!reached.holds(middle) && reached.nearest(middle).distance > cutter_.radius + GRAZE)
                return 2 * room.nearest(middle).distance;
        return {};
    }

    /** The ways of a contour, or nothing where there is none and `fail()` when that cannot be told. */
    std::vector<Ring> ways_of(const Floor &floor) {
        const auto ways = sorted(floor.room).inset(cutter_.radius); // each piece keeps the name of its ring
        if (!ways)
            fail("The way of the bit cannot be worked out for this shape.");
        return ways ? beside(*ways, floor) : std::vector<Ring>{};
    }

    void contour(const Floor &floor) {
        if (auto problem = wrong_side(floor); !problem.empty())
            return fail(std::move(problem));
        const auto wanted = ways_of(floor);
        if (failed())
            return;
        if (wanted.empty()) {
            const double widest = floor.room.widest();
            return fail(widest < bit_.width() ? no_safe_path(widest, bit_, shop_.model.units) : "No safe path. The bit does not fit beside this wall. Use a smaller bit.");
        }
        const auto tabs = tabs_for(floor, wanted);
        if (failed())
            return;
        const auto deep = depths(floor);
        eval::Hasher hash;
        add(hash.add("contour"), wanted);
        add(hash, cutter_, deep);
        for (const auto &one : tabs) {
            hash.add(static_cast<std::uint64_t>(one.all.size())).add(rounded(one.top));
            for (const auto &tab : one.all)
                hash.add(rounded(tab.from)).add(rounded(tab.to));
        }
        take(floor, shop_.store.get(hash.key(), [&] { return follow(wanted, tabs, cutter_, deep); }));
        result_.wanted.push_back({.kind = Wanted::Kind::contour, .z = floor.z, .rings = wanted, .tabs = tabs});
    }

    bool failed() const { return !result_.problem.empty() || result_.stopped; }

    /** Only whether the tabs find their place. */
    std::string tabs(const Floor &floor) {
        const auto wanted = ways_of(floor);
        if (failed())
            return {};
        tabs_for(floor, wanted);
        return result_.problem;
    }

  private:
    Depths depths(const Floor &floor) const { return {.top = piece_.blank_top, .floor = floor.z, .per_pass = *result_.numbers.depth}; }

    void fail(std::string problem) { result_.problem = std::move(problem); }

    // trace: R-CAM-011.C1
    /** A side that somebody chose counts only where the part stays whole. */
    std::string wrong_side(const Floor &floor) const {
        const auto found = operation_.settings.find("side");
        const auto *side = found == operation_.settings.end() ? nullptr : found->second.as<std::string>();
        for (const auto &[ring, right] : floor.along)
            if (side && *side != (right == Side::outside ? "outside" : "inside"))
                return right == Side::outside ? "The bit would cut into the part. Around the outside of a shape it has to run outside."
                                              : "The bit would cut into the part. In an opening it has to run inside.";
        return {};
    }

    // trace: R-CAM-011.C2, R-CAM-011.C4, R-CAM-011.C6, R-CAM-036.C13
    std::vector<Tabs> tabs_for(const Floor &floor, const std::vector<Ring> &ways) {
        std::vector<Tabs> result(ways.size());
        if (!floor.through)
            return result;
        const auto wish = tabs_in(operation_.settings, piece_.blank_top - piece_.blank_bottom);
        const auto core = floor.room.inset(bit_.width());
        for (std::size_t i = 0; i < ways.size(); ++i) {
            const auto sides = std::ranges::find_if(floor.along, [&](const auto &wanted) {
                return std::ranges::any_of(ways[i], [&](const Piece &piece) { return piece.source == "ring-" + std::to_string(wanted.first); });
            });
            // In an opening as narrow as the cut nothing is left that could come loose.
            const bool frees = sides->second == Side::outside || !core || std::ranges::any_of(*core, [&](const Ring &ring) { return Space({ways[i]}).holds(ring.front().from); });
            if (!frees)
                continue;
            if (wish.count == 0) {
                warn(sides->second == Side::outside ? "Without tabs the part comes loose at the end of the cut. The bit can catch it and throw it." : "Without tabs the piece inside comes loose at the end of the cut. The bit can catch it and throw it.");
                continue;
            }
            if (wish.height >= piece_.blank_top - piece_.blank_bottom - 1e-6)
                return fail("The tabs are as high as the blank, " + length(piece_.blank_top - piece_.blank_bottom) + ". Make them lower."), result;
            result[i].top = piece_.blank_bottom + wish.height;
            for (int count = wish.count; count > 0 && result[i].all.empty(); count = wish.typed ? 0 : count - 1)
                result[i].all = lay_tabs(ways[i], count, wish.width, cutter_.radius);
            if (result[i].all.empty() && wish.typed)
                return fail(std::to_string(wish.count) + " tabs of " + length(wish.width) + " do not fit along this outline. Use fewer or narrower ones."), result;
            if (result[i].all.empty())
                warn("There is no room for tabs here. The piece at " + place_of(ways[i]) + " comes loose at the end of the cut.");
            result_.tabs += static_cast<int>(result[i].all.size());
        }
        return result;
    }

    void warn(std::string text) { cam::warn(result_, std::move(text)); }
    /** The middle of a way, from the zero. */
    std::string place_of(const Ring &way) const {
        cutting::Box box;
        for (const auto &one : way)
            box.add(one.from);
        return length((box.low.x + box.high.x) / 2) + ", " + length((box.low.y + box.high.y) / 2);
    }
    std::string length(double mm) const { return stock::length_text(mm, shop_.model.units); }

    // trace: R-CAM-010.C7, R-CAM-010.C8, R-CAM-012.C6
    void take(const Floor &floor, const std::shared_ptr<const Path> &path) {
        if (path->stopped) {
            result_.stopped = true;
            return;
        }
        if (!path->problem.empty()) {
            const double widest = floor.room.widest();
            if (widest < bit_.width() - 2 * GRAZE)
                return fail(no_safe_path(widest, bit_, shop_.model.units));
            return fail(path->no_way_down.empty() ? "No safe path. " + path->problem
                                                  : "No safe path. There is no room here for this bit to go down in a slope. Use a smaller bit, or one that cuts straight down and is marked so in the tool library.");
        }
        if (!path->no_way_down.empty()) // a part of the pocket would stay
            return fail("No safe path. A part of this is too tight for the bit to go down in a slope. Use a smaller bit, or one that cuts straight down and is marked so in the tool library.");
        for (const auto &one : cam::unreached(floor.room, cutter_.radius))
            if (matters(floor, one))
                result_.unreached.push_back(one);
        result_.depth = std::max(result_.depth, piece_.blank_top - floor.z);
        result_.floors.push_back(floor.z);
        take_path(result_, shop_, path);
    }

    const Shop &shop_;
    const Operation &operation_;
    const Workpiece &piece_;
    const Bit &bit_;
    Toolpath &result_;
    Cutter cutter_;
};

/** What to choose for a kind of operation that has nothing to cut. */
std::string asks_for(const std::string &type) {
    if (is_contour(type))
        return "Choose the outline to cut around, or the wall of an opening.";
    if (type == "countersink")
        return "Choose the cone of a countersink.";
    if (is_hole_work(type))
        return "Choose the round wall of a hole.";
    return is_line_work(type) ? "Choose the floor of the engraved shape." : "Choose the floor of the pocket.";
}

/** Why the bit of an operation cannot be used in a room; the sentences are those of the panel (R-CAM-008 C3). */
std::optional<std::string> problem_of_bit(const Shop &shop, const Operation &operation, const Workpiece &piece, const Bit &bit, const Room &room) {
    if (bit.type != "flat")
        return "Only a flat bit can cut this. " + bit.name + " is a " + word_for(BIT_TYPES, bit.type) + " bit.";
    auto need = need_of(operation.type, operation.need, operation.settings, shop.material.id, shop.material.sheet);
    need.depth = piece.blank_top - room.floors.back().z;
    return harm_of(bit, need, shop.model.units);
}

} // namespace

std::shared_ptr<const Path> PathStore::get(const eval::Key &key, const std::function<Path()> &make) {
    {
        const std::scoped_lock lock(mutex_);
        if (const auto found = std::ranges::find(kept_, key, &Kept::key); found != kept_.end()) {
            kept_.splice(kept_.begin(), kept_, found);
            return found->path;
        }
    }
    auto path = std::make_shared<const Path>(make());
    if (path->stopped)
        return path;
    const std::scoped_lock lock(mutex_);
    ++made_;
    kept_.push_front({key, path});
    if (kept_.size() > MOST)
        kept_.pop_back();
    return path;
}

int PathStore::made() const {
    const std::scoped_lock lock(mutex_);
    return made_;
}

PathStore &paths() {
    static PathStore store;
    return store;
}

bool has_toolpath(const std::string &type) { return type == "pocket" || type == "face" || type == "pin_holes" || type == ISOLATE || is_contour(type) || is_hole_work(type) || is_line_work(type); }

Target target_of(const attach::Body &body, const json::Array &geometry) {
    Target result;
    for (const auto &one : geometry) {
        const bool face = one.member("face") != nullptr;
        const std::string word = face ? "face" : "edge";
        const auto kind = face ? kernel::Part::face : kernel::Part::edge;
        auto name = attach::part_name_from(one.member(word));
        const auto found = name ? body.find(kind, *name) : naming::Outcome{};
        if (!name || found.state == naming::Outcome::State::lost || found.numbers.empty())
            return {.problem = "A " + word + " that is cut here is gone. Choose it again."};
        if (found.state == naming::Outcome::State::likely)
            return {.problem = "The part changed, and a " + word + " that is cut here is only likely the same. Choose it again."};
        name->seen = body.looks(kind, found.numbers, name->path);
        result.geometry.push_back(json::Value{json::Object{{word, attach::to_json(*name)}}});
        auto &numbers = face ? result.chosen.faces : result.chosen.edges;
        numbers.insert(numbers.end(), found.numbers.begin(), found.numbers.end());
    }
    return result;
}

// trace: R-CAM-009.C8, R-CAM-009.C9
Room room_of(const Operation &operation, const Workpiece &piece, const Chosen &chosen, double radius) {
    const auto depth = operation.type == "engrave" ? std::nullopt : number_in(operation.settings, "depth"); // a line is as deep as it is wide
    if (depth && *depth < 1e-3 && operation.type != "face") // a face may leave something above the part
        return {.problem = "At this depth the bit does not reach the part. Type how deep it goes from the top of the blank."};
    return is_contour(operation.type) ? contour_room(piece, chosen, radius, depth) : pocket_room(piece, chosen, radius, depth);
}

void ask_of_room(Need &need, const Room &room, const Workpiece &piece) {
    if (room.floors.empty())
        return;
    need.depth = piece.blank_top - room.floors.back().z;
    const auto least = [](std::optional<double> &value, double other) { value = std::min(value.value_or(other), other); };
    const bool any_narrow = !need.narrowest, any_corner = !need.corner;
    for (const auto &floor : room.floors) {
        const double widest = floor.room.widest();
        if (any_narrow) {
            least(need.narrowest, widest);
            for (const auto &one : unreached(floor.room, widest / 2))
                if (!one.corner && one.width > 0 && one.width < widest - SAME_WIDTH && matters(floor, one))
                    least(need.narrowest, one.width);
        }
        for (std::size_t ring = 0; any_corner && ring < floor.room.rings().size(); ++ring) {
            if (!floor.along.empty() && std::ranges::none_of(floor.along, [&](const auto &wanted) { return wanted.first == ring; }))
                continue;
            // The room lies on the left of its edge, so an arc to the left is one that the bit has to get into.
            for (const auto &one : floor.room.rings()[ring])
                if (one.form == cutting::Form::arc && one.sweep > 0 && one.radius > SHARP && one.source != OPEN)
                    least(need.corner, one.radius);
        }
    }
}

TabWish tabs_in(const json::Object &settings, double thickness) {
    TabWish wish;
    const auto found = settings.find("tabs");
    if (const auto *tabs = found == settings.end() ? nullptr : found->second.as<json::Object>()) {
        const auto usual = tabs->find("usual");
        const auto *is_usual = usual == tabs->end() ? nullptr : usual->second.as<bool>();
        wish.typed = !is_usual || !*is_usual;
        wish.count = static_cast<int>(number_in(*tabs, "count").value_or(wish.count));
        wish.width = number_in(*tabs, "width").value_or(wish.width);
        wish.height = number_in(*tabs, "height").value_or(wish.height);
        if (wish.typed)
            return wish;
    }
    // In a thin sheet the usual tabs would be the whole sheet.
    wish.height = std::min(wish.height, thickness / 2);
    return wish;
}

// trace: R-CAM-011.C6
std::string tabs_problem(const Shop &shop, const Operation &operation, const Workpiece &piece) {
    if (!is_contour(operation.type) || !operation.settings.contains("tabs") || operation.geometry.empty())
        return {};
    const auto target = target_of(*piece.body, operation.geometry);
    const auto *tool = tool_in(shop.job, operation.tool);
    // Without a bit only what does not depend on one can be told.
    const Bit thin{};
    const auto &bit = tool && tool->bit ? *tool->bit : thin;
    const auto room = target.problem.empty() ? room_of(operation, piece, target.chosen, bit.width() / 2) : Room{};
    for (const auto &floor : room.floors) {
        Toolpath result;
        if (auto problem = Work(shop, operation, piece, bit, result).tabs(floor); !problem.empty())
            return problem;
    }
    return {};
}

// trace: R-CAM-006.C1
std::string ask_of_body(Need &need, const Model &model, const Workpiece &piece, const Operation &operation, const Bit *bit) {
    need.depth = number_in(operation.settings, "depth");
    if (need.depth)
        *need.depth += part_below(piece);
    if ((operation.geometry.empty() && operation.type != "face") || !has_toolpath(operation.type))
        return {};
    auto target = target_of(*piece.body, operation.geometry);
    if (!target.problem.empty())
        return std::move(target.problem);
    if (is_hole_work(operation.type))
        return ask_of_holes(need, model, piece, operation, target.chosen, bit);
    if (target.chosen.faces.empty() && operation.type == "face")
        target.chosen.faces = top_faces(piece);
    auto room = room_of(operation, piece, target.chosen, 0);
    if (operation.type == "face" || operation.type == "v_carve") {
        if (operation.type == "face" && !room.floors.empty())
            need.depth = piece.blank_top - room.floors.back().z;
        return std::move(room.problem);
    }
    if (operation.type == "engrave") {
        for (const auto &floor : room.floors)
            if (const auto wide = need.line ? std::nullopt : line_width(floor.room))
                need.line = std::round(*wide * 1000) / 1000;
        need.depth.reset();
        if (need.line && bit && bit->angle && *bit->angle > 0 && *bit->angle < 180)
            need.depth = part_below(piece) + engraved_depth(*bit, *need.line);
        return std::move(room.problem);
    }
    ask_of_room(need, room, piece);
    return std::move(room.problem);
}

std::optional<double> carving_floor(const Workpiece &piece, const Operation &operation) {
    const auto target = target_of(*piece.body, operation.geometry);
    if (operation.geometry.empty() || !target.problem.empty())
        return {};
    const auto room = room_of(operation, piece, target.chosen, 0);
    return room.floors.empty() ? std::nullopt : std::optional(room.floors.back().z);
}

std::string side_for(const Operation &operation, const Workpiece &piece) {
    if (!is_contour(operation.type))
        return {};
    const auto target = target_of(*piece.body, operation.geometry);
    const auto room = target.problem.empty() ? contour_room(piece, target.chosen, 0, {}) : Room{};
    for (const auto &floor : room.floors)
        if (!floor.along.empty())
            return floor.along.front().second == Side::outside ? "outside" : "inside";
    return {};
}

namespace {

/** The path as the shape asks for it, whatever stands in the blank. */
Toolpath made_path(const Shop &shop, const Operation &operation, const Workpiece &piece) {
    Toolpath result;
    const auto fail = [&](std::string problem) {
        result = {.progress = Progress::problem, .problem = std::move(problem), .warnings = std::move(result.warnings), .numbers = result.numbers};
        return result;
    };
    if (!operation.on)
        return {.progress = Progress::off};
    if (!has_toolpath(operation.type))
        return {.progress = operation.tool.empty() ? Progress::needs_bit : Progress::not_built};
    if (operation.geometry.empty() && operation.type != "face" && operation.type != "pin_holes" && operation.type != ISOLATE)
        return fail(asks_for(operation.type));
    const auto target = target_of(*piece.body, operation.geometry);
    if (!target.problem.empty())
        return fail(target.problem);
    if (operation.type == "tap" && !shop.tapping)
        return fail("This machine cannot turn a tap in time with its way down. Leave this step out and tap these by hand.");
    if (operation.tool.empty())
        return {.progress = Progress::needs_bit};
    const auto *tool = tool_in(shop.job, operation.tool);
    if (!tool || !tool->bit)
        return fail("Nothing is known of this bit but its name. Choose it again.");
    const auto &bit = *tool->bit;
    if (operation.type != "pocket" && !is_contour(operation.type)) {
        if (operation.type == "pin_holes")
            cut_pin_holes(shop, operation, piece, bit, result);
        else if (operation.type == ISOLATE)
            cut_isolation(shop, operation, piece, bit, result);
        else
            (operation.type == "face" ? cut_face : is_line_work(operation.type) ? cut_lines : cut_holes)(shop, operation, piece, target.chosen, bit, result);
        if (result.stopped)
            return {.stopped = true};
        if (!result.problem.empty())
            return fail(std::string(result.problem));
        result.progress = Progress::ready;
        return result;
    }
    const auto room = room_of(operation, piece, target.chosen, bit.width() / 2);
    if (!room.problem.empty())
        return fail(room.problem);
    result.warnings = room.warnings;
    if (auto problem = problem_of_bit(shop, operation, piece, bit, room))
        return fail(*std::move(problem));
    result.numbers = numbers_of(shop, operation, bit);
    if (auto problem = depth_problem(shop, bit, result.numbers); !problem.empty())
        return fail(std::move(problem));

    Work work(shop, operation, piece, bit, result);
    for (const auto &floor : room.floors) {
        if (shop.stop())
            result.stopped = true;
        else if (is_contour(operation.type))
            work.contour(floor);
        else
            work.pocket(floor);
        if (result.stopped)
            return {.stopped = true};
        if (work.failed())
            return fail(std::string(result.problem));
    }
    result.progress = Progress::ready;
    return result;
}

} // namespace

Toolpath toolpath(const Shop &shop, const Operation &operation, const Workpiece &piece) {
    auto result = made_path(shop, operation, piece);
    if (result.progress == Progress::ready)
        if (auto problem = hits_pin(shop, operation, piece, result); !problem.empty())
            return {.progress = Progress::problem, .problem = std::move(problem), .warnings = std::move(result.warnings), .numbers = result.numbers};
    if (result.progress == Progress::ready && (operation.type == "contour" || is_hole_work(operation.type)))
        check_board(shop, operation, piece, *tool_in(shop.job, operation.tool)->bit, result);
    return result;
}

} // namespace core::cam
