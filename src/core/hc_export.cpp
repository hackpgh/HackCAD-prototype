/**
 * @file
 * Export through the C interface (R-XCH-001 to R-XCH-003, R-XCH-007): taking bodies, making their triangles, and writing the files.
 */
#include "hackcad/hc_api.h"

#include "core/assembly/instances.h"
#include "core/context.h"
#include "core/disk.h"
#include "core/exchange/files.h"
#include "core/exchange/names.h"
#include "core/exchange/shapes.h"
#include "core/exchange/step_export.h"
#include "core/exchange/stl.h"
#include "core/exchange/three_mf_plan.h"
#include "core/exchange/three_mf_write.h"
#include "core/history/stoppable.h"
#include "core/params/variants.h"
#include "core/hc_support.h"
#include "core/messages.h"
#include "core/json.h"
#include "core/schema.h"

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

using hc_support::fail;
using hc_support::OwnedMesh;
using hc_support::read_object;
using hc_support::run;

namespace exchange = core::exchange;

/** The bodies of an export: the solids that were taken, which nothing changes, and their triangles once they are made. */
struct hc_export {
    std::vector<exchange::Source> sources;
    exchange::Quality quality;
    std::vector<exchange::Ready> ready; ///< Empty until hc_make_export().
    std::string report, files;          ///< The texts that were given last.
    std::shared_ptr<const core::Model> model;     ///< As it was taken, for the slots and plates of a 3MF file.
    std::optional<exchange::PrintMarks> marks;    ///< Read from it when a 3MF file is first planned.
    /** Of a variant (R-PRM-016): `model` has its values, and hc_make_export() builds it and takes the bodies of these parts, all when empty. */
    bool variant = false;
    std::vector<std::string> parts = {};
    bool side_by_side = false; ///< Asked for by variant or by parts, as a batch export does: a 3MF file has its bodies on one plate.
};

namespace {

/** How much of the work on a STEP file is done when it is made and not yet written. */
constexpr double MADE = 0.9;

/** A file of an export, before it is written. */
struct Planned {
    std::string name;                            ///< With its ending.
    std::vector<const exchange::Ready *> bodies; ///< What is in it.
    bool exists = false;                         ///< The folder has one with this name.
    std::optional<exchange::ThreeMf> content = {}; ///< Of a 3MF file.

