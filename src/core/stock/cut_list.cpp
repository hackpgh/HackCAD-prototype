#include "core/stock/cut_list.h"

#include "core/assembly/placings.h"
#include "core/attach/attachment.h"
#include "core/bodies.h"
#include "core/csv.h"
#include "core/eval/key.h"
#include "core/eval/model_footprints.h"
#include "core/eval/model_inlay.h"
#include "core/eval/model_steps.h"
#include "core/eval/model_stock.h"
#include "core/eval/plan.h"
#include "core/joints/joints.h"
#include "core/kernel/face.h"
#include "core/kernel/motion.h"
#include "core/print/process.h"
#include "core/stock/cut.h"
#include "core/stock/glue_up.h"
#include "core/stock/lumber_order.h"
#include "core/stock/sheet_layout.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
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

namespace stock {
namespace {

using core::Applied;
using core::Model;
using core::Refusal;

constexpr double INCH = 25.4;
constexpr double SAME = 0.01;           ///< Sizes this close are one, in mm.
constexpr double AS_THICK = 0.1;        ///< A side this close to the thickness of the stock is that of the part, in mm.
constexpr double SMALLER = 0.999;       ///< A leaning box is taken when it has less than this much of the upright one.
constexpr double MOST_KERF = INCH;      ///< No saw takes more away.
constexpr double ROUGH_THICKER = INCH / 4, ROUGH_LONGER = INCH; ///< What a rough board has more than its part (R-WOOD-016 C4).
constexpr double FAS = 20, COMMON = 30; ///< The waste of two grades in percent (R-WOOD-017 C3).

using Copy = std::shared_ptr<const core::Source>;

/** The size of a part, and whether its stock has a grain, which then runs along the length. */
using Sides = std::array<double, 3>;

Sides sides_of(const kernel::Measures &box) { return {box.high.x - box.low.x, box.high.y - box.low.y, box.high.z - box.low.z}; }

double volume(const Sides &sides) { return sides[0] * sides[1] * sides[2]; }

/** The sides of the smaller of two boxes round a shape: along the axes, or along its largest flat face. */
std::optional<Sides> box_of(const kernel::Shape &shape) {
    const auto upright = kernel::bounding_box(shape);
    if (!upright)
        return std::nullopt;
    const auto sides = sides_of(*upright);
    std::optional<kernel::FlatFace> largest;
    for (std::uint32_t face = 1; face <= kernel::face_count(shape); ++face)
        if (const auto flat = kernel::flat_face(shape, face); flat && (!largest || flat->width * flat->height > largest->width * largest->height))
            largest = *flat;
    if (!largest)
        return sides;
    const auto &x = largest->plane.x_axis, &z = largest->plane.normal;
    const kernel::Vec3 y{z.y * x.z - z.z * x.y, z.z * x.x - z.x * x.z, z.x * x.y - z.y * x.x};
    const auto level = kernel::placed(shape, {.turn = {x.x, x.y, x.z, y.x, y.y, y.z, z.x, z.y, z.z}, .shift = {}});
    const auto box = level ? kernel::bounding_box(level->shape) : kernel::Result<kernel::Measures>(level.failure());
    return box && volume(sides_of(*box)) < SMALLER * volume(sides) ? sides_of(*box) : sides;
}

/** A part that was drawn, as it comes out of its stock: as thick as that where one side is, its longest side along the grain. */
Sizes sizes_from(Sides sides, const Copy &stock) {
    std::ranges::sort(sides);
    const auto sold = stock ? values_of(*stock) : Sizes{};
    const auto side_like = [&](double wanted) { return std::ranges::find_if(sides, [&](double one) { return wanted > 0 && std::abs(one - wanted) < AS_THICK; }); };
    if (const auto found = side_like(sold.thickness); found != sides.end())
        std::rotate(sides.begin(), found, found + 1);
    // A short piece of a board is shorter than it is wide.
    if (stock && form_of(*stock) == "board" && std::abs(sides[2] - sold.width) < AS_THICK && std::abs(sides[1] - sold.width) >= AS_THICK)
        std::swap(sides[1], sides[2]);
    return {.thickness = sides[0], .width = sides[1], .length = sides[2]};
}

/** The sides in the order in which they are closest to other sizes: which one of a mirrored part is along the grain. */
Sizes sizes_like(Sides sides, const Sizes &other) {
    const auto off = [&](const Sides &one) { return std::abs(one[0] - other.thickness) + std::abs(one[1] - other.width) + std::abs(one[2] - other.length); };
    std::ranges::sort(sides);
    auto best = sides;
    while (std::ranges::next_permutation(sides).found)
        if (off(sides) < off(best) - SAME)
            best = sides;
    return {.thickness = best[0], .width = best[1], .length = best[2]};
}

/** What a part is made from: the stock of its part, for the insert of an inlay its own. */
Copy stock_of(const Model &model, const eval::Body &body) {
    if (!body.steps.empty() && body.steps.front().type == eval::model_inlay::TYPE) {
        const auto feature = core::attach::feature_of(model, body.steps.front().id);
        const auto found = feature ? feature->params.find("stock") : json::Object::const_iterator{};
        return feature && found != feature->params.end() ? core::read_source(found->second) : nullptr;
    }
    const auto part = std::ranges::find(model.parts, body.part, [](const auto &one) { return one->id; });
    return part == model.parts.end() ? nullptr : (*part)->stock;
}

/** Measures the parts of a model. */
class Measuring {
  public:
    explicit Measuring(const Model &model) : model_(model), plan_(eval::plan_of(model)) {}

