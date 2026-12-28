#include "core/stock/library.h"

#include "core/disk.h"
#include "core/in_time.h"
#include "core/library/space.h"
#include "core/library/space_files.h"
#include "core/params/parameters.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <functional>
#include <initializer_list>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <variant>
#include <vector>

namespace stock {
namespace {

constexpr unsigned char BYTES[] = { // unsigned: the files are UTF-8, as `×`
#include "stock.inc" // made by CMake: the files of data/stock, each with a zero at the end
};

constexpr double INCH = 25.4;
constexpr std::string_view FOLDER = "stock";
constexpr std::string_view BY_HAND = "Sizes entered by hand";

/** A size of a stock: its name in files, where it is, and what messages call it. */
struct Field {
    const char *name;
    double Sizes::*member;
    const char *said;
};
constexpr std::array<Field, 4> FIELDS{{{"thickness", &Sizes::thickness, "actual thickness"},
                                       {"width", &Sizes::width, "actual width"},
                                       {"length", &Sizes::length, "length"},
                                       {"wall", &Sizes::wall, "wall"}}};

/** A form of metal: its name in files, what people call it, whether it is as thick as it is wide, and whether it has a wall. */
struct Shape {
    std::string_view form, name;
    bool even, tube;
};
constexpr std::array<Shape, 7> SHAPES{{{"bar", "Flat bar", false, false},
                                       {"plate", "Plate", false, false},
                                       {"round", "Round bar", true, false},
                                       {"square", "Square bar", true, false},
                                       {"round_tube", "Round tube", true, true},
                                       {"square_tube", "Square tube", true, true},
                                       {"angle", "Angle", false, false}}};
constexpr std::string_view PLATE = "plate";
constexpr const char *ANY_METAL = "Metal"; ///< The material of a metal in no alloy yet.

/** The shape of a metal; null for wood. */
const Shape *shape_of(std::string_view form) {
    const auto found = std::ranges::find(SHAPES, form, &Shape::form);
    return found == SHAPES.end() ? nullptr : &*found;
}

/** Whether a stock of a form must have a size. */
bool needs(std::string_view form, const Field &field) {
    const auto *shape = shape_of(form);
    if (field.member == &Sizes::wall)
        return shape && shape->tube;
    if (field.member == &Sizes::length)
        return !shape;
    return field.member == &Sizes::thickness || form != PLATE;
}

const std::string *text(const json::Value &value, std::string_view name) {
    const auto *member = value.member(name);
    return member ? member->as<std::string>() : nullptr;
}

/** Why a length is none, or nothing. */
std::optional<std::string> length_problem(double value, const std::string &said) {
    if (!(value > 0))
        return "The " + said + " must be more than 0";
    if (value < core::params::SHORTEST || value > core::params::LONGEST)
        return "The " + said + " must be more than 0.001 mm and at most 1 km";
    return std::nullopt;
}

/** Reads the sizes that are there into those that are known; the reason when one cannot be used. */
std::optional<std::string> read_sizes(const json::Value *given, double unit, bool actual, Sizes &sizes) {
    if (!given)
        return std::nullopt;
    if (!given->as<json::Object>())
        return std::string(actual ? "`actual`" : "`nominal`") + " must be an object with thickness, width, length and wall.";
    for (const auto &field : FIELDS) {
        const auto *value = given->member(field.name);
        if (!value)
            continue;
        const auto said = actual ? std::string(field.said) : std::string("nominal ") + field.name;
        const auto *number = value->as<double>();
        if (!number)
            return "The " + said + " must be a number.";
        if (auto problem = length_problem(*number * unit, said))
            return *problem + ".";
        sizes.*field.member = *number * unit;
    }
    return std::nullopt;
}

/** `1/4 × 2 in` of a flat bar, `1 in, wall 1/8 in` of a tube, `1 × 1 × 1/8 in` of an angle: the section as a shop writes it. */
std::string cross_text(std::string_view form, const Sizes &sizes, core::Units units) {
    const std::string by = " \xC3\x97 "; // a multiplication sign
    const auto thickness = plain_length(sizes.thickness, units), width = plain_length(sizes.width, units);
    const auto unit = units == core::Units::mm ? std::string(" mm") : std::string(" in");
    const auto *shape = shape_of(form);
    if (form == "board" || form == "bar")
        return thickness + by + width + unit;
    if (form == "angle")
        return width + by + width + by + thickness + unit;
    if (shape && shape->tube)
        return width + unit + ", wall " + plain_length(sizes.wall, units) + unit;
    return (shape && shape->even ? width : thickness) + unit;
}

/** A stock from its JSON, on top of what is known of it; the reason when it cannot be used. */
std::variant<Entry, std::string> read_entry(const json::Value &value, const Entry *known) {
    const auto *id = text(value, "id");
    if (!id || id->empty())
        return std::string("`id` is missing or not a text.");
    Entry entry = known ? *known : Entry{};
    entry.id = *id;
    if (known)
        entry.source = BY_HAND; // unless the file names its own
    for (const auto &[name, member] : std::initializer_list<std::pair<const char *, std::string Entry::*>>{
             {"name", &Entry::name}, {"form", &Entry::form}, {"material", &Entry::material}, {"sold", &Entry::sold},
             {"source", &Entry::source}, {"link", &Entry::link}, {"note", &Entry::note}}) {
        if (!value.member(name))
            continue;
        const auto *words = text(value, name);
        if (!words)
            return "`" + std::string(name) + "` must be a text.";
        entry.*member = *words;
    }
    if (const auto *grain = value.member("grain")) {
        if (!grain->as<bool>())
            return std::string("`grain` must be true or false.");
        entry.grain = *grain->as<bool>();
    }
    if (const auto *alloys = value.member("alloys")) {
        const auto *list = alloys->as<json::Array>();
        if (!list || std::ranges::any_of(*list, [](const auto &one) { return !one.template as<std::string>() || one.template as<std::string>()->empty(); }))
            return std::string("`alloys` must be a list of texts.");
        entry.alloys.clear();
        for (const auto &one : *list)
            entry.alloys.push_back(*one.as<std::string>());
    }
    const auto *unit = text(value, "unit");
    if (value.member("unit") && (!unit || (*unit != "in" && *unit != "mm")))
        return std::string("`unit` must be mm or in.");
    const double scale = unit && *unit == "in" ? INCH : 1;
    if (unit)
        entry.unit = *unit;
    if (auto problem = read_sizes(value.member("nominal"), scale, false, entry.nominal))
        return *problem;
    if (auto problem = read_sizes(value.member("actual"), scale, true, entry.actual))
        return *problem;
    if (entry.name.empty())
        return std::string("`name` is missing.");
    if (entry.form != "board" && entry.form != "sheet" && entry.form != "rough" && !is_metal(entry.form))
        return std::string("`form` must be board, sheet, rough, bar, plate, round, square, round_tube, square_tube or angle.");
    if (const auto *shape = shape_of(entry.form); shape && shape->even) { // one size says both
        const auto *actual = value.member("actual");
        const bool thick = actual && actual->member("thickness"), wide = actual && actual->member("width");
        if (thick != wide)
            (thick ? entry.actual.width : entry.actual.thickness) = thick ? entry.actual.thickness : entry.actual.width;
    }
    for (const auto &field : FIELDS)
        if (needs(entry.form, field) && !(entry.actual.*field.member > 0))
            return "The " + std::string(field.said) + " is missing.";
    if (auto problem = section_problem(entry.form, entry.actual))
        return *problem + ".";
    if (is_metal(entry.form) && entry.material.empty())
        entry.material = ANY_METAL;
    if (entry.source.empty())
        return std::string("`source` is missing: it says where the sizes come from.");
    if (!(entry.nominal.thickness > 0))
        entry.nominal.thickness = entry.actual.thickness;
    if (!(entry.nominal.width > 0))
        entry.nominal.width = entry.actual.width;
    if (entry.sold.empty()) {
        const auto units = scale == INCH ? core::Units::inch_fractions : core::Units::mm;
        entry.sold = is_metal(entry.form) ? cross_text(entry.form, entry.actual, units) : length_text(entry.nominal.thickness, units);
    }
    if (known)
        entry.below = known->actual;
    return entry;
}

/** The stocks of a file, each with what the file says for all of them; the reason when it holds none. */
std::variant<std::vector<json::Value>, std::string> stocks_of(const core::ProfileFile &file) {
    auto content = core::json_of(file);
    if (auto *problem = std::get_if<std::string>(&content))
        return std::move(*problem);
    auto &value = std::get<json::Value>(content);
    if (!value.as<json::Object>())
        return std::string("The file holds no JSON object.");
    const auto *entries = value.member("entries");
    if (!entries)
        return std::vector<json::Value>{std::move(value)};
    if (!entries->as<json::Array>())
        return std::string("`entries` must be a list.");
    auto shared = *value.as<json::Object>();
    shared.erase("entries");
    std::vector<json::Value> result;
    for (const auto &one : *entries->as<json::Array>()) {
        if (!one.as<json::Object>())
            return std::string("Each of `entries` must be an object.");
        auto whole = *one.as<json::Object>();
        whole.insert(shared.begin(), shared.end());
        result.push_back({std::move(whole)});
    }
    return result;
}

/** Puts the files of one layer over the stocks. A file with a fault in it counts for nothing. */
void add_layer(Library &library, const std::vector<core::ProfileFile> &files, Owner owner) {
    const auto before = library.entries; // what a layer says twice does not hide the sizes below
    Library below;
    below.entries = before;
    std::map<std::string, std::string, std::less<>> file_of;
    for (const auto &file : files) {
        const auto fault = [&](std::string reason) { library.faulty.push_back({.file = file.name, .reason = std::move(reason)}); };
        auto stocks = stocks_of(file);
        if (auto *problem = std::get_if<std::string>(&stocks)) {
            fault(std::move(*problem));
            continue;
        }
        std::vector<Entry> read;
        std::optional<std::string> problem;
        for (const auto &one : std::get<std::vector<json::Value>>(stocks)) {
            const auto *id = text(one, "id");
            auto entry = read_entry(one, id ? find(below, *id) : nullptr);
            if (auto *reason = std::get_if<std::string>(&entry))
                problem = std::move(*reason);
            else if (const auto other = file_of.find(*id); other != file_of.end())
                problem = "`id` is " + *id + ", which " + other->second + " has too.";
            if (problem)
                break;
            read.push_back(std::get<Entry>(std::move(entry)));
        }
        if (problem) {
            fault(std::move(*problem));
            continue;
        }
        for (auto &entry : read) {
            entry.owner = owner;
            entry.file = file.name;
            file_of.emplace(entry.id, file.name);
            const auto known = std::ranges::find(library.entries, entry.id, &Entry::id);
            if (known != library.entries.end())
                *known = std::move(entry);
            else
                library.entries.push_back(std::move(entry));
        }
    }
}

std::optional<std::vector<core::ProfileFile>> files_in(const std::string &folder) {
    return core::read_json_files(folder, FOLDER, "The file is too large for a stock.");
}

std::string_view unit_text(core::Units units) { return units == core::Units::mm ? " mm" : " in"; }

/** `baltic-birch-18-mm` from "Baltic birch, 18 mm". */
std::string id_from(std::string_view name) {
    std::string result;
    for (const char c : name) {
        const char lower = c >= 'A' && c <= 'Z' ? char(c - 'A' + 'a') : c;
        if ((lower >= 'a' && lower <= 'z') || (lower >= '0' && lower <= '9'))
            result += lower;
        else if (!result.empty() && result.back() != '-')
            result += '-';
        if (result.size() == 48)
            break;
    }
    while (result.ends_with('-'))
        result.pop_back();
    return result.empty() ? "stock" : result;
}

std::string trimmed(const std::string &text) {
    const auto first = text.find_first_not_of(" \t\r\n");
    return first == std::string::npos ? std::string() : text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1);
}

/** The file of a folder that says something about a stock. */
struct Found {
    std::string file;
    json::Value content; ///< The stock itself when it is alone in the file.
    bool alone = true;
};

std::optional<Found> file_with(const std::vector<core::ProfileFile> &files, std::string_view id) {
    for (const auto &file : files) {
        const auto stocks = stocks_of(file);
        const auto *list = std::get_if<std::vector<json::Value>>(&stocks);
        if (!list)
            continue;
        for (const auto &one : *list)
            if (const auto *own = text(one, "id"); own && *own == id)
                return Found{file.name, one, !std::get<json::Value>(core::json_of(file)).member("entries")};
    }
    return std::nullopt;
}

core::Refusal in_a_list(const Found &found) {
    return core::Refusal{"This stock is in the file " + found.file + " with others. Change it there."};
}

/** A new stock as its file has it. A metal is sold as what its sizes say, in any alloy. */
json::Object new_entry(const Entry &base, const std::string &name, const std::string &unit) {
    if (is_metal(base.form)) {
        json::Object actual;
        const auto in_mm = to_json(base.actual);
        for (const auto &[size, value] : *in_mm.as<json::Object>())
            actual.emplace(size, json::Value{*value.as<double>() / (unit == "in" ? INCH : 1)});
        return {{"name", {name}},
                {"form", {base.form}},
                {"material", {std::string(ANY_METAL)}},
                {"unit", {unit.empty() ? std::string("mm") : unit}},
                {"actual", {std::move(actual)}},
                {"source", {std::string(BY_HAND)}}};
    }
    return {{"name", {name}},
            {"form", {base.form}},
            {"material", {base.material}},
            {"grain", {base.grain}},
            {"nominal", to_json(base.nominal)},
            {"actual", to_json(base.actual)},
            {"sold", {base.sold}},
            {"source", {std::string(BY_HAND)}}};
}

} // namespace

