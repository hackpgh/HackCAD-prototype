#include "core/cam/grip.h"

#include "core/attach/body.h"
#include "core/cam/turn.h"
#include "core/cam/workpiece.h"
#include "core/eval/plan.h"
#include "core/stock/library.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace core::cam {
namespace {

using kernel::Vec3;

/** The side of a cell of a jaw, in mm. */
constexpr double CELL = 0.5;
/** How fine the picture of the blank is for this, in mm and degrees. */
constexpr double CLOSE = 0.05, TURN = 10;
/** Of the contact, so much may be thinner than the wall that is told: the round edge of a rib is no thin wall. */
constexpr double EDGE = 0.01;
/** A face counts as upright up to this sine of its lean, which cast faces with a draft are well within. */
constexpr double LEAN = 0.17;

double dot(const Vec3 &a, const Vec3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Vec3 cross(const Vec3 &a, const Vec3 &b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
Vec3 minus(const Vec3 &a, const Vec3 &b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }

/** A box as triangles, seen from outside. */
kernel::Mesh mesh_of(const Box &box) {
    kernel::Mesh mesh;
    const auto side = [&](const std::array<Vec3, 4> &corners) {
        const auto first = static_cast<std::uint32_t>(mesh.points.size());
        for (const auto &one : corners)
            mesh.points.push_back({.position = one, .normal = {}});
        mesh.triangles.push_back({.points = {first, first + 1, first + 2}, .face = 1});
        mesh.triangles.push_back({.points = {first, first + 2, first + 3}, .face = 1});
    };
    const auto &a = box.low, &b = box.high;
    side({{{a.x, a.y, a.z}, {b.x, a.y, a.z}, {b.x, a.y, b.z}, {a.x, a.y, b.z}}});
    side({{{b.x, b.y, a.z}, {a.x, b.y, a.z}, {a.x, b.y, b.z}, {b.x, b.y, b.z}}});
    side({{{a.x, b.y, a.z}, {a.x, a.y, a.z}, {a.x, a.y, b.z}, {a.x, b.y, b.z}}});
    side({{{b.x, a.y, a.z}, {b.x, b.y, a.z}, {b.x, b.y, b.z}, {b.x, a.y, b.z}}});
    side({{{a.x, a.y, b.z}, {b.x, a.y, b.z}, {b.x, b.y, b.z}, {a.x, b.y, b.z}}});
    side({{{a.x, b.y, a.z}, {b.x, b.y, a.z}, {b.x, a.y, a.z}, {a.x, a.y, a.z}}});
    return mesh;
}

/** The directions of a pair of jaws in the setup: out of the picked face, along the jaws, and up. */
struct Vise {
    Vec3 out, along;
    double from = 0, bottom = 0; ///< The left lower corner of a jaw, along it and in height.
    double width = 0, height = 0;
};

/** What one jaw touches. */
struct Touch {
    double contact = 0; ///< Of its area.
    double wall = 0;    ///< The material behind it, in mm.
    double reach = 0;   ///< Where the jaw stands, along `out`.
};

/** Where a surface goes into the material and out of it, over a cell. */
struct Crossing {
    double at = 0;
    bool in = false;
};

// trace: R-CAM-022.C2
/**
 * Lays a jaw against the blank: it stops at the first that stands in its way within its own rectangle, and touches what lies no deeper
 * than MOST_UNEVEN behind that.
 */
std::optional<Touch> touch_of(const std::vector<std::array<Vec3, 3>> &blank, const Vise &vise, double turned) {
    const int columns = std::max(1, static_cast<int>(std::lround(vise.width / CELL))), rows = std::max(1, static_cast<int>(std::lround(vise.height / CELL)));
    const double wide = vise.width / columns, high = vise.height / rows;
    std::vector<std::vector<Crossing>> cells(static_cast<std::size_t>(columns) * static_cast<std::size_t>(rows));
    for (const auto &corners : blank) {
        std::array<double, 3> u{}, v{}, d{};
        for (std::size_t i = 0; i < 3; ++i) {
            u[i] = (dot(corners[i], vise.along) - vise.from) / wide - 0.5;
            v[i] = (corners[i].z - vise.bottom) / high - 0.5;
            d[i] = turned * dot(corners[i], vise.out);
        }
        const double area = (u[1] - u[0]) * (v[2] - v[0]) - (u[2] - u[0]) * (v[1] - v[0]);
        if (std::abs(area) < 1e-9)
            continue;
        const bool in = turned * dot(cross(minus(corners[1], corners[0]), minus(corners[2], corners[0])), vise.out) > 0;
        const auto [left, right] = std::ranges::minmax(u);
        const auto [low, top] = std::ranges::minmax(v);
        for (int y = std::max(0, static_cast<int>(std::ceil(low))); y <= std::min(rows - 1, static_cast<int>(std::floor(top))); ++y)
            for (int x = std::max(0, static_cast<int>(std::ceil(left))); x <= std::min(columns - 1, static_cast<int>(std::floor(right))); ++x) {
                const double b = ((x - u[0]) * (v[2] - v[0]) - (u[2] - u[0]) * (y - v[0])) / area, c = ((u[1] - u[0]) * (y - v[0]) - (x - u[0]) * (v[1] - v[0])) / area;
                if (b < -1e-9 || c < -1e-9 || b + c > 1 + 1e-9)
                    continue;
                cells[static_cast<std::size_t>(y) * static_cast<std::size_t>(columns) + static_cast<std::size_t>(x)].push_back({.at = d[0] + b * (d[1] - d[0]) + c * (d[2] - d[0]), .in = in});
            }
    }
    double reach = -std::numeric_limits<double>::infinity();
    for (const auto &cell : cells)
        for (const auto &one : cell)
            if (one.in)
                reach = std::max(reach, one.at);
    if (!std::isfinite(reach))
        return {};
    std::vector<double> walls;
    for (const auto &cell : cells) {
        double first = -std::numeric_limits<double>::infinity(), behind = first;
        for (const auto &one : cell)
            if (one.in)
                first = std::max(first, one.at);
        if (first < reach - MOST_UNEVEN)
            continue;
        for (const auto &one : cell)
            if (!one.in && one.at <= first)
                behind = std::max(behind, one.at);
        walls.push_back(first - behind);
    }
    std::ranges::sort(walls);
    return Touch{.contact = static_cast<double>(walls.size()) / static_cast<double>(cells.size()), .wall = walls[static_cast<std::size_t>(EDGE * static_cast<double>(walls.size()))], .reach = reach};
}

std::string percent(double share) { return std::to_string(static_cast<int>(std::floor(100 * share + 1e-6))) + " %"; }

/** Turns a warning into its text. */
void warn(Grip &grip, std::string reason) {
    grip.state = Grip::State::warned;
    grip.reasons.push_back(std::move(reason));
}

/** The picked face, as triangles in the setup. */
struct Picked {
    Vec3 out;            ///< The mean direction it faces.
    double uneven = 0;   ///< How far it lies apart along that direction.
    double left = 0, right = 0, bottom = 0;
};

Vec3 along_of(const Vec3 &out) {
    const double length = std::hypot(out.x, out.y);
    return {-out.y / length, out.x / length, 0};
}

/** Reads a face out of the triangles of its body; nothing when it does not stand upright. */
std::optional<Picked> picked_in(const std::vector<std::array<Vec3, 3>> &face) {
    Vec3 sum;
    for (const auto &one : face) {
        const auto normal = cross(minus(one[1], one[0]), minus(one[2], one[0]));
        sum = {sum.x + normal.x, sum.y + normal.y, sum.z + normal.z};
    }
    const double length = std::sqrt(dot(sum, sum));
    if (length < 1e-9 || std::abs(sum.z) > LEAN * length)
        return {};
    Picked result{.out = {sum.x / length, sum.y / length, sum.z / length}, .left = std::numeric_limits<double>::infinity(), .right = -std::numeric_limits<double>::infinity(), .bottom = std::numeric_limits<double>::infinity()};
    const auto along = along_of(result.out);
    double nearest = std::numeric_limits<double>::infinity(), farthest = -nearest;
    for (const auto &triangle : face)
        for (const auto &point : triangle) {
            nearest = std::min(nearest, dot(point, result.out));
            farthest = std::max(farthest, dot(point, result.out));
            result.left = std::min(result.left, dot(point, along));
            result.right = std::max(result.right, dot(point, along));
            result.bottom = std::min(result.bottom, point.z);
        }
    result.uneven = farthest - nearest;
    return result;
}

/** The place of a jaw as a box around it, for the bit to keep clear of. */
Obstacle jaw_at(const Vise &vise, double reach, double turned, double floor, const std::string &name) {
    Box box{.low = {1e300, 1e300, std::min(floor, vise.bottom)}, .high = {-1e300, -1e300, vise.bottom + vise.height}};
    for (const double away : {reach, reach + JAW_THICK})
        for (const double side : {vise.from, vise.from + vise.width}) {
            const double x = turned * away * vise.out.x + side * vise.along.x, y = turned * away * vise.out.y + side * vise.along.y;
            box.low = {std::min(box.low.x, x), std::min(box.low.y, y), box.low.z};
            box.high = {std::max(box.high.x, x), std::max(box.high.y, y), box.high.z};
        }
    return {.box = box, .name = name};
}

/** The triangles of a mesh in the coordinates of a setup, all of them or those of some faces. */
std::vector<std::array<Vec3, 3>> triangles_of(const kernel::Mesh &mesh, const Frame &frame, const std::vector<std::uint32_t> *faces = nullptr) {
    std::vector<std::array<Vec3, 3>> result;
    for (const auto &one : mesh.triangles)
        if (!faces || std::ranges::find(*faces, one.face) != faces->end())
            result.push_back({frame.in_machine(mesh.points[one.points[0]].position), frame.in_machine(mesh.points[one.points[1]].position), frame.in_machine(mesh.points[one.points[2]].position)});
    return result;
}

constexpr const char *NOT_CHECKED = "Nobody can check whether the bit keeps clear of the vise: ";

/** The setup before that cuts something; empty when none does. */
std::string cut_before(const Job &job, std::size_t setup) {
    for (std::size_t i = 0; i < setup; ++i)
        if (std::ranges::any_of(job.setups[i].operations, &Operation::on))
            return job.setups[i].name;
    return {};
}

// trace: R-CAM-022.C3
void check_vise(Grip &grip, const Model &model, const Job &job, std::size_t setup, const Box &blank, const Frame &frame, double underside) {
    const auto &holding = job.setups[setup].holding;
    const auto open = [&](std::string text) {
        grip.unheld = NOT_CHECKED + text;
        grip.text = std::move(text);
    };
    if (!holding.face)
        return open("Click the face that sits in the jaws.");
    const bool own = job.blank.kind == "body"; // the blank is a body, such as one as it was cast
    const auto bodies = attach::bodies_of(model);
    const auto held = bodies(own ? job.blank.body : job.body);
    const auto target = held ? target_of(*held, {json::Value{json::Object{{"face", *holding.face}}}}) : Target{};
    if (!held || !target.problem.empty() || target.chosen.faces.empty())
        return open(own ? "The picked face is not on the body that is the blank. Click a face of the blank: the jaws hold it and not the finished part." : "The picked face is not on the part any more. Click it again.");
    const auto mesh = kernel::tessellate(held->shape(), CLOSE, TURN);
    if (!mesh)
        return open("The body that the jaws hold has no surface that can be measured. Repair it first.");
    const auto picked = picked_in(triangles_of(*mesh, frame, &target.chosen.faces));
    if (!picked)
        return open("The picked face does not stand upright in this setup, so no jaw can hold it. Click another one.");

    const double level = std::hypot(picked->out.x, picked->out.y);
    // A body lies where its own underside is; a sawn piece where that of the blank is.
    Vise vise{.out = {picked->out.x / level, picked->out.y / level, 0}, .along = along_of(picked->out), .bottom = own ? std::max(underside, picked->bottom) : underside, .width = holding.jaw_width, .height = holding.jaw_height};
    const auto triangles = triangles_of(own ? *mesh : mesh_of(blank), frame);
    // In the middle of the picked face, as far as the blank reaches: nobody lets a jaw hang over the end of a longer piece.
    double left = std::numeric_limits<double>::infinity(), right = -left;
    for (const auto &one : triangles)
        for (const auto &point : one) {
            left = std::min(left, dot(point, vise.along));
            right = std::max(right, dot(point, vise.along));
        }
    vise.from = (picked->left + picked->right - vise.width) / 2;
    if (right - left >= vise.width)
        vise.from = std::clamp(vise.from, left, right - vise.width);
    const auto first = touch_of(triangles, vise, 1), second = touch_of(triangles, vise, -1);
    if (!first || !second)
        return open("The jaws do not reach the blank at the picked face. Click another one.");
    grip.obstacles = {jaw_at(vise, first->reach, 1, underside, "the jaw at the picked face"), jaw_at(vise, second->reach, -1, underside, "the other jaw")};

    grip.state = Grip::State::enough;
    grip.contact = std::min(first->contact, second->contact);
    grip.wall = std::min(first->wall, second->wall);
    grip.uneven = own ? picked->uneven : 0; // the sides of a sawn piece are flat
    if (*grip.contact < LEAST_CONTACT)
        warn(grip, (first->contact <= second->contact ? "The jaw at the picked face touches only " : "The other jaw touches only ") + percent(*grip.contact) + " of its area. With less than 50 % the blank can turn in the jaws.");
    if (*grip.wall < LEAST_WALL)
        warn(grip, "The wall between the jaws is only " + stock::length_text(*grip.wall, model.units) + " thick. Below " + stock::length_text(LEAST_WALL, model.units) + " it can bend or break.");
    if (*grip.uneven > MOST_UNEVEN)
        warn(grip, "The picked face is " + stock::length_text(*grip.uneven, model.units) + " out of flat. Above " + stock::length_text(MOST_UNEVEN, model.units) + " the jaws hold it in a few places only.");
    if (const auto name = cut_before(job, setup); !name.empty())
        warn(grip, "What setup " + name + " cuts away is not counted here. Look at the blank whether the jaws still hold enough of it.");
    grip.text = grip.reasons.empty() ? "The jaws have enough contact: " + percent(*grip.contact) + " of their area." : grip.reasons.front();
}

// trace: R-CAM-022.C8
/** What holds the blank against the registration pins: they need a board under the blank, and nothing over them. */
void check_pins_under(Grip &grip, const std::vector<PinHole> &pins, bool drilled_here, bool in_vise) {
    if (pins.empty() || grip.state == Grip::State::open)
        return;
    if (in_vise)
        warn(grip, "Registration pins stand in a board under the blank. Check that there is one between the jaws, or take clamps.");
    for (const auto &one : grip.obstacles)
        for (const auto &pin : pins) {
            const double x = std::max({one.box.low.x - pin.at.x, 0.0, pin.at.x - one.box.high.x}), y = std::max({one.box.low.y - pin.at.y, 0.0, pin.at.y - one.box.high.y});
            if (std::hypot(x, y) < pin.diameter / 2)
                warn(grip, first_upper(one.name) + (drilled_here ? " is where the hole of " + pin.name + " is drilled" : " stands on " + pin.name) + ". Move one of them.");
        }
    if (!grip.reasons.empty())
        grip.text = grip.reasons.front();
}

/** The grips that were worked out, by their keys: the list of the jobs is asked for after every change. */
class Known {
  public:
    std::optional<Grip> find(const std::string &key) {
        const std::scoped_lock lock(mutex_);
        const auto found = grips_.find(key);
        return found == grips_.end() ? std::nullopt : std::optional(found->second);
    }
    void keep(const Grip &grip) {
        const std::scoped_lock lock(mutex_);
        if (grips_.size() >= 64)
            grips_.clear();
        grips_.insert_or_assign(grip.key, grip);
    }

  private:
    std::mutex mutex_;
    std::map<std::string, Grip> grips_;
};
Known &known() {
    static Known all;
    return all;
}

} // namespace

// trace: R-CAM-022.C4, R-CAM-022.C5, R-CAM-022.C6, R-CAM-022.C7
Grip grip_of(const Model &model, const Job &job, std::size_t setup, const Remaining &left, const Stop &stop) {
    const auto &one = job.setups[setup];
    auto wanted = one.holding;
    wanted.confirmed.clear();
    eval::Hasher hash;
    hash.add(json::write(to_json(wanted))).add(one.flip).add(json::write(to_json(job.blank))).add(cut_before(job, setup)).add(static_cast<std::uint64_t>(model.units));
    hash.add(cut_of(model, job.body).key).add(job.blank.kind == "body" ? cut_of(model, job.blank.body).key : eval::Key{});
    for (const auto &corner : {left.blank.low, left.blank.high})
        for (const double value : {corner.x, corner.y, corner.z})
            hash.add(value);
    // The boxes of the jaws and clamps are told from the zero.
    const auto frame = left.frame(one);
    for (const double value : {frame.origin.x, frame.origin.y, frame.origin.z})
        hash.add(value);
    // The pins that stand under it, or the holes for them that are drilled in the first setup.
    std::vector<PinHole> pins;
    if (std::ranges::any_of(job.setups, [](const Setup &each) { return !each.pins.empty(); }))
        if (const auto whole = place(model, job.body, job.blank).blank)
            pins = setup == 0 ? holes_in(job, 0, *whole) : standing_pins(job, setup);
    for (const auto &pin : pins)
        for (const double value : {pin.at.x, pin.at.y, pin.diameter})
            hash.add(value);
    const auto key = eval::text_of(hash.key());
    auto found = known().find(key);
    if (!found) {
        Grip grip{.text = {}, .key = key};
        const auto a = frame.in_machine(left.blank.low), b = frame.in_machine(left.blank.high);
        const Vec3 corner{std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z)};
        if (one.holding.kind == "vise")
            check_vise(grip, model, job, setup, left.blank, frame, corner.z);
        else if (one.holding.kind == "clamps" && !one.holding.clamps.empty()) {
            grip.state = Grip::State::enough;
            const auto count = one.holding.clamps.size();
            grip.text = std::to_string(count) + (count == 1 ? " clamp is" : " clamps are") + " placed. The simulation checks that the bit keeps clear. Whether they hold tight, only you can tell.";
            for (std::size_t i = 0; i < count; ++i) {
                const auto &clamp = one.holding.clamps[i];
                const Vec3 low{corner.x + clamp.x, corner.y + clamp.y, corner.z};
                grip.obstacles.push_back({.box = {.low = low, .high = {low.x + clamp.width, low.y + clamp.depth, low.z + clamp.height}}, .name = "clamp " + std::to_string(i + 1)});
            }
        } else if (one.holding.kind == "clamps") {
            grip.text = "No clamp is placed yet.";
            grip.unheld = "No clamp is placed, so nobody checked whether the bit or its holder hits one.";
        } else if (one.holding.kind == "tape") {
            grip.text = "HackCAD cannot tell whether tape holds this part.";
        } else {
            grip.text = "Nobody said what holds the blank.";
            grip.unheld = "Nobody said what holds the blank, so nobody checked whether the bit or its holder hits a clamp.";
        }
        check_pins_under(grip, pins, setup == 0, one.holding.kind == "vise");
        if (stop())
            return grip;
        known().keep(grip);
        found = std::move(grip);
    }
    found->confirmed = found->state != Grip::State::enough && one.holding.confirmed == key;
    return *std::move(found);
}

} // namespace core::cam
