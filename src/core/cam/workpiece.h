/**
 * @file
 * A body as the machine has it in front of it in one setup, and the room that a bit has in it for a pocket or along a contour
 * (R-CAM-010, R-CAM-011). The room is read off the body where the bit cuts deepest, and nothing of the body may stand in its way
 * above that. All coordinates are those that the machine is told.
 */
#pragma once

#include "core/attach/body.h"
#include "core/cam/placement.h"
#include "core/cam/space.h"
#include "core/kernel/anatomy.h"
#include "core/kernel/splits.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace core::cam {

/** The body of a job in one of its setups. */
struct Workpiece {
    std::shared_ptr<const attach::Body> body;
    Frame frame;
    double top = 0, bottom = 0;             ///< Of the body.
    double blank_top = 0, blank_bottom = 0;
    cutting::Box around;                    ///< The body, seen from above.
    cutting::Box block;                     ///< The blank, seen from above.
    std::vector<double> corners;            ///< How high each corner of the body is, the first being number 1.
    std::vector<kernel::Looks> faces;       ///< What each face looks like, in the model.

    /** The heights at which the body was cut to look into it; only one thread may use a workpiece. */
    struct Read;
    std::shared_ptr<Read> read;

    /** The plane at a height, on which the coordinates are those of the machine. */
    kernel::Plane level(double z) const;
    /** 1 for a flat face that looks up at the bit, -1 for one that looks down, otherwise 0. */
    int facing(std::uint32_t face) const;
    /** The lowest and the highest corner of a face. */
    std::pair<double, double> heights(std::uint32_t face) const;
};

/** Reads the body; nothing when the kernel cannot. */
std::optional<Workpiece> workpiece(std::shared_ptr<const attach::Body> body, const Box &blank, const Frame &frame);

/** What of the body an operation is for: numbers of its faces and edges. */
struct Chosen {
    std::vector<std::uint32_t> faces, edges;
};

/** Where a contour runs, seen from the shape that it goes round. */
enum class Side { outside, inside };

/** The room at one depth. The source of an edge of the room is `ring-` and the number of its ring, or OPEN where no wall is. */
struct Floor {
    double z = 0;
    Space room{{}};
    bool through = false; ///< It goes through the blank, and a little further.
    /** Of a contour: the rings to go along, and on which side of the shape the bit is there. */
    std::vector<std::pair<std::size_t, Side>> along = {};
    std::vector<cutting::Point> middles = {}; ///< Of a pocket: for each floor that was chosen, the point farthest from its edges.
};
inline constexpr const char *OPEN = "open";

/** The room for an operation, the least deep part first, or in `problem` why there is none. */
struct Room {
    std::vector<Floor> floors = {};
    std::string problem = {};
    std::vector<std::string> warnings = {};
};

/** Whether something of the part lies in a room between two heights; nothing when the kernel cannot tell. */
std::optional<bool> blocked(const Workpiece &piece, const Space &room, double from, double to);

/** Walls that go round the body, or round an opening that goes through it. Those that do not stand on its underside come one by one. */
struct Round {
    bool outer = false; ///< Around the body.
    std::vector<std::uint32_t> walls;
};
std::vector<Round> rounds_of(const Workpiece &piece);

/** How far below the blank a cut goes that has to go through it, in mm (R-CAM-009 C9). */
inline constexpr double BELOW = 0.5;

/**
 * The room above the chosen floors.
 * @param radius of the bit: where a pocket has no wall, the bit runs out over the side of the part
 * @param depth  below the top of the part, as the project keeps one that was typed (depth.h)
 */
Room pocket_room(const Workpiece &piece, const Chosen &chosen, double radius, std::optional<double> depth);

/** The room beside the walls that the chosen faces and edges belong to; every contour is followed all the way round. */
Room contour_room(const Workpiece &piece, const Chosen &chosen, double radius, std::optional<double> depth);

} // namespace core::cam