bool is_metal(std::string_view form) { return shape_of(form) != nullptr; }

std::string shape_name(std::string_view form) {
    const auto *shape = shape_of(form);
    return shape ? std::string(shape->name) : std::string();
}

std::optional<std::string> section_problem(std::string_view form, const Sizes &sizes) {
    const auto *shape = shape_of(form);
    if (!shape)
        return std::nullopt;
    if (shape->even && std::abs(sizes.thickness - sizes.width) > core::params::SHORTEST)
        return "The thickness and the width of this stock must be the same";
    if (shape->tube && !(sizes.wall < sizes.width / 2))
        return "The wall must be less than half the width of the tube";
    if (form == "angle" && !(sizes.thickness < sizes.width))
        return "The thickness must be less than the leg of the angle";
    return std::nullopt;
}

void even_out(std::string_view form, std::map<std::string, double, std::less<>> &actual) {
    const auto *shape = shape_of(form);
    if (!shape || !shape->even)
        return;
    const auto thickness = actual.find("thickness"), width = actual.find("width");
    if (thickness == actual.end() && width != actual.end())
        actual.emplace("thickness", width->second);
    else if (width == actual.end() && thickness != actual.end())
        actual.emplace("width", thickness->second);
}

std::vector<std::string> alloys_of(const Entry &entry) {
    if (!is_metal(entry.form))
        return {};
    if (!entry.alloys.empty())
        return entry.alloys;
    if (!entry.material.empty() && entry.material != ANY_METAL)
        return {entry.material};
    static const std::vector<std::string> known = [] {
        std::vector<std::string> all;
        for (const auto &one : builtin_library().entries)
            for (const auto &alloy : one.alloys)
                if (std::ranges::find(all, alloy) == all.end())
                    all.push_back(alloy);
        return all;
    }();
    return known;
}

