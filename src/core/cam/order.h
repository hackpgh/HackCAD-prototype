/**
 * @file
 * The order in which the operations of a setup are cut (R-CAM-009 C2, C3): what holds the blank comes first, what frees the part last.
 */
#pragma once

#include "core/cam/job.h"

#include <cstddef>
#include <string>
#include <vector>

namespace core::cam {

/** Where an operation is cut among the others; a lower one comes first. */
int rank_of(const Operation &operation);
/** Whether it is the outline that frees the part. */
bool is_outline(const Operation &operation);

/** Where a new operation goes: behind the last one that is cut before it or with it. */
std::size_t place_for(const std::vector<Operation> &operations, const Operation &one);

/** Why the operation at a place must not be there; empty when it may. Only what comes of that operation counts. */
std::string order_problem(const std::vector<Operation> &operations, std::size_t place);

} // namespace core::cam