    std::vector<const exchange::Facets *> facets() const {
        std::vector<const exchange::Facets *> result;
        for (const auto *body : bodies)
            result.push_back(&body->checked.facets);
        return result;
    }
    std::vector<const exchange::Source *> sources(const hc_export &taken) const {
        std::vector<const exchange::Source *> result;
        for (const auto *body : bodies)
            result.push_back(&taken.sources[static_cast<std::size_t>(body - taken.ready.data())]);
        return result;
    }
    std::size_t triangles() const {
        std::size_t result = 0;
        for (const auto *body : bodies)
            result += body->checked.facets.triangles.size();
        return result;
    }
};

/** What the shell chose. */
struct Options {
    exchange::StlOptions stl;
    std::optional<kernel::StepForm> step; ///< Exact shapes in this form instead of triangles.
    std::optional<exchange::Slicer> three_mf; ///< A 3MF file for this slicer instead of STL (R-XCH-004, R-XCH-005).
    json::Array notes;                        ///< What to say about the files.
    std::filesystem::path folder;
    std::string existing;
    std::vector<Planned> files;
};

/** A place in mm, for the report. */
void add(json::Array &to, const kernel::Vec3 &point) {
    for (const double number : {point.x, point.y, point.z})
        to.push_back({number});
}

json::Value to_json(const exchange::Ready &body) {
    json::Object result{
        {"id", {body.id}}, {"name", {body.name}}, {"triangles", {static_cast<double>(body.checked.facets.triangles.size())}}};
    if (!body.problem.empty())
        result.emplace("problem", json::Value{body.problem});
    json::Array open;
    for (const auto &edge : body.checked.open) {
        json::Array ends;
        add(ends, edge.from);
        add(ends, edge.to);
        open.push_back({std::move(ends)});
    }
    result.emplace("openEdges", json::Value{std::move(open)});
    return {std::move(result)};
}

const std::string &text_of(const json::Value &object, const char *name) { return *object.member(name)->as<std::string>(); }

/** The bodies that have an exact shape, whether their triangles close or not. */
std::vector<const exchange::Ready *> with_shapes(const hc_export &taken) {
    std::vector<const exchange::Ready *> result;
    for (std::size_t i = 0; i < taken.ready.size(); ++i)
        if (taken.sources[i].solid)
            result.push_back(&taken.ready[i]);
    return result;
}

/** The files of a 3MF export: one with every plate, or one for each (R-XCH-005 C2), whatever `onePerBody` says. */
std::vector<std::string> plan_3mf(hc_export &taken, exchange::Slicer slicer, const std::string &project, Options &result) {
    if (!taken.marks) {
        taken.marks = taken.model ? exchange::print_marks(*taken.model) : exchange::PrintMarks{};
        if (taken.side_by_side) // one file for each request, and a variant's bodies differ from those that were packed
            taken.marks->plates = json::Value{json::Object{}};
    }
    auto plan = exchange::plan_3mf(*taken.marks, exchange::closed(taken.ready), slicer, project);
    std::vector<std::string> names;
    for (auto &file : plan.files) {
        names.push_back(file.name);
        result.files.push_back({.name = {}, .bodies = file.bodies, .exists = false, .content = std::move(file.content)});
    }
    result.notes = std::move(plan.notes);
    return names;
}

/** Works out the files; the reason when the options do not fit. */
std::optional<std::string> read_options(hc_export &taken, const char *text, Options &result) {
    json::Value given;
    if (auto problem = read_object(text, "export_options", given))
        return problem;
    result.stl = {.ascii = text_of(given, "encoding") == "ascii", .inches = text_of(given, "units") == "in"};
    const auto *format = given.member("format");
    const std::string form = format ? *format->as<std::string>() : "stl";
    if (form == "3mf") {
        if (given.member("slicer"))
            result.three_mf = exchange::slicer_named(text_of(given, "slicer"));
        if (!result.three_mf) // the shell names the printer's slicer, or the one the member chose (DLG-EXPORT-01 E8)
            return std::string("slicer: a 3MF file is written for bambustudio or prusaslicer.");
    } else if (form != "stl") {
        result.step = exchange::step_form(form);
    }
    result.folder = disk::native(text_of(given, "folder"));
    result.existing = text_of(given, "existing");
    const auto wanted = result.step ? with_shapes(taken) : exchange::closed(taken.ready);
    std::string project = text_of(given, "project");
    if (project.empty())
        project = "untitled";
    std::vector<std::string> names;
    if (result.three_mf)
        names = plan_3mf(taken, *result.three_mf, project, result);
    else if (*given.member("onePerBody")->as<bool>())
        for (const auto *body : wanted) {
            names.push_back(project + "-" + body->name);
            result.files.push_back({.name = {}, .bodies = {body}});
        }
    else if (!wanted.empty()) {
        names.push_back(project);
        result.files.push_back({.name = {}, .bodies = wanted});
    }
    if (const auto *edited = given.member("names")) {
        const auto &all = *edited->as<json::Array>();
        if (all.size() != names.size())
            return "names: there are " + std::to_string(names.size()) + " files.";
        for (std::size_t i = 0; i < names.size(); ++i)
            names[i] = *all[i].as<std::string>();
    }
    std::error_code ignored;
    const auto is_there = [&](const std::string &name) { return std::filesystem::exists(result.folder / disk::native(name), ignored); };
    const auto chosen =
        exchange::file_names(names, result.three_mf ? "3mf" : result.step ? "step" : "stl", result.existing == "keep_both" ? std::function<bool(const std::string &)>(is_there) : nullptr);
    for (std::size_t i = 0; i < chosen.size(); ++i) {
        result.files[i].name = chosen[i];
        result.files[i].exists = is_there(chosen[i]);
    }
    return {};
}

json::Value to_json(const hc_export &taken, const Options &options) {
    json::Array files;
    std::size_t exported = 0;
    for (const auto &file : options.files) {
        exported += file.bodies.size();
        json::Array bodies;
        for (const auto *body : file.bodies)
            bodies.push_back({body->id});
        json::Object about{{"name", {file.name}}, {"bodies", {std::move(bodies)}}, {"exists", {file.exists}}};
        const auto number = [&](const char *name, std::size_t value) { about.emplace(name, json::Value{static_cast<double>(value)}); };
        if (options.step) { // how large it gets is known when it is written
            const auto sources = file.sources(taken);
            std::size_t faces = 0;
            for (const auto *source : sources)
                faces += source->solid->faces.size();
            number("faces", faces);
            number("plainThreads", exchange::plain_threads(sources));
        } else {
            number("triangles", file.triangles());
            number("size", file.content            ? exchange::write_3mf(*file.content).size()
                           : options.stl.ascii     ? exchange::write_stl(file.facets(), options.stl).size()
                                                   : exchange::binary_stl_size(file.triangles()));
        }
        files.push_back({std::move(about)});
    }
    // What the shell says once they are written, in the member's language (R-APP-027 C2).
    auto said = messages::make("bodies exported", {{"count", {static_cast<double>(exported)}}});
    json::Object result{{"files", {std::move(files)}}, {"message", std::move(said)}};
    if (options.three_mf)
        result.emplace("notes", json::Value{options.notes});
    return {std::move(result)};
}

/** Works out the files and does something with them. */
template <typename Function> hc_status with_files(hc_export *taken, const char *options, const char **files, Function use) {
    if (files)
        *files = nullptr;
    if (!taken || !options || !files)
        return fail(HC_BAD_ARGUMENT, "The files of an export need the export, the options and a place for the answer.");
    return run([&] {
        Options read;
        if (const auto problem = read_options(*taken, options, read))
            return fail(HC_BAD_ARGUMENT, problem->c_str());
        auto text = json::write(to_json(*taken, read));
        const hc_status status = use(read);
        if (status == HC_OK) {
            taken->files = std::move(text);
            *files = taken->files.c_str();
        }
        return status;
    });
}

/** The IDs of the bodies of a result that belong to these parts, all when none is named. */
std::vector<std::string> bodies_of(const eval::Results &built, const std::vector<std::string> &parts) {
    std::vector<std::string> result;
    for (const auto &body : built.bodies)
        if (body.merged_into.empty() && (parts.empty() || std::find(parts.begin(), parts.end(), body.part) != parts.end()))
            result.push_back(body.id);
    return result;
}

std::vector<std::string> ids_in(const json::Value &given, const char *name) {
    std::vector<std::string> result;
    if (const auto *list = given.member(name))
        for (const auto &id : *list->as<json::Array>())
            result.push_back(*id.as<std::string>());
    return result;
}

/** Builds a variant on the calling thread; false when `stop` said so. Why a body failed is told with the step (R-PRM-016 C9). */
bool build_variant(hc_export &taken, hc_stop stop, void *user) {
    const std::function<bool()> stopped = [stop, user] { return stop && stop(user) != 0; };
    std::atomic<bool> halt = false;
    const auto built = eval::evaluate(eval::plan_of(*taken.model), core::history::stoppable_how(halt, stopped, false));
    if (!built || stopped())
        return false;
    taken.sources = exchange::sources(*taken.model, *built, bodies_of(*built, taken.parts));
    for (auto &source : taken.sources)
        if (const auto *body = built->body(source.id); body && !body->up_to_date)
            for (const auto &step : body->steps)
                if (step.failure && source.problem.back() == '.') {
                    source.problem.back() = ':';
                    source.problem += " " + step.failure->reason;
                }
    return true;
}

} // namespace

