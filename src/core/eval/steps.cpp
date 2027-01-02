/**
 * @file
 * The types of steps.
 */
#include "core/eval/steps.h"

#include "core/eval/plan.h"
#include "core/eval/model_artwork.h"
#include "core/eval/model_carving.h"
#include "core/eval/model_cabinets.h"
#include "core/eval/model_edge_profiles.h"
#include "core/eval/model_cutouts.h"
#include "core/eval/model_enclosure.h"
#include "core/eval/model_fits.h"
#include "core/eval/model_flex.h"
#include "core/eval/model_holes.h"
#include "core/eval/model_imports.h"
#include "core/eval/model_inlay.h"
#include "core/eval/model_interfaces.h"
#include "core/eval/model_footprints.h"
#include "core/eval/model_gears.h"
#include "core/eval/model_joints.h"
#include "core/eval/model_board.h"
#include "core/eval/model_library.h"
#include "core/eval/model_openings.h"
#include "core/eval/model_patterns.h"
#include "core/eval/model_rounds.h"
#include "core/eval/model_shapes.h"
#include "core/eval/model_shells.h"
#include "core/eval/model_splits.h"
#include "core/eval/model_steps.h"
#include "core/eval/model_stock.h"
#include "core/eval/model_turning.h"

#include <exception>
#include <string>
#include <utility>
#include <vector>

