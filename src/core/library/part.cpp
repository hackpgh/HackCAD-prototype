/**
 * @file
 * Reading library parts (R-LIB-001 C1 to C5): every fault refused with its name, nothing run, loaded or followed.
 */
#include "core/library/part.h"

#include "core/disk.h"
#include "core/eval/steps.h"
#include "core/model.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstddef>
#include <filesystem>
#include <functional>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <variant>
#include <vector>

namespace library {
namespace {

constexpr unsigned char BYTES[] = { // unsigned: the files are UTF-8, as `×` in `M3 × 8`
#include "library.inc" // made by CMake: the files of data/library, each with a zero at the end
};

using core::Refusal;

/** Members that would hold something to run; never read (C3). */
constexpr std::array SCRIPTS = {"script", "scripts", "macro", "macros", "code", "program", "exec", "execute", "run", "eval",
                                "javascript", "python", "lua", "shell", "command", "commands", "plugin", "onload"};

/** The members of a part file, of its metadata, its connectors and its footprint (C3: no other kind of entry). */
const std::set<std::string, std::less<>> TOP = {"format", "id",    "version",    "name",      "shelf",   "exposed",
                                                "parameters", "part", "sizes", "connectors", "footprint", "metadata", "settings", "machine",
                                                "counts", "top"};
const std::set<std::string, std::less<>> MACHINE = {"travel", "feet"};
const std::set<std::string, std::less<>> TRAVEL = {"from", "to"};
const std::set<std::string, std::less<>> FOOT = {"at", "size"};
const std::set<std::string, std::less<>> METADATA = {"source", "standard", "tags", "bom",   "supplier", "owner",
                                                     "licence", "bought", "mode", "date", "process", "screw"};
const std::set<std::string, std::less<>> COUNT = {"along", "every"};
const std::set<std::string, std::less<>> SETTING_INFO = {"label", "smallest", "largest"};
const std::set<std::string, std::less<>> CONNECTOR = {"name", "kind", "at", "direction"};
const std::set<std::string, std::less<>> CUT = {"shape", "diameter", "diameter2", "top", "depth", "x", "y", "length", "fit",
                                                "count", "stepX", "stepY", "corner"};

std::string lower(std::string_view text) {
    std::string result(text);
    for (auto &c : result)
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return result;
}

/** A text that leads somewhere else: an address on the web or a file. */
bool is_link(std::string_view text) {
    const auto low = lower(text);
    return low.find("://") != std::string::npos || low.starts_with("www.") || low.starts_with("file:") || low.starts_with("data:") ||
           low.starts_with("javascript:") || low.starts_with("\\\\");
}

/** A script or a link anywhere in the file (C3), with the name of the member that holds it. */
std::optional<Refusal> active_content(const json::Value &value, std::string_view where) {
    if (const auto *text = value.as<std::string>())
        return is_link(*text) ? std::optional(Refusal{"It holds a link (\"" + std::string(where) +
                                                      "\"). A library part is data only; HackCAD follows no link in it."})
                              : std::nullopt;
    if (const auto *list = value.as<json::Array>())
        for (const auto &item : *list)
            if (auto found = active_content(item, where))
                return found;
    if (const auto *object = value.as<json::Object>())
        for (const auto &[key, member] : *object) {
            if (std::find(SCRIPTS.begin(), SCRIPTS.end(), lower(key)) != SCRIPTS.end())
                return Refusal{"It holds a script (\"" + key + "\"). A library part is data only; HackCAD runs nothing in it."};
            if (auto found = active_content(member, key))
                return found;
        }
    return std::nullopt;
}

/** The first member of an object that is not one of `known`. */
std::optional<Refusal> unknown_entry(const json::Value &object, const std::set<std::string, std::less<>> &known, std::string_view of) {
    for (const auto &[key, member] : *object.as<json::Object>())
        if (known.count(key) == 0)
            return Refusal{"Unknown entry \"" + key + "\" in " + std::string(of) + ". This HackCAD reads only the entries that it knows."};
    return std::nullopt;
}

std::string text(const json::Value &object, std::string_view name) {
    const auto *member = object.member(name);
    const auto *found = member ? member->as<std::string>() : nullptr;
    return found ? *found : std::string();
}

std::vector<std::string> texts(const json::Value *list) {
    std::vector<std::string> result;
    if (const auto *items = list ? list->as<json::Array>() : nullptr)
        for (const auto &item : *items)
            if (const auto *one = item.as<std::string>())
                result.push_back(*one);
    return result;
}

/** As many numbers as asked for, or nothing. */
template <std::size_t N> std::optional<std::array<double, N>> numbers(const json::Value *value) {
    const auto *list = value ? value->as<json::Array>() : nullptr;
    if (!list || list->size() != N)
        return std::nullopt;
    std::array<double, N> result{};
    for (std::size_t i = 0; i < N; ++i) {
        const auto *number = (*list)[i].as<double>();
        if (!number)
            return std::nullopt;
        result[i] = *number;
    }
    return result;
}

/** Three numbers, or nothing. */
std::optional<std::array<double, 3>> point(const json::Value *value) { return numbers<3>(value); }

/** Takes where a connector is: three, each a number or a formula. False when it says something else. */
bool take_place(const json::Value *value, Connector &connector) {
    const auto *list = value ? value->as<json::Array>() : nullptr;
    if (!list || list->size() != 3)
        return false;
    for (std::size_t i = 0; i < 3; ++i) {
        const auto *formula = (*list)[i].as<std::string>();
        const auto *number = (*list)[i].as<double>();
        if (formula && !formula->empty())
            connector.formulas[i] = *formula;
        else if (number)
            connector.at[i] = *number;
        else
            return false;
    }
    return true;
}

/** A list member, or a refusal that names it. */
std::variant<const json::Array *, Refusal> list_of(const json::Value &file, std::string_view name, bool required) {
    const auto *member = file.member(name);
    if (!member)
        return required ? std::variant<const json::Array *, Refusal>(Refusal{"The part has no \"" + std::string(name) + "\"."})
                        : std::variant<const json::Array *, Refusal>(static_cast<const json::Array *>(nullptr));
    if (const auto *list = member->as<json::Array>())
        return list;
    return Refusal{"\"" + std::string(name) + "\" is not a list."};
}

/** Steps of a type that this HackCAD does not know, a missing ID, too many steps (C2, C4). */
std::optional<Refusal> check_steps(const json::Value &part) {
    const auto *features = part.member("features");
    const auto *steps = features ? features->as<json::Array>() : nullptr;
    if (!part.as<json::Object>() || !steps)
        return Refusal{"The part has no \"features\"."};
    if (steps->size() > MOST_STEPS)
        return Refusal{"The part has " + std::to_string(steps->size()) + " steps; a library part may have at most " + std::to_string(MOST_STEPS) + "."};
    const auto &types = eval::registry();
    for (std::size_t i = 0; i < steps->size(); ++i) {
        const auto &step = (*steps)[i];
        const auto type = text(step, "type");
        if (text(step, "id").empty())
            return Refusal{"Step " + std::to_string(i + 1) + " has no \"id\"."};
        if (type != "sketch" && type != "plane" && types.find(type) == types.end())
            return Refusal{"Step " + std::to_string(i + 1) + " is of a type that this HackCAD does not know: \"" + type + "\"."};
    }
    return std::nullopt;
}

/** Sizes: each with a name, naming only settings of the part (C2); not too many of them (C4). */
std::optional<Refusal> read_sizes(const json::Array *rows, const std::set<std::string, std::less<>> &settings, Part &part) {
    if (!rows)
        return std::nullopt;
    if (rows->size() > MOST_SIZES)
        return Refusal{"The part has " + std::to_string(rows->size()) + " sizes; a library part may have at most " + std::to_string(MOST_SIZES) + "."};
    std::set<std::string, std::less<>> names;
    for (const auto &row : *rows) {
        Size size{text(row, "name"), {}};
        if (size.name.empty())
            return Refusal{"A size has no \"name\"."};
        if (!names.insert(size.name).second)
            return Refusal{"Two sizes are called \"" + size.name + "\"."};
        const auto *values = row.member("values");
        const auto *object = values ? values->as<json::Object>() : nullptr;
        if (!object)
            return Refusal{"Size \"" + size.name + "\" has no \"values\"."};
        for (const auto &[key, value] : *object) {
            if (settings.count(key) == 0)
                return Refusal{"Size \"" + size.name + "\" names \"" + key + "\", which is not a setting of the part."};
            const auto *formula = value.as<std::string>();
            if (!formula)
                return Refusal{"Size \"" + size.name + "\" gives \"" + key + "\" no formula."};
            size.values.emplace(key, *formula);
        }
        part.sizes.push_back(std::move(size));
    }
    return std::nullopt;
}

std::optional<Refusal> read_connectors(const json::Array *list, Part &part) {
    if (!list)
        return std::nullopt;
    for (const auto &item : *list) {
            if (!item.as<json::Object>())
                return Refusal{"A connector is not an object."};
            if (auto unknown = unknown_entry(item, CONNECTOR, "a connector"))
                return unknown;
            Connector connector{text(item, "name"), text(item, "kind"), {}, {0, 0, 1}};
            const auto direction = point(item.member("direction"));
            if (connector.name.empty() || (connector.kind != "axis" && connector.kind != "seat") || !take_place(item.member("at"), connector) ||
                !direction)
                return Refusal{"A connector needs a \"name\", \"kind\" axis or seat, \"at\" as three numbers or formulas, and "
                               "\"direction\" as three numbers."};
            connector.direction = *direction;
            part.connectors.push_back(std::move(connector));
        }
    // What stands on a face in the view while people place it: its place is known without working out the settings.
    if (const auto *seat = connector_of(part); seat && seat->formulas != Connector{}.formulas)
        return Refusal{"The place of the connector \"" + seat->name + "\", on which the part stands, is three numbers."};
    return std::nullopt;
}

std::optional<Refusal> read_footprint(const json::Array *list, Part &part) {
    if (!list)
        return std::nullopt;
    for (const auto &item : *list) {
            if (!item.as<json::Object>())
                return Refusal{"A piece of the footprint is not an object."};
            if (auto unknown = unknown_entry(item, CUT, "the footprint"))
                return unknown;
            Cut cut{.shape = text(item, "shape"),
                    .diameter = text(item, "diameter"),
                    .diameter2 = text(item, "diameter2"),
                    .top = text(item, "top"),
                    .depth = text(item, "depth"),
                    .x = text(item, "x"),
                    .y = text(item, "y"),
                    .length = text(item, "length"),
                    .corner = text(item, "corner"),
                    .fit = text(item, "fit"),
                    .count = text(item, "count"),
                    .step_x = text(item, "stepX"),
                    .step_y = text(item, "stepY")};
            for (auto *formula : {&cut.top, &cut.x, &cut.y, &cut.step_x, &cut.step_y})
                if (formula->empty())
                    *formula = "0 mm";
            if ((cut.shape != "cylinder" && cut.shape != "cone" && cut.shape != "slot") || cut.diameter.empty() || cut.depth.empty() ||
                (cut.shape == "cone") != !cut.diameter2.empty() || (cut.shape == "slot") != !cut.length.empty() ||
                (cut.shape != "slot" && !cut.corner.empty()))
                return Refusal{"A piece of the footprint needs a \"shape\" cylinder, cone or slot, a \"diameter\" and a \"depth\"; a cone also "
                               "\"diameter2\", a slot also \"length\" and, for round corners, \"corner\"."};
            if (!cut.fit.empty() && cut.fit != "clearance" && cut.fit != "running" && cut.fit != "slip" && cut.fit != "press")
                return Refusal{"The \"fit\" of a piece of the footprint is clearance, running, slip or press."};
            part.footprint.push_back(std::move(cut));
        }
    return std::nullopt;
}

/** The settings that count what fits on a length: of settings that the part has. */
std::optional<Refusal> read_counts(const json::Value *counts, const std::set<std::string, std::less<>> &settings, Part &part) {
    if (!counts)
        return std::nullopt;
    const auto *object = counts->as<json::Object>();
    if (!object)
        return Refusal{"\"counts\" is not an object."};
    for (const auto &[name, entry] : *object) {
        if (settings.count(name) == 0)
            return Refusal{"\"counts\" names \"" + name + "\", which is not a setting of the part."};
        if (!entry.as<json::Object>())
            return Refusal{"A count is not an object."};
        if (auto unknown = unknown_entry(entry, COUNT, "a count"))
            return unknown;
        Count count{text(entry, "along"), text(entry, "every")};
        if (count.along.empty() || count.every.empty())
            return Refusal{"A count needs \"along\" and \"every\" as formulas."};
        part.counts.emplace(name, std::move(count));
    }
    return std::nullopt;
}

std::optional<Refusal> read_metadata(const json::Value *metadata, Part &part) {
    if (!metadata)
        return std::nullopt;
    part.source = text(*metadata, "source");
    part.standard = text(*metadata, "standard");
    part.bom = text(*metadata, "bom");
    part.supplier = text(*metadata, "supplier");
    part.owner = text(*metadata, "owner");
    part.licence = text(*metadata, "licence");
    part.tags = texts(metadata->member("tags"));
    const auto *bought = metadata->member("bought");
    part.mode = text(*metadata, "mode");
    part.date = text(*metadata, "date");
    part.process = text(*metadata, "process");
    part.screw = text(*metadata, "screw");
    if (bought && bought->as<bool>())
        part.bought = *bought->as<bool>();
    else // one buys it unless the entry says otherwise (R-FAB-001 C3); one with an owner was made by a member (R-LIB-009)
        part.bought = part.process.empty() && part.owner.empty();
    if (!part.process.empty() && part.process != "print" && part.process != "cut" && part.process != "bought")
        return Refusal{"The \"process\" of a part is print, cut or bought."};
    if (part.process == "bought")
        part.bought = true;
    else if (!part.process.empty() && part.bought)
        return Refusal{"A part is bought or has the process " + part.process + ", not both."};
    return std::nullopt;
}

/** The labels and limits of a template's settings (R-LIB-009 C1, C3): of settings it has, texts only. */
std::optional<Refusal> read_setting_info(const json::Value *info, const std::set<std::string, std::less<>> &settings, Part &part) {
    if (!info)
        return std::nullopt;
    const auto *object = info->as<json::Object>();
    if (!object)
        return Refusal{"\"settings\" is not an object."};
    for (const auto &[name, entry] : *object) {
        if (settings.count(name) == 0)
            return Refusal{"\"settings\" names \"" + name + "\", which is not a setting of the part."};
        if (!entry.as<json::Object>())
            return Refusal{"\"settings\" gives \"" + name + "\" no object."};
        if (auto unknown = unknown_entry(entry, SETTING_INFO, "the settings"))
            return unknown;
        for (const auto &[key, member] : *entry.as<json::Object>())
            if (!member.as<std::string>())
                return Refusal{"\"settings\" gives \"" + name + "\" a " + key + " that is no text."};
        part.settings.emplace(name, SettingInfo{text(entry, "label"), text(entry, "smallest"), text(entry, "largest")});
    }
    return std::nullopt;
}

/** What makes a part a machine (R-LIB-012 C1, C2): a travel box with a size, feet with a size, nothing to cut, only a reference. */
std::optional<Refusal> read_machine(const json::Value *given, Part &part) {
    if (!given)
        return std::nullopt;
    if (!given->as<json::Object>())
        return Refusal{"\"machine\" is not an object."};
    if (auto unknown = unknown_entry(*given, MACHINE, "the machine"))
        return unknown;
    const auto *travel = given->member("travel");
    if (!travel || !travel->as<json::Object>())
        return Refusal{"The machine has no \"travel\"."};
    if (auto unknown = unknown_entry(*travel, TRAVEL, "the travel of the machine"))
        return unknown;
    const auto from = point(travel->member("from")), to = point(travel->member("to"));
    if (!from || !to || !((*from)[0] < (*to)[0] && (*from)[1] < (*to)[1] && (*from)[2] < (*to)[2]))
        return Refusal{"The \"travel\" of a machine needs \"from\" and \"to\", three numbers each, \"to\" the larger along every axis."};
    Machine machine{*from, *to, {}};
    const auto feet = list_of(*given, "feet", false);
    if (const auto *refusal = std::get_if<Refusal>(&feet))
        return *refusal;
    if (const auto *list = std::get<const json::Array *>(feet))
        for (const auto &item : *list) {
            if (!item.as<json::Object>())
                return Refusal{"A foot of the machine is not an object."};
            if (auto unknown = unknown_entry(item, FOOT, "a foot of the machine"))
                return unknown;
            const auto at = numbers<2>(item.member("at")), size = numbers<2>(item.member("size"));
            if (!at || !size || (*size)[0] <= 0 || (*size)[1] <= 0)
                return Refusal{"A foot of a machine needs \"at\" and \"size\", two numbers each, the size larger than 0."};
            machine.feet.push_back({(*at)[0], (*at)[1], (*size)[0], (*size)[1]});
        }
    if ((!part.mode.empty() && part.mode != "reference") || !part.footprint.empty())
        return Refusal{"A machine is only ever a reference: its \"mode\" is reference, and it has no \"footprint\"."};
    part.machine = std::move(machine);
    return std::nullopt;
}

/** All that read_part() checks, in the order in which it is cheapest. */
std::optional<Refusal> read_into(const json::Value &file, Part &part) {
    if (!file.as<json::Object>())
        return Refusal{"The file is not a library part: it is not an object."};
    if (auto active = active_content(file, "the file")) // before unknown entries: a script is named as one
        return active;
    if (auto unknown = unknown_entry(file, TOP, "the file"))
        return unknown;
    const auto *format = file.member("format");
    if (!format || !format->as<double>())
        return Refusal{"The part has no \"format\"."};
    if (*format->as<double>() > FORMAT)
        return Refusal{"The part was made for a newer HackCAD (format " + json::write(*format) + ")."};
    for (const auto &[name, field] : {std::pair("id", &Part::id), std::pair("version", &Part::version), std::pair("name", &Part::name),
                                      std::pair("shelf", &Part::shelf)}) {
        part.*field = text(file, name);
        if (part.*field == "")
            return Refusal{"The part has no \"" + std::string(name) + "\"."};
    }
    const auto *body = file.member("part");
    if (!body)
        return Refusal{"The part has no \"part\"."};
    if (auto steps = check_steps(*body))
        return steps;
    const auto sizes = list_of(file, "sizes", false);
    const auto parameters = list_of(file, "parameters", false);
    const auto connectors = list_of(file, "connectors", false);
    const auto footprint = list_of(file, "footprint", false);
    for (const auto *list : {&sizes, &parameters, &connectors, &footprint})
        if (const auto *refusal = std::get_if<Refusal>(list))
            return *refusal;
    std::set<std::string, std::less<>> settings;
    if (const auto *list = std::get<const json::Array *>(parameters))
        for (const auto &parameter : *list)
            settings.insert(text(parameter, "name"));
    if (auto refusal = read_sizes(std::get<const json::Array *>(sizes), settings, part))
        return refusal;
    part.exposed = texts(file.member("exposed"));
    for (const auto &name : part.exposed)
        if (settings.count(name) == 0)
            return Refusal{"\"exposed\" names \"" + name + "\", which is not a setting of the part."};
    if (auto refusal = read_setting_info(file.member("settings"), settings, part))
        return refusal;
    if (auto refusal = read_counts(file.member("counts"), settings, part))
        return refusal;
    if (auto refusal = read_connectors(std::get<const json::Array *>(connectors), part))
        return refusal;
    if (auto refusal = read_footprint(std::get<const json::Array *>(footprint), part))
        return refusal;
    const auto *metadata = file.member("metadata");
    if (metadata && !metadata->as<json::Object>())
        return Refusal{"\"metadata\" is not an object."};
    if (metadata)
        if (auto unknown = unknown_entry(*metadata, METADATA, "the metadata"))
            return unknown;
    if (auto refusal = read_metadata(metadata, part))
        return refusal;
    if (!part.mode.empty() && part.mode != "reference" && part.mode != "part" && part.mode != "footprint")
        return Refusal{"The \"mode\" of the metadata is reference, part or footprint."};
    if (auto refusal = read_machine(file.member("machine"), part))
        return refusal;
    if (const auto *top = file.member("top")) {
        if (!top->as<std::string>() || *top->as<std::string>() != "below")
            return Refusal{"The \"top\" of a part is \"below\", or it is left out."};
        part.seen_from_below = true;
    }
    part.parameters = file.member("parameters") ? *file.member("parameters") : json::Value{json::Array{}};
    part.features = *body;
    // The settings and steps as a project would have them: what this HackCAD cannot use is refused here, not when it is placed.
    const auto model = core::from_json(document_of(part));
    if (const auto *refusal = std::get_if<Refusal>(&model))
        return Refusal{"The part cannot be read: " + refusal->reason};
    return std::nullopt;
}

/** Raises the last number of a sort to that of every ID `<sort>-<n>` among the texts of a value. */
void count_ids(const json::Value &value, json::Object &last) {
    if (const auto *object = value.as<json::Object>()) {
        for (const auto &[key, member] : *object)
            count_ids(member, last);
    } else if (const auto *array = value.as<json::Array>()) {
        for (const auto &member : *array)
            count_ids(member, last);
    } else if (const auto *id = value.as<std::string>()) {
        const auto dash = id->rfind('-');
        if (dash == std::string::npos || dash == 0 || dash + 1 == id->size() || dash + 11 < id->size() || (*id)[dash + 1] == '0' ||
            id->find_first_not_of("0123456789", dash + 1) != std::string::npos)
            return;
        const auto number = static_cast<double>(std::stoull(id->substr(dash + 1)));
        auto &kept = last[id->substr(0, dash)];
        if (!kept.as<double>() || *kept.as<double>() < number)
            kept = json::Value{number};
    }
}

} // namespace

json::Value document_of(const Part &part) {
    json::Object last;
    count_ids(part.parameters, last);
    count_ids(part.features, last);
    return {json::Object{{"lastNumbers", json::Value{std::move(last)}},
                         {"parameters", part.parameters},
                         {"parts", json::Value{json::Array{part.features}}}}};
}

std::string source_of(const Part &part) { return part.source.empty() ? std::string(NO_SOURCE) : part.source; }

std::variant<Part, Refusal> read_part(std::string_view text, Origin origin) {
    if (text.size() > LARGEST_FILE)
        return Refusal{"The file is larger than 20 MB. A library part is never that large."};
    if (text.starts_with("\xEF\xBB\xBF"))
        text.remove_prefix(3);
    const auto file = json::parse(text);
    if (!file)
        return Refusal{"The file is not JSON."};
    Part part;
    part.origin = origin;
    if (auto refusal = read_into(*file, part))
        return *refusal;
    part.text = std::string(text);
    return part;
}

void add_files(Library &library, const std::vector<core::ProfileFile> &files, Origin origin) {
    for (const auto &file : files) {
        if (const auto *refusal = std::get_if<Refusal>(&file.text)) {
            library.faulty.push_back({file.name, refusal->reason});
            continue;
        }
        auto read = read_part(std::get<std::string>(file.text), origin);
        if (const auto *refusal = std::get_if<Refusal>(&read)) {
            library.faulty.push_back({file.name, refusal->reason});
            continue;
        }
        auto &part = std::get<Part>(read);
        if (const auto *before = find_part(library, part.id)) {
            library.faulty.push_back({file.name, "The ID \"" + part.id + "\" is already that of " + before->name +
                                                     (before->file.empty() ? std::string() : " (" + before->file + ")") + "."});
            continue;
        }
        part.file = file.name;
        library.parts.push_back(std::move(part));
    }
}

const Library &builtin_library() {
    static const Library library = [] {
        std::vector<core::ProfileFile> files;
        for (std::size_t at = 0; at < sizeof BYTES;) {
            std::string text(reinterpret_cast<const char *>(BYTES) + at); // each file ends with a zero
            at += text.size() + 1;
            files.push_back({"built-in", std::move(text)});
        }
        Library result;
        add_files(result, files, Origin::builtin);
        return result;
    }();
    return library;
}

std::optional<std::vector<core::ProfileFile>> read_library_files(const std::string &folder) {
    constexpr std::string_view too_large = "The file is larger than 20 MB. A library part is never that large.";
    auto files = core::read_json_files(folder, "library", too_large, LARGEST_FILE);
    if (!files)
        return files;
    // The parts of installed packages, each in a folder of its own (R-APP-019); those whose name starts with a dot are
    // being installed or put aside.
    namespace fs = std::filesystem;
    const auto library = disk::native(folder) / "library";
    std::error_code error;
    std::vector<std::string> packages;
    for (fs::directory_iterator at(library, error), end; !error && at != end; at.increment(error)) {
        std::error_code unknown;
        if (const auto name = disk::utf8(at->path().filename()); !name.starts_with(".") && at->is_directory(unknown))
            packages.push_back(name);
    }
    std::sort(packages.begin(), packages.end());
    for (const auto &package : packages)
        if (const auto inside = core::read_json_files(disk::utf8(library), package, too_large, LARGEST_FILE))
            for (const auto &file : *inside)
                files->push_back({.name = package + "/" + file.name, .text = file.text});
    return files;
}

Library load_library(const std::string &space_folder, const std::string &member_folder) {
    auto library = builtin_library();
    for (const auto &[folder, origin] : {std::pair(&space_folder, Origin::space), std::pair(&member_folder, Origin::user)})
        if (!folder->empty())
            if (const auto files = read_library_files(*folder))
                add_files(library, *files, origin);
    return library;
}

const Connector *connector_of(const Part &part, std::string_view name) {
    const Connector *found = nullptr;
    for (const auto &one : part.connectors)
        if (name.empty() ? one.kind == "seat" : one.name == name)
            return &one;
        else if (!found && name.empty())
            found = &one;
    return found;
}

const Part *find_part(const Library &library, std::string_view id) {
    const auto found = std::find_if(library.parts.begin(), library.parts.end(), [&](const Part &part) { return part.id == id; });
    return found == library.parts.end() ? nullptr : &*found;
}

const Size *find_size(const Part &part, std::string_view name) {
    const auto found = std::find_if(part.sizes.begin(), part.sizes.end(), [&](const Size &size) { return size.name == name; });
    return found == part.sizes.end() ? nullptr : &*found;
}

} // namespace library
