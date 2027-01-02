#include "core/assembly/button_press.h"

#include "core/assembly/instances.h"
#include "core/assembly/meant.h"
#include "core/assembly/meetings.h"
#include "core/assembly/placed_parts.h"
#include "core/eval/model_board.h"
#include "core/eval/model_footprints.h"
#include "core/eval/model_library.h"
#include "core/kernel/motion.h"
#include "core/stock/library.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace assembly {
namespace {

using kernel::Motion;

/** What stands for the middle of a button: a square this wide and deep, in mm. */
constexpr double PROBE_WIDE = 1, PROBE_DEEP = 0.2;
/** The longest way between two looks at a cap and what is beside it, and how exactly the place of a contact is found, in mm. */
constexpr double LOOK = 0.02, EXACT = 0.002;

/** A switch with a button. */
struct Button {
    const PlacedBody *body = nullptr;
    std::optional<double> height, travel;
    Motion at; ///< From the frame of the library part to the project.
};

/** What the library says of a body, when it is a switch that is pressed. */
std::optional<Button> button_of(const eval::Plan &plan, const PlacedBody &body) {
    const auto *its = eval::body_in(plan, body.body);
    if (!its || its->steps.empty() || !body.solid)
        return std::nullopt;
    const auto *step = &its->steps.front();
    Motion seat;
    if (step->type == "board_component") {
        seat = eval::model_board::place_of(*step);
    } else {
        const auto *origin = eval::model_footprints::origin_of(plan, *its);
        if (!origin || !body.solid->copies || body.solid->copies->empty())
            return std::nullopt;
        step = &origin->steps.front();
        seat = body.solid->copies->front().at;
    }
    const auto part = eval::model_library::part_of(*step);
    if (!part || !part->electronic || (!part->electronic->travel && part->electronic->symbol != "button"))
        return std::nullopt;
    return Button{.body = &body, .height = part->electronic->height, .travel = part->electronic->travel, .at = kernel::then(seat, body.at)};
}

std::string millimetres(double value, core::Units units) { return stock::length_text(std::round(value * 100) / 100, units); }

class Presser {
  public:
    Presser(const core::Model &model, const PlacedParts &parts, std::vector<const PlacedBody *> bodies, const std::function<bool()> &stop)
        : model_(model), bodies_(std::move(bodies)), meant_(parts.plan), stop_(stop) {}

    Press press(const Button &button) {
        Press all{.id = button.body->id(), .name = button.body->name, .cap = {}, .cap_name = {}, .on = {}, .on_name = {}, .outcome = {}, .words = {}};
        if (!button.travel || !button.height)
            return unknown(std::move(all), "the library does not say how far its button goes");
        all.travel = *button.travel;
        up_ = kernel::turned_by(button.at, {0, 0, 1});
        const auto cap = cap_over(button);
        if (!cap)
            return unknown(std::move(all), failed_ ? "the parts over it could not be compared" : "no part is over its button within " + millimetres(CAP_WITHIN, model_.units));
        all.cap = cap->body->id();
        all.cap_name = cap->body->name;
        if (cap->held_down) {
            all.end = PressEnd::held_down;
            return told(std::move(all), "holds the button down all the time");
        }
        if (const auto instance = find(model_, cap->body->path.substr(0, cap->body->path.find('/'))); instance && instance->grounded) {
            const auto why = all.cap_name + " over its button is grounded, so nobody can press it";
            return unknown(std::move(all), why);
        }
        const auto hit = binding(*cap->body, button, all.travel);
        if (!trouble_.empty())
            return unknown(std::move(all), std::exchange(trouble_, {}));
        if (hit) {
            all.end = PressEnd::binds;
            all.on = hit->body->id();
            all.on_name = hit->body->name;
            all.way = hit->way;
            return told(std::move(all), "binds on " + hit->body->name);
        }
        all.way = cap->way;
        if (cap->way > all.travel + EXACT) {
            all.end = PressEnd::falls_short;
            all.missing = cap->way - all.travel;
            const auto outcome = "does not reach, " + millimetres(all.missing, model_.units) + " short";
            return told(std::move(all), outcome);
        }
        all.end = PressEnd::reaches;
        return told(std::move(all), "reaches the switch");
    }

  private:
    struct Cap {
        const PlacedBody *body = nullptr;
        double way = 0;
        bool held_down = false;
    };
    struct Hit {
        const PlacedBody *body = nullptr;
        double way = 0;
    };

    static Press told(Press all, std::string outcome) {
        all.outcome = std::move(outcome);
        all.words = all.cap_name + " " + all.outcome + (all.end == PressEnd::reaches ? " " : ": ") + all.name;
        return all;
    }
    static Press unknown(Press all, const std::string &why) {
        all.end = PressEnd::unchecked;
        all.outcome = "not checked: " + why;
        all.words = all.name + " is " + all.outcome;
        return all;
    }

    /** A block over the middle of the button, from a height over the seat of the part up. */
    std::optional<PlacedBody> block(const Button &button, double from, double high) const {
        const auto shape = kernel::box(PROBE_WIDE, PROBE_WIDE, high);
        if (!shape)
            return std::nullopt;
        PlacedBody all;
        all.solid = std::make_shared<const eval::Solid>(eval::Solid{*shape});
        all.at = kernel::then(kernel::shifted({-PROBE_WIDE / 2, -PROBE_WIDE / 2, from}), button.at);
        return all;
    }
    PlacedBody moved(const PlacedBody &body, double way) const {
        auto now = body;
        now.at = kernel::then(body.at, kernel::shifted(add({}, up_, -way)));
        now.box = {add(body.box.low, up_, -way), add(body.box.high, up_, -way)};
        return now;
    }

