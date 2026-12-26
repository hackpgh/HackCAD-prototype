/**
 * @file
 * Cutting files through the C interface (R-XCH-010 to R-XCH-013): the contours of a flat face or a sketch, their check, gaps closed,
 * and the DXF or SVG file written.
 */
#include "hackcad/hc_api.h"

#include "core/context.h"
#include "core/cutting/layout.h"
#include "core/cutting/profile.h"
#include "core/cutting/sources.h"
#include "core/cutting/writers.h"
#include "core/disk.h"
#include "core/exchange/files.h"
#include "core/exchange/shapes.h"
#include "core/hc_support.h"
#include "core/json.h"
#include "core/kernel/face.h"
#include "core/sketch/args.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>

using hc_support::fail;
using hc_support::read_object;
using hc_support::run;

namespace cutting = core::cutting;

/** The cutting profiles of a shell. */
struct hc_cut_profiles {
    cutting::CutProfiles profiles;
    std::string text;
};

/** The contours of a face or a sketch as they were taken, with the gaps closed since. */
struct hc_cutting {
    cutting::Flat flat;
    std::string report; ///< The text that was given last.
};

namespace {

constexpr std::array<const char *, 4> OPERATIONS{"cut", "score", "engrave", "leave_out"};
constexpr std::array<const char *, 4> ROLES{"outline", "hole", "line", "engraving"};

const char *word(cutting::Operation operation) { return OPERATIONS[static_cast<std::size_t>(operation)]; }

cutting::Operation operation_of(const std::string &text) {
    for (std::size_t i = 0; i < OPERATIONS.size(); ++i)
        if (text == OPERATIONS[i])
            return static_cast<cutting::Operation>(i);
    return cutting::Operation::cut;
}

/** What the member chose. */
struct Options {
    std::vector<cutting::Operation> operations; ///< Of each contour.
    double kerf = 0;
    json::Value given;
};

std::optional<std::string> read_options(const cutting::Flat &flat, const char *text, Options &result) {
    if (auto problem = read_object(text, "cutting_options", result.given))
        return problem;
    result.kerf = *result.given.member("kerf")->as<double>();
    const auto *chosen = result.given.member("operations");
    for (std::size_t i = 0; i < flat.contours.size(); ++i) {
        const auto *one = chosen ? chosen->member(flat.contours[i].key) : nullptr;
        result.operations.push_back(one ? operation_of(*one->as<std::string>()) : cutting::proposed(flat, i));
    }
    return {};
}

json::Value points_of(const std::vector<cutting::Point> &points) {
    json::Array numbers;
    for (const auto p : points) {
        numbers.push_back({p.x});
        numbers.push_back({p.y});
    }
    return {std::move(numbers)};
}

json::Value pairs_of(const cutting::Flat &flat, const std::vector<std::pair<std::size_t, std::size_t>> &pairs) {
    json::Array result;
    for (const auto &[a, b] : pairs)
        result.push_back({json::Array{{flat.contours[a].name}, {flat.contours[b].name}}});
    return {std::move(result)};
}

/** Why an outline cannot be cut, in plain words. */
std::string reason_of(const cutting::Contour &contour, const cutting::Trouble &trouble) {
    const auto width = cutting::decimal(std::round(trouble.width * 100) / 100);
    const std::string what = contour.role == cutting::Role::hole ? "slot" : "part";
    return contour.name + ": the " + width + " mm " + what + (trouble.vanished ? " is narrower than the cut." : " is too narrow for the cut.");
}

json::Value report_of(const cutting::Flat &flat, const Options &options, const cutting::Check &checked) {
    json::Array contours, gaps, troubles;
    cutting::Box box;
    for (std::size_t i = 0; i < flat.contours.size(); ++i) {
        const auto &contour = flat.contours[i];
        const auto points = cutting::ring_of(contour);
        for (const auto &piece : contour.pieces)
            box.add(cutting::box_of(piece));
        const auto &cut = checked.kerfed[i].contour;
        contours.push_back({json::Object{{"key", {contour.key}},
                                         {"name", {contour.name}},
                                         {"role", {std::string(ROLES[static_cast<std::size_t>(contour.role)])}},
                                         {"closed", {contour.closed}},
                                         {"proposed", {std::string(word(cutting::proposed(flat, i)))}},
                                         {"operation", {std::string(word(options.operations[i]))}},
                                         {"points", points_of(cutting::trace(contour.pieces))},
                                         {"cut", points_of(cutting::trace(cut.pieces))}}});
    }
    for (const auto &gap : checked.gaps) {
        std::size_t index = 0;
        while (index < flat.gaps.size() && (cutting::apart(flat.gaps[index].from, gap.from) > 0 || cutting::apart(flat.gaps[index].to, gap.to) > 0))
            ++index;
        gaps.push_back({json::Object{{"index", {static_cast<double>(index)}},
                                     {"size", {gap.size}},
                                     {"from", points_of({gap.from})},
                                     {"to", points_of({gap.to})},
                                     {"contours", {json::Array{{flat.contours[gap.first].name}, {flat.contours[gap.second].name}}}}}});
    }
    for (const auto &trouble : checked.troubles)
        troubles.push_back({json::Object{{"contour", {flat.contours[trouble.contour].name}},
                                         {"width", {trouble.width}},
                                         {"reason", {reason_of(flat.contours[trouble.contour], trouble)}}}});
    return {json::Object{{"contours", {std::move(contours)}},
                         {"closed", {static_cast<double>(checked.closed)}},
                         {"open", {static_cast<double>(checked.open)}},
                         {"gaps", {std::move(gaps)}},
                         {"duplicates", pairs_of(flat, checked.overlaps.duplicates)},
                         {"crossings", pairs_of(flat, checked.overlaps.crossings)},
                         {"troubles", {std::move(troubles)}},
                         {"box", {json::Object{{"left", {box.empty() ? 0 : box.low.x}},
                                               {"bottom", {box.empty() ? 0 : box.low.y}},
                                               {"width", {box.width()}},
                                               {"height", {box.height()}}}}}}};
}

cutting::Layer layer_from(const json::Value &given) {
    return {.name = *given.member("name")->as<std::string>(),
            .colour = *given.member("colour")->as<std::string>(),
            .width = *given.member("width")->as<double>()};
}

/** The contours of a sketch; the reason when there is none with the ID. */
std::variant<cutting::Flat, std::string> sketch_flat(const core::Model &model, const std::string &id) {
    const auto found = core::sketch_args::find_sketch(model, id);
    if (!found.feature)
        return std::string("There is no sketch " + id + ".");
    auto read = sketch::from_json(found.feature->params);
    if (const auto *problem = std::get_if<std::string>(&read))
        return *problem;
    return cutting::arrange(cutting::sketch_pieces(std::get<sketch::Sketch>(read)));
}

/** The contours of a flat face, seen from outside; the reason when it is not flat or not there. */
std::variant<cutting::Flat, std::string> face_flat(hc_context &context, const std::string &body, std::uint32_t face) {
    std::vector<core::exchange::Source> sources;
    if (const auto shown = context.worker.shown())
        sources = core::exchange::sources(*context.session->document().snapshot(), *shown, {body}, true);
    if (sources.empty() || !sources.front().solid)
        return sources.empty() ? "There is no body " + body + "." : sources.front().problem;
    const auto &shape = sources.front().solid->shape;
    const auto flat = kernel::flat_face(shape, face);
    if (!flat)
        return std::string("Pick a flat face or a sketch.");
    const auto edges = kernel::face_edges(shape, face, flat->plane);
    if (!edges)
        return edges.failure().reason;
    std::set<std::string> engraved;
    auto pieces = cutting::face_pieces(*edges, engraved);
    return cutting::arrange(std::move(pieces), std::move(engraved));
}

} // namespace

