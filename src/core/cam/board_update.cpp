#include "core/cam/board_update.h"

#include "core/attach/part_name.h"
#include "core/cam/board_job.h"
#include "core/cam/job_fields.h"
#include "core/cam/order.h"
#include "core/cam/placement.h"
#include "core/cam/project_board.h"
#include "core/cam/remaining.h"
#include "core/cam/toolpath.h"
#include "core/cam/turn.h"
#include "core/drawing/change_sheet.h"
#include "core/electronics/board_check.h"
#include "core/electronics/board_form.h"
#include "core/electronics/boards.h"
#include "core/project_commands.h"
#include "core/stock/library.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::cam {
namespace {

using Outcome = std::variant<Applied, Refusal>;
using Problem = std::optional<Refusal>;
using drawing::field_in;

// trace: R-ELEC-016.C6
/** Refuses a board with faults, and one with open connections while nobody said that they are meant. */
Problem not_ready(const Model &model, const electronics::Layout &layout, const json::Value &args) {
    const auto found = hindrance_of(model, layout);
    if (!found.problem.empty())
        return Refusal{found.problem};
    if (found.errors > 0)
        return Refusal{"The design check finds " + (found.errors == 1 ? std::string("1 error") : std::to_string(found.errors) + " errors") + ". Correct that first, then mill the board."};
    if (found.open > 0 && !field_in<bool>(args, "openConnections").value_or(false))
        return Refusal{(found.open == 1 ? std::string("1 connection is") : std::to_string(found.open) + " connections are") + " not connected yet. Finish the traces, or say that the board is to be milled like this."};
    return {};
}

std::optional<double> hole_of(const Operation &operation) {
    const auto found = operation.need.find("hole");
    const auto *size = found == operation.need.end() ? nullptr : found->second.as<double>();
    return size ? std::optional(*size) : std::nullopt;
}
bool makes_holes(const Operation &operation) { return operation.type == "drill" || operation.type == "peck_drill"; }
bool same_size(double one, double other) { return std::abs(one - other) < 0.006; } // a job keeps them in hundredths of a mm

/** The walls of a board as it is now, by the names that operations call them. */
class Walls {
  public:
    Walls(const std::string &body, const electronics::BoardForm &form) {
        for (const auto &hole : form.holes) {
            if (hole.shape.core.size() == 1) {
                holes_.emplace(path(body, hole.name), 2 * hole.shape.radius);
                continue;
            }
            for (const int side : {1, 2, 3, 4})
                all_.insert(path(body, hole.name + "-" + std::to_string(side)));
        }
        for (const auto &name : form.shape.outer.names)
            outer_.insert(path(body, name));
        for (const auto &rim : form.shape.cut_outs)
            for (const auto &name : rim.names)
                all_.insert(path(body, name));
    }
    /** Whether an operation can still cut a wall: a hole of another size is work for another drill. */
    [[nodiscard]] bool is_there(const std::string &wall, const Operation &operation) const {
        if (const auto hole = holes_.find(wall); hole != holes_.end()) {
            const auto size = makes_holes(operation) ? hole_of(operation) : std::nullopt;
            return !size || same_size(*size, hole->second);
        }
        return all_.contains(wall) || outer_.contains(wall);
    }
    [[nodiscard]] const std::set<std::string> &outer() const { return outer_; }

