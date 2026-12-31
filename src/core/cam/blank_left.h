/**
 * @file
 * A blank while bits cut it from above and from below, seen from both sides: how high the material still stands at a place, and what
 * the whole blank reaches up to or lies on. It takes the paths as they are, so a corner that a round bit does not get into stays.
 * Where it cannot tell whether something is left it says both ends, the highest and the lowest that are possible.
 */
#pragma once

#include "core/cam/bit.h"
#include "core/cam/path.h"
#include "core/cam/placement.h"
#include "core/cutting/pieces.h"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <optional>
#include <vector>

namespace core::cam {

/** One of the two sides of a blank as the model lies. */
enum class Face { top, underside };
inline Face other(Face side) { return side == Face::top ? Face::underside : Face::top; }

/** Between which heights of the model a side of the blank ends; `outer` is the thicker blank. */
struct Level {
    double outer = 0;
    double inner = 0; ///< The same as `outer` where it is certain.
    bool looked_at_all = true; ///< Otherwise there was too much to look at, and `inner` is only the lowest that is possible.

    bool certain() const;
};

/** What is left at one place. */
struct Spot {
    Level level = {};
    bool gone = false;     ///< Cut through for certain.
    bool may_be_gone = false;
};

/** The height that a side reaches, and a place where it does. */
struct Outermost {
    double height = 0;
    std::optional<cutting::Box> place = {}; ///< Nothing when material is only possible there, or none is left.
};

/** The cuts that count for a question: all, or those that are marked. */
using Counted = std::optional<std::vector<bool>>;

/** A blank and the cuts in it. */
class CutBlank {
  public:
    explicit CutBlank(const Box &whole);

    /**
     * Cuts along a path.
     * @param frame   of the setup that the path is in
     * @param shallow how much less deep than planned it may have come out, in mm
     * @return the number of the cut, from 0
     */
    std::size_t cut(const std::vector<std::shared_ptr<const Path>> &paths, const Bit &bit, const Frame &frame, double shallow = 0);
    std::size_t cuts() const { return count_; }

    /** How far out anything of a side may still stand. */
    Outermost outermost(Face side, const Counted &counted = {}) const;
    /** Whether no cut has changed a place since it was found; much quicker than to look for it again. */
    bool still_there(Face side, const Outermost &found) const;

    /**
     * How far out a side stands, and how far out it surely has material all round, wide enough to lie flat on.
     * @param area  the part of the blank that is asked about, in the plan of the model
     * @param floor no cut takes the side below this height
     */
    Level level(Face side, const cutting::Box &area, double floor) const;
    /** The plan of the whole blank. */
    cutting::Box plan() const;

    /** What a probe of 0.2 mm meets at a place. */
    Spot at(Face side, cutting::Point place) const;

  private:
    /** The way of a bit from one point to another. */
    struct Stroke {
        cutting::Piece way = {};
        cutting::Box box = {};
        double radius = 0;
        double sure = 0, deepest = 0; ///< Heights in the model: what it takes away for certain, and at most.
        bool whole = true;            ///< Whether it takes away all that is under its radius down to `sure`.
        Face side = Face::top;
        std::size_t cut = 0;
    };
    /** A piece of the plan, with the strokes that may still change it. Heights count outwards from the side that is asked about. */
    struct Patch {
        cutting::Point low = {}, high = {};
        double height = 0, least = 0;  ///< Of the side.
        double back = 0, most = 0;     ///< Of the other side, and as far as it may have come.
        std::vector<std::size_t> open = {};

        double size() const { return std::max(high.x - low.x, high.y - low.y); }
        bool gone() const;
        bool may_be_gone() const;
    };
    class Search;

    Patch whole_patch(Face side, const cutting::Box &area, const Counted &counted) const;
    void settle(Patch &patch, Face side) const;

    Box whole_;
    std::vector<Stroke> strokes_;
    std::size_t count_ = 0;
};

} // namespace core::cam