hc_status hc_take_export(hc_context *context, const char *request, hc_export **taken) {
    if (taken)
        *taken = nullptr;
    if (!context || !request || !taken)
        return fail(HC_BAD_ARGUMENT, "hc_take_export needs a context, a request and a place for the answer.");
    if (!context->session)
        return hc_support::no_document();
    return run([&] {
        json::Value given;
        if (const auto problem = read_object(request, "export_request", given))
            return fail(HC_BAD_ARGUMENT, problem->c_str());
        if (context->worker.busy() || context->worker.has_news() || context->rebuild_waits)
            return fail(HC_BUSY, "The model is still being rebuilt.");
        auto ids = ids_in(given, "bodies");
        auto parts = ids_in(given, "parts");
        std::vector<exchange::Source> sources;
        auto model = context->session->document().snapshot();
        const auto *variant = given.member("variant");
        if (variant) { // the project as that variant has it; built by hc_make_export()
            const auto table = core::params::table_of(*model);
            const auto row = std::find_if(table.rows.begin(), table.rows.end(), [&](const auto &one) { return one.id == *variant->as<std::string>(); });
            if (row == table.rows.end())
                return fail(HC_NOT_FOUND, "The project has no such variant.");
            if (auto problem = core::params::variant_problem(*model, table, *row))
                return fail(HC_BAD_ARGUMENT, problem->c_str());
            model = std::make_shared<const core::Model>(core::params::variant_model(*model, table, *row));
        } else if (const auto shown = context->worker.shown()) {
            if (given.member("parts"))
                ids = bodies_of(*shown, parts);
            else if (const auto *whole = given.member("assembly"); whole && *whole->as<bool>())
                ids = assembly::all_placed(*model);
            sources = exchange::sources(*model, *shown, ids, !given.member("parts") && ids.size() == 1); // that one is picked by hand
        }
        *taken = new hc_export{std::move(sources), *exchange::find_quality(text_of(given, "quality")), {}, {}, {}, std::move(model), {}, variant != nullptr,
                               std::move(parts), variant != nullptr || given.member("parts") != nullptr};
        return HC_OK;
    });
}

