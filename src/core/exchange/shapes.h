/**
 * @file
 * From bodies to checked triangles at a quality (A-XCH-1 K1, K2): what every exporter of triangles starts with.
 */
#pragma once

#include "core/eval/evaluator.h"
#include "core/exchange/facets.h"
#include "core/kernel/motion.h"
#include "core/model.h"

#include <array>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace core::exchange {

/** How exact a mesh is: the farthest from the true surface in mm, and the angle between neighbouring facets in degrees. */
struct Quality {
    const char *id;
    double distance, angle;
};

/** Draft, normal and fine (R-XCH-001 C3). */
const std::array<Quality, 3> &qualities();
/** The one with an ID; null when there is none. */
const Quality *find_quality(std::string_view id);

/** A body to export, or why it cannot be. */
struct Source {
    std::string id, name;
    std::shared_ptr<const eval::Solid> solid;
    std::string problem;                 ///< In plain words, when there is no solid to use.
    std::string part = {};               ///< The name of its part.
    std::string colour = {};             ///< Such as `#1f6fd6`, as the file gave it that it came from; empty for none.
    std::string data = {};               ///< Bodies with the same are one shape at several places; empty for one that is its own.
    kernel::Motion at = {};              ///< Where `data` stands.
    std::vector<std::string> threads = {}; ///< Its holes whose thread is only shown, by the names of their walls.
};

/**
 * The bodies with these IDs as a rebuild left them, in the order of the project. One that failed is a problem: the last good shape on the
 * screen is not what the project says. What does not exist, or is part of another body now, is left out; so are references and
 * bought bodies, unless `by_hand` says that a member picked them for this export (R-FAB-002 C1).
 */
std::vector<Source> sources(const Model &model, const eval::Results &built, const std::vector<std::string> &ids, bool by_hand = false);

/** The triangles of a body; with a problem and without them when it has no shape, or its mesh does not close. */
struct Ready {
    std::string id, name, problem;
    CheckedFacets checked;
};

/** Makes and checks the triangles of a body. */
Ready make_ready(const Source &source, const Quality &quality);

/** Those that a file of triangles may have: what does not close is left out, and the others are written still (R-XCH-002 C3, C4). */
std::vector<const Ready *> closed(const std::vector<Ready> &bodies);

} // namespace core::exchange
