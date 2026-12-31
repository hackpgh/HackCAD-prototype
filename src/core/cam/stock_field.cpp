#include "core/cam/stock_field.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <memory>
#include <numbers>
#include <vector>

namespace core::cam {
namespace {

/** How far the straight pieces of an arc may lie beside it, in mm. */
constexpr double BESIDE = 0.002;
/** The point that a drill counts as having when its file does not say the angle, in degrees: an assumption of HackCAD. */
constexpr double DRILL_POINT = 118;

double half_angle(double whole) { return whole / 2 * std::numbers::pi / 180; }

} // namespace

BitShape::BitShape(const Bit &bit)
    : radius_(bit.width() / 2), flat_(radius_), cutting_(bit.mm(bit.cutting_length)), reach_(bit.mm(bit.reach)), shank_(std::max(bit.mm(bit.shank) / 2, radius_)) {
    const auto cone = [&](double from, double low, double angle) {
        if (angle <= 0 || angle >= 180)
            return;
        cone_from_ = from;
        cone_low_ = low;
        steep_ = 1 / std::tan(half_angle(angle));
    };
    if (bit.type == "ball") {
        flat_ = 0;
        ball_ = radius_;
    } else if (bit.type == "bull_nose") {
        ball_ = std::min(radius_, bit.mm(bit.corner_radius.value_or(0)));
        flat_ = radius_ - ball_;
    } else if (bit.type == "tapered_ball") {
        flat_ = 0;
        ball_ = std::min(radius_, bit.mm(bit.corner_radius.value_or(0)));
        const double half = half_angle(bit.angle.value_or(0));
        cone(ball_ * std::cos(half), ball_ * (1 - std::sin(half)), bit.angle.value_or(0));
    } else if (bit.type == "v_bit" || bit.type == "countersink" || bit.type == "drill") {
        flat_ = std::min(radius_, bit.mm(bit.tip_width.value_or(0)) / 2);
        cone(flat_, 0, bit.angle.value_or(bit.type == "drill" ? DRILL_POINT : 0));
    }
}

double BitShape::rise(double distance) const {
    if (steep_ > 0 && distance > cone_from_)
        return cone_low_ + (std::min(distance, radius_) - cone_from_) * steep_;
    if (distance <= flat_ || ball_ <= 0)
        return 0;
    const double out = std::min(distance - flat_, ball_);
    return ball_ - std::sqrt(ball_ * ball_ - out * out);
}

std::vector<Cylinder> BitShape::cylinders() const {
    std::vector<Cylinder> result;
    constexpr int PARTS = 8;
    if (flat())
        result.push_back({.from = 0, .radius = radius_});
    else
        for (int i = 0; i < PARTS; ++i) {
            const auto out = [&](int part) { return flat_ + (radius_ - flat_) * part / PARTS; };
            result.push_back({.from = rise(out(i)), .radius = out(i + 1)});
        }
    result.push_back({.from = cutting_, .radius = shank_, .section = Section::shank});
    result.push_back({.from = reach_, .radius = std::max(HOLDER / 2, shank_), .section = Section::holder});
    return result;
}

Grid::Grid(const cutting::Box &plan, double size)
    : low(plan.low), cell(size), columns(std::max(1, static_cast<int>(std::ceil(plan.width() / size - 1e-6)))), rows(std::max(1, static_cast<int>(std::ceil(plan.height() / size - 1e-6)))) {}

Heights::Heights(const Grid &grid, double level) : grid_(grid), across_((grid.columns + SIDE - 1) / SIDE), up_((grid.rows + SIDE - 1) / SIDE) {
    slots_.assign(static_cast<std::size_t>(across_) * static_cast<std::size_t>(up_), {.level = static_cast<float>(level), .highest = static_cast<float>(level)});
}

void Heights::put(int column, int row, float height) {
    auto &slot = slots_[slot_of(column, row)];
    if (!slot.tile) {
        slot.tile = std::make_shared<Tile>();
        slot.tile->fill(slot.level);
        ++made_;
    } else if (slot.tile.use_count() > 1) {
        slot.tile = std::make_shared<Tile>(*slot.tile);
    }
    (*slot.tile)[cell_of(column, row)] = height;
    slot.highest = std::max(slot.highest, height);
}

void Heights::settle() {
    for (std::size_t i = 0; i < slots_.size(); ++i) {
        auto &slot = slots_[i];
        if (!slot.tile)
            continue;
        // The last tiles reach over the edge of the blank, where nothing is ever cut.
        const int left = static_cast<int>(i % static_cast<std::size_t>(across_)) * SIDE, front = static_cast<int>(i / static_cast<std::size_t>(across_)) * SIDE;
        const int columns = std::min(SIDE, grid_.columns - left), rows = std::min(SIDE, grid_.rows - front);
        float low = slot.tile->front(), high = low;
        for (int row = 0; row < rows; ++row)
            for (int column = 0; column < columns; ++column) {
                const float one = (*slot.tile)[static_cast<std::size_t>(row) * SIDE + static_cast<std::size_t>(column)];
                low = std::min(low, one);
                high = std::max(high, one);
            }
        slot.highest = high;
        if (low == high) {
            slot.level = low;
            slot.tile.reset();
            --made_;
        }
    }
}

Stock::Stock(const Box &blank, double cell) {
    const Grid grid({.low = {blank.low.x, blank.low.y}, .high = {blank.high.x, blank.high.y}}, cell);
    top = Heights(grid, blank.high.z);
    underside = Heights(grid, -blank.low.z);
}

Lying::Lying(const Frame &frame) : frame_(frame), offset_(frame.z.z > 0 ? frame.origin.z : -frame.origin.z) {}

cutting::Point Lying::plan(cutting::Point place) const {
    const auto point = frame_.in_model({place.x, place.y, 0});
    return {point.x, point.y};
}

cutting::Point Lying::place(cutting::Point plan) const {
    const auto point = frame_.in_machine({plan.x, plan.y, frame_.origin.z});
    return {point.x, point.y};
}

std::vector<Stroke> strokes_of(const Lying &lying, cutting::Point from, double from_z, const Move &move, double part) {
    const auto stroke = [&](cutting::Point start, double low, cutting::Point end, double high) {
        return Stroke{.from = lying.plan(start), .to = lying.plan(end), .from_z = lying.height(low), .to_z = lying.height(high)};
    };
    const auto height = [&](double at) { return from_z + (move.z - from_z) * at; };
    if (move.sweep == 0)
        return {stroke(from, from_z, part >= 1 ? move.to : from + (move.to - from) * part, part >= 1 ? move.z : height(part))};
    const auto out = from - move.centre;
    const double radius = cutting::size(out), start = std::atan2(out.y, out.x);
    const double step = radius > BESIDE ? 2 * std::acos(1 - BESIDE / radius) : 1;
    const int steps = std::max(1, static_cast<int>(std::ceil(std::abs(move.sweep) / step)));
    std::vector<Stroke> result;
    auto last = from;
    double last_at = 0;
    for (int i = 1; i <= steps && last_at < part; ++i) {
        const double at = std::min(part, static_cast<double>(i) / steps), angle = start + move.sweep * at;
        const auto next = at >= 1 ? move.to : cutting::Point{move.centre.x + radius * std::cos(angle), move.centre.y + radius * std::sin(angle)};
        result.push_back(stroke(last, height(last_at), next, height(at)));
        last = next;
        last_at = at;
    }
    return result;
}

void take_away(Heights &side, const BitShape &bit, const Stroke &stroke) {
    visit(side.grid(), stroke, bit.radius(), bit.flat(), [&](int column, int row, double distance, double low) {
        const auto height = static_cast<float>(low + bit.rise(distance));
        if (height < side.at(column, row))
            side.put(column, row, height);
    });
}

} // namespace core::cam