Entry in_alloy(const Entry &entry, const std::string &alloy) {
    auto result = entry;
    result.id += "-" + id_from(alloy);
    result.name += ", " + alloy;
    result.material = alloy;
    return result;
}

std::string decimals(double value) {
    char digits[48];
    std::snprintf(digits, sizeof digits, "%.3f", value);
    std::string result = digits;
    result.erase(result.find_last_not_of('0') + 1);
    if (result.ends_with('.'))
        result.pop_back();
    return result;
}

std::string plain_length(double length, core::Units units) {
    if (units == core::Units::mm)
        return decimals(length);
    const double inches = length / INCH;
    const double parts = inches * 32;
    if (units == core::Units::inch_fractions && std::abs(parts - std::round(parts)) < 32 * 0.0005 && std::round(parts) > 0)
        return core::show_length(std::round(parts) / 32 * INCH, {units}).text;
    return decimals(inches);
}

const Library &builtin_library() {
    static const Library loaded = [] {
        Library result;
        add_layer(result, core::embedded_files({reinterpret_cast<const char *>(BYTES), sizeof BYTES}), Owner::built_in);
        if (!result.faulty.empty()) // the tests read them, so a fault here is one of the build
            throw std::logic_error("A built-in stock cannot be used: " + result.faulty.front().reason);
        for (auto &entry : result.entries)
            entry.file.clear();
        return result;
    }();
    return loaded;
}

