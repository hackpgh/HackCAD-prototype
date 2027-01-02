#include "core/cam/simulation.h"

#include "core/cam/copper_check.h"

#include "core/cam/playback.h"
#include "core/cam/run_time.h"
#include "core/stock/library.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <exception>
#include <memory>
#include <new>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace core::cam {
namespace {

using cutting::Point;
using kernel::Vec3;

/** What a bit may be in the material on its way through the air or beside a wall, in mm: the walls that it cut itself are so near. */
constexpr double GRAZED = 0.02;
/** How far beside its shank a wall counts as touched, in mm: a wall that a bit as wide as its shank cut stands right there. */
constexpr double RUBS = 0.15;
/** Two places of one trouble that are nearer than this are one finding, in mm. */
constexpr double TOGETHER = 10;
/** How steep a way may be in one piece for the distance to a clamp, in mm. */
constexpr double PIECE = 0.2;

/** What a cut that goes too deep below the blank goes into. */
constexpr const char *BOARD = "board";

struct Stopped : std::exception {};
struct TooLarge : std::exception {};

bool worse(const Finding &one, const Finding &than) {
    constexpr double SAME = 0.005;
    return one.kind == Trouble::clamp ? one.size < than.size - SAME : one.size > than.size + SAME;
}

bool close_by(const Box &one, const Box &other) {
    const auto apart = [](double low, double high, double from, double to) { return std::max({0.0, from - high, low - to}); };
    return std::hypot(apart(one.low.x, one.high.x, other.low.x, other.high.x), apart(one.low.y, one.high.y, other.low.y, other.high.y)) < TOGETHER;
}

/** The distance of a straight way from a box in the plan. */
double distance_of(Point from, Point to, const Box &box) {
    double first = 0, last = 1;
    bool meets = true;
    const auto clip = [&](double at, double way, double low, double high) {
        if (std::abs(way) < 1e-12) {
            meets = meets && at >= low && at <= high;
            return;
        }
        const double a = (low - at) / way, b = (high - at) / way;
        first = std::max(first, std::min(a, b));
        last = std::min(last, std::max(a, b));
    };
    clip(from.x, to.x - from.x, box.low.x, box.high.x);
    clip(from.y, to.y - from.y, box.low.y, box.high.y);
    if (meets && first <= last)
        return 0;
    const auto to_box = [&](Point p) { return std::hypot(std::max({0.0, box.low.x - p.x, p.x - box.high.x}), std::max({0.0, box.low.y - p.y, p.y - box.high.y})); };
    double nearest = std::min(to_box(from), to_box(to));
    const auto way = cutting::line(from, to);
    for (const Point corner : {Point{box.low.x, box.low.y}, Point{box.high.x, box.low.y}, Point{box.low.x, box.high.y}, Point{box.high.x, box.high.y}})
        nearest = std::min(nearest, nearest_on(way, corner).distance);
    return nearest;
}

/** The distance of a straight way from what stands on the machine, in the plan. */
double distance_of(Point from, Point to, const Obstacle &obstacle) {
    if (obstacle.radius <= 0)
        return distance_of(from, to, obstacle.box);
    const Point middle{(obstacle.box.low.x + obstacle.box.high.x) / 2, (obstacle.box.low.y + obstacle.box.high.y) / 2};
    const double away = cutting::apart(from, to) < 1e-9 ? cutting::apart(from, middle) : nearest_on(cutting::line(from, to), middle).distance;
    return std::max(0.0, away - obstacle.radius);
}

/** The worst of one trouble on one move, with all of its places. */
class Worst {
  public:
    void add(Vec3 at, double size) {
        widen(box_, at);
        if (size > size_) {
            size_ = size;
            at_ = at;
        }
    }
    bool any() const { return size_ > 0; }
    double size() const { return size_; }
    Finding finding(Trouble kind, const Step &step, Section section = Section::bit) const {
        return {.kind = kind, .setup = step.setup, .operation = step.operation, .move = step.number, .moment = step.end, .at = at_, .around = box_, .size = size_, .section = section};
    }