namespace eval {
namespace {

Probe &probe() {
    static Probe set;
    return set;
}

} // namespace

const Registry &registry() {
    static const Registry types{
        {"extrude",
         {.version = 3,
          .evaluate = &model_steps::extrude,
          .sizes = {"width", "depth", "distance", "distance2", "offset"},
          .place = &model_steps::place_extrude,
          .read = &model_steps::read_extrude,
          .either_way = {"offset"}}},
        {"push_pull",
         {.version = 1,
          .evaluate = &model_steps::push_pull,
          .sizes = {"distance"},
          .place = &onto_body,
          .read = &model_steps::read_push_pull,
          .either_way = {"distance"}}},
        {"revolve",
         {.version = 1,
          .evaluate = &model_shapes::revolve,
          .sizes = {},
          .place = &model_steps::place_extrude,
          .read = &model_shapes::read_revolve,
          .either_way = {}}},
        {"turning",
         {.version = 1,
          .evaluate = &model_turning::turn,
          .sizes = {"square"},
          .place = &model_steps::place_extrude,
          .read = &model_turning::read_turning,
          .either_way = {}}},
        {"stock_cut",
         {.version = 1,
          .evaluate = &model_stock::stock_cut,
          .sizes = {"length", "width"},
          .place = &own_body,
          .read = &model_stock::read_stock_cut,
          .either_way = {}}},
        {model_stock::BAR,
         {.version = 1,
          .evaluate = &model_stock::stock_bar,
          .sizes = {"length", "width"},
          .place = &own_body,
          .read = &model_stock::read_stock_bar,
          .either_way = {}}},
        {"glue_up",
         {.version = 1,
          .evaluate = &model_stock::stock_cut,
          .sizes = {"length", "width", "board"},
          .place = &own_body,
          .read = &model_stock::read_glue_up,
          .either_way = {}}},
        {"cabinet",
         {.version = 1,
          .evaluate = &model_stock::stock_cut,
          .sizes = {"width", "depth", "height", "offset"},
          .place = &own_body,
          .read = &model_cabinets::read_cabinet,
          .either_way = {"offset"}}},
        {"panel",
         {.version = 1,
          .evaluate = &model_stock::stock_cut,
          .sizes = {"offset"},
          .place = &own_body,
          .read = &model_cabinets::read_panel,
          .either_way = {"offset"}}},
        {"drawers",
         {.version = 1,
          .evaluate = &model_stock::stock_cut,
          .sizes = {},
          .place = &own_body,
          .read = &model_cabinets::read_drawers,
          .either_way = {},
          .numbers = {"count"}}},
        {"slides",
         {.version = 1,
          .evaluate = &model_cabinets::slides,
          .sizes = {},
          .place = &own_body,
          .read = &model_cabinets::read_slides,
          .either_way = {},
          .numbers = {"drawer"}}},
        {"sweep",
         {.version = 1,
          .evaluate = &model_shapes::sweep,
          .sizes = {"diameter"},
          .place = &model_steps::place_extrude,
          .read = &model_shapes::read_sweep,
          .either_way = {}}},
        {"loft",
         {.version = 1,
          .evaluate = &model_shapes::loft,
          .sizes = {},
          .place = &model_steps::place_extrude,
          .read = &model_shapes::read_loft,
          .either_way = {}}},
        {"edge_profile",
         {.version = 1,
          .evaluate = &model_edge_profiles::edge_profile,
          .sizes = {"inset"},
          .place = &model_steps::place_extrude,
          .read = &model_edge_profiles::read_edge_profile,
          .either_way = {"inset"}}},
        {"artwork",
         {.version = 1,
          .evaluate = &model_artwork::artwork,
          .sizes = {"height", "width", "depth", "length", "tick", "numberEvery", "span", "bit"},
          .place = &onto_body_after_uses,
          .read = &model_artwork::read_artwork,
          .either_way = {}}},
        {"inlay",
         {.version = 1,
          .evaluate = &model_inlay::inlay,
          .sizes = {"width", "depth", "gap", "bit"},
          .place = &model_inlay::place_inlay,
          .read = &model_inlay::read_inlay,
          .either_way = {}}},
        {"carved_relief",
         {.version = 1,
          .evaluate = &model_carving::carved_relief,
          .sizes = {"width", "height", "depth", "base", "smoothing", "fade", "stock"},
          .place = &own_body,
          .read = &model_carving::read_carved_relief,
          .either_way = {}}},
        {"hole",
         {.version = 2, // 2: tap drills, clearances and heads of the standards (R-MACH-004, R-MACH-005)
          .evaluate = &model_holes::hole,
          .sizes = {"diameter", "head", "headDepth", "depth", "length"},
          .place = &onto_body_after_uses,
          .read = &model_holes::read_hole,
          .either_way = {}}},
        {"socket",
         {.version = 1,
          .evaluate = &model_fits::socket,
          .sizes = {"depth"},
          .place = &onto_body_after_uses,
          .read = &model_fits::read_socket,
          .either_way = {}}},
        {"fit_piece",
         {.version = 1,
          .evaluate = &model_fits::fit_piece,
          .sizes = {"gap"},
          .place = &own_body,
          .read = &model_fits::read_fit_piece,
          .either_way = {"gap"},
          .numbers = {"index"}}},
        {"fillet",
         {.version = 1,
          .evaluate = &model_rounds::fillet,
          .sizes = model_rounds::size_names(),
          .place = &onto_body,
          .read = &model_rounds::read_rounds,
          .either_way = {}}},
        {"chamfer",
         {.version = 1,
          .evaluate = &model_rounds::chamfer,
          .sizes = model_rounds::size_names(),
          .place = &onto_body,
          .read = &model_rounds::read_rounds,
          .either_way = {}}},
        {"shell",
         {.version = 1,
          .evaluate = &model_shells::shell,
          .sizes = {"wall", "gap", "liner"},
          .place = &onto_body,
          .read = &model_shells::read_shell,
          .either_way = {},
          .numbers = {"ribs"}}},
        {"draft",
         {.version = 1,
          .evaluate = &model_shells::draft,
          .sizes = {},
          .place = &onto_body,
          .read = &model_shells::read_draft,
          .either_way = {},
          .numbers = {"angle"}}},
        {"split",
         {.version = 2, // 2: the sizes of its screws are those of the standards
          .evaluate = &model_splits::split,
          .sizes = {"offset", "clearance", "pinDiameter", "pinLength"},
          .place = &model_splits::place_split,
          .read = &model_splits::read_split,
          .either_way = {"offset"},
          .numbers = {"pins", "dovetails", "bosses"}}},
        {"interface",
         {.version = 1,
          .evaluate = &model_interfaces::interface_step,
          .sizes = {"depth", "gap"},
          .place = &onto_body,
          .read = &model_interfaces::read_interface,
          .either_way = {}}},
        {"lip",
         {.version = 1,
          .evaluate = &model_splits::lip,
          .sizes = {"wall", "clearance"},
          .place = &model_splits::place_lip,
          .read = &model_splits::read_lip,
          .either_way = {}}},
        {"diffuser",
         {.version = 1,
          .evaluate = &model_openings::diffuser,
          .sizes = {"thickness", "inset"},
          .place = &model_openings::place_diffuser,
          .read = &model_openings::read_diffuser,
          .either_way = {}}},
        {"snap_fit",
         {.version = 1,
          .evaluate = &model_flex::snap_fit,
          .sizes = {"width", "thickness", "overlap", "clearance"},
          .place = &model_flex::place_snap_fit,
          .read = &model_flex::read_snap_fit,
          .either_way = {},
          .numbers = {"number", "strain"}}},
        {"joint",
         {.version = 1,
          .evaluate = &model_joints::joint,
          .sizes = {"depth", "length", "thickness", "shoulder", "diameter", "edge", "spacing", "screw", "gap"},
          .place = &model_joints::place_joint,
          .read = &model_joints::read_joint,
          .either_way = {},
          .numbers = {"fingers"}}},
        {"living_hinge",
         {.version = 1,
          .evaluate = &model_flex::living_hinge,
          .sizes = {"thickness", "width"},
          .place = &model_patterns::place_combine,
          .read = &model_flex::read_living_hinge,
          .either_way = {}}},
        {"spring",
         {.version = 1,
          .evaluate = &model_flex::spring,
          .sizes = {"travel", "thickness", "width", "clearance"},
          .place = &model_patterns::place_combine,
          .read = &model_flex::read_spring,
          .either_way = {},
          .numbers = {"turns"}}},
        {"pattern",
         {.version = 1,
          .evaluate = &model_patterns::pattern,
          .sizes = {"spacing1", "spacing2", "length1", "length2"},
          .place = &model_patterns::place_pattern,
          .read = &model_patterns::read_pattern,
          .either_way = {},
          .numbers = {"count", "count1", "count2", "angle"}}},
        {"mirror",
         {.version = 1,
          .evaluate = &model_patterns::mirror,
          .sizes = {},
          .place = &model_patterns::place_mirror,
          .read = &model_patterns::read_mirror,
          .either_way = {}}},
        {"combine",
         {.version = 1,
          .evaluate = &model_patterns::combine,
          .sizes = {},
          .place = &model_patterns::place_combine,
          .read = &model_patterns::read_combine,
          .either_way = {}}},
        {"idler_end",
         {.version = 1,
          .evaluate = &model_patterns::idler_end,
          .sizes = {"length"},
          .place = &onto_body,
          .read = &model_patterns::read_idler_end,
          .either_way = {}}},
        {"import",
         {.version = 1,
          .evaluate = &model_imports::import,
          .sizes = {},
          .place = &model_imports::place_import,
          .read = &model_imports::read_import,
          .either_way = {}}},
        {"board",
         {.version = 1,
          .evaluate = &model_board::board,
          .sizes = {},
          .place = &own_body,
          .read = &model_board::read_board,
          .either_way = {}}},
        {"reference_board",
         {.version = 1,
          .evaluate = &model_board::reference_board,
          .sizes = {"length", "width", "thickness", "hole", "across", "along", "above", "below"},
          .place = &own_body,
          .read = &model_board::read_reference_board,
          .either_way = {"above", "below"}}},
        {"milled_board",
         {.version = 1,
          .evaluate = &model_board::reference_board,
          .sizes = {},
          .place = &own_body,
          .read = &model_board::read_milled_board,
          .either_way = {}}},
        {"mounting_plate",
         {.version = 1,
          .evaluate = &model_board::mounting_plate,
          .sizes = {"thickness", "standoff", "spacing", "length", "width"},
          .place = &own_body,
          .read = &model_board::read_mounting_plate,
          .either_way = {}}},
        {"board_enclosure",
         {.version = 1,
          .evaluate = &model_enclosure::base,
          .sizes = {"wall", "clearance", "standoff"},
          .place = &own_body,
          .read = &model_enclosure::read_base,
          .either_way = {}}},
        {"board_enclosure_lid",
         {.version = 1, .evaluate = &model_enclosure::lid, .sizes = {}, .place = &own_body, .read = &model_enclosure::read_lid, .either_way = {}}},
        {"board_cutouts",
         {.version = 1,
          .evaluate = &model_cutouts::cut,
          .sizes = {"clearance", "chamfer"},
          .place = &onto_body,
          .read = &model_cutouts::read,
          .either_way = {}}},
        {"board_component",
         {.version = 1,
          .evaluate = &model_board::component,
          .sizes = {},
          .place = &model_board::place_component,
          .read = &model_board::read_component,
          .either_way = {}}},
        {"library_part",
         {.version = 1,
          .evaluate = &model_library::library_part,
          .sizes = {},
          .place = &model_library::place_library_part,
          .read = &model_library::read_library_part,
          .either_way = {}}},
        {"footprint",
         {.version = 1,
          .evaluate = &model_footprints::footprint,
          .sizes = {},
          .place = &model_footprints::place_footprint,
          .read = &model_footprints::read_footprint,
          .either_way = {}}},
        {model_gears::GEAR,
         {.version = 1,
          .evaluate = &model_gears::gear,
          .sizes = {"module", "width", "bore", "flat", "backlash"},
          .place = &own_body,
          .read = &model_gears::read_gear,
          .either_way = {},
          .numbers = {"teeth", "angle"}}},
        {model_gears::MOUNT,
         {.version = 1,
          .evaluate = &model_gears::mount,
          .sizes = {"depth", "movement"},
          .place = &onto_body,
          .read = &model_gears::read_mount,
          .either_way = {},
          .numbers = {"slot"}}},
        {"footprint_copies", // no feature: a pattern or a mirror adds it (is_added())
         {.version = 1, .evaluate = &model_footprints::footprint, .sizes = {}, .place = &onto_body, .read = {}, .either_way = {}}}};
    return types;
}

kernel::Result<Solid> run(const StepType &type, const Inputs &inputs, bool *probed) {
    if (probed)
        *probed = static_cast<bool>(probe());
    try {
        if (probe())
            if (auto failure = probe()(inputs.step))
                return std::move(*failure);
        if (probed)
            *probed = false;
        auto made = type.evaluate(inputs);
        if (!made)
            return made;
        auto solid = *made;
        const auto unnamed = naming::complete(solid.shape, inputs.step.id, solid.faces);
        if (!unnamed)
            return unnamed.failure();
        solid.unnamed = *unnamed;
        if (!solid.copies && inputs.body) // whatever else changes a library part leaves it where it stands
            solid.copies = inputs.body->copies;
        return solid;
    } catch (const std::exception &problem) {
        return kernel::Failure{kernel::Error::kernel_failure, std::string("The step stopped: ") + problem.what()};
    } catch (...) {
        return kernel::Failure{kernel::Error::kernel_failure, "The step stopped for an unknown reason."};
    }
}

void set_probe(Probe given) { probe() = std::move(given); }

} // namespace eval