std::optional<SpaceFiles> read_space(const std::string &space_folder) {
    auto files = files_in(space_folder);
    if (!files)
        return std::nullopt;
    const auto refusal = refuse_space(space_folder);
    return SpaceFiles{*std::move(files), refusal ? refusal->reason : std::string()};
}

Library load_library(const Reading &reading, const ReadSpace &read) {
    auto result = builtin_library();
    if (!reading.space.empty()) {
        std::optional<SpaceFiles> space;
        if (reading.try_space)
            space = core::in_time<SpaceFiles>([read, folder = reading.space] { return read(folder); }, reading.patience);
        result.state = space ? "reached" : reading.try_space ? "offline" : "waiting";
        result.refused = space ? space->refused : "The space folder cannot be reached.";
        if (space && !reading.cache.empty())
            library::write_copy(reading.cache, reading.space, space->files); // without it, only the next time offline is poorer
        if (!space && !reading.cache.empty())
            if (auto copy = library::read_copy(reading.cache, reading.space))
                space = SpaceFiles{*std::move(copy)};
        if (space)
            add_layer(result, space->files, Owner::space);
    }
    if (!reading.member.empty())
        if (const auto own = files_in(reading.member))
            add_layer(result, *own, Owner::member);
    return result;
}

const Entry *find(const Library &library, std::string_view id) {
    const auto found = std::ranges::find(library.entries, id, &Entry::id);
    return found == library.entries.end() ? nullptr : &*found;
}