  private:
    double size_ = 0;
    Vec3 at_;
    Box box_ = {{1e300, 1e300, 1e300}, {-1e300, -1e300, -1e300}};
};

/** An operation as the sweep needs it. */
class Cutting {
  public:
    Cutting(const Planned &operation, const Lying &lying) : bit(operation.bit), parts(bit.cylinders()), lying_(lying) {
        for (const auto &one : operation.path.wanted)
            if (one.kind == Wanted::Kind::lines)
                lines_.emplace_back(one.rings, one);
            else if (one.kind == Wanted::Kind::strip)
                strips_ = one.z;
            else if (one.kind == Wanted::Kind::hole && (operation.type == "tap" || operation.type == "pin_holes"))
                holes_.push_back(one);
        lowest = operation.lowest;
    }

    /**
     * How deep somebody asked to cut at a place although the body has no such cut: engraved lines get deeper than drawn when they are to be
     * wider, which their operation says, the model of a board has no grooves between its copper, a thread is wider than the hole that the body shows, and a member can put a pin into the part.
     */
    std::optional<double> allowed(Point plan) const {
        if (strips_)
            return lying_.height(*strips_); // check_copper() looks whether it is beside the copper
        if (lines_.empty() && holes_.empty())
            return {};
        const auto at = lying_.place(plan);
        for (const auto &one : holes_)
            if (cutting::apart(one.at, at) <= one.radius)
                return lying_.height(one.z);
        for (const auto &[room, one] : lines_)
            if (room.holds(at))
                return lying_.height(std::max(one.z, one.surface - room.nearest(at).distance * bit.slope()));
        return {};
    }

    BitShape bit;
    std::vector<Cylinder> parts;
    std::optional<double> lowest; ///< In the coordinates of the setup.

  private:
    Lying lying_;
    std::vector<std::pair<Space, Wanted>> lines_;
    std::vector<Wanted> holes_;
    std::optional<double> strips_; ///< How deep an isolation goes.
};

class Sweep {
  public:
    Sweep(const Program &program, const Settings &settings, Simulation &result) : program_(program), settings_(settings), result_(result) {
        const Grid grid({.low = {program.blank.low.x, program.blank.low.y}, .high = {program.blank.high.x, program.blank.high.y}}, settings.cell);
        part_ = std::make_unique<PartHeights>(program.part, grid);
        stock_ = blank_of(program, settings.cell);
        check_room();
    }

    void run() {
        const auto &steps = result_.steps;
        std::optional<Cutting> cutting;
        for (std::size_t i = 0; i < steps.size(); ++i) {
            const auto &step = steps[i];
            const bool new_setup = i == 0 || steps[i - 1].setup != step.setup;
            if (new_setup || steps[i - 1].operation != step.operation) {
                stock_.top.settle();
                stock_.underside.settle();
                if (new_setup)
                    begin(step.setup);
                cutting.emplace(program_.setups[step.setup].operations[step.operation], *lying_);
            }
            if (i % 32 == 0)
                check_room();
            if (const auto percent = i * 100 / steps.size(); settings_.progress && (i == 0 || percent != (i - 1) * 100 / steps.size()))
                settings_.progress(static_cast<double>(percent) / 100);
            if (settings_.stop())
                throw Stopped();
            move(step, *cutting);
            result_.playback->add(i);
            if (i + 1 == steps.size() || steps[i + 1].setup != step.setup)
                end(step);
        }
        if (settings_.progress)
            settings_.progress(1);
    }

  private:
    void check_room() const {
        if (stock_.top.room() + stock_.underside.room() + part_->room() + result_.playback->room() > settings_.most)
            throw TooLarge();
    }

    void begin(std::size_t setup) {
        lying_.emplace(program_.setups[setup].frame);
        machine_ = {{0, 0, 0}, {0, 0, 0}};
        too_far_ = {};
        obstacles_.clear();
        for (const auto &one : program_.setups[setup].obstacles) {
            const auto low = lying_->plan({one.box.low.x, one.box.low.y}), high = lying_->plan({one.box.high.x, one.box.high.y});
            obstacles_.push_back({.box = {{std::min(low.x, high.x), std::min(low.y, high.y), lying_->height(one.box.low.z)}, {std::max(low.x, high.x), std::max(low.y, high.y), lying_->height(one.box.high.z)}}, .name = one.name, .radius = one.radius, .keep = one.keep});
        }
    }

