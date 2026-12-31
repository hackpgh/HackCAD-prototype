/**
 * @file
 * Points, boxes and coordinate systems as the views of the jobs write them.
 */
#pragma once

#include "core/cam/placement.h"
#include "core/json.h"

namespace core::cam {

inline json::Value vector_json(const kernel::Vec3 &one) { return {json::Object{{"x", {one.x}}, {"y", {one.y}}, {"z", {one.z}}}}; }

inline json::Value box_json(const Box &box) { return {json::Object{{"low", vector_json(box.low)}, {"high", vector_json(box.high)}}}; }

inline json::Value frame_json(const Frame &frame) {
    return {json::Object{{"origin", vector_json(frame.origin)}, {"x", vector_json(frame.x)}, {"y", vector_json(frame.y)}, {"z", vector_json(frame.z)}}};
}

} // namespace core::cam
