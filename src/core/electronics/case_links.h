/**
 * @file
 * How parts on a board and openings in the case follow each other (R-ELEC-029 C3 to C6). A part that follows an opening has its
 * middle where that of the opening is, seen along the axis of the board. An opening that follows a part moves with the sketch that it
 * was cut from, by the `shift` of what the sketch lies on (attach/attachment.h), so that its dimensions stay.
 *
 * The case of a board is what was made with Enclosure or Cutout for it, and every other part drawn in the project that covers a
 * third of the board or more, seen from above. All of it counts where it was drawn, not where an assembly has put it.
 */
#pragma once

#include "core/electronics/case_link.h"
#include "core/electronics/layout.h"
#include "core/electronics/placed.h"
#include "core/kernel/kernel.h"
#include "core/model.h"
#include "core/refusal.h"

#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace core::electronics {

/** The middle of a part that lies in the middle of an opening: its axis for a round one, else the middle of its outline. */
kernel::Point2 middle_of(const PlacedPart &part, bool round);

/** The step that cut an opening, by the name of one of its edges: the latest one with a sketch or for a board, else the latest; null when none is there. */
std::shared_ptr<const Feature> cutter_of(const Model &model, std::string_view path);

/** The sketch that a part moves when the opening follows it, or why the opening cannot follow one, in a sentence. */
std::variant<std::shared_ptr<const Feature>, std::string> moved_by_part(const Model &model, const CaseLink &link);

/** The link of a part that gives it its place; null when it has none. */
const CaseLink *placed_by(const Placement &placement);

/** The layouts and parts of a model after all links were read again. */
struct LinksRead {
    std::vector<std::shared_ptr<const Layout>> layouts;
    std::vector<std::shared_ptr<const core::Part>> parts;
    bool behind = false; ///< Something had to move, or an opening was lost or found.
};
LinksRead links_read_again(const Model &model);

/** Refuses a change that lets a part and an opening depend on each other (C6), with both names; none when it was so before. */
std::optional<Refusal> refuse_case_loop(const Model &before, const Model &after);

} // namespace core::electronics
