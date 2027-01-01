/**
 * @file
 * The parts of a milled board with their footprints where they lie on it (R-ELEC-008 C3 to C5): pads, holes, outlines and ports in
 * mm from the middle of the board, seen from above. A part on the bottom is mirrored left to right, then turned.
 */
#pragma once

#include "core/electronics/flat.h"
#include "core/electronics/layout.h"
#include "core/library/part.h"
#include "core/model.h"

#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace core::electronics {

/** A pad on the board. */
struct PlacedPad {
    std::string pin; ///< Its number.
    std::string net; ///< The ID of the net of the pin; empty when it is on none.
    Flat copper;
    std::optional<Flat> hole; ///< Nothing for a surface pad.
    bool top = false;         ///< The side of a surface pad; one with a hole has copper on every layer.
};

/** A port on the board: where something plugs in, and the way out. */
struct PlacedPort {
    std::string name;
    kernel::Point2 at, out;
    double width = 0, height = 0;
    std::optional<double> up = {}; ///< The height of its middle above the lower face of the board; nothing when it is not known.
    bool card = false;            ///< A card goes into it.
};

/** A part on the board. */
struct PlacedPart {
    std::string part; ///< Its designator.
    std::shared_ptr<const library::Part> library;
    Spot spot;
    double rotation = 0;
    std::vector<PlacedPad> pads;
    std::vector<Flat> holes; ///< Without copper.
    std::vector<kernel::Point2> outline;
    std::vector<std::vector<kernel::Point2>> marks;
    std::vector<PlacedPort> ports;

    /** Above the board: as the member typed it, else as the library part has it; nothing when nobody said it (R-ELEC-011 C4). */
    [[nodiscard]] std::optional<double> height() const { return spot.height ? spot.height : library->electronic->height; }
};

/** Where a point of a footprint lies on the board. */
kernel::Point2 on_board(const Spot &spot, double rotation, kernel::Point2 point);

/** The library part with an ID: the copy that the project keeps, else the one that HackCAD has; null when neither has a footprint. */
std::shared_ptr<const library::Part> electronic_part(const Model &model, const std::string &id);

/** The way of a footprint on the board: mirrored for the bottom, then turned, without a shift. */
kernel::Point2 turned_way(bool top, double rotation, kernel::Point2 way);

/** The middle line, or the corners, of a flat shape of a pad about its middle; `radius` is what is round of it. */
Flat flat_of(const std::string &shape, double width, double height);

/** A flat shape of a footprint at a place in it, and points of a footprint, where they lie on the board. */
Flat placed_flat(const Spot &spot, double rotation, Flat flat, kernel::Point2 at);
std::vector<kernel::Point2> placed_points(const Spot &spot, double rotation, std::vector<kernel::Point2> points);

/** One part where it lies; nothing when its footprint is not there. */
std::optional<PlacedPart> placed_part(const Model &model, const Placement &placement);

/** All parts of a milled board whose footprints are there; those of a linked board are in the order of its link. */
std::vector<PlacedPart> placed_parts(const Model &model, const Layout &layout);

/**
 * The parts of a board from KiCad. A net is given by its name, for the nets of the file are not those of the project. A connector
 * whose outline is within 3 mm of the outline of the board has a port (R-ELEC-020 C4).
 */
std::vector<PlacedPart> placed_parts(const Linked &link);

/**
 * Where a connector goes that is dropped with its middle within 3 mm of the outline (R-ELEC-008 C6): its opening faces outward and
 * its edge lies on the outline. False, and nothing changed, for any other part or place.
 */
bool snap_to_edge(const library::Electronic &part, const std::vector<kernel::Point2> &outline, Spot &spot, double &rotation);

} // namespace core::electronics
