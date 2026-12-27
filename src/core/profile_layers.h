/**
 * @file
 * Profile files that are kept by their ID (A-PROF-1): cutting profiles, saws and printers. An entry has its `id` and the name of
 * its `file`, and comes in layers: first the files of the program, then those of a space, and for printers those of a member.
 * The stock library is not one of them: a file of it has several entries.
 */
#pragma once

#include "core/profiles.h"

#include <algorithm>
#include <functional>
#include <map>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace core {

/**
 * Puts the files of one layer into a list. A faulty file is left out and recorded with its reason, and so is the second file of
 * the layer with an ID; an entry of an earlier layer with the same ID is replaced where it stands.
 * @param read the entry of one file, or why it cannot be used; `file` and the member `layer` need not be set
 * @param layer, of_layer what every entry of this layer gets, such as its owner
 */
template <class Entry, class Layer>
void add_profile_layer(std::vector<Entry> &entries, std::vector<FaultyFile> &faulty, const std::vector<ProfileFile> &files,
                       std::variant<Entry, std::string> (*read)(const ProfileFile &), Layer Entry::*layer,
                       std::type_identity_t<Layer> of_layer) {
    std::map<std::string, std::string, std::less<>> file_of; // by the ID in it
    for (const auto &file : files) {
        auto given = read(file);
        if (auto *problem = std::get_if<std::string>(&given)) {
            faulty.push_back({.file = file.name, .reason = std::move(*problem)});
            continue;
        }
        auto entry = std::get<Entry>(std::move(given));
        if (const auto other = file_of.find(entry.id); other != file_of.end()) {
            faulty.push_back({.file = file.name, .reason = "`id` is " + entry.id + ", which " + other->second + " has too."});
            continue;
        }
        file_of.emplace(entry.id, file.name);
        entry.*layer = of_layer;
        entry.file = file.name;
        const auto known = std::ranges::find(entries, entry.id, &Entry::id);
        if (known != entries.end())
            *known = std::move(entry);
        else
            entries.push_back(std::move(entry));
    }
}

/**
 * The profiles of the files that the build put into the program. The tests check them, so a fault here is one of the build.
 * @param bytes as embedded_files() takes them
 * @param fault what the error says before the reason of the first faulty file
 * @param add puts these files into the empty result
 */
template <class Profiles, class Add> Profiles built_in_profiles(std::string_view bytes, std::string_view fault, const Add &add) {
    Profiles result;
    add(result, embedded_files(bytes));
    if (!result.faulty.empty())
        throw std::logic_error(std::string(fault) + result.faulty.front().reason);
    return result;
}

} // namespace core