  private:
    static std::string path(const std::string &body, const std::string &name) { return body + "/" + name + "/side"; }
    std::set<std::string> all_, outer_;
    std::map<std::string, double> holes_; ///< The diameters of the round ones.
};

/** Calls the walls of one board by the names that they have on another. */
void rename_walls(json::Object &entry, const std::string &from, const std::string &to) {
    for (const char *kind : {"face", "edge"}) {
        const auto found = entry.find(kind);
        auto name = found == entry.end() ? std::nullopt : attach::part_name_from(&found->second);
        if (!name)
            continue;
        if (name->feature == from)
            name->feature = to;
        for (std::size_t at = 0; at != std::string::npos; at = name->path.find('+', at), at += at == std::string::npos ? 0 : 1)
            if (name->path.compare(at, from.size() + 1, from + "/") == 0)
                name->path.replace(at, from.size(), to);
        found->second = attach::to_json(*name);
    }
}

/** Takes the walls out of an operation that the board has no more; whether that were any. */
bool drop_gone(Operation &operation, const std::string &body, const Walls &walls) {
    const auto is_gone = [&](const json::Value &entry) {
        for (const char *kind : {"face", "edge"}) {
            const auto name = attach::part_name_from(entry.member(kind));
            if (!name || !name->path.starts_with(body + "/") || !name->path.ends_with("/side"))
                continue;
            for (std::size_t from = 0; from != std::string::npos;) {
                const auto to = name->path.find('+', from);
                const auto wall = name->path.substr(from, to == std::string::npos ? to : to - from);
                if (wall.ends_with("/side") && !walls.is_there(wall, operation))
                    return true;
                from = to == std::string::npos ? to : to + 1;
            }
        }
        return false;
    };
    return std::erase_if(operation.geometry, is_gone) > 0;
}

/** Whether an outline goes round other walls than the board has now. */
bool is_other_outline(const Operation &operation, const Walls &walls) {
    std::set<std::string> cut;
    for (const auto &one : operation.geometry)
        if (const auto name = attach::part_name_from(one.member("face")))
            cut.insert(name->path);
    return !cut.empty() && cut != walls.outer();
}

/** Whether a proposal is work of the kind that an operation does already. */
bool takes(const Operation &operation, const Operation &proposed) {
    if (makes_holes(proposed)) {
        const auto one = hole_of(operation), other = hole_of(proposed);
        return makes_holes(operation) && one && other && same_size(*one, *other);
    }
    return operation.type == proposed.type && operation.name == proposed.name && rank_of(operation) == rank_of(proposed);
}

/** Gives what nothing cuts yet to the operations that do such work, and makes one where there is none. */
void hand_out(const Model &before, Model &after, Job &job, std::size_t place) {
    auto fresh = job;
    const bool last = place + 1 == job.setups.size();
    auto counted = after;
    if (!take_from_model(before, counted, fresh, place, last ? std::function<bool(const Operation &)>() : [](const Operation &one) { return one.type == ISOLATE; }))
        return;
    std::set<std::string> known;
    for (const auto &one : job.setups[place].operations)
        known.insert(one.id);
    for (auto &one : fresh.setups[place].operations) {
        if (known.contains(one.id))
            continue;
        bool taken = false;
        for (auto &setup : job.setups)
            for (auto &operation : setup.operations) {
                if (one.type == ISOLATE && &setup != &job.setups[place])
                    continue;
                if (is_outline(one) ? is_outline(operation) && operation.geometry.empty() : !taken && takes(operation, one)) {
                    operation.geometry.insert(operation.geometry.end(), one.geometry.begin(), one.geometry.end());
                    taken = true;
                }
            }
        if (taken)
            continue;
        one.id = "operation-" + project_commands::next_number(after, "operation");
        put_in_order(job.setups[place].operations, std::move(one));
    }
}

/** What a member has to know about pins that moved. The words in the middle tell it from other changes. */
constexpr const char *MOVED_PINS = "The registration pins are at new places. Do not use pin holes that were drilled for this job before. Start with a new blank, or drill the new holes first.";

bool has_pins(const Setup &setup) { return !setup.pins.empty(); }
std::vector<std::pair<double, double>> places_of_pins(const Job &job) {
    std::vector<std::pair<double, double>> result;
    for (const auto &setup : job.setups)
        for (const auto &pin : setup.pins)
            result.emplace_back(pin.x, pin.y);
    return result;
}

/** Why the pins cannot stay where they are; empty when they can. */
std::string wrong_pins(const Model &model, const Job &job) {
    const auto placed = place(model, job.body, job.blank);
    if (auto problem = pin_problem(model, job, placed); !problem.empty())
        return problem;
    for (std::size_t i = 0; i < job.setups.size(); ++i)
        if (auto problem = typed_pins_problem(model, job, i, placed); !problem.empty())
            return problem;
    const auto close = pins_in_board(model, job, pin_room(job) - 0.01); // a margin is rounded to hundredths
    return close.empty() ? std::string() : first_upper(close.front()) + " is too near to the board.";
}

// trace: R-CAM-038.C4, R-CAM-038.C10, R-CAM-038.C11, R-CAM-038.C13
/** The pins stay where they are while they are right for the board; else new ones of the same size take their places. */
Problem settle_pins(const Model &model, Job &job, const Reach &reach) {
    if (std::ranges::none_of(job.setups, &has_pins) || wrong_pins(model, job).empty())
        return {};
    const double margin = job.blank.margin;
    auto anew = job;
    for (auto &setup : anew.setups)
        setup.pins.clear();
    for (std::size_t i = 0; i < job.setups.size(); ++i)
        if (has_pins(job.setups[i]))
            if (auto refused = give_pins(model, anew, reach, job.setups[i].pins.front().diameter, i))
                return refused;
    if (const auto problem = wrong_pins(model, anew); !problem.empty())
        return Refusal{"There is no good place for the registration pins beside this board. " + problem + " Take a larger blank."};
    job = std::move(anew);
    job.board_changes.emplace_back(MOVED_PINS);
    if (job.blank.kind == "margin" && job.blank.margin > margin)
        job.board_changes.push_back("The margin around the board is " + margin_text(job.blank.margin, model.units) + " now, so that the pins have room.");
    return {};
}

/** Whether an operation is there to go through the board when somebody types a depth for it that is large enough. */
bool may_go_through(const Operation &operation) {
    constexpr std::array NEVER{"spot", "face", "engrave", "v_carve", "countersink", "pin_holes"};
    return operation.type != ISOLATE && std::ranges::find(NEVER, operation.type) == NEVER.end();
}

// trace: R-CAM-038.C4, R-CAM-038.C12, R-CAM-038.C13
/** What went through the board before goes through it now, and tabs are not as high as the blank. */
void settle_depths(const Model &model, Job &job, double now) {
    constexpr double SAME = 0.005;
    const double was = job.board_thickness;
    const auto placed = place(model, job.body, job.blank);
    const double blank = placed.blank ? placed.blank->high.z - placed.blank->low.z : now;
    const auto length = [&](double mm) { return stock::length_text(mm, model.units); };
    for (auto &setup : job.setups)
        for (auto &operation : setup.operations) {
            auto &settings = operation.settings;
            if (const auto depth = may_go_through(operation) ? field_in<double>(json::Value{settings}, "depth") : std::nullopt; depth && was > 0 && std::abs(was - now) > SAME) {
                if (*depth >= was - SAME) {
                    settings.erase("depth");
                    job.board_changes.push_back(operation.name + " goes through the board again: the board is " + length(now) + " thick now, and the depth of " + length(*depth) + " was typed for one of " + length(was) + ".");
                } else if (*depth >= now - SAME) {
                    job.board_changes.push_back(operation.name + " goes through the board now: it is " + length(*depth) + " deep, and the board is only " + length(now) + " thick.");
                }
            }
            const auto found = settings.find("tabs");
            const auto *tabs = found == settings.end() ? nullptr : found->second.as<json::Object>();
            const auto height = tabs ? field_in<double>(found->second, "height") : std::nullopt;
            if (!height || *height < blank - SAME || !tabs_in(settings, blank).typed)
                continue;
            auto lower = *tabs;
            lower.insert_or_assign("height", json::Value{blank / 2});
            found->second = {std::move(lower)};
            job.board_changes.push_back("The tabs of " + operation.name + " are " + length(blank / 2) + " high now. They were " + length(*height) + ", which is not less than the blank is thick.");
        }
}

/** Starts the list of what an update changes; that old pin holes are of no use stays true. */
void start_changes(Job &job) {
    std::erase_if(job.board_changes, [](const std::string &one) { return one != MOVED_PINS; });
}
/** Says each change once. */
void say_once(std::vector<std::string> &changes) {
    std::set<std::string> said;
    std::erase_if(changes, [&](const std::string &one) { return !said.insert(one).second; });
}

// trace: R-ELEC-016.C9, R-CAM-038.C4
Problem bring_up(const Model &before, Model &after, Job &job, const json::Value &args) {
    const auto *layout = layout_of_body(before, job.body);
    const auto form = electronics::form_of(before, *layout);
    if (const auto *refused = std::get_if<Refusal>(&form))
        return *refused;
    const Walls walls(job.body, std::get<electronics::BoardForm>(form));
    std::set<std::string> poorer;
    for (auto &setup : job.setups)
        for (auto &operation : setup.operations) {
            bool less = drop_gone(operation, job.body, walls);
            if (is_outline(operation) && (less || is_other_outline(operation, walls))) {
                operation.geometry.clear();
                less = true;
            }
            if (less)
                poorer.insert(operation.id);
        }
    const auto reach = reach_in(args);
    if (auto refused = check_blank(before, job, reach))
        return refused;
    for (std::size_t place = 0; place < job.setups.size(); ++place)
        hand_out(before, after, job, place);
    for (auto &setup : job.setups)
        std::erase_if(setup.operations, [&](const Operation &one) { return one.geometry.empty() && poorer.contains(one.id); });
    const auto source = board_copper(before, job.body);
    if (!source)
        return Refusal{"This board has no outline that can be cut."};
    start_changes(job);
    settle_depths(before, job, source->board->form.thickness);
    const auto bits = library_in(args);
    for (auto &setup : job.setups)
        choose_bits(before, job, setup, bits, *source);
    if (auto refused = settle_pins(before, job, reach))
        return refused;
    say_once(job.board_changes);
    sort_out_tools(job);
    return {};
}

// trace: R-CAM-037.C12
/** A job that is made anew keeps whether it goes by a height map, and its grid; the heights were those of the old one. */
void keep_height_maps(const Job &old, Job &fresh) {
    for (auto &setup : fresh.setups)
        if (const auto same = std::ranges::find(old.setups, setup.flip, &Setup::flip); same != old.setups.end()) {
            setup.height_map = same->height_map;
            if (!setup.height_map.heights.empty())
                setup.height_map.clear("The job was made anew after the heights were measured, so they do not count any more. Measure the points again.");
        }
}

} // namespace

