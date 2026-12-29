#include "core/cam/bit_library.h"

#include "core/disk.h"
#include "core/profile_layers.h"

#include <algorithm>
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>

namespace core::cam {
namespace {

constexpr unsigned char BYTES[] = { // unsigned: the files are UTF-8, as `°`
#include "bits.inc" // made by CMake: the files of data/bits, each with a zero at the end
};
constexpr std::string_view FOLDER = "bits";

json::Value text(const std::string &value) { return {value}; }

std::optional<std::vector<ProfileFile>> files_in(const std::string &folder) { return read_json_files(folder, FOLDER, "The file is too large for a bit."); }

std::variant<Bit, std::string> read_file(const ProfileFile &file) {
    const auto read = json_of(file);
    if (const auto *problem = std::get_if<std::string>(&read))
        return *problem;
    return read_bit(std::get<json::Value>(read));
}

void add_layer(Bits &bits, const std::vector<ProfileFile> &files, BitOwner owner) { add_profile_layer(bits.bits, bits.faulty, files, read_file, &Bit::owner, owner); }

/** The file of a folder with a bit; empty when none has it. */
std::string file_with(const std::vector<ProfileFile> &files, std::string_view id) {
    for (const auto &file : files)
        if (const auto bit = read_file(file); std::holds_alternative<Bit>(bit) && std::get<Bit>(bit).id == id)
            return file.name;
    return {};
}

const char *name_of(BitOwner owner) { return owner == BitOwner::space ? "space" : owner == BitOwner::member ? "member" : "builtIn"; }

} // namespace

const Bits &starter_bits() {
    static const auto loaded = built_in_profiles<Bits>(
        {reinterpret_cast<const char *>(BYTES), sizeof BYTES}, "A built-in bit cannot be used: ", [](Bits &result, const std::vector<ProfileFile> &files) { add_layer(result, files, BitOwner::built_in); });
    return loaded;
}

std::optional<library::SpaceFiles> read_space_bits(const std::string &space_folder) { return library::read_space_files(space_folder, &files_in, &refuse_space_bits); }

Bits load_bits(const library::LayerReading &reading, const library::ReadSpaceFiles &read) {
    auto result = starter_bits();
    auto space = library::read_space_layer(reading, read);
    result.state = std::move(space.state);
    result.refused = std::move(space.refused);
    result.copied = std::move(space.copied);
    if (space.files)
        add_layer(result, *space.files, BitOwner::space);
    if (!reading.member.empty())
        if (const auto own = files_in(reading.member))
            add_layer(result, *own, BitOwner::member);
    return result;
}

const Bit *find(const std::vector<Bit> &bits, std::string_view id) {
    const auto found = std::ranges::find(bits, id, &Bit::id);
    return found == bits.end() ? nullptr : &*found;
}

std::optional<Refusal> save_bit(const std::string &folder, Bit bit, std::string *id) {
    if (folder.empty())
        return Refusal{"There is no folder for your own bits."};
    const auto first = bit.name.find_first_not_of(" \t\r\n");
    if (first == std::string::npos)
        return Refusal{"A bit needs a name."};
    bit.name = bit.name.substr(first, bit.name.find_last_not_of(" \t\r\n") - first + 1);
    if (auto problem = problem_of(bit))
        return Refusal{*std::move(problem)};
    const auto files = files_in(folder).value_or(std::vector<ProfileFile>{});
    if (bit.id.empty()) {
        const auto wanted = id_of_name(bit.name, "bit");
        bit.id = wanted;
        for (int number = 2; find(starter_bits().bits, bit.id) || !file_with(files, bit.id).empty(); ++number)
            bit.id = wanted + "-" + std::to_string(number);
    }
    auto file = file_with(files, bit.id);
    if (file.empty())
        file = id_of_name(bit.id, "bit") + ".json";
    if (id)
        *id = bit.id;
    const auto place = disk::native(folder) / FOLDER;
    std::error_code error;
    std::filesystem::create_directories(place, error);
    if (error)
        return Refusal{"The folder for the bits cannot be made: " + error.message()};
    return disk::replace(disk::utf8(place / disk::native(file)), json::write_lines(to_json(bit)), disk::real());
}

std::optional<Refusal> remove_bit(const std::string &folder, std::string_view id) {
    const auto files = files_in(folder);
    if (!files)
        return Refusal{"The folder with the bits cannot be reached."};
    const auto file = file_with(*files, id);
    if (file.empty())
        return std::nullopt;
    std::error_code error;
    std::filesystem::remove(disk::native(folder) / FOLDER / disk::native(file), error);
    if (error)
        return Refusal{"The file " + file + " cannot be deleted: " + error.message()};
    return std::nullopt;
}

std::optional<Refusal> refuse_space_bits(const std::string &space_folder) { return library::refuse_space_folder(space_folder, FOLDER, "Keep the bit in your own library"); }

const std::vector<double> &flat_widths() {
    static const auto widths = [] {
        std::vector<double> result;
        for (const auto &bit : starter_bits().bits)
            if (bit.type == "flat")
                result.push_back(bit.width());
        std::ranges::sort(result, std::greater{});
        const auto twice = std::ranges::unique(result);
        result.erase(twice.begin(), twice.end());
        return result;
    }();
    return widths;
}

json::Value library_json(const Bit &bit) {
    auto result = to_json(bit);
    auto &fields = std::get<json::Object>(result.content);
    fields.insert_or_assign("owner", text(name_of(bit.owner)));
    fields.insert_or_assign("file", text(bit.file));
    fields.insert_or_assign("owned", json::Value{bit.owned()});
    fields.insert_or_assign("typeName", text(word_for(BIT_TYPES, bit.type)));
    fields.insert_or_assign("kind", text(kind_text(bit)));
    fields.insert_or_assign("size", text(size_text(bit, bit.diameter)));
    fields.insert_or_assign("width", json::Value{bit.width()});
    return result;
}

// trace: R-CAM-005.C7
json::Value to_json(const Bits &bits) {
    std::vector<const Bit *> order;
    for (const auto &bit : bits.bits)
        order.push_back(&bit);
    const auto rank = [](const Bit *bit) { return std::tuple(!bit->owned(), bit->owned() && bit->drawer.empty(), bit->owned() ? std::string_view(bit->drawer) : std::string_view()); };
    std::ranges::stable_sort(order, {}, rank);
    json::Array list, problems;
    for (const auto *bit : order)
        list.push_back(library_json(*bit));
    for (const auto &faulty : bits.faulty)
        problems.push_back({json::Object{{"file", text(faulty.file)}, {"reason", text(faulty.reason)}}});
    return {json::Object{{"bits", {std::move(list)}}, {"problems", {std::move(problems)}}, {"state", text(bits.state)}, {"refused", text(bits.refused)}, {"copied", text(bits.copied)}}};
}

} // namespace core::cam