    void end(const Step &step) {
        for (auto &one : too_far_)
            if (one)
                result_.findings.push_back(*std::move(one));
        stock_.top.settle();
        stock_.underside.settle();
        find_uncut(result_, program_, step.setup, stock_, *part_);
        check_copper(result_, program_, step.setup);
        if (settings_.stop())
            throw Stopped();
    }

    Vec3 place(Point plan, double height) const { return {plan.x, plan.y, lying_->side() == Face::top ? height : -height}; }

    void move(const Step &step, const Cutting &cutting) {
        travel(step);
        into_board(step, cutting);
        keep_off(step, cutting, strokes_of(*lying_, step.from, step.from_z, step.move)); // that is where it really is
        const auto strokes = strokes_in_stock(*lying_, step);
        auto &side = stock_.side(lying_->side());
        const bool rapid = step.move.motion == Motion::rapid;
        Worst through;
        std::array<Worst, 2> above;
        Section first = Section::bit;
        for (const auto &stroke : strokes) {
            // From the holder down, so that the bit is named where both touch.
            for (const auto section : {Section::holder, Section::shank}) {
                const double up = section == Section::holder ? cutting.bit.reach() : cutting.bit.cutting_length();
                const double radius = section == Section::holder ? cutting.parts.back().radius : cutting.bit.shank();
                auto &found = rapid ? through : above[section == Section::holder ? 1 : 0];
                const double before = found.size();
                touching(stroke, radius + (rapid ? -GRAZED : RUBS), up, found);
                if (rapid && found.size() > before)
                    first = section;
            }
            if (rapid && reaches(stroke, cutting.bit.radius(), 0)) {
                const double before = through.size();
                visit(side.grid(), stroke, cutting.bit.radius() - GRAZED, cutting.bit.flat(), [&](int column, int row, double distance, double low) {
                    const double height = side.at(column, row), into = std::min(height - low - cutting.bit.rise(distance), stock_.thickness(column, row));
                    if (into > GRAZED)
                        through.add(place(side.grid().middle(column, row), height), into);
                });
                if (through.size() > before)
                    first = Section::bit;
            }
            cut(step, cutting, stroke);
        }
        if (through.any())
            result_.findings.push_back(through.finding(Trouble::rapid, step, first));
        for (const auto section : {Section::shank, Section::holder})
            if (const auto &found = above[section == Section::holder ? 1 : 0]; found.any())
                add_place(result_.findings, found.finding(Trouble::too_short, step, section));
    }

    /** Whether anything of the blank under a stroke can be higher than so far over the tip: quick, and never no when it is. */
    bool reaches(const Stroke &stroke, double radius, double up) const {
        const auto &side = stock_.side(lying_->side());
        const auto &grid = side.grid();
        const double z = stroke.lowest() + up;
        const auto tile = [](int cell, int count) { return std::clamp(cell / Heights::SIDE, 0, count - 1); };
        const double left = std::min(stroke.from.x, stroke.to.x) - radius, right = std::max(stroke.from.x, stroke.to.x) + radius;
        const double front = std::min(stroke.from.y, stroke.to.y) - radius, back = std::max(stroke.from.y, stroke.to.y) + radius;
        if (grid.column_at(right) < 0 || grid.row_at(back) < 0 || grid.column_at(left) >= grid.columns || grid.row_at(front) >= grid.rows)
            return false;
        for (int row = tile(grid.row_at(front), side.up()); row <= tile(grid.row_at(back), side.up()); ++row)
            for (int column = tile(grid.column_at(left), side.across()); column <= tile(grid.column_at(right), side.across()); ++column)
                if (side.highest(column, row) > z)
                    return true;
        return false;
    }

    // trace: R-CAM-020.C4, R-CAM-020.C5
    /** Where the shank or the holder meets the blank as it is before the stroke. */
    void touching(const Stroke &stroke, double radius, double up, Worst &found) const {
        if (!reaches(stroke, radius, up))
            return;
        const auto &side = stock_.side(lying_->side());
        visit(side.grid(), stroke, radius, true, [&](int column, int row, double, double low) {
            const double height = side.at(column, row), into = std::min(height - low - up, stock_.thickness(column, row));
            if (into > GRAZED)
                found.add(place(side.grid().middle(column, row), height), height - low - up);
        });
    }