    /** The part that a button meets first when its top goes up. */
    std::optional<Cap> cap_over(const Button &button) {
        failed_ = false;
        const auto top = block(button, *button.height - PROBE_DEEP, PROBE_DEEP), column = block(button, *button.height - PROBE_DEEP, CAP_WITHIN + PROBE_DEEP);
        if (!top || !column) {
            failed_ = true;
            return std::nullopt;
        }
        std::optional<Cap> best;
        Meetings meetings;
        for (const auto *body : bodies_) {
            if (stop_())
                return std::nullopt;
            const auto head = kernel::applied(button.at, {0, 0, *button.height});
            if (body == button.body || apart(body->box, {head, head}) > CAP_WITHIN + PROBE_WIDE)
                continue;
            const auto &over = meetings.of(*column, *body);
            if (!over.gap) {
                failed_ = true;
                continue;
            }
            if (over.volume <= LEAST_SHARED)
                continue;
            if (meetings.of(*top, *body).volume > LEAST_SHARED)
                return Cap{.body = body, .way = 0, .held_down = true};
            // It cannot be closer along the axis than in any direction.
            double way = 0;
            for (int i = 0; i < 1000 && way <= CAP_WITHIN; ++i) {
                const auto gap = meetings.of(*top, moved(*body, way)).gap;
                if (!gap) {
                    failed_ = true;
                    break;
                }
                if (*gap <= TOUCHING) {
                    if (!best || way < best->way)
                        best = Cap{.body = body, .way = way, .held_down = false};
                    break;
                }
                way += *gap;
            }
        }
        if (failed_)
            return std::nullopt;
        return best;
    }

    /** What the cap, with all that is fixed in its part, hits on its way. */
    std::optional<Hit> binding(const PlacedBody &cap, const Button &button, double travel) {
        const auto goes_along = [&](const PlacedBody &body) { return &body == &cap || (!cap.path.empty() && body.path == cap.path && button.body->path != cap.path); };
        std::optional<Hit> first;
        for (const auto *moving : bodies_) {
            if (!goes_along(*moving))
                continue;
            for (const auto *other : bodies_) {
                if (stop_() || !trouble_.empty())
                    return std::nullopt;
                if (other == button.body || goes_along(*other) || apart(moving->box, other->box) > travel)
                    continue;
                if (const auto way = way_to(*moving, *other, first ? first->way : travel))
                    first = Hit{.body = other, .way = *way};
            }
        }
        return first;
    }

    /** How far a body goes until it shares volume with another; nothing when it gets to `most` without that. */
    std::optional<double> way_to(const PlacedBody &moving, const PlacedBody &other, double most) {
        Meetings meetings;
        double free = 0;
        for (double way = 0;;) {
            const auto &now = meetings.of(moved(moving, way), other);
            if (!now.gap) {
                trouble_ = moving.name + " and " + other.name + " could not be compared";
                return std::nullopt;
            }
            const bool hits = now.volume > LEAST_SHARED;
            if (hits && way <= 0) {
                if (why_meant(now, meant_.between(moving, other)).empty())
                    trouble_ = moving.name + " and " + other.name + " overlap before anything moves";
                return std::nullopt;
            }
            if (hits)
                return narrowed(meetings, moving, other, free, way);
            if (way >= most)
                return std::nullopt;
            free = way;
            way = std::min(most, way + std::max(*now.gap, LOOK));
        }
    }
    double narrowed(Meetings &meetings, const PlacedBody &moving, const PlacedBody &other, double free, double hit) const {
        while (hit - free > EXACT) {
            const double middle = (free + hit) / 2;
            (meetings.of(moved(moving, middle), other).volume > LEAST_SHARED ? hit : free) = middle;
        }
        return hit;
    }

    const core::Model &model_;
    std::vector<const PlacedBody *> bodies_;
    MeantOverlaps meant_;
    const std::function<bool()> &stop_;
    kernel::Vec3 up_;
    std::string trouble_; ///< Why the way of a cap cannot be told.
    bool failed_ = false;
};

} // namespace

std::optional<Presses> press_buttons(const core::Model &model, bool references, const std::function<bool()> &stop) {
    const auto parts = placed_parts(model, stop);
    if (!parts)
        return std::nullopt;
    Presses all;
    Presser presser(model, *parts, comparable(*parts, references, all.unchecked), stop);
    std::size_t reached = 0;
    for (const auto &body : parts->bodies) {
        if (stop())
            return std::nullopt;
        if (const auto button = button_of(parts->plan, body))
            all.switches.push_back(presser.press(*button));
    }
    if (stop())
        return std::nullopt;
    for (const auto &one : all.switches)
        reached += one.end == PressEnd::reaches ? 1 : 0;
    const auto count = all.switches.size();
    all.good = count > 0 && reached == count && all.unchecked.empty();
    if (count == 0)
        all.headline = "Not checked: no switch with a button is in this project.";
    else
        all.headline = std::to_string(reached) + " of " + std::to_string(count) + (count == 1 ? " switch reached" : " switches reached") +
                       (all.unchecked.empty() ? "" : ". Not checked as parts that a cap may hit: " + std::to_string(all.unchecked.size()));
    return all;
}

} // namespace assembly
