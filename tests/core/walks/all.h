// The changes that every module of the core (core::modules()) offers the random walk. A new module adds its file here, and nothing else.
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
#include "exchange.h"
#include "extrude.h"
#include "fits.h"
#include "flex.h"
#include "height_map.h"
#include "history.h"
#include "holes.h"
#include "joints.h"
#include "library.h"
#include "marks.h"
#include "params.h"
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
#include "variants.h"
#include "walk.h"

#include <vector>

namespace walks {

inline std::vector<Walk> all() {
    return {
        project(),
        extrude(),
        attach(),
        sketch(),
        params(),
        history(),
        shapes(),
        holes(),
        rounds(),
        patterns(),
        shells(),
        splits(),
        fits(),
        flex(),
        edge_profiles(),
        exchange(),
        tolerance(),
        drawing(),
        electronics(),
        print(),
        variants(),
        library(),
        stock(),
        joints(),
        cabinets(),
        assembly(),
        turning(),
        marks(),
        artwork(),
        inlay(),
        carving(),
        plans(),
        cam(),
        board_milling(),
        height_map(),
    };
}

} // namespace walks