hc_cut_profiles *hc_load_cut_profiles(const char *space_folder) {
    hc_cut_profiles *profiles = nullptr;
    run([&] {
        auto loaded = cutting::load_cut_profiles(space_folder ? space_folder : "");
        auto text = json::write(cutting::to_json(loaded));
        profiles = new hc_cut_profiles{std::move(loaded), std::move(text)};
        return HC_OK;
    });
    return profiles;
}

const char *hc_cut_profiles_text(const hc_cut_profiles *profiles) { return profiles ? profiles->text.c_str() : ""; }

void hc_free_cut_profiles(hc_cut_profiles *profiles) { delete profiles; }

hc_status hc_take_cutting(hc_context *context, const char *request, hc_cutting **taken) {
    if (taken)
        *taken = nullptr;
    if (!context || !request || !taken)
        return fail(HC_BAD_ARGUMENT, "hc_take_cutting needs a context, a request and a place for the answer.");
    if (!context->session)
        return hc_support::no_document();
    return run([&] {
        json::Value given;
        if (const auto problem = read_object(request, "cutting_request", given))
            return fail(HC_BAD_ARGUMENT, problem->c_str());
        std::variant<cutting::Flat, std::string> made;
        if (const auto *sketch = given.member("sketch"))
            made = sketch_flat(*context->session->document().snapshot(), *sketch->as<std::string>());
        else {
            if (context->worker.busy() || context->worker.has_news() || context->rebuild_waits)
                return fail(HC_BUSY, "The model is still being rebuilt.");
            made = face_flat(*context, *given.member("body")->as<std::string>(),
                             static_cast<std::uint32_t>(*given.member("face")->as<double>()));
        }
        if (const auto *problem = std::get_if<std::string>(&made))
            return fail(HC_NOT_FOUND, problem->c_str());
        *taken = new hc_cutting{std::get<cutting::Flat>(std::move(made)), {}};
        return HC_OK;
    });
}

