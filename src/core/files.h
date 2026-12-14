/**
 * @file
 * Opens and saves a document as one text file, until A-FILE-1 brings the `.hackcad` file.
 */
#pragma once

#include "core/model.h"

#include <optional>
#include <string>
#include <variant>

namespace core {

/** Writes the document's text over the file at a UTF-8 path; returns the reason when that fails. */
std::optional<Refusal> save(const Model &model, const std::string &path);

/** Reads a file that save() wrote. */
std::variant<Model, Refusal> open(const std::string &path);

} // namespace core
