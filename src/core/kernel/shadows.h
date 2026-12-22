/**
 * @file
 * What the files of the adapter that lay edges flat share. It includes Open CASCADE: nothing outside this folder may include it.
 */
#pragma once

#include "core/kernel/project.h"

#include <TopoDS_Edge.hxx>

namespace kernel {

/** What an edge becomes on a plane at right angles to it: a true line, circle, arc or ellipse where it is one (project()). */
Shadow shadow_of(const TopoDS_Edge &edge, const Plane &plane);

} // namespace kernel