    // trace: R-CAM-020.C1, R-CAM-020.C9
    void cut(const Step &step, const Cutting &cutting, const Stroke &stroke) {
        if (!reaches(stroke, cutting.bit.radius(), 0))
            return;
        const auto face = lying_->side();
        auto &side = stock_.side(face);
        const auto &bit = cutting.bit;
        Worst into;
        visit(side.grid(), stroke, bit.radius(), bit.flat(), [&](int column, int row, double distance, double low) {
            const double height = low + bit.rise(distance), before = side.at(column, row);
            if (height >= before)
                return;
            if (const double part = part_->at(face, column, row); height < part - DEEP && stock_.thickness(column, row) > 0) {
                const double nearer = distance + DEEP - static_cast<double>(part_->to_edge(face, column, row, DEEP));
                const auto middle = side.grid().middle(column, row);
                if (nearer < bit.radius() && low + bit.rise(nearer) < part - DEEP) {
                    const auto allowed = cutting.allowed(middle);
                    if (!allowed || height < *allowed - DEEP)
                        into.add(place(middle, height), std::min(part, allowed.value_or(part)) - height);
                }
            }
            side.put(column, row, static_cast<float>(height));
        });
        if (into.any())
            add_place(result_.findings, into.finding(Trouble::gouge, step));
    }

    // trace: R-CAM-020.C15, R-CAM-017.C4
    /** The board under the blank is no part, but a bit that goes deeper into it than it is meant to may come out of it below. */
    void into_board(const Step &step, const Cutting &cutting) {
        const double low = std::min(step.from_z, step.move.z);
        if (!cutting.lowest || low >= *cutting.lowest - DEEP)
            return;
        const auto from = place(lying_->plan(step.from), lying_->height(low)), to = place(lying_->plan(step.move.to), lying_->height(low));
        Finding found{.kind = Trouble::gouge, .setup = step.setup, .operation = step.operation, .move = step.number, .moment = step.end, .at = to, .around = {to, to}, .size = *cutting.lowest - low, .what = BOARD};
        widen(found.around, from);
        add_place(result_.findings, std::move(found));
    }

    // trace: R-CAM-020.C6
    void keep_off(const Step &step, const Cutting &cutting, const std::vector<Stroke> &strokes) {
        for (const auto &obstacle : obstacles_) {
            Finding nearest{.kind = Trouble::clamp, .setup = step.setup, .operation = step.operation, .move = step.number, .moment = step.end, .size = obstacle.keep, .what = obstacle.name};
            for (const auto &whole : strokes) {
                // Far away by its box alone: most of all moves.
                const double wide = std::max(cutting.parts.back().radius, cutting.bit.shank()) + obstacle.keep;
                if (whole.lowest() > obstacle.box.high.z + obstacle.keep || distance_of(whole.from, whole.to, obstacle) > wide)
                    continue;
                const int pieces = std::max(1, static_cast<int>(std::ceil(std::abs(whole.to_z - whole.from_z) / PIECE)));
                const auto along = [&](double part) { return whole.from + (whole.to - whole.from) * part; };
                for (int i = 0; i < pieces; ++i) {
                    const double from = static_cast<double>(i) / pieces, to = static_cast<double>(i + 1) / pieces;
                    const double low = std::min(whole.from_z + (whole.to_z - whole.from_z) * from, whole.from_z + (whole.to_z - whole.from_z) * to);
                    const double beside = distance_of(along(from), along(to), obstacle);
                    for (const auto &part : cutting.parts) {
                        const double gap = std::hypot(std::max(0.0, beside - part.radius), std::max(0.0, low + part.from - obstacle.box.high.z));
                        if (gap < nearest.size - 1e-9) {
                            nearest.size = gap;
                            nearest.section = part.section;
                            const auto at = along((from + to) / 2);
                            nearest.at = place({std::clamp(at.x, obstacle.box.low.x, obstacle.box.high.x), std::clamp(at.y, obstacle.box.low.y, obstacle.box.high.y)}, obstacle.box.high.z);
                        }
                    }
                }
            }
            if (nearest.size < obstacle.keep) {
                nearest.around = {nearest.at, nearest.at};
                add_place(result_.findings, nearest);
            }
        }
    }

