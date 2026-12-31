#include "core/exchange/by_process.h"

#include "core/assembly/placings.h"
#include "core/cutting/layout.h"
#include "core/cutting/profile.h"
#include "core/cutting/sources.h"
#include "core/cutting/writers.h"
#include "core/disk.h"
#include "core/electronics/wire_list.h"
#include "core/exchange/files.h"
#include "core/exchange/names.h"
#include "core/exchange/step_export.h"
#include "core/exchange/three_mf_plan.h"
#include "core/kernel/face.h"
#include "core/kernel/measure.h"
#include "core/messages.h"
#include "core/print/process.h"
#include "core/print/slot_store.h"
#include "core/print/slots.h"
#include "core/stock/cut_list.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <variant>
#include <vector>

namespace core::exchange {
namespace {

/** The order of the groups (R-FAB-003 C1). */
constexpr std::array<std::string_view, 5> ORDER{"cut", "laser", "print", "cnc", "cast"};
/** Between two parts of a cutting file, in mm. */
constexpr double GAP = 5;
/** Another side of a sheet is as good as the largest one when it has this much of its rectangle. */
constexpr double AS_LARGE = 0.9;
/** Directions this close are the same. */
constexpr double SAME_WAY = 1 - 1e-9;

double dot(const kernel::Vec3 &a, const kernel::Vec3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

/** A message about some names. */
json::Value about(std::string_view id, const std::vector<std::string> &names, const std::string &reason = {}) {
    std::string list;
    for (const auto &name : names)
        list += (list.empty() ? "" : ", ") + name;
    json::Object values{{"count", {static_cast<double>(names.size())}}, {"names", {std::move(list)}}};
    if (!reason.empty())
        values.emplace("reason", json::Value{reason});
    return messages::make(id, std::move(values));
}

/** The bodies of a group that have no shape, as a message; nothing when all have one. */
std::optional<json::Value> not_ready(const ProcessGroup &group) {
    std::vector<std::string> names;
    std::string reason;
    for (const auto &body : group.bodies)
        if (!body.source.solid) {
            names.push_back(body.source.name);
            reason = reason.empty() ? body.source.problem : reason;
        }
    return names.empty() ? std::nullopt : std::optional(about("process body not ready", names, reason));
}

/** The names of the files of a group that has no maker yet, which is the pattern of a casting. */
std::vector<ProcessFile> later_files(const ProcessJob &job) { return {{.name = safe_name(job.project) + ".3mf"}}; }

/** A flat face of a body. */
struct Side {
    std::uint32_t number = 0;
    kernel::FlatFace flat;
    double size() const { return flat.width * flat.height; }
};

std::vector<Side> sides_of(const eval::Solid &solid) {
    std::vector<Side> result;
    for (std::uint32_t face = 1; face <= solid.faces.size(); ++face)
        if (const auto flat = kernel::flat_face(solid.shape, face))
            result.push_back({face, *flat});
    return result;
}

/** The largest one; null when there is none. */
const Side *largest(const std::vector<Side> &sides) {
    const auto found = std::ranges::max_element(sides, {}, &Side::size);
    return found == sides.end() ? nullptr : &*found;
}

/** How far a face lies along a direction. */
double height(const Side &side, const kernel::Vec3 &normal) { return dot(side.flat.plane.origin, normal); }

/** How thick a sheet is: from its largest side to the farthest one that looks the other way. */
double thickness_of(const Source &body) {
    const auto sides = sides_of(*body.solid);
    const auto *top = largest(sides);
    double result = 0;
    for (const auto &side : sides)
        if (top && dot(side.flat.plane.normal, top->flat.plane.normal) < -SAME_WAY)
            result = std::max(result, height(*top, top->flat.plane.normal) - height(side, top->flat.plane.normal));
    return result;
}

/** What a side is cut along; of a body in several pieces, along those of its sides that lie in the same plane. */
std::variant<cutting::Flat, std::string> contours_of(const eval::Solid &solid, const std::vector<Side> &sides, const Side &side) {
    const auto measured = kernel::measure(solid.shape);
    const auto &plane = side.flat.plane;
    std::vector<cutting::Piece> pieces;
    std::set<std::string> engraved;
    for (const auto &one : sides) {
        const bool level = measured && measured->solids > 1 && dot(one.flat.plane.normal, plane.normal) > SAME_WAY &&
                           std::abs(height(one, plane.normal) - height(side, plane.normal)) < cutting::JOINED;
        if (one.number != side.number && !level)
            continue;
        const auto edges = kernel::face_edges(solid.shape, one.number, plane);
        if (!edges)
            return edges.failure().reason;
        auto more = cutting::face_pieces(*edges, engraved);
        pieces.insert(pieces.end(), more.begin(), more.end());
    }
    return cutting::arrange(std::move(pieces), std::move(engraved));
}

/** Adds what is cut for one body to a sheet, to the right of what is there. */
void lay_beside(cutting::Laid &sheet, cutting::Laid part) {
    const double x = sheet.contours.empty() ? 0 : sheet.width + GAP;
    for (auto &contour : part.contours) {
        for (auto &piece : contour.pieces)
            piece = cutting::moved(std::move(piece), {x, 0});
        sheet.contours.push_back(std::move(contour));
    }
    sheet.operations.insert(sheet.operations.end(), part.operations.begin(), part.operations.end());
    sheet.width = x + part.width;
    sheet.height = std::max(sheet.height, part.height);
}

/** What is wrong with the bodies of a cutting file, by kind. */
struct Faults {
    std::vector<std::string> open, crossed;
    std::optional<json::Value> first; ///< That the outline itself tells.

    std::optional<json::Value> told() const {
        if (first)
            return first;
        if (!open.empty())
            return about("process open contour", open);
        return crossed.empty() ? std::nullopt : std::optional(about("process outline crosses", crossed));
    }
};

/** What a laser does for a body, lying at 0,0. */
std::optional<cutting::Laid> laid_of(const Source &body, const Outline &outline, Faults &faults) {
    const auto made = outline(body);
    if (const auto *problem = std::get_if<json::Value>(&made)) {
        faults.first = faults.first ? faults.first : *problem;
        return std::nullopt;
    }
    const auto &flat = std::get<cutting::Flat>(made);
    std::vector<cutting::Operation> operations;
    for (std::size_t i = 0; i < flat.contours.size(); ++i)
        operations.push_back(cutting::proposed(flat, i));
    const auto checked = cutting::check(flat, operations, 0);
    if (checked.open > 0)
        faults.open.push_back(body.name);
    else if (!checked.troubles.empty())
        faults.crossed.push_back(body.name);
    return cutting::lay_out(flat, operations, checked);
}

ProcessPlan plan_laser(const ProcessGroup &group, const Outline &outline, const Stopped &stopped) {
    if (auto problem = not_ready(group))
        return {.files = {}, .problem = std::move(problem)};
    std::vector<std::string> names;
    std::vector<cutting::Laid> sheets;
    Faults faults;
    for (const auto &body : group.bodies) {
        if (stopped && stopped())
            return {};
        const auto sheet = body.stock.empty() ? cutting::decimal(std::round(thickness_of(body.source) * 100) / 100) + " mm sheet" : body.stock;
        const auto found = std::ranges::find(names, sheet);
        const auto index = static_cast<std::size_t>(found - names.begin());
        if (found == names.end()) {
            names.push_back(sheet);
            sheets.emplace_back();
        }
        if (auto laid = laid_of(body.source, outline, faults))
            for (std::size_t copy = 0; copy < body.count; ++copy)
                lay_beside(sheets[index], *laid);
    }
    ProcessPlan plan{.files = {}, .problem = faults.told()};
    const auto files = file_names(names, "dxf");
    const auto profiles = cutting::make_cut_profiles({});
    for (std::size_t i = 0; i < files.size(); ++i)
        plan.files.push_back({.name = files[i], .bytes = [laid = std::move(sheets[i]), profile = *cutting::find_cut_profile(profiles, "plain")](const Stopped &) {
                                  return Bytes{cutting::dxf_text(laid, profile, cutting::DxfVersion::r2000, false)};
                              }});
    return plan;
}

/** The triangles of a 3MF file, and the file that points to them. */
struct Printed {
    std::vector<Ready> ready;
    std::vector<ThreeMfFile> files;
};

/** One file with every body: on the plates when they hold all of them in one file, else side by side. */
void plan_plates(const ProcessJob &job, Printed &printed) {
    const auto bodies = closed(printed.ready);
    auto marks = print_marks(*job.model);
    printed.files = plan_3mf(marks, bodies, job.slicer, job.project).files;
    if (printed.files.size() == 1 && printed.files.front().bodies.size() == bodies.size())
        return;
    marks.plates = json::Value{json::Object{}};
    printed.files = plan_3mf(marks, bodies, job.slicer, job.project).files;
}

ProcessPlan plan_print(const ProcessJob &job, const ProcessGroup &group, const Stopped &stopped) {
    ProcessPlan plan{.files = {{.name = safe_name(job.project) + ".3mf"}}, .problem = not_ready(group)};
    if (plan.problem)
        return plan;
    const auto printed = std::make_shared<Printed>();
    std::vector<std::string> names;
    std::string reason;
    for (const auto &body : group.bodies) {
        if (stopped && stopped())
            return plan;
        printed->ready.push_back(make_ready(body.source, job.quality));
        const auto &made = printed->ready.back();
        if (!made.problem.empty() || !made.checked.open.empty()) {
            names.push_back(made.name);
            if (reason.empty())
                reason = made.problem.empty() ? "Its surface has a hole." : made.problem;
        }
    }
    if (!names.empty()) {
        plan.problem = about("process body not ready", names, reason);
        return plan;
    }
    plan_plates(job, *printed);
    plan.files.front().bytes = [printed](const Stopped &) { return Bytes{write_3mf(printed->files.front().content)}; };
    return plan;
}

ProcessPlan plan_cnc(const ProcessGroup &group) {
    std::vector<std::string> parts, names;
    std::vector<std::vector<Source>> bodies;
    for (const auto &body : group.bodies) {
        const auto index = static_cast<std::size_t>(std::ranges::find(parts, body.part) - parts.begin());
        if (index == parts.size()) {
            parts.push_back(body.part);
            names.push_back(body.source.part);
            bodies.emplace_back();
        }
        bodies[index].push_back(body.source);
    }
    ProcessPlan plan{.files = {}, .problem = not_ready(group)};
    const auto files = file_names(names, "step");
    for (std::size_t i = 0; i < files.size(); ++i)
        plan.files.push_back({.name = files[i], .bytes = [sources = std::move(bodies[i]), name = names[i], file = files[i]](const Stopped &stopped) {
                                  std::vector<const Source *> all;
                                  for (const auto &one : sources)
                                      all.push_back(&one);
                                  auto text = kernel::write_step(step_bodies(all), name, step_form("ap242"), [&](double) { return stopped && stopped(); });
                                  return text ? Bytes{std::move(*text)} : Bytes{about("process not written", {file}, text.failure().reason)};
                              }});
    return plan;
}

/** The cut list of the project (R-WOOD-016 C6), and its plans as they were drawn (R-WOOD-019 C5). */
ProcessPlan plan_cut(const ProcessJob &job, const ProcessGroup &group) {
    return {.files = {{.name = "cut-list.csv", .bytes = [model = job.model](const Stopped &) { return Bytes{stock::csv_text(*model)}; }},
                      {.name = PLANS,
                       .bytes =
                           [plans = job.plans](const Stopped &) {
                               return !plans->empty() ? Bytes{*plans} : Bytes{about("process not written", {PLANS}, "The plan set has no pages")};
                           }}},
            .problem = not_ready(group)};
}

/** The wiring list of the project (R-ELEC-031 C6). */
ProcessPlan plan_electronics(const ProcessJob &job, const ProcessGroup &group) {
    return {.files = {{.name = "wiring-list.csv", .bytes = [model = job.model](const Stopped &stopped) { return Bytes{electronics::wiring_csv(*model, stopped)}; }}},
            .problem = not_ready(group)};
}

/** The bytes of a group's files; a message when one of them has none. */
std::variant<std::vector<std::string>, json::Value> all_bytes(const ProcessPlan &plan, const Stopped &stopped) {
    std::vector<std::string> result;
    for (const auto &file : plan.files) {
        if (stopped && stopped())
            break;
        auto made = file.bytes(stopped);
        if (auto *problem = std::get_if<json::Value>(&made))
            return std::move(*problem);
        result.push_back(std::get<std::string>(std::move(made)));
    }
    return result;
}

/** A reason that ends a sentence of the register, which has its own full stop. */
std::string without_stop(std::string reason) {
    if (reason.ends_with('.'))
        reason.pop_back();
    return reason;
}

/** Writes one group; the problem when that fails, with no empty folder left behind. */
std::optional<json::Value> write_group(const std::filesystem::path &folder, const ProcessPlan &plan, const std::vector<std::string> &bytes) {
    std::error_code error;
    const bool made = std::filesystem::create_directories(folder, error);
    std::vector<std::string> names;
    for (const auto &file : plan.files)
        names.push_back(file.name);
    if (error)
        return about("process not written", names, without_stop(disk::reason(error)));
    std::vector<OutFile> out;
    for (std::size_t i = 0; i < names.size(); ++i)
        out.push_back({.path = disk::utf8(folder / disk::native(names[i])), .bytes = [&one = bytes[i]] { return one; }});
    const auto end = write_files(out, disk::real());
    if (!end.refusal)
        return std::nullopt;
    if (made)
        std::filesystem::remove(folder, error);
    return about("process not written", {names.at(end.file)}, without_stop(end.refusal->reason));
}

/**
 * How often a body is made. The cut list leaves out what is not placed; the other files have it once, because somebody chose how it is made
 * and may want to try one before the assembly.
 */
std::size_t made_count(const Model &model, const assembly::Placings &placings, const eval::Body &body, std::string_view process) {
    if (process == "print")
        return static_cast<std::size_t>(print::quantity_of(placings, body.part, print::entry_of(print::list_of(model, "bodies"), "body", json::Value{body.id})));
    return process == "cut" ? placings.of(body.part) : std::max<std::size_t>(1, placings.of(body.part));
}

} // namespace

std::variant<cutting::Flat, json::Value> sheet_outline(const Source &body) {
    const auto sides = sides_of(*body.solid);
    const auto *best = largest(sides);
    if (!best)
        return about("process no flat face", {body.name});
    auto result = contours_of(*body.solid, sides, *best);
    const auto *first = std::get_if<cutting::Flat>(&result);
    for (const auto &side : sides) { // the engraving may be on the other side
        if (!first || !first->engraved.empty() || side.size() < AS_LARGE * best->size() ||
            std::abs(dot(side.flat.plane.normal, best->flat.plane.normal)) < SAME_WAY)
            continue;
        auto other = contours_of(*body.solid, sides, side);
        if (const auto *flat = std::get_if<cutting::Flat>(&other); flat && !flat->engraved.empty()) {
            result = std::move(other);
            break;
        }
    }
    if (const auto *reason = std::get_if<std::string>(&result))
        return about("process body not ready", {body.name}, *reason);
    return std::get<cutting::Flat>(std::move(result));
}

Maker laser_maker(Outline outline) {
    return [outline = std::move(outline)](const ProcessJob &, const ProcessGroup &group, const Stopped &stopped) { return plan_laser(group, outline, stopped); };
}

const Makers &built_in_makers() {
    static const Makers MAKERS{{"cut", [](const ProcessJob &job, const ProcessGroup &group, const Stopped &) { return plan_cut(job, group); }},
                               {"laser", laser_maker()},
                               {"print", &plan_print},
                               {std::string(ELECTRONICS), [](const ProcessJob &job, const ProcessGroup &group, const Stopped &) { return plan_electronics(job, group); }},
                               {"cnc", [](const ProcessJob &, const ProcessGroup &group, const Stopped &) { return plan_cnc(group); }}};
    return MAKERS;
}

ProcessJob take_by_process(std::shared_ptr<const Model> model, const eval::Results *built, const std::string &project, const Quality &quality, Slicer slicer) {
    ProcessJob job{.model = std::move(model), .groups = {}, .project = project.empty() ? "untitled" : project, .quality = quality, .slicer = slicer};
    const auto plan = eval::plan_of(*job.model);
    std::vector<std::string> ids;
    for (const auto &body : print::bodies_for(*job.model, print::Output::files))
        ids.push_back(body.id);
    const auto all = built ? sources(*job.model, *built, ids) : std::vector<Source>{};
    const assembly::Placings placings(*job.model);
    for (const auto process : ORDER) {
        ProcessGroup group{.process = std::string(process), .bodies = {}};
        for (const auto &source : all) {
            const auto *body = eval::body_in(plan, source.id);
            if (!body || print::process_of(*job.model, plan, *body) != process)
                continue;
            const auto part = std::ranges::find(job.model->parts, body->part, [](const auto &one) { return one->id; });
            const auto stock = part != job.model->parts.end() && (*part)->stock ? (*part)->stock : job.model->stock;
            group.bodies.push_back({.source = source,
                                    .part = body->part,
                                    .stock = stock ? stock->name : std::string(),
                                    .count = made_count(*job.model, placings, *body, process),
                                    .not_placed = placings.forgotten(body->part)});
        }
        if (!group.bodies.empty())
            job.groups.push_back(std::move(group));
    }
    if ((job.model->netlist && !job.model->netlist->parts.empty()) || !job.model->layouts.empty())
        job.groups.push_back({.process = ELECTRONICS, .bodies = {}});
    return job;
}

std::optional<std::vector<ProcessPlan>> plan_by_process(const ProcessJob &job, const Makers &makers, const Stopped &stopped) {
    std::vector<ProcessPlan> result;
    for (const auto &group : job.groups) {
        const auto maker = makers.find(group.process);
        if (maker != makers.end()) {
            result.push_back(maker->second(job, group, stopped));
        } else {
            auto files = later_files(job);
            auto problem = messages::make("process files later", {{"count", {static_cast<double>(files.size())}}});
            result.push_back({.files = std::move(files), .problem = std::move(problem), .later = true});
        }
        if (stopped && stopped())
            return std::nullopt;
    }
    return result;
}

ProcessEnd write_by_process(const ProcessJob &job, const std::vector<ProcessPlan> &plan, const std::string &folder, bool replace, const Stopped &stopped) {
    const auto place = disk::native(folder) / disk::native(safe_name(job.project));
    std::error_code ignored;
    ProcessEnd end;
    if (!replace && std::filesystem::exists(place, ignored)) {
        end.exists = true;
        return end;
    }
    end.groups = plan;
    std::vector<std::vector<std::string>> bytes(plan.size());
    for (std::size_t i = 0; i < plan.size(); ++i) {
        if (!plan[i].problem) {
            auto made = all_bytes(plan[i], stopped);
            if (auto *problem = std::get_if<json::Value>(&made))
                end.groups[i].problem = std::move(*problem);
            else
                bytes[i] = std::get<std::vector<std::string>>(std::move(made));
        }
        if (stopped && stopped()) {
            end.stopped = true;
            return end;
        }
    }
    for (std::size_t i = 0; i < plan.size(); ++i) {
        auto &group = end.groups[i];
        if (!group.problem)
            group.problem = write_group(place / disk::native(job.groups[i].process), plan[i], bytes[i]);
        if (group.problem)
            group.files.clear();
    }
    return end;
}

json::Value to_json(const ProcessJob &job, const std::vector<ProcessPlan> &plan) {
    json::Array groups;
    for (std::size_t i = 0; i < plan.size(); ++i) {
        json::Array bodies, files;
        for (const auto &body : job.groups[i].bodies) {
            json::Object one{{"id", {body.source.id}}, {"name", {body.source.name}}, {"part", {body.part}}};
            if (body.count != 1)
                one.emplace("count", json::Value{static_cast<double>(body.count)});
            if (body.not_placed)
                one.emplace("notPlaced", json::Value{true});
            bodies.push_back({std::move(one)});
        }
        for (const auto &file : plan[i].files)
            files.push_back({file.name});
        json::Object group{{"process", {job.groups[i].process}}, {"bodies", {std::move(bodies)}}, {"files", {std::move(files)}}};
        if (plan[i].problem)
            group.emplace("problem", *plan[i].problem);
        if (plan[i].later)
            group.emplace("later", json::Value{true});
        groups.push_back({std::move(group)});
    }
    return {json::Object{{"folder", {safe_name(job.project)}}, {"groups", {std::move(groups)}}}};
}

} // namespace core::exchange
