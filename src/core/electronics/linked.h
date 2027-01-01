/**
 * @file
 * A board that was made in KiCad, as a project keeps it (R-ELEC-020, R-ELEC-021): the board as it was when its file was last read, where
 * the file lies, and what changed then. It is the `link` of a milled board (board.h), which has no parts, traces or holes of its own.
 *
 * All in mm from the middle of the outline as it was first read, seen from above, x to the right and y up. Each part, hole and piece of
 * the outline has an ID that stays when the file is read again, by the `key` that KiCad gives it, so what was built on it finds it.
 */
#pragma once

#include "core/electronics/board_shape.h"
#include "core/json.h"
#include "core/kernel/kernel.h"
#include "core/library/electronic.h"
#include "core/library/part.h"
#include "core/refusal.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <variant>
#include <vector>

namespace core::electronics {

/** The most parts and holes of a linked board, and the most things it names as not read. */
inline constexpr std::size_t MOST_LINKED_PARTS = 2000, MOST_LINKED_HOLES = 2000, MOST_LEFT_OUT = 200;
/** With more holes of pads than this, none of them is cut into the 3D board: it would be slow. */
inline constexpr std::size_t MOST_CUT = 400;
/** How high the block of a part is that has no 3D model (R-ELEC-020 C3). */
inline constexpr double ESTIMATED_HEIGHT = 2;

/** A closed line with the identifier in the file of each piece; empty for a piece that has none. */
struct LinkedRim {
    Rim rim;
    std::vector<std::string> keys;
};

/** A pad, in the frame of its part. */
struct LinkedPad {
    std::string id, key;     ///< Such as `pad-12`; the wall of its hole in the board is named after it.
    std::string number, net; ///< The net by its name; empty for none.
    kernel::Point2 at;
    double width = 0, height = 0;
    std::string shape = "rect"; ///< `round`, `oval` or `rect`.
    double turn = 0;            ///< Of its copper about its middle, in degrees, counter-clockwise.
    kernel::Point2 hole_at;
    double hole_width = 0, hole_height = 0; ///< 0 for a surface pad.
};

/** A round hole of a part without copper, in the frame of the part. */
struct LinkedBore {
    std::string id, key;
    library::Bore bore;
};

/** A part on the board. Its frame is as for a library part: seen from the side it is on, x to the right, y up. */
struct LinkedPart {
    std::string id;  ///< Such as `board_component-4`, the ID of the step that is its body too.
    std::string key;
    std::string name; ///< Its designator, such as `U3`, or `U3 (2)` when the file has it twice.
    std::string value, footprint;
    kernel::Point2 at;
    double rotation = 0; ///< As of a Placement: one on the bottom is mirrored left to right first.
    bool top = true;
    std::vector<LinkedPad> pads;
    std::vector<LinkedBore> holes;
    std::vector<kernel::Point2> outline;
    double height = ESTIMATED_HEIGHT;
    bool estimated = true;  ///< Its body is a block, for no 3D model was found.
    std::string shape;      ///< The SHA-256 of its 3D model in the project, in the frame of the part; empty for a block.
    bool connector = false; ///< Something plugs in, when it lies near the outline (C4).
    std::shared_ptr<const library::Part> library = {}; ///< The same as a library part, for what asks for one; not in files.
};

/** A mounting hole; `to` is the other end of a slot. */
struct LinkedHole {
    std::string id, key, name;
    kernel::Point2 at, to;
    double diameter = 0;
};

struct LinkedTrack {
    std::string net;
    bool top = true;
    double width = 0;
    std::vector<kernel::Point2> points;
};

struct LinkedVia {
    std::string net;
    kernel::Point2 at;
    double drill = 0, size = 0;
};

/** Something in the file that is not on the board here, or is simpler here. What `kind` says stands in linked_words.cpp. */
struct LeftOut {
    std::string kind, name;
    std::optional<kernel::Point2> at;
    int line = 0;  ///< Of the file; 0 when it has none.
    int count = 1; ///< Of the same kind, when they are not named one by one.
};

/** One difference between the board and what it was before the last time its file was read (R-ELEC-021 C5). */
struct LinkChange {
    std::string what; ///< `part`, `connector`, `hole` or `outline`.
    std::string how;  ///< `added`, `removed`, `moved`, `height` or `changed`.
    std::string id, name;
    std::optional<kernel::Point2> at; ///< Where it is now, or was last.
};

/** A part or hole that is not in the file any longer. It gets its ID back when it returns. */
struct Gone {
    std::string what, id, key, name;
    kernel::Point2 at;
};

/** A linked board. */
struct Linked {
    std::string file;   ///< Its name without the folder.
    std::string path;   ///< Where it lies. In a project file relative to that file when they share a folder, with `/`.
    std::string format; ///< `kicad_pcb` or `step`.
    std::string hash;   ///< The SHA-256 of the file as it was read.
    std::string saved;  ///< When the file was last changed, as `2026-12-31T14:32:05`; empty when nobody said it.
    int major = 0;      ///< The version of KiCad that saved it; 0 for STEP.
    kernel::Point2 origin; ///< Where 0,0 lies in the file, with y up.
    double width = 0, height = 0;
    double thickness = 0;
    int copper = 2; ///< Copper layers; 0 for STEP, which does not say it.
    LinkedRim outer;
    std::vector<LinkedRim> cut_outs;
    std::vector<LinkedHole> holes;
    std::vector<LinkedPart> parts;
    std::vector<LinkedTrack> tracks;
    std::vector<LinkedVia> vias;
    std::vector<LeftOut> left_out;
    std::vector<LinkChange> changes;
    std::vector<Gone> gone;
    std::uint64_t last = 0; ///< The last number given to a hole or a piece of the outline.
    json::Object unknown = {};
};

/** The form of the board without its holes. */
BoardShape shape_of(const Linked &link);

/** Whether the holes of the pads are cut into the 3D board. */
bool cuts_pads(const Linked &link);

/** Moves the outline and everything that stands on the board; `origin` stays. */
void move_by(Linked &link, kernel::Point2 by);

/** Names the holes that the 3D board does not have, before everything else that was left out. */
void name_uncut(Linked &link);

/** Fills in what is worked out from the rest: the library part of each part. */
void complete(Linked &link);

/** The record as the document and the reader write it: `linked_board` in the schema. */
json::Value to_json(const Linked &link);

/** Reads what to_json() gave; refused when it is more than the limits, or has an outline or a number that cannot be. */
std::variant<Linked, Refusal> linked_of(const json::Value &value);

/** Whether a name is a letter and a number, as `J1` for a connector and `H2` for a hole. */
bool is_numbered(const std::string &name, char letter);

/** A name that is not taken yet: `U3`, then `U3 (2)`. It is taken then. */
std::string name_once(std::set<std::string> &taken, const std::string &name);

/** Keeps the first MOST_LEFT_OUT and says how many more there are. */
void shorten(std::vector<LeftOut> &left_out);

/** A place in the file, as `x 12.5, y 30 mm`, where y runs down in a file of KiCad. Given with y up. */
std::string place_in_file(kernel::Point2 at);

/** A sentence about something that was not read, such as `A line of the outline has an open end at x 12.5, y 30 mm (line 40).` */
std::string sentence(const LeftOut &one, const Linked &link);

} // namespace core::electronics