    // trace: R-CAM-020.C7
    void travel(const Step &step) {
        const auto flat = cutting::box_of(std::vector<cutting::Point>{step.from, step.move.to});
        Vec3 low{flat.low.x, flat.low.y, std::min(step.from_z, step.move.z)}, high{flat.high.x, flat.high.y, std::max(step.from_z, step.move.z)};
        if (step.move.sweep != 0)
            for (const auto &one : strokes_of(Lying(Frame{}), step.from, step.from_z, step.move)) {
                low = {std::min(low.x, one.to.x), std::min(low.y, one.to.y), low.z};
                high = {std::max(high.x, one.to.x), std::max(high.y, one.to.y), high.z};
            }
        widen(machine_, low);
        widen(machine_, high);
        const auto size = machine_.size();
        const std::array<double, 3> needed{size.x, size.y, size.z};
        constexpr std::array<const char *, 3> NAMES{"X", "Y", "Z"};
        for (std::size_t axis = 0; axis < needed.size(); ++axis) {
            const auto &has = program_.travel[axis];
            if (!has || needed[axis] <= *has + 1e-6 || (too_far_[axis] && needed[axis] - *has <= too_far_[axis]->size + 1e-6))
                continue;
            const auto at = lying_->plan(step.move.to);
            const auto end = place(at, lying_->height(step.move.z));
            const auto said = [&](double length) { return stock::length_text(length, program_.units); };
            too_far_[axis] = Finding{.kind = Trouble::travel, .setup = step.setup, .operation = step.operation, .move = step.number, .moment = step.end, .at = end, .around = {end, end}, .size = needed[axis] - *has, .what = NAMES[axis],
                                     .text = std::string(NAMES[axis]) + " needs " + said(needed[axis]) + ", the machine has " + said(*has)};
        }
    }

    const Program &program_;
    const Settings &settings_;
    Simulation &result_;
    Stock stock_;
    std::unique_ptr<PartHeights> part_;
    std::optional<Lying> lying_;
    std::vector<Obstacle> obstacles_; ///< Of this setup, over the plan of the model.
    Box machine_;                     ///< Where the tip was in this setup, and the zero.
    std::array<std::optional<Finding>, 3> too_far_;
};

std::string text_of(const Finding &one, Units units) {
    const auto size = stock::length_text(one.size, units);
    switch (one.kind) {
    case Trouble::gouge:
        return size + (one.what == BOARD ? " deeper into the board than intended" : one.what == INTO_COPPER ? " into the copper that has to stay" : " too deep");
    case Trouble::uncut:
        return size + " left";
    case Trouble::rapid:
        return (one.section == Section::bit ? "The bit" : one.section == Section::shank ? "The shank" : "The holder") + std::string(" is ") + size + " deep in material";
    case Trouble::too_short:
        return one.section == Section::shank ? "The cutting edges are " + size + " too short" : "The bit sticks out " + size + " too little: its holder touches";
    case Trouble::clamp:
        return (one.section == Section::holder ? "The holder" : "The bit") + (one.size < 0.005 ? " hits " + one.what : " comes within " + size + " of " + one.what);
    case Trouble::travel:
        break;
    }
    return one.text;
}

/** What a simulation of cells cannot tell; the member has to hear it with every result. */
void tell_unknown(Simulation &result, const Program &program) {
    const auto say = [&](std::string text, std::string setup = {}) { result.unknown.push_back({.setup = std::move(setup), .text = std::move(text)}); };
    for (const auto &setup : program.setups) {
        if (!setup.unheld.empty())
            say(setup.unheld, setup.id);
        for (const auto &one : setup.unknown)
            say(one, setup.id);
        for (const auto &note : setup.notes)
            result.notes.push_back({.setup = setup.id, .text = note});
        for (const auto &operation : setup.operations)
            for (const auto &warning : operation.path.warnings)
                result.notes.push_back({.setup = setup.id, .operation = operation.id, .text = warning});
    }
    constexpr std::array<const char *, 3> NAMES{"X", "Y", "Z"};
    for (std::size_t axis = 0; axis < NAMES.size(); ++axis)
        if (!program.travel[axis])
            say(std::string("The machine profile does not say how far ") + NAMES[axis] + " can go, so nobody checked it.");
    if (!program.limits.feed_xy || !program.limits.feed_z)
        say("The machine profile does not say how fast the machine can go. Moves through the air count as fast as the cuts.");
    if (!program.acceleration)
        say("The machine profile does not say how quickly the machine gets faster. The run time counts with " + stock::decimals(USUAL_ACCELERATION) + " mm/s².");
    if (program.inexact > DEEP / 5)
        say("A curved face of the part is only known to within " + stock::length_text(program.inexact, program.units) + ". A cut that goes into it by less is not found.");
    say("No bit in the library says how wide its holder is. It counts as " + stock::length_text(HOLDER, program.units) + " wide.");
    say("The run time counts " + stock::decimals(BIT_CHANGE) + " s for each change of the bit and " + stock::decimals(SPINDLE_START) + " s until the spindle turns fast enough. It was not compared with a real machine.");
    say("Not checked: a bit that bends, wobbles or is worn, a part or an offcut that comes loose, a blank of another size than entered, and a zero that is set wrong.");
}

} // namespace

