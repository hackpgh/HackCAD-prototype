// The examples of every module of the core (core::modules()). A new module adds its file here, and nothing else.
#pragma once

#include "artwork.h"
#include "assembly.h"
#include "attach.h"
#include "board_milling.h"
#include "cabinets.h"
#include "cam.h"
#include "carving.h"
#include "drawing.h"
#include "edge_profiles.h"
#include "electronics.h"
#include "example.h"
#include "exchange.h"
#include "extrude.h"
#include "fits.h"
#include "flex.h"
#include "height_map.h"
#include "history.h"
#include "holes.h"
#include "inlay.h"
#include "joints.h"
#include "library.h"
#include "marks.h"
#include "measure.h"
#include "params.h"
#include "parts_list.h"
#include "patterns.h"
#include "plans.h"
#include "print.h"
#include "project.h"
#include "rounds.h"
#include "shapes.h"
#include "shells.h"
#include "sketch.h"
#include "splits.h"
#include "stock.h"
#include "tolerance.h"
#include "turning.h"
#include "tutorials.h"
#include "variants.h"

#include <vector>

namespace examples {

inline std::vector<Set> all() {
    return {
        project(),
        extrude(),
        attach(),
        sketch(),
        params(),
        history(),
        shapes(),
        holes(),
        measure(),
        rounds(),
        patterns(),
        shells(),
        splits(),
        fits(),
        flex(),
        edge_profiles(),
        print(),
        exchange(),
        drawing(),
        electronics(),
        variants(),
        library(),
        parts_list(),
        stock(),
        joints(),
        cabinets(),
        assembly(),
        turning(),
        tolerance(),
        marks(),
        artwork(),
        inlay(),
        carving(),
        plans(),
        cam(),
        board_milling(),
        height_map(),
        tutorials(),
    };
}

} // namespace examples
