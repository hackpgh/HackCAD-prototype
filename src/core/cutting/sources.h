/**
 * @file
 * The lines a cutting file is made of (R-XCH-010 C1, C7): the edges of a sketch, or those of a flat face of a body.
 */
#pragma once

#include "core/cutting/pieces.h"
#include "core/kernel/cut_face.h"
#include "core/sketch/sketch.h"

#include <set>
#include <string>
#include <vector>

namespace core::cutting {

/** The entities of a sketch that make edges, with their IDs as sources: no points, no construction and no reference geometry. */
std::vector<Piece> sketch_pieces(const sketch::Sketch &sketch);

/** The edges of a flat face, `edge-<number>` as sources; adds those of recesses to `engraved`. */
std::vector<Piece> face_pieces(const std::vector<kernel::FaceEdge> &edges, std::set<std::string> &engraved);

} // namespace core::cutting
