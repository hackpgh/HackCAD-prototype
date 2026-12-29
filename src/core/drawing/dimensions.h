/**
 * @file
 * What the dimensions of a sheet measure now (R-DRW-004 C2, C3, C4): their edges and corners found again by name, measured in
 * the coordinates of their view, and what of a view can be picked.
 */
#pragma once

#include "core/attach/body.h"
#include "core/drawing/dimension.h"
#include "core/drawing/lines.h"
#include "core/drawing/sheet.h"
#include "core/drawing/shown.h"
#include "core/eval/plan.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace core::drawing {

inline constexpr const char *FLAT_VIEW = "Dimension a flat view instead";            ///< R-DRW-004 C7
inline constexpr const char *GONE = "The edge this measured is gone";                ///< SCR-DRAW-01 S3
inline constexpr const char *SIZE_GONE = "The size this showed is gone";

/** The plane on which a view that looks so shows the model, in the coordinates of the view. */
kernel::Plane plane_of(const kernel::Look &look);

/** A model with its bodies, evaluated once for all that is asked of it. Neither copied nor moved: its bodies refer to it. */
class Evaluated {
public:
    /** Null when it was stopped. The model must outlive it. */
    static std::shared_ptr<const Evaluated> of(const Model &model, const std::function<bool()> &stop);

    const Model &model;
    const eval::Results results;
    const eval::Plan plan;
    const attach::Bodies bodies;

private:
    Evaluated(const Model &model, eval::Results results);
};

/** What became of a dimension. */
struct Found {
    /** As with other references (architecture/naming.md): `likely` when only something like it was found. */
    enum class State { ok, likely, lost };
    State state = State::lost;
    Measured measured;       ///< Unless lost; when likely, of what is like it.
    std::vector<Anchor> of;  ///< Unless lost, of a picked one: its edges and corners as they are named and look now.
    std::string message = {};///< Unless ok: what is wrong (SCR-DRAW-01 S3).
    std::string reason = {}; ///< The step that is the cause, when one is: "Extrude 3 is suppressed".
};

/** The name of a state as views have it. */
std::string name(Found::State state);

/** What picked edges and corners measure in a view of a sheet (C1); a message in plain words when they cannot be measured there. */
Found measure(const Evaluated &evaluated, const Sheet &sheet, const std::string &view, const std::vector<Anchor> &of);

/** Whether an edge or a corner is still there and can be measured in that view; one that is only like it is not. */
bool stands(const Evaluated &evaluated, const Sheet &sheet, const std::string &view, const Anchor &anchor);

/** Where a corner, or the centre of a round edge, is in a view that looks so. */
struct Held {
    kernel::Point2 at;    ///< In mm of the model, in the coordinates of the view.
    Anchor anchor;        ///< As it is named and looks now.
    bool guessed = false; ///< Only something like it was found.
};
std::optional<Held> held(const Evaluated &evaluated, const Sheet &sheet, const kernel::Look &look, const Anchor &anchor);

/** What a dimension measures now: that of its picks or of its sources. */
Found find(const Evaluated &evaluated, const Sheet &sheet, const SheetDimension &dimension);

/** What a sheet shows for a dimension: what it measures now, or, unless that was found, what it measured last (C4); turned. */
Measured shown(const SheetDimension &dimension, const Found &found);

/** An edge or a corner of a flat view that can be picked. */
struct Pickable {
    std::string body;
    bool corner = false;
    std::uint32_t number = 0;
    kernel::Shadow shape; ///< In mm of the model: a line, a circle, an arc or a point.
    double depth = 0;     ///< How far from the viewer it is; only for comparing.
};

struct Place;

/** Those that lie on the lines drawn, the nearest to the viewer where several lie on one another; none in an isometric view. */
std::vector<Pickable> pickable(const Evaluated &evaluated, const Place &place, const ViewLines &lines);

/** Its name, with what it looks like. */
std::optional<Anchor> anchor_of(const Evaluated &evaluated, const Pickable &pickable);

/** Whether a point of a view lies on one of its lines, and whether that one is a hidden line. */
enum class On { nothing, hidden, visible };
On line_at(const ViewLines &lines, const kernel::Point2 &point);

/**
 * Before a command changes a part, the dimensions that measure it keep what they measure now and what their edges look like, so
 * that this is what they show when the command takes the edges away (C4), and the sections and details keep where they are taken
 * (R-DRW-006 C5). Nothing is noted when the bodies are not at hand.
 */
void settle(const Model &before, Model &after);

} // namespace core::drawing