hc_status hc_make_export(hc_export *taken, hc_stop stop, void *user, const char **report) {
    if (report)
        *report = nullptr;
    if (!taken || !report)
        return fail(HC_BAD_ARGUMENT, "hc_make_export needs what hc_take_export() took and a place for the answer.");
    return run([&] {
        if (taken->variant && taken->ready.empty() && !build_variant(*taken, stop, user))
            return fail(HC_STOPPED, "The export was not wanted any more.");
        std::vector<exchange::Ready> made;
        json::Array bodies;
        for (const auto &source : taken->sources) {
            if (stop && stop(user) != 0)
                return fail(HC_STOPPED, "The export was not wanted any more.");
            made.push_back(exchange::make_ready(source, taken->quality));
            bodies.push_back(to_json(made.back()));
        }
        taken->ready = std::move(made);
        taken->report = json::write({json::Object{{"bodies", {std::move(bodies)}}}});
        *report = taken->report.c_str();
        return HC_OK;
    });
}

hc_status hc_export_mesh(const hc_export *taken, const char *body, const hc_mesh **mesh) {
    if (mesh)
        *mesh = nullptr;
    if (!taken || !body || !mesh)
        return fail(HC_BAD_ARGUMENT, "hc_export_mesh needs an export, a body and a place for the mesh.");
    return run([&] {
        for (const auto &one : taken->ready)
            if (one.id == body) {
                *mesh = new OwnedMesh(exchange::to_draw(one.checked.facets));
                return HC_OK;
            }
        return fail(HC_NOT_FOUND, "The export has no such body.");
    });
}

hc_status hc_plan_export(hc_export *taken, const char *options, const char **files) {
    return with_files(taken, options, files, [](const Options &) { return HC_OK; });
}

hc_status hc_write_export(hc_export *taken, const char *options, hc_export_progress progress, void *user, const char **files) {
    return with_files(taken, options, files, [&](const Options &read) {
        for (const auto &file : read.files)
            if (file.exists && read.existing == "ask")
                return fail(HC_BAD_FILE, (file.name + " is there already").c_str());
        std::vector<exchange::OutFile> out;
        for (const auto &file : read.files) {
            std::function<std::string()> bytes = [facets = file.facets(), stl = read.stl] { return exchange::write_stl(facets, stl); };
            if (file.content)
                bytes = [content = &*file.content] { return exchange::write_3mf(*content); };
            if (read.step) { // all are made before the first is written, for one may not be made
                const auto text = kernel::write_step(exchange::step_bodies(file.sources(*taken)), file.name.substr(0, file.name.rfind('.')),
                                                     *read.step, [&](double done) {
                                                         return progress && progress(user, out.size(), done * MADE) != 0;
                                                     });
                if (!text)
                    return text.failure().reason == kernel::STEP_STOPPED ? fail(HC_STOPPED, "The export was stopped.")
                                                                         : fail(HC_NO_SHAPE, text.failure().reason.c_str());
                bytes = [step = *text] { return step; };
            }
            out.push_back({.path = disk::utf8(read.folder / disk::native(file.name)), .bytes = std::move(bytes)});
        }
        const auto tell = [&](std::size_t file, double done) {
            return progress && progress(user, file, read.step ? MADE + done * (1 - MADE) : done) != 0;
        };
        const auto end = exchange::write_files(out, disk::real(), tell);
        if (end.stopped)
            return fail(HC_STOPPED, "The export was stopped.");
        return end.refusal ? fail(HC_BAD_FILE, end.refusal->reason.c_str()) : HC_OK;
    });
}

void hc_free_export(hc_export *taken) { delete taken; }

std::optional<std::string> hc_support::read_object(const char *text, const char *definition, json::Value &result) {
    auto given = json::parse(text);
    if (!given)
        return "It is not JSON.";
    if (auto problem = schema::check(*given, *schema::definition(definition)))
        return problem;
    result = std::move(*given);
    return {};
}