void widen(Box &box, const Vec3 &point) {
    box.low = {std::min(box.low.x, point.x), std::min(box.low.y, point.y), std::min(box.low.z, point.z)};
    box.high = {std::max(box.high.x, point.x), std::max(box.high.y, point.y), std::max(box.high.z, point.z)};
}

void add_place(std::vector<Finding> &findings, Finding one) {
    // What joins two places makes one of them.
    for (std::size_t i = findings.size(); i-- > 0;) {
        auto &other = findings[i];
        if (other.kind != one.kind || other.setup != one.setup || other.operation != one.operation || other.section != one.section || other.what != one.what || (one.kind != Trouble::clamp && !close_by(other.around, one.around)))
            continue;
        auto kept = worse(one, other) ? one : other;
        kept.around = other.around;
        widen(kept.around, one.around.low);
        widen(kept.around, one.around.high);
        findings.erase(findings.begin() + static_cast<std::ptrdiff_t>(i));
        one = std::move(kept);
    }
    findings.push_back(std::move(one));
}

Stock blank_of(const Program &program, double cell) {
    Stock stock(program.blank, cell);
    if (!program.cast)
        return stock;
    const auto &grid = stock.top.grid();
    PartHeights cast(*program.cast, grid);
    for (int row = 0; row < grid.rows; ++row)
        for (int column = 0; column < grid.columns; ++column) {
            stock.top.put(column, row, cast.at(Face::top, column, row));
            stock.underside.put(column, row, cast.at(Face::underside, column, row));
        }
    stock.top.settle();
    stock.underside.settle();
    return stock;
}

// trace: R-CAM-020.C8, R-CAM-020.C10, R-CAM-020.C12
Simulation simulate(const Program &program, const Settings &settings) {
    Simulation result;
    const auto fail = [&](std::string reason) {
        Simulation none;
        none.reason = std::move(reason);
        return none;
    };
    try {
        result.steps = steps_of(program);
        if (result.steps.empty())
            return fail("No operation of this job cuts anything.");
        result.playback = std::make_shared<Playback>(program, result.steps);
        Sweep(program, settings, result).run();
        result.playback->finish();
    } catch (const Stopped &) {
        return fail("The simulation was stopped.");
    } catch (const TooLarge &) {
        return fail("There is not enough memory to simulate this job.");
    } catch (const std::bad_alloc &) {
        return fail("There is not enough memory to simulate this job.");
    } catch (const std::exception &error) {
        return fail(std::string("The simulation failed: ") + error.what());
    }
    std::ranges::stable_sort(result.findings, {}, [](const Finding &one) { return std::pair(one.moment, one.move); });
    for (auto &one : result.findings)
        one.text = text_of(one, program.units);
    for (const auto &setup : program.setups)
        if (!setup.doubt.empty())
            result.notes.push_back({.setup = setup.id, .text = setup.doubt});
    tell_unknown(result, program);
    result.outcome = result.findings.empty() ? Simulation::Outcome::passed : Simulation::Outcome::findings;
    return result;
}

} // namespace core::cam