std::optional<std::string> size_problem(const std::map<std::string, double, std::less<>> &actual) {
    for (const auto &[name, value] : actual) {
        const auto field = std::ranges::find(FIELDS, std::string_view(name), [](const Field &one) { return std::string_view(one.name); });
        if (field == FIELDS.end())
            return name + " is no size of a stock";
        if (auto problem = length_problem(value, field->said))
            return problem;
    }
    return std::nullopt;
}

std::optional<core::Refusal> save(const std::string &folder, const Change &change, std::string *id) {
    if (folder.empty())
        return core::Refusal{"There is no folder for your own stocks."};
    if (auto problem = size_problem(change.actual))
        return core::Refusal{*problem};
    const auto files = files_in(folder).value_or(std::vector<core::ProfileFile>{});
    auto known = builtin_library();
    add_layer(known, files, Owner::member);
    auto sizes = change.actual;
    const auto *of = change.id.empty() && change.base ? &*change.base : find(known, change.id.empty() ? change.like : change.id);
    if (of) {
        even_out(of->form, sizes);
        auto together = of->actual;
        for (const auto &field : FIELDS)
            if (const auto given = sizes.find(field.name); given != sizes.end())
                together.*field.member = given->second;
        if (auto problem = section_problem(of->form, together))
            return core::Refusal{*problem};
    }
    std::string own_id = change.id, file;
    json::Object content;
    if (own_id.empty()) {
        const auto name = trimmed(change.name);
        if (name.empty())
            return core::Refusal{"A stock needs a name"};
        if (std::ranges::any_of(known.entries, [&](const Entry &one) { return one.name == name; }))
            return core::Refusal{"There is already a stock called " + name + " in this library."};
        const auto *like = change.base ? &*change.base : find(known, change.like);
        if (!like)
            return core::Refusal{"There is no stock " + change.like + "."};
        const auto wanted = id_from(name);
        own_id = wanted;
        for (int number = 2; find(known, own_id); ++number)
            own_id = wanted + "-" + std::to_string(number);
        content = new_entry(*like, name, change.unit);
        file = own_id + ".json";
    } else if (auto found = file_with(files, own_id)) {
        if (!found->alone)
            return in_a_list(*found);
        content = *found->content.as<json::Object>();
        file = found->file;
    } else {
        file = id_from(own_id) + ".json";
    }
    content["id"] = {own_id};
    const auto unit = content.contains("unit") && content["unit"].as<std::string>() && *content["unit"].as<std::string>() == "in" ? INCH : 1.0;
    const auto *before = content.contains("actual") ? content["actual"].as<json::Object>() : nullptr;
    auto actual = before ? *before : json::Object{};
    for (const auto &[name, value] : sizes)
        actual[name] = {value / unit};
    content["actual"] = {std::move(actual)};
    if (id)
        *id = own_id;
    const auto place = disk::native(folder) / FOLDER;
    std::error_code error;
    std::filesystem::create_directories(place, error);
    if (error)
        return core::Refusal{"The folder for the stocks cannot be made: " + error.message()};
    return disk::replace(disk::utf8(place / disk::native(file)), json::write_lines({std::move(content)}), disk::real());
}