Hindrance hindrance_of(const Model &model, const electronics::Layout &layout, const std::function<bool()> &stop) {
    if (auto linked = linked_problem(layout); !linked.empty())
        return {.problem = std::move(linked)};
    const auto checked = electronics::check_board(model, layout, stop);
    if (const auto *refused = std::get_if<Refusal>(&checked))
        return {.problem = refused->reason};
    const auto &found = std::get<electronics::Checked>(checked);
    return {.problem = {}, .errors = found.errors.size(), .open = found.unrouted.size()};
}

std::string anew_problem(const Model &model, const Job &job) {
    const auto source = board_copper(model, job.body);
    if (!source || !source->problem.empty())
        return {};
    const auto &board = *source->board;
    bool up_top = false, up_bottom = false, cuts_top = false, cuts_bottom = false;
    for (const auto &setup : job.setups)
        if (const auto piece = workpiece_in(model, job, setup)) {
            const bool top = copper_side(*source, *piece).top;
            (top ? up_top : up_bottom) = true;
            if (std::ranges::any_of(setup.operations, [](const Operation &one) { return one.type == ISOLATE; }))
                (top ? cuts_top : cuts_bottom) = true;
        }
    const auto moved = [](const char *side, const char *what) { return std::string("The ") + side + " of the board " + what + ", so its sides are milled in another way. The job has to be made anew, and what was set in it by hand starts over."; };
    if (!board.top.empty() && !up_top)
        return moved("top", "has copper now");
    if (!board.bottom.empty() && !up_bottom)
        return moved("bottom", "has copper now");
    if (board.top.empty() && cuts_top)
        return moved("top", "has no copper any more");
    if (board.bottom.empty() && cuts_bottom)
        return moved("bottom", "has no copper any more");
    return {};
}

