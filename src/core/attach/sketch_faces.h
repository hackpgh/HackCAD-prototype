/**
 * @file
 * Where the face that a sketch lies on is in the model that is shown, to tint it (R-SKT-057 C6, C7).
 */
#pragma once

#include "core/model.h"
#include "core/queries.h"
#include "core/session.h"

#include <cstdint>
#include <string>
#include <vector>

namespace core::attach {

/** Faces of one body, by their numbers in the mesh, from 1. */
struct BodyFaces {
    std::string body;
    std::vector<std::uint32_t> numbers;
};

/**
 * Every piece that the model has of the face that a sketch lies on. The face is the one that the sketch was put on, as it was before the
 * sketch; a later step may have divided it, also between bodies. `before` names a step when the model is shown as it was just before
 * that. Empty for a sketch on a plane or beside a round face, for one that lost its face, and when nothing is left of the face.
 */
std::vector<BodyFaces> faces_of_sketch(const Model &model, const std::string &sketch, const std::string &before = {});

/** The view `sketch_faces`: the same for a shell. */
json::Value read_sketch_faces(const Session &session, const json::Value &args);

} // namespace core::attach
