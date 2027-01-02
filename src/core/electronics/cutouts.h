/**
 * @file
 * Openings in a part that a member drew, for what is on a board inside it: its controls (R-ELEC-028), its ports (R-ELEC-027
 * C2) or the pictures of its displays (R-ELEC-038 C2). They
 * are the feature `board_cutouts` in the shell that it cuts. The settings name the `body`, the `board` by its step and what the
 * openings are `from` (`controls`, `ports` or `displays`), `off` (IDs of controls, ports or displays without one), `notches` (of ports), `clearance`,
 * `chamfer` and `caps`. Where the openings are follows from the board and the shell each time they are built.
 *
 * A control is measured along its own axis, away from the board: 0 is the face of the board that rests on standoffs, and for a control
 * on the lower side the same face, with lengths downward.
 */
#pragma once

#include "core/electronics/carrier.h"
#include "core/electronics/port_opening.h"
#include "core/json.h"
#include "core/kernel/kernel.h"
#include "core/model.h"
#include "core/refusal.h"

#include <cstddef>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace core::electronics {

inline constexpr const char *BOARD_CUTOUTS = "board_cutouts"; ///< The type of its step.

inline constexpr double CAP_CLEARANCE = 0.4; ///< Across an opening, more than the cap (R-ELEC-028 C1).
inline constexpr double CAP_CHAMFER = 0.6;   ///< Around the outer edge of an opening (R-ELEC-028 C2).
inline constexpr double LEAST_BETWEEN = 0.8; ///< Of wall between two openings (R-ELEC-028 C5); assumed.

/** `window` is the picture of a display and not a cap: its `size` is its width and its `arm` its height. */
enum class CapShape { round, cross, stick, window };
/** What the openings of a step are for. */
enum class OpeningsFor { controls, ports, displays };

/** A cap as it was typed, in mm; a size that nobody typed is missing. One cap can sit on several controls. */
struct Cap {
    std::vector<std::string> controls = {};
    CapShape shape = CapShape::round;
    std::optional<double> size = {};   ///< Its diameter, or the length of a cross.
    std::optional<double> arm = {};    ///< How wide the arms of a cross are.
    std::optional<double> height = {}; ///< Above the control.
    std::optional<double> neck = {}, thick = {}, pivot = {}, tilt = {}; ///< Of a stick: its diameter under the cap, how thick the cap is, the pivot above the board, and how far it tilts, in degrees.

    bool sized() const { return size && ((shape != CapShape::cross && shape != CapShape::window) || arm); }
    /** Whether all is known that the check of the tilt needs. */
    bool tilts() const { return size && height && neck && thick && pivot && tilt; }
};

/** A control, or several under one cap, for one opening; or a display, at the middle of its picture. */
struct Capped {
    Cap cap;
    std::string id = {}, name = {}; ///< The first control, and what people call all of them.
    kernel::Point2 at = {};
    double turn = 0;      ///< Degrees, of a cross or a window.
    bool top = true;
    double face = 0;      ///< Of the board on that side.
    std::optional<double> stands = {}; ///< The far end of the control; nothing when nobody knows it.
    bool on = true;
};

/** A port and whether it gets an opening. */
struct Ported {
    CarrierPort port;
    bool on = true, notch = false;
};

/** All openings of a step, before the shell is known. */
struct Cutouts {
    std::string body = {}, board = {}, name = {}; ///< The shell, the board and what people call the board.
    OpeningsFor from = OpeningsFor::controls;
    double clearance = CAP_CLEARANCE, chamfer = CAP_CHAMFER;
    std::vector<Capped> controls = {}; ///< Or the displays.
    std::vector<Ported> openings = {};
    kernel::Motion at = {}; ///< Where the board is in the project.
};

/** The openings as the settings say; refused with the reason when there can be none. */
std::variant<Cutouts, Refusal> cutouts_of(const Model &model, const Feature &feature);
/** The controls of the library on a board: buttons, switches, sticks and knobs. */
std::vector<const CarrierBody *> controls_of(const Model &model, const Carrier &carrier);
/** What is on a board whose picture the library knows. */
std::vector<const CarrierBody *> displays_of(const Carrier &carrier);
/** The IDs of the up, down, left and right switch of the board when it has one of each; else empty. */
std::vector<std::string> dpad_of(const Model &model, const Carrier &carrier);

/** The name in files: `round`, `cross`, `stick` or `window`. */
const char *name_of(CapShape shape);
/** For a step, and back. */
std::string cutouts_text(const Cutouts &all);
std::optional<Cutouts> cutouts_from(const std::string &text);

/** Of an opening: the cap and its room, and the chamfer with `more`. As points and a radius, in the plane of the board. */
std::vector<Flat> opening_of(const Capped &control, double clearance, double more = 0);

/** What was found out about the opening for a control. */
struct CapFound {
    enum class State { opening, off, size, none } state = State::opening; ///< `size`: the size of the cap is missing; `none`: the shell is not over it.
    double inside = 0, outside = 0; ///< Of the shell, along the axis of the control.
    bool curved = false, beside = false; ///< The outside is not level; the opening reaches over an edge or into another hole.
    std::optional<double> above;     ///< How far the cap stands out of the shell; below 0 inside it.
    std::optional<double> touches;   ///< Of a stick: the angle at which it meets the shell, or its full tilt when it does not.
    std::optional<double> wall;      ///< To the nearest opening, when that is less than LEAST_BETWEEN.
    std::size_t nearest = 0;         ///< That opening.
};
/** What was found out about a port. */
struct PortFound {
    CasePort made;
    double from = 0, to = 0;             ///< What is cut, along its way out.
    double notch_from = 0, notch_to = 0;
    double outside = 0;                  ///< Of the shell in front of its middle.
};
struct CutoutsFound {
    std::vector<CapFound> controls;
    std::vector<PortFound> ports;
    std::size_t count() const; ///< Of the openings.
};
/** Measures the shell in front of each control and port. */
kernel::Result<CutoutsFound> look(const Cutouts &all, const kernel::Shape &shell);
/** Why there is nothing to cut, or the chamfer is too large; nothing when all is well. */
std::optional<std::string> impossible(const Cutouts &all, const CutoutsFound &found);
/** What a member should look at, in plain words; empty when there is nothing. */
std::string worth_a_look(const Cutouts &all, const CutoutsFound &found);

/** The tilt at which a stick meets the shell, or its full tilt when it does not; the cap has to have all sizes. */
double touching_angle(const Capped &control, double clearance, double chamfer, double inside, double outside);

} // namespace core::electronics
