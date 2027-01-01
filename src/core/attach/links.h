/**
 * @file
 * Linked instances of a sketch (R-SKT-043, R-SKT-044). An instance is a sketch feature that notes its source as `linkedTo` beside its
 * placement. What is drawn in it is the source moved there, with the IDs of the source; it is made anew after every command that
 * changes the source, and stays as it is while the source has no shape. It has no formulas and no tolerances of its own.
 */
#pragma once

#include "core/attach/placed_copy.h"
#include "core/commands.h"
#include "core/json.h"
#include "core/model.h"
#include "core/refusal.h"

#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace core::attach {

/** The source of an instance, and what it was called when it was linked. */
struct Link {
    std::string sketch, name;
};

/** The link of a feature; nothing for one that is no instance. */
std::optional<Link> link_of(const Feature &feature);

/** A sketch with its name, as `linkedTo` and `copiedFrom` keep it. */
json::Value note_of(const std::string &sketch, const std::string &name);

/** The formulas and tolerances of a sketch; those of an instance are the ones of its source, unless its placement changed the size. */
Sizes sizes_through(const Model &model, const Feature &sketch);

/** Puts an instance elsewhere on its face; refused when its rules do not allow that. */
std::variant<Applied, Refusal> place_instance(const Model &before, const Feature &instance, const json::Value &placement);

/**
 * To be called after every command: makes the instances anew whose source or placement changed, also through other instances, and
 * makes those independent whose source was just deleted, so that what is built on them stays. Returns whether any changed.
 */
bool follow_links(const Model &before, Model &after);

/** Refuses a command that changed what is drawn in an instance, or its sizes (R-SKT-043 C3); to be asked before follow_links(). */
std::optional<Refusal> refuse_linked_edit(const Model &before, const Model &after);

/** The instances of a sketch, also those of its instances, in the order of the parts and their steps. */
struct Linked {
    std::vector<std::string> sketches;
    std::vector<std::shared_ptr<const Part>> parts; ///< That hold one, each once.
};
Linked linked_to(const Model &model, const std::string &sketch);

/** `sketch`, `name`, `part` and `partName` of the source as they are now, `root` for the one that can be changed, and `problem` when it has no shape. */
json::Value link_view(const Model &model, const Feature &instance);

/** `sketches` and `parts` of linked_to(); nothing when there is none. */
std::optional<json::Value> linked_view(const Model &model, const std::string &sketch);

std::vector<Command> link_commands();

} // namespace core::attach
