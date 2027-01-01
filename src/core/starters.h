/**
 * @file
 * The templates of the start screen and the built-in sample projects (R-APP-015 C4, C5, R-LIB-011 C4): each a list of
 * commands with its sizes as settings, in data/starters. A step that inserts a library part names it in `library` instead of
 * holding its file, so a starter has the part as the library has it now. A new project is built from one; the starter itself
 * never changes.
 */
#pragma once

#include "core/files.h"
#include "core/json.h"
#include "core/refusal.h"

#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace core {

/** A template, or a built-in sample when it has a type. */
struct Starter {
    std::string id, name;
    std::string type;        ///< The project type of a sample; empty for a template, which suits every type.
    std::string description; ///< Of a sample.
    std::string picture;     ///< The drawn picture of a sample, by name.
    std::string owner;       ///< Of a sample.
    json::Value source;      ///< The file, with `part`, `settings` and `commands`.
};

/** Every starter in data/starters, templates and samples, in the order of their IDs. */
const std::vector<Starter> &starters();

/** The starter with this ID; null when there is none. */
const Starter *find_starter(std::string_view id);

/**
 * Builds a starter into a new model of a type: its part, its settings with sizes in the model's units, then its steps.
 * The project that results has no file, no name and no undo.
 */
std::variant<Model, Refusal> build_starter(const Starter &starter, Model model);

} // namespace core