// trace: R-ELEC-016.C4, R-CAM-038.C1, R-CAM-038.C3
Outcome mill_board(const Model &before, const json::Value &args) {
    const auto id = drawing::text_in(args, "layout");
    const auto *layout = electronics::layout_named(before, id);
    if (!layout)
        return project_commands::unknown("layout", id);
    const auto body = body_of_layout(before, id);
    if (body.empty())
        return Refusal{"This board has no body that could be milled. Only a milled board of the project has one."};
    if (auto refused = not_ready(before, *layout, args))
        return *std::move(refused);
    const auto *given = args.member("job");
    if (!given)
        return Refusal{"Choose the machine that mills this board first."};
    auto job = *given->as<json::Object>();
    job.insert_or_assign("body", json::Value{body});
    return add_board_job({before, {}}, json::Value{std::move(job)});
}

// trace: R-ELEC-016.C9, R-CAM-038.C4, R-CAM-038.C6
Outcome update_board_job(const Model &before, const json::Value &args) {
    const auto id = drawing::text_in(args, "job");
    const auto place = project_commands::place(before.jobs, id);
    if (place == before.jobs.size())
        return project_commands::unknown("job", id);
    auto job = *before.jobs[place];
    const bool again = field_in<bool>(args, "again").value_or(false);
    if (const auto other = field_in<std::string>(args, "layout")) {
        const auto body = body_of_layout(before, *other);
        if (body.empty())
            return Refusal{"This board has no body that could be milled. Only a milled board of the project has one."};
        for (auto &setup : job.setups)
            for (auto &operation : setup.operations)
                for (auto &one : operation.geometry)
                    if (const auto *entry = one.as<json::Object>()) {
                        auto named = *entry;
                        rename_walls(named, job.body, body);
                        one = {std::move(named)};
                    }
        if (body != job.body)
            job.board_revision.clear();
        job.body = body;
    }
    const auto *layout = layout_of_body(before, job.body);
    if (!layout)
        return Refusal{board_state(before, job) == BoardState::gone ? board_state_text(BoardState::gone) : "The body of this job is no board of the project."};
    if (!again && board_state(before, job) == BoardState::current)
        return Refusal{"The job is up to date with its board."};
    if (auto refused = not_ready(before, *layout, args))
        return *std::move(refused);
    Applied result{before, job.name};
    if (again) {
        json::Object wanted{{"body", json::Value{job.body}}, {"machine", {json::Object{{"id", json::Value{job.machine.id}}, {"name", json::Value{job.machine.name}}}}}};
        for (const char *name : {"travel", "bits"})
            if (const auto *given = args.member(name))
                wanted.emplace(name, *given);
        auto made = add_board_job(std::move(result), json::Value{std::move(wanted)});
        if (std::holds_alternative<Refusal>(made))
            return made;
        result = std::get<Applied>(std::move(made));
        auto fresh = *result.model.jobs.back();
        result.model.jobs.pop_back();
        fresh.id = job.id;
        fresh.name = result.name = job.name;
        start_changes(job);
        fresh.board_changes = std::move(job.board_changes);
        if (const auto old = places_of_pins(job); fresh.board_changes.empty() && !old.empty() && old != places_of_pins(fresh))
            fresh.board_changes.emplace_back(MOVED_PINS);
        keep_height_maps(job, fresh);
        job = std::move(fresh);
    } else {
        if (auto problem = anew_problem(before, job); !problem.empty())
            return Refusal{std::move(problem)};
        if (auto refused = bring_up(before, result.model, job, args))
            return *std::move(refused);
        remember_board(before, job);
    }
    drop_old_heights(job);
    result.model.jobs[place] = std::make_shared<const Job>(std::move(job));
    return result;
}

} // namespace core::cam