std::optional<core::Refusal> remove(const std::string &folder, std::string_view id) {
    const auto files = files_in(folder);
    if (!files)
        return core::Refusal{"The folder with the stocks cannot be reached."};
    const auto found = file_with(*files, id);
    if (!found)
        return std::nullopt;
    if (!found->alone)
        return in_a_list(*found);
    std::error_code error;
    std::filesystem::remove(disk::native(folder) / FOLDER / disk::native(found->file), error);
    if (error)
        return core::Refusal{"The file " + found->file + " cannot be deleted: " + error.message()};
    return std::nullopt;
}

std::optional<core::Refusal> refuse_space(const std::string &space_folder) {
    std::error_code error;
    if (space_folder.empty())
        return core::Refusal{"There is no space folder."};
    if (!std::filesystem::is_directory(disk::native(space_folder), error))
        return core::Refusal{"The space folder cannot be reached."};
    if (library::space_files::asks_for_approval(space_folder)) {
        if (!library::may_approve(space_folder))
            return core::Refusal{"Your space approves what everyone uses. Keep the sizes in your own library, or ask an admin of the space."};
        return std::nullopt;
    }
    if (!library::space_files::may_write(space_folder, FOLDER))
        return core::Refusal{"You cannot write to the space folder."};
    return std::nullopt;
}

std::string length_text(double length, core::Units units) { return plain_length(length, units) + std::string(unit_text(units)); }

json::Value shown_length(double length, core::Units units) {
    return {json::Object{{"text", {length_text(length, units)}},
                         {"exact", {length_text(length, units == core::Units::mm ? units : core::Units::inch_decimals)}}}};
}

json::Value texts(std::string_view form, const Sizes &sizes, core::Units units) {
    const std::string by = " \xC3\x97 "; // a multiplication sign
    const auto width = plain_length(sizes.width, units), length = plain_length(sizes.length, units);
    const auto unit = std::string(unit_text(units));
    const auto each = [&](double size) { return is_metal(form) && !(size > 0) ? std::string() : length_text(size, units); };
    // The same with decimals, for a fraction that the pointer rests on (UXR-WOOD-001 C1).
    const auto exact_units = units == core::Units::mm ? units : core::Units::inch_decimals;
    const auto exact = cross_text(form, sizes, exact_units), cross = cross_text(form, sizes, units);
    json::Object result{{"cross", {cross}},
                        {"rest", {form == "sheet" ? width + by + length : form == "board" ? length + unit : std::string()}},
                        {"exact", {exact == cross ? std::string() : exact}},
                        {"thickness", {each(sizes.thickness)}},
                        {"width", {each(sizes.width)}},
                        {"length", {each(sizes.length)}}};
    if (sizes.wall > 0)
        result.emplace("wall", json::Value{each(sizes.wall)});
    return {std::move(result)};
}