    const eval::Plan &plan() const { return plan_; }

    /** The size of a shape that a body has or is a piece of, its length along the grain; nothing when it cannot be measured. */
    std::optional<Sizes> size(const eval::Body &body, const kernel::Shape &shape, const Copy &stock) const {
        if (const auto *step = cut_step(plan_, body)) {
            const auto blank = blank_size(body, *step);
            auto size = blank ? blank : finished_size(shape, *step);
            const auto feature = core::attach::feature_of(model_, step->id);
            const auto grain = feature ? eval::model_stock::grain_of(*feature, stock.get()) : std::string();
            if (size && (grain == "width" || (grain.empty() && size->width > size->length)))
                std::swap(size->width, size->length);
            return size;
        }
        const auto sides = box_of(shape);
        if (!sides)
            return std::nullopt;
        const auto like = original_size(body);
        return like ? sizes_like(*sides, *like) : sizes_from(*sides, stock);
    }

  private:
    /** The size of the body that this one is a mirror image of; nothing when it is none. */
    std::optional<Sizes> original_size(const eval::Body &body) const {
        if (body.steps.empty() || body.steps.front().type != "mirror")
            return std::nullopt;
        const auto *original = eval::body_in(plan_, eval::model_steps::reference(body.steps.front(), "original"));
        const auto shape = original ? core::shape(model_, original->id) : std::nullopt;
        return shape && *shape ? size(*original, **shape, stock_of(model_, *original)) : std::nullopt;
    }