hc_status hc_check_cutting(hc_cutting *taken, const char *options, const char **report) {
    if (report)
        *report = nullptr;
    if (!taken || !options || !report)
        return fail(HC_BAD_ARGUMENT, "hc_check_cutting needs what hc_take_cutting() took, the options and a place for the answer.");
    return run([&] {
        Options read;
        if (const auto problem = read_options(taken->flat, options, read))
            return fail(HC_BAD_ARGUMENT, problem->c_str());
        const auto checked = cutting::check(taken->flat, read.operations, read.kerf);
        taken->report = json::write(report_of(taken->flat, read, checked));
        *report = taken->report.c_str();
        return HC_OK;
    });
}

hc_status hc_close_cutting_gaps(hc_cutting *taken, const char *gaps) {
    if (!taken || !gaps)
        return fail(HC_BAD_ARGUMENT, "hc_close_cutting_gaps needs what hc_take_cutting() took and the gaps.");
    return run([&] {
        json::Value given;
        if (const auto problem = read_object(gaps, "cutting_gaps", given))
            return fail(HC_BAD_ARGUMENT, problem->c_str());
        std::vector<std::size_t> chosen;
        for (const auto &index : *given.member("gaps")->as<json::Array>()) {
            const auto at = static_cast<std::size_t>(*index.as<double>());
            if (at >= taken->flat.gaps.size())
                return fail(HC_BAD_ARGUMENT, "There is no such gap.");
            chosen.push_back(at);
        }
        taken->flat = cutting::close_gaps(taken->flat, chosen);
        return HC_OK;
    });
}

hc_status hc_write_cutting(hc_cutting *taken, const char *options) {
    if (!taken || !options)
        return fail(HC_BAD_ARGUMENT, "hc_write_cutting needs what hc_take_cutting() took and the options.");
    return run([&] {
        Options read;
        if (const auto problem = read_options(taken->flat, options, read))
            return fail(HC_BAD_ARGUMENT, problem->c_str());
        const auto &given = read.given;
        const auto *format = given.member("format");
        const auto *layers = given.member("layers");
        const auto *path = given.member("path");
        if (!format || !layers || !path)
            return fail(HC_BAD_ARGUMENT, "Writing a cutting file needs `format`, `layers` and `path`.");
        const auto checked = cutting::check(taken->flat, read.operations, read.kerf);
        if (!checked.troubles.empty()) {
            const auto &trouble = checked.troubles.front();
            return fail(HC_BAD_COMMAND, reason_of(taken->flat.contours[trouble.contour], trouble).c_str());
        }
        const auto *confirmed = given.member("openConfirmed");
        if (checked.open > 0 && !(confirmed && *confirmed->as<bool>()))
            return fail(HC_BAD_COMMAND, (std::to_string(checked.open) + (checked.open == 1 ? " open line" : " open lines") +
                                         " would be exported as it is: confirm it first.")
                                            .c_str());
        const auto laid = cutting::lay_out(taken->flat, read.operations, checked);
        if (laid.contours.empty())
            return fail(HC_BAD_COMMAND, "There is nothing to export: every line is left out.");
        cutting::CutProfile profile{.id = {},
                                    .name = {},
                                    .format = *format->as<std::string>(),
                                    .cut = layer_from(*layers->member("cut")),
                                    .score = layer_from(*layers->member("score")),
                                    .engrave = layer_from(*layers->member("engrave")),
                                    .kerf = read.kerf,
                                    .space = false,
                                    .file = {}};
        const auto *version = given.member("version");
        const auto *polylines = given.member("polylines");
        std::function<std::string()> bytes;
        if (profile.format == "svg")
            bytes = [laid, profile] { return cutting::svg_text(laid, profile); };
        else
            bytes = [laid, profile, r12 = version && *version->as<std::string>() == "r12", lines = polylines && *polylines->as<bool>()] {
                return cutting::dxf_text(laid, profile, r12 ? cutting::DxfVersion::r12 : cutting::DxfVersion::r2000, lines);
            };
        const std::vector<core::exchange::OutFile> out{{.path = *path->as<std::string>(), .bytes = std::move(bytes)}};
        const auto end = core::exchange::write_files(out, disk::real());
        return end.refusal ? fail(HC_BAD_FILE, end.refusal->reason.c_str()) : HC_OK;
    });
}

void hc_free_cutting(hc_cutting *taken) { delete taken; }
