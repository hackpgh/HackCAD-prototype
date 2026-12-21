#include "core/printers.h"

#include "core/disk.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <functional>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <variant>
#include <vector>

namespace core {
namespace {

constexpr char BYTES[] = {
#include "printers.inc" // made by CMake: the files of data/printers, each with a zero at the end
};

static_assert(LARGEST_GAP == 2, "the messages name it");

/** The most filaments a printer of a hobby workshop loads at once; more is a typing error. */
constexpr int MOST_SLOTS = 16;

/** A number member, or nothing. */
std::optional<double> number(const json::Value &value, std::string_view name) {
    const auto *member = value.member(name);
    const auto *found = member ? member->as<double>() : nullptr;
    return found ? std::optional(*found) : std::nullopt;
}

/** A text member, or nothing. */
std::optional<std::string> text(const json::Value &value, std::string_view name) {
    const auto *member = value.member(name);
    const auto *found = member ? member->as<std::string>() : nullptr;
    return found ? std::optional(*found) : std::nullopt;
}

/** An ID that can be the name of a file on every system: letters, digits, `-`, `_` and `.`, but not first. */
bool file_safe(std::string_view id) {
    return !id.empty() && id.front() != '.' && id.size() <= 64 && std::all_of(id.begin(), id.end(), [](char c) {
               return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.';
           });
}

/** One gap of a file: a number, or {`value`, `origin`, `date`}. */
std::variant<Clearance, std::string> clearance_of(const json::Value &value, const std::string &field) {
    Clearance result;
    if (const auto *plain = value.as<double>())
        result.value = *plain;
    else if (const auto given = number(value, "value")) {
        result.value = *given;
        result.origin = text(value, "origin").value_or("default");
        result.date = text(value, "date").value_or("");
    } else
        return "`" + field + "` must be a number in mm, or an object with `value`.";
    if (gap_problem(result.value))
        return "`" + field + "` must be between 0 and 2 mm.";
    return result;
}

/** The gaps of a file. Those it has are checked first, so that a wrong one is named before one that is missing. */
std::optional<std::string> read_clearances(const json::Value &file, Printer &printer) {
    const auto *given = file.member("clearances");
    if (!given || !given->as<json::Object>())
        return std::string("`clearances` is missing: it needs press, slip, run, hinge and clear in mm.");
    for (const auto &[name, value] : *given->as<json::Object>()) {
        if (std::find(CLEARANCES.begin(), CLEARANCES.end(), name) == CLEARANCES.end())
            continue; // a gap of a later version
        auto read = clearance_of(value, "clearances." + name);
        if (auto *problem = std::get_if<std::string>(&read))
            return std::move(*problem);
        printer.clearances[name] = std::get<Clearance>(std::move(read));
    }
    for (const auto name : CLEARANCES)
        if (!printer.clearances.contains(name))
            return "`clearances." + std::string(name) + "` is missing.";
    return {};
}

/** A printer from the JSON of a file, or why it cannot be used, naming the field. */
std::variant<Printer, std::string> read_printer(const json::Value &file) {
    if (!file.as<json::Object>())
        return std::string("The file holds no JSON object; a printer profile is one object.");
    Printer result;
    for (const auto &[key, member] : {std::pair("id", &Printer::id), std::pair("name", &Printer::name)}) {
        auto given = text(file, key);
        if (!given || given->empty())
            return "`" + std::string(key) + "` is missing or not a text.";
        result.*member = *std::move(given);
    }
    if (!file_safe(result.id))
        return std::string("`id` may only have letters, digits, - and _, because it names a file.");
    result.slicer = text(file, "slicer").value_or("");

    const auto *volume = file.member("build_volume");
    for (const auto &[axis, member] : {std::pair("x", &Printer::x), std::pair("y", &Printer::y), std::pair("z", &Printer::z)}) {
        const auto given = volume ? number(*volume, axis) : std::nullopt;
        if (!given || !(*given > 0))
            return "`build_volume." + std::string(axis) + "` must be a length in mm over 0.";
        result.*member = *given;
    }
    const auto nozzle = number(file, "nozzle");
    if (!nozzle || !(*nozzle > 0) || *nozzle > LARGEST_GAP)
        return std::string("`nozzle` must be a diameter in mm over 0 and at most 2.");
    result.nozzle = *nozzle;
    const auto slots = number(file, "slots");
    if (!slots || *slots != std::floor(*slots) || *slots < 1 || *slots > MOST_SLOTS)
        return "`slots` must be a whole number from 1 to " + std::to_string(MOST_SLOTS) + ".";
    result.slots = static_cast<int>(*slots);
    if (auto problem = read_clearances(file, result))
        return *std::move(problem);
    if (const auto *sources = file.member("sources"); sources && sources->as<json::Object>())
        for (const auto &[field, source] : *sources->as<json::Object>())
            if (const auto *words = source.as<std::string>())
                result.sources.emplace(field, *words);
    return result;
}

/** A printer from a file, or why not. */
std::variant<Printer, std::string> read_printer(const ProfileFile &file) {
    auto content = json_of(file);
    if (auto *problem = std::get_if<std::string>(&content))
        return std::move(*problem);
    return read_printer(std::get<json::Value>(content));
}

/** Puts the files of one layer into the printers; an ID that is there already is replaced. */
void add_layer(Printers &printers, const std::vector<ProfileFile> &files, PrinterOwner owner) {
    std::map<std::string, std::string, std::less<>> file_of; // by the ID in it
    for (const auto &file : files) {
        auto read = read_printer(file);
        if (auto *problem = std::get_if<std::string>(&read)) {
            printers.faulty.push_back({.file = file.name, .reason = std::move(*problem)});
            continue;
        }
        auto printer = std::get<Printer>(std::move(read));
        if (const auto other = file_of.find(printer.id); other != file_of.end()) {
            printers.faulty.push_back({.file = file.name, .reason = "`id` is " + printer.id + ", which " + other->second + " has too."});
            continue;
        }
        file_of.emplace(printer.id, file.name);
        printer.owner = owner;
        printer.file = file.name;
        const auto known = std::find_if(printers.printers.begin(), printers.printers.end(),
                                        [&](const Printer &one) { return one.id == printer.id; });
        if (known != printers.printers.end())
            *known = std::move(printer);
        else
            printers.printers.push_back(std::move(printer));
    }
}

/** The shipped printers. The tests check them, so a fault here is one of the build. */
const Printers &only_built_in() {
    static const Printers loaded = [] {
        std::vector<ProfileFile> files;
        for (std::string_view rest(BYTES, sizeof BYTES); !rest.empty();) {
            const std::string_view one(rest.data());
            files.push_back({.name = {}, .text = std::string(one)});
            rest.remove_prefix(one.size() + 1);
        }
        Printers result;
        add_layer(result, files, PrinterOwner::built_in);
        if (!result.faulty.empty())
            throw std::logic_error("A built-in printer profile cannot be used: " + result.faulty.front().reason);
        return result;
    }();
    return loaded;
}

/** A gap as a file has it: a plain number while it is the default. */
json::Value clearance_json(const Clearance &clearance) {
    if (clearance.origin == "default" && clearance.date.empty())
        return {clearance.value};
    return {json::Object{{"value", {clearance.value}}, {"origin", {clearance.origin}}, {"date", {clearance.date}}}};
}

/** The bed as JSON. */
json::Value volume_json(const Printer &printer) {
    return {json::Object{{"x", {printer.x}}, {"y", {printer.y}}, {"z", {printer.z}}}};
}

/** Where the numbers come from, as JSON. */
json::Value sources_json(const Printer &printer) {
    json::Object result;
    for (const auto &[field, words] : printer.sources)
        result.emplace(field, json::Value{words});
    return {std::move(result)};
}

/** The text of a profile file. */
std::string file_text(const Printer &printer) {
    json::Object clearances;
    for (const auto &[name, clearance] : printer.clearances)
        clearances.emplace(name, clearance_json(clearance));
    json::Object file{{"id", {printer.id}},
                      {"name", {printer.name}},
                      {"build_volume", volume_json(printer)},
                      {"nozzle", {printer.nozzle}},
                      {"slots", {static_cast<double>(printer.slots)}},
                      {"clearances", {std::move(clearances)}},
                      {"sources", sources_json(printer)}};
    if (!printer.slicer.empty())
        file.emplace("slicer", json::Value{printer.slicer});
    return json::write_lines({std::move(file)});
}

std::string owner_name(PrinterOwner owner) {
    switch (owner) {
    case PrinterOwner::space:
        return "space";
    case PrinterOwner::member:
        return "member";
    case PrinterOwner::built_in:
        break;
    }
    return "builtIn";
}

} // namespace

std::optional<std::string_view> preset(std::string_view word) {
    for (const auto &[name, gap] : {std::pair<std::string_view, std::string_view>("Tight", "press"), {"Normal", "slip"}, {"Loose", "hinge"}})
        if (word == name)
            return gap;
    return {};
}

std::optional<std::vector<ProfileFile>> read_printer_files(const std::string &folder) {
    return read_json_files(folder, "printers", "The file is too large for a printer profile.");
}

Printers make_printers(const std::vector<ProfileFile> &space, const std::vector<ProfileFile> &member) {
    auto result = only_built_in();
    add_layer(result, space, PrinterOwner::space);
    add_layer(result, member, PrinterOwner::member);
    return result;
}

const Printers &builtin_printers() { return only_built_in(); }

Printers load_printers(const std::string &space_folder, const std::string &member_folder, const ReadProfiles &read,
                       std::chrono::milliseconds patience) {
    std::optional<std::vector<ProfileFile>> space;
    if (!space_folder.empty())
        space = read_in_time(read, space_folder, patience);
    // The member's folder is on this computer; while it is not there, they have no printers of their own.
    std::optional<std::vector<ProfileFile>> member;
    if (!member_folder.empty())
        member = read_in_time(read, member_folder, patience);
    auto result = make_printers(space.value_or(std::vector<ProfileFile>{}), member.value_or(std::vector<ProfileFile>{}));
    result.reached = space_folder.empty() || space.has_value();
    return result;
}

const Printer *find_printer(const Printers &printers, std::string_view id) {
    const auto found = std::find_if(printers.printers.begin(), printers.printers.end(), [&](const Printer &one) { return one.id == id; });
    return found == printers.printers.end() ? nullptr : &*found;
}

std::optional<std::string> gap_problem(double value) {
    if (value >= 0 && value <= LARGEST_GAP)
        return {};
    return "Enter a gap between 0 and 2 mm";
}

std::variant<Printer, Refusal> with_clearances(const Printer &printer, const std::map<std::string, double, std::less<>> &changed,
                                               std::string_view date) {
    auto result = printer;
    for (const auto &[name, value] : changed) {
        if (std::find(CLEARANCES.begin(), CLEARANCES.end(), name) == CLEARANCES.end())
            return Refusal{name + " is no gap of a printer profile"};
        if (auto problem = gap_problem(value))
            return Refusal{*std::move(problem)};
        auto &clearance = result.clearances[name];
        if (clearance.value != value)
            clearance = {.value = value, .origin = "edited", .date = std::string(date)};
    }
    result.owner = PrinterOwner::member;
    result.file = result.id + ".json";
    return result;
}

std::optional<Refusal> save_printer(const std::string &member_folder, const Printer &printer) {
    if (member_folder.empty())
        return Refusal{"There is no folder for your own printer profiles."};
    const auto folder = disk::native(member_folder) / "printers";
    std::error_code error;
    std::filesystem::create_directories(folder, error);
    if (error)
        return Refusal{"The folder for your printer profiles cannot be made: " + error.message()};
    return disk::replace(disk::utf8(folder / disk::native(printer.id + ".json")), file_text(printer), disk::real());
}

json::Value source_json(const Printer &printer) {
    json::Object values{{"nozzle", {printer.nozzle}}};
    json::Object test_fit;
    for (const auto &[name, clearance] : printer.clearances) {
        values.emplace(name, json::Value{clearance.value});
        if (clearance.origin == "Test fit")
            test_fit.emplace(name, json::Value{json::Object{{"date", {clearance.date}}}});
    }
    json::Object result{{"id", {printer.id}},
                        {"name", {printer.name}},
                        {"values", {std::move(values)}},
                        {"buildVolume", volume_json(printer)},
                        {"slots", {static_cast<double>(printer.slots)}}};
    if (!test_fit.empty())
        result.emplace("testFit", json::Value{std::move(test_fit)});
    return {std::move(result)};
}

json::Value to_json(const Printers &printers) {
    json::Array list;
    json::Array problems;
    for (const auto &printer : printers.printers) {
        json::Object clearances;
        for (const auto &[name, clearance] : printer.clearances)
            clearances.emplace(name, json::Value{json::Object{
                                         {"value", {clearance.value}}, {"origin", {clearance.origin}}, {"date", {clearance.date}}}});
        list.push_back({json::Object{{"id", {printer.id}},
                                     {"name", {printer.name}},
                                     {"slicer", {printer.slicer}},
                                     {"buildVolume", volume_json(printer)},
                                     {"nozzle", {printer.nozzle}},
                                     {"slots", {static_cast<double>(printer.slots)}},
                                     {"clearances", {std::move(clearances)}},
                                     {"sources", sources_json(printer)},
                                     {"owner", {owner_name(printer.owner)}},
                                     {"file", {printer.file}},
                                     {"source", source_json(printer)}}});
    }
    for (const auto &faulty : printers.faulty)
        problems.push_back({json::Object{{"file", {faulty.file}}, {"reason", {faulty.reason}}}});
    return {json::Object{{"printers", {std::move(list)}}, {"problems", {std::move(problems)}}, {"reached", {printers.reached}}}};
}

} // namespace core