json::Value to_json(const Sizes &sizes) {
    json::Object result;
    for (const auto &field : FIELDS)
        if (sizes.*field.member > 0)
            result.emplace(field.name, json::Value{sizes.*field.member});
    return {std::move(result)};
}

Sizes sizes_of(const json::Value *value) {
    Sizes result;
    for (const auto &field : FIELDS)
        if (const auto *one = value ? value->member(field.name) : nullptr; one && one->as<double>())
            result.*field.member = *one->as<double>();
    return result;
}

json::Value source_json(const Entry &entry) {
    json::Object result{{"id", {entry.id}},
                        {"name", {entry.name}},
                        {"values", to_json(entry.actual)},
                        {"actual", to_json(entry.actual)},
                        {"nominal", to_json(entry.nominal)},
                        {"form", {entry.form}},
                        {"material", {entry.material}},
                        {"sold", {entry.sold}},
                        {"grain", {entry.grain}},
                        {"source", {entry.source}}};
    if (!entry.note.empty())
        result.emplace("note", json::Value{entry.note});
    return {std::move(result)};
}

Entry entry_of(const core::Source &source) {
    const json::Value kept{source.unknown};
    const auto words = [&](std::string_view name) {
        const auto *found = text(kept, name);
        return found ? *found : std::string();
    };
    Entry entry{.id = source.id, .name = source.name, .form = words("form"), .material = words("material"), .sold = words("sold"),
                .nominal = sizes_of(kept.member("nominal")), .actual = {}, .source = words("source"), .link = {}, .note = words("note")};
    if (const auto *grain = kept.member("grain"); grain && grain->as<bool>())
        entry.grain = *grain->as<bool>();
    entry.actual = sizes_of(kept.member("actual"));
    for (const auto &field : FIELDS)
        if (const auto found = source.values.find(field.name); found != source.values.end() && !(entry.actual.*field.member > 0))
            entry.actual.*field.member = found->second;
    if (const auto *below = kept.member("library"))
        entry.below = sizes_of(below);
    return entry;
}

json::Value to_json(const Library &library) {
    json::Array list, problems;
    for (const auto &entry : library.entries) {
        json::Object one{{"id", {entry.id}},
                         {"name", {entry.name}},
                         {"form", {entry.form}},
                         {"material", {entry.material}},
                         {"sold", {entry.sold}},
                         {"grain", {entry.grain}},
                         {"source", {entry.source}},
                         {"link", {entry.link}},
                         {"note", {entry.note}},
                         {"unit", {entry.unit}},
                         {"owner", {std::string(entry.owner == Owner::built_in ? "builtIn" : entry.owner == Owner::space ? "space" : "mine")}},
                         {"nominal", to_json(entry.nominal)},
                         {"actual", to_json(entry.actual)},
                         {"mm", texts(entry.form, entry.actual, core::Units::mm)},
                         {"in", texts(entry.form, entry.actual, core::Units::inch_fractions)},
                         {"stock", source_json(entry)}};
        if (entry.below)
            one.emplace("below", json::Value{json::Object{{"actual", to_json(*entry.below)},
                                                          {"mm", texts(entry.form, *entry.below, core::Units::mm)},
                                                          {"in", texts(entry.form, *entry.below, core::Units::inch_fractions)}}});
        json::Array alloys;
        for (const auto &alloy : alloys_of(entry)) {
            const auto chosen = in_alloy(entry, alloy);
            alloys.push_back({json::Object{{"id", {chosen.id}}, {"name", {chosen.name}}, {"material", {alloy}}}});
        }
        if (!alloys.empty())
            one.emplace("alloys", json::Value{std::move(alloys)});
        list.push_back({std::move(one)});
    }
    for (const auto &faulty : library.faulty)
        problems.push_back({json::Object{{"file", {faulty.file}}, {"reason", {faulty.reason}}}});
    return {json::Object{{"stocks", {std::move(list)}},
                         {"problems", {std::move(problems)}},
                         {"state", {library.state}},
                         {"refused", {library.refused}}}};
}

} // namespace stock
