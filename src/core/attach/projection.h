/**
 * @file
 * Edges of bodies in a sketch (R-SKT-026, R-SKT-027). A projected edge keeps the name of its source, never its number or its
 * place, and follows it. What the source no longer has stays where it was, marked as lost, with all that was made on it.
 */
#pragma once

#include "core/attach/attachment.h"
#include "core/attach/body.h"
#include "core/attach/sources.h"
#include "core/kernel/project.h"
#include "core/sketch/curves.h"
#include "core/sketch/sketch.h"

#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace core::attach {

/** An edge of a body to project. */
using Edge = PartName;

/** What an edge becomes in a sketch; a point where it stands upright on the plane. */
sketch::Kind kind_of(kernel::Shadow::Form form);

/** A source with the name of an edge. */
sketch::Source source_of(const Edge &edge);

/** What a source looks like in its body now; what is known of it when it is not there. */
std::shared_ptr<const naming::Fingerprint> looks_of(const Body &body, const sketch::Source &source);

/** A sketch with what was added to it. */
struct Projected {
    sketch::Sketch sketch;
    std::vector<std::string> added; ///< Without the points of a spline.
};

/**
 * Adds edges to a sketch that lies on a plane; the reason when none of them can be. Those that are in it already are left
 * out. With more than one, as of a face, those are left out too that fall on what is projected already, as the upper and
 * the lower edge of a wall do. One that a drawing tool has caught as construction geometry becomes an ordinary one.
 */
std::variant<Projected, std::string> project(const sketch::Sketch &sketch, const kernel::Plane &plane, const std::vector<Edge> &edges,
                                             const Sources &sources);

/**
 * Projects the edge of the face that a sketch lies on which runs along a side of it, given by its ends; the longest one when
 * it is in pieces. The reason when it cannot be.
 */
std::variant<sketch::Sketch, std::string> project_side(const Model &model, const std::string &feature, const sketch::Sketch &sketch,
                                                       const std::array<sketch::Vec, 2> &side);

/**
 * Puts the projected edges where their sources are now, for those whose feature `stale` says, and lets what is drawn follow
 * (R-SKT-026 C4). One whose source is gone, divided or of another form is marked as lost and stays; it heals when the source
 * is back. Where the rules cannot follow, the drawn shapes stay as they are. Returns whether anything changed.
 */
bool refresh(sketch::Sketch &sketch, const kernel::Plane &plane, const Sources &sources, const std::function<bool(const std::string &)> &stale);

/** Gives a projected entity another source; its rules and sizes stay (R-SKT-027 C4). The reason when that cannot be. */
std::variant<sketch::Sketch, std::string> relink(const sketch::Sketch &sketch, const kernel::Plane &plane, const std::string &entity, const Edge &edge,
                                                 const Sources &sources);

/** Makes projected entities ordinary ones, locked where they are (R-SKT-027 C5). A point of a spline stands for all of it. */
std::variant<sketch::Sketch, std::string> break_link(const sketch::Sketch &sketch, const std::vector<std::string> &entities);

/** To be called after every command, when the sketches have their planes: refresh() for every sketch that needs it. */
void follow_sources(const Model &before, Model &after);

/** To be called with a project that was just opened: marks the projected edges that do not find their source. */
void mark_lost_sources(Model &model);

/** Whether the settings of a feature name another one; the source that a copy notes is no use of it (R-SKT-039 C6). */
bool uses(const Feature &feature, const std::string &other);

/** Whether a feature is made from another one, also through others (R-SKT-026 C8). */
bool depends_on(const Model &model, const std::string &feature, const std::string &other);

/** Fills in what the parts of the sources are called, for names; lost ones keep what they have. */
void name_parts(const Model &model, sketch::Sketch &sketch);

} // namespace core::attach
