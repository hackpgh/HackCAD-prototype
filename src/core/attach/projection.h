/**
 * @file
 * Edges of bodies in a sketch (R-SKT-026, R-SKT-027). A projected edge keeps the name of its source, never its number or its
 * place, and follows it. What the source no longer has stays where it was, marked as lost, with all that was made on it.
 */
#pragma once

#include "core/attach/attachment.h"
#include "core/kernel/project.h"
#include "core/sketch/curves.h"
#include "core/sketch/sketch.h"

#include <array>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace core::attach {

/** A body with the names of its edges. */
struct Body {
    kernel::Shape shape;
    std::string part;                                        ///< What its part is called.
    std::vector<kernel::Meet> meets;                         ///< Its edges, but those that no name can tell apart from the rest.
    std::map<std::string, std::vector<std::uint32_t>> edges; ///< The numbers of the edges with a name; several after a split.

    /** The name of an edge; nothing when one of its faces has none, or when another edge has the same one. */
    std::optional<std::string> name_of(std::uint32_t edge) const;
    /** The only edge with a name. Never a guess. */
    std::optional<std::uint32_t> find(const std::string &path) const;
};

/** A body whose faces have these names, the first of them face 1; an empty one is of a face that has none. */
std::shared_ptr<const Body> named(const kernel::Shape &shape, std::string part, const std::vector<std::string> &faces);

/** Gives the body that a feature made; null when there is none, or when it has no shape. */
using Bodies = std::function<std::shared_ptr<const Body>(const std::string &feature)>;

/** The bodies of a model, each worked out once, when it is first asked for. The model must outlive it. */
Bodies bodies_of(const Model &model);

/** An edge of a body to project. */
struct Edge {
    std::string feature, path; ///< As sketch::Source has them.
};

/** A sketch with what was added to it. */
struct Projected {
    sketch::Sketch sketch;
    std::vector<std::string> added; ///< Without the points of a spline.
};

/**
 * Adds edges to a sketch that lies on a plane; the reason when none of them can be. Those that are in it already are left
 * out. With more than one, as of a face, those are left out too that fall on what is projected already, as the upper and
 * the lower edge of a wall do.
 */
std::variant<Projected, std::string> project(const sketch::Sketch &sketch, const kernel::Plane &plane, const std::vector<Edge> &edges,
                                             const Bodies &bodies);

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
bool refresh(sketch::Sketch &sketch, const kernel::Plane &plane, const Bodies &bodies, const std::function<bool(const std::string &)> &stale);

/** Gives a projected entity another source; its rules and sizes stay (R-SKT-027 C4). The reason when that cannot be. */
std::variant<sketch::Sketch, std::string> relink(const sketch::Sketch &sketch, const kernel::Plane &plane, const std::string &entity, const Edge &edge,
                                                 const Bodies &bodies);

/** Makes projected entities ordinary ones, locked where they are (R-SKT-027 C5). A point of a spline stands for all of it. */
std::variant<sketch::Sketch, std::string> break_link(const sketch::Sketch &sketch, const std::vector<std::string> &entities);

/** To be called after every command, when the sketches have their planes: refresh() for every sketch that needs it. */
void follow_sources(const Model &before, Model &after);

/** Whether a feature is made from another one, also through others (R-SKT-026 C8). */
bool depends_on(const Model &model, const std::string &feature, const std::string &other);

/** Fills in what the parts of the sources are called, for names; lost ones keep what they have. */
void name_parts(const Model &model, sketch::Sketch &sketch);

} // namespace core::attach