    const Model &model_;
    eval::Plan plan_;
};

/** The pieces of a body: one for each separate solid, as a pattern makes them, and with `boards` one for each board of a glued-up panel. */
std::vector<Piece> body_pieces(const Measuring &measuring, const eval::Body &body, const kernel::Shape &shape, const Piece &like, bool boards = true) {
    const auto *step = cut_step(measuring.plan(), body);
    const bool glued = boards && step && step->type == GLUE_UP;
    std::vector<std::pair<double, Sizes>> known; // copies are turned in any way, but have one volume
    std::vector<Piece> result;
    for (const auto &solid : kernel::solids(shape)) {
        const auto measured = kernel::volume_and_box(solid);
        const double volume = measured ? measured->volume : 0;
        auto found = std::ranges::find_if(known, [&](const auto &one) { return std::abs(one.first - volume) <= 1e-6 * volume; });
        if (found == known.end()) {
            const auto size = measuring.size(body, solid, like.stock);
            if (!size)
                continue;
            found = known.insert(known.end(), {volume, *size});
        }
        auto piece = like;
        piece.size = found->second;
        if (!glued) {
            result.push_back(std::move(piece));
            continue;
        }
        piece.name += ", board";
        for (const double width : boards_in(body, *step, piece.size.width)) {
            result.push_back(piece);
            result.back().size.width = width;
        }
    }
    return result;
}

bool close(const Sizes &a, const Sizes &b) {
    return std::abs(a.thickness - b.thickness) < SAME && std::abs(a.width - b.width) < SAME && std::abs(a.length - b.length) < SAME;
}

/** Adds a note to those of a row, each once. */
void add_note(std::string &notes, const std::string &note) {
    if (!note.empty() && (", " + notes + ", ").find(", " + note + ", ") == std::string::npos)
        notes += (notes.empty() ? "" : ", ") + note;
}

/** Largest first by thickness, width and length, as rounded so that equal ones stay in their order. */
bool larger(const Row &a, const Row &b) {
    const auto key = [](const Row &row) {
        return std::array{std::llround(row.size.thickness / SAME), std::llround(row.size.width / SAME), std::llround(row.size.length / SAME)};
    };
    return key(a) > key(b);
}

std::optional<double> number(const json::Object &object, std::string_view name) {
    const auto found = object.find(name);
    const auto *value = found == object.end() ? nullptr : found->second.as<double>();
    return value ? std::optional(*value) : std::nullopt;
}

/** The widest cut of the saws that the parts were cut with. */
std::optional<double> widest_kerf(const Model &model) {
    std::optional<double> widest;
    for (const auto &part : model.parts)
        for (const auto &feature : part->features)
            if (const auto saw = feature->params.find("saw"); saw != feature->params.end())
                if (const auto *all = saw->second.as<json::Object>())
                    if (const auto kerf = number(*all, "kerf"); kerf && *kerf <= MOST_KERF)
                        widest = std::max(widest.value_or(0), *kerf);
    return widest;
}

std::variant<Applied, Refusal> set_cut_list(const Model &before, const json::Value &args) {
    auto kept = before.cut_list ? *before.cut_list : json::Object{};
    for (const auto &[name, value] : *args.as<json::Object>())
        kept.insert_or_assign(name, value);
    if (const auto waste = number(kept, "waste"); waste && (*waste < 0 || *waste > 100))
        return Refusal{"The waste must be from 0 to 100 percent."};
    if (const auto kerf = number(kept, "kerf"); kerf && (*kerf < 0 || *kerf > MOST_KERF))
        return Refusal{"The kerf must be from 0 to " + length_text(MOST_KERF, before.units) + "."};
    if (json::write({kept}) == json::write({before.cut_list ? *before.cut_list : json::Object{}}))
        return Refusal{"The cut list is set like that already."};
    Applied result{before, "Cut list"};
    result.model.cut_list = std::make_shared<const json::Object>(std::move(kept));
    return result;
}

json::Value texts_of(const std::vector<std::string> &all) {
    json::Array list;
    for (const auto &one : all)
        list.push_back({one});
    return {std::move(list)};
}

bool wants_rough(const json::Value &args) {
    const auto *rough = args.member("rough");
    return rough && *rough->as<bool>();
}

/** `view:cut_list` in the schema. */
json::Value read_cut_list(const Model &model, const json::Value &args, const std::function<bool()> & /*stop*/) {
    const auto pieces = pieces_of(model);
    const auto settings = settings_of(model);
    json::Array groups;
    for (const auto &group : grouped(pieces.all, wants_rough(args))) {
        json::Array rows;
        for (const auto &row : group.rows) {
            json::Object one{{"name", {row.name}},
                             {"count", {static_cast<double>(row.count)}},
                             {"bodies", texts_of(row.bodies)},
                             {"size", to_json(row.size)},
                             {"shown", json::Value{json::Object{{"length", shown_length(row.size.length, model.units)},
                                                                {"width", shown_length(row.size.width, model.units)},
                                                                {"thickness", shown_length(row.size.thickness, model.units)}}}},
                             {"grain", {row.grain}}};
            if (!row.note.empty())
                one.emplace("note", json::Value{row.note});
            rows.push_back({std::move(one)});
        }
        json::Object one{{"rows", {std::move(rows)}}};
        if (group.stock)
            one.emplace("stock", stock_json(*group.stock));
        groups.push_back({std::move(one)});
    }
    return {json::Object{{"groups", {std::move(groups)}},
                         {"unfinished", texts_of(pieces.unfinished)},
                         {"madeOtherwise", texts_of(pieces.other)},
                         {"notPlaced", texts_of(pieces.not_placed)},
                         {"key", {layout_key(pieces, settings)}},
                         {"settings", to_json(settings, model.units)}}};
}

/** `view:cut_list_csv` in the schema. */
json::Value read_csv(const Model &model, const json::Value &args, const std::function<bool()> & /*stop*/) {
    return {json::Object{{"text", {csv_text(model, wants_rough(args))}}}};
}

/** A view that reads at once what another reads apart. */
template <core::ReadApart READ> json::Value at_once(const core::Session &session, const json::Value &args) {
    return READ(*session.document().snapshot(), args, [] { return false; });
}

} // namespace

CutSettings settings_of(const Model &model) {
    CutSettings settings;
    settings.kerf = widest_kerf(model).value_or(settings.kerf);
    if (!model.cut_list)
        return settings;
    settings.waste = number(*model.cut_list, "waste").value_or(settings.waste);
    settings.kerf = number(*model.cut_list, "kerf").value_or(settings.kerf);
    if (const auto keep = model.cut_list->find("keepGrain"); keep != model.cut_list->end() && keep->second.as<bool>())
        settings.keep_grain = *keep->second.as<bool>();
    return settings;
}

Pieces pieces_of(const Model &model) {
    const Measuring measuring(model);
    const auto longer = joints::longer_parts(model, joints::worked(model));
    std::set<std::string, std::less<>> cut;
    for (const auto &body : core::print::bodies_for(model, core::print::Output::cut_lists))
        cut.insert(body.id);
    const assembly::Placings placings(model);
    Pieces result;
    // Whether a part is made; one that is only a reference is meant to be left out, one that stands nowhere may be forgotten.
    const auto made = [&](const eval::Body &body, const std::string &name) {
        if (placings.forgotten(body.part) && std::ranges::find(result.not_placed, name) == result.not_placed.end())
            result.not_placed.push_back(name);
        return placings.of(body.part) > 0;
    };
    for (const auto &body : measuring.plan().bodies) {
        if (!body.merged_into.empty())
            continue;
        const auto name = core::body_name(model, body.id, body.name, body.part);
        const auto stock = stock_of(model, body);
        if (!cut.contains(body.id) || (stock && is_metal(form_of(*stock)))) { // metal has no board feet, grain or sheets (R-MACH-001)
            if (const auto process = core::print::process_of(model, measuring.plan(), body); stock && process != "ref" && process != "bought" && made(body, name))
                result.other.push_back(name);
            continue;
        }
        if (!made(body, name))
            continue;
        const auto shape = core::shape(model, body.id);
        const auto its = longer.find(body.id);
        const Piece like{.body = body.id,
                         .name = name,
                         .stock = stock,
                         .size = {},
                         .grain = stock && entry_of(*stock).grain,
                         .note = its == longer.end() ? std::string() : its->second.note,
                         .part = body.part,
                         .process = "cut",
                         .count = placings.of(body.part)};
        auto pieces = shape && *shape ? body_pieces(measuring, body, **shape, like) : std::vector<Piece>{};
        if (pieces.empty())
            result.unfinished.push_back(name);
        for (auto &piece : pieces)
            result.all.push_back(std::move(piece));
    }
    return result;
}

std::vector<Piece> each_made(const std::vector<Piece> &pieces) {
    std::vector<Piece> all;
    for (const auto &piece : pieces)
        for (std::size_t i = 0; i < piece.count; ++i) {
            all.push_back(piece);
            all.back().count = 1;
            all.back().again = i > 0;
        }
    return all;
}

Pieces drawn_parts(const Model &model, const std::function<bool()> &stop) {
    const Measuring measuring(model);
    const auto longer = joints::longer_parts(model, joints::worked(model));
    Pieces result;
    for (const auto &body : core::print::bodies_for(model, core::print::Output::parts_list)) {
        if (stop())
            return {};
        if (eval::model_footprints::origin_of(measuring.plan(), body))
            continue; // a part of the library, which says itself what it is
        const auto its = longer.find(body.id);
        const Piece like{.body = body.id,
                         .name = core::body_name(model, body.id, body.name, body.part),
                         .stock = stock_of(model, body),
                         .size = {},
                         .note = its == longer.end() ? std::string() : its->second.note,
                         .part = body.part,
                         .process = core::print::process_of(model, measuring.plan(), body)};
        const auto shape = core::shape(model, body.id);
        auto pieces = shape && *shape ? body_pieces(measuring, body, **shape, like, false) : std::vector<Piece>{};
        if (pieces.empty()) { // it is needed all the same
            result.unfinished.push_back(like.name);
            pieces.push_back(like);
        }
        for (auto &piece : pieces)
            result.all.push_back(std::move(piece));
    }
    return result;
}

std::vector<Group> grouped(const std::vector<Piece> &pieces, bool rough) {
    std::vector<Group> groups;
    for (const auto &piece : pieces) {
        auto group = std::ranges::find_if(groups, [&](const Group &one) { return piece.stock && one.stock ? one.stock->id == piece.stock->id : !piece.stock && !one.stock; });
        if (group == groups.end())
            group = groups.insert(groups.end(), {.stock = piece.stock, .rows = {}});
        auto size = piece.size;
        if (rough && piece.stock && form_of(*piece.stock) == "rough") {
            size.thickness += ROUGH_THICKER;
            size.length += ROUGH_LONGER;
        }
        auto row = std::ranges::find_if(group->rows, [&](const Row &one) { return close(one.size, size) && one.grain == piece.grain; });
        if (row == group->rows.end())
            row = group->rows.insert(group->rows.end(), {.name = piece.name, .count = 0, .bodies = {}, .size = size, .grain = piece.grain, .note = {}});
        row->count += piece.count;
        add_note(row->note, piece.note);
        if (std::ranges::find(row->bodies, piece.body) == row->bodies.end())
            row->bodies.push_back(piece.body);
    }
    for (auto &group : groups)
        std::ranges::stable_sort(group.rows, larger);
    std::ranges::stable_partition(groups, [](const Group &one) { return one.stock != nullptr; });
    return groups;
}

std::string csv_text(const Model &model, bool rough) {
    const bool metric = model.units == core::Units::mm;
    const std::string unit = metric ? " (mm)" : " (in)";
    std::vector<std::string> header{"Part", "Quantity", "Stock"};
    if (!metric)
        header.insert(header.end(), {"Thickness", "Width", "Length"});
    header.insert(header.end(), {"Thickness" + unit, "Width" + unit, "Length" + unit, "Grain", "Notes"});
    auto text = core::csv::line(header);
    for (const auto &group : grouped(pieces_of(model).all, rough))
        for (const auto &row : group.rows) {
            std::vector<std::string> fields{core::csv::field(row.name), std::to_string(row.count), core::csv::field(group.stock ? group.stock->name : std::string())};
            const std::array sides{row.size.thickness, row.size.width, row.size.length};
            if (!metric)
                for (const double side : sides)
                    fields.push_back(core::show_length(side, {.units = core::Units::inch_fractions}).text);
            for (const double side : sides)
                fields.push_back(decimals(metric ? side : side / INCH));
            fields.emplace_back(row.grain ? "along the length" : "");
            fields.push_back(core::csv::field(row.note));
            text += core::csv::line(fields);
        }
    return text;
}

bool same_size(const Sizes &a, const Sizes &b) { return close(a, b); }

std::string layout_key(const Pieces &pieces, const CutSettings &settings) {
    eval::Hasher hash;
    hash.add(settings.kerf).add(static_cast<std::uint64_t>(settings.keep_grain));
    for (const auto &piece : pieces.all) {
        if (!piece.stock || form_of(*piece.stock) != "sheet")
            continue;
        const auto sheet = values_of(*piece.stock);
        hash.add(piece.stock->id).add(piece.stock->name).add(sheet.length).add(sheet.width).add(piece.body).add(piece.name);
        for (const double side : {piece.size.thickness, piece.size.width, piece.size.length})
            hash.add(static_cast<double>(std::llround(side / SAME)));
        hash.add(static_cast<std::uint64_t>(piece.grain));
        if (piece.count != 1) // a layout from before parts were counted as they are placed keeps its key
            hash.add(static_cast<std::uint64_t>(piece.count));
    }
    return eval::text_of(hash.key());
}

std::string form_of(const core::Source &stock) { return entry_of(stock).form; }

Sizes values_of(const core::Source &stock) {
    const auto value = [&](std::string_view name) {
        const auto found = stock.values.find(name);
        return found == stock.values.end() ? 0 : found->second;
    };
    return {.thickness = value("thickness"), .width = value("width"), .length = value("length"), .wall = value("wall")};
}

json::Value stock_json(const core::Source &stock) { return {json::Object{{"id", {stock.id}}, {"name", {stock.name}}, {"form", {form_of(stock)}}}}; }

json::Value to_json(const CutSettings &settings, core::Units units) {
    json::Object result{{"waste", {settings.waste}}, {"kerf", {settings.kerf}}, {"kerfShown", shown_length(settings.kerf, units)}, {"keepGrain", {settings.keep_grain}}};
    if (settings.waste == FAS || settings.waste == COMMON)
        result.emplace("grade", json::Value{std::string(settings.waste == FAS ? "fas" : "common")});
    return {std::move(result)};
}

std::vector<core::Command> cut_list_commands() { return {{"set_cut_list", &set_cut_list}}; }

std::vector<core::NamedView> cut_list_views() {
    return {{"cut_list", &at_once<&read_cut_list>},
            {"cut_list_csv", &at_once<&read_csv>},
            {"lumber_order", &at_once<&read_lumber_order>},
            {"sheet_layout", &at_once<&read_sheet_layout>}};
}

std::vector<core::ApartView> cut_list_apart_views() {
    return {{"cut_list", &read_cut_list}, {"cut_list_csv", &read_csv}, {"lumber_order", &read_lumber_order}, {"sheet_layout", &read_sheet_layout}};
}

} // namespace stock
