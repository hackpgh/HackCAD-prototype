/**
 * @file
 * What a document says at one moment: its parts and their features (M-DOC-1). Intent only; shapes are computed from it.
 */
#pragma once

#include "core/json.h"

#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace core {

/** Why something was refused, in plain words, with the name of the field. */
struct Refusal {
    std::string reason;
};

/** One step in the making of a part (M-FEAT-1). */
struct Feature {
    std::string id;      ///< Type and number, such as `extrude-1`.
    std::string type;    ///< Such as `extrude`.
    std::string name;    ///< What people see, such as `Extrude 1`.
    json::Object params; ///< The settings. Lengths in mm.
};

/** A thing that can be made (M-PART-1). */
struct Part {
    std::string id; ///< Such as `part-1`.
    std::string name;
    std::vector<std::shared_ptr<const Feature>> features; ///< In the order they were added.
};

/**
 * The whole content of a document. Parts and features are never changed, only replaced, so a changed model shares
 * everything else with the one before, and any thread may read it.
 */
struct Model {
    std::map<std::string, std::uint64_t> last_numbers; ///< The last number given out for each sort of ID.
    std::vector<std::shared_ptr<const Part>> parts;    ///< In the order they were added.
};

/** A part or a feature, as events name them. */
struct Entity {
    std::string kind; ///< `part` or `feature`.
    std::string id;

    /** Same kind and same ID. */
    bool operator==(const Entity &) const = default;
};

/** What is different between two models. */
struct Changes {
    std::vector<Entity> added, changed, removed;
};

/**
 * Compares two models, of which one came from the other. A part counts as changed when its own name does, not when one
 * of its features does.
 */
Changes compare(const Model &before, const Model &after);

/** The model as JSON; equal models give equal text. */
std::string write(const Model &model);

/** Reads what write() gave. Refuses any other text, also one with unknown fields, because it would lose them. */
std::variant<Model, Refusal> read(std::string_view text);

} // namespace core
