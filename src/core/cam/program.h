/**
 * @file
 * From a job of the project to what the simulation works with: the blank and the part as triangles, the machine, and the paths of all
 * operations that are on (A-CAM-2). Whoever writes the files of a job starts from the same (R-CAM-024).
 */
#pragma once

#include "core/cam/machine.h"
#include "core/cam/remaining.h"
#include "core/cam/simulation.h"

#include <optional>
#include <string>

namespace core::cam {

/** A program, or in `problem` why there is none. */
struct Planning {
    std::optional<Program> program = {};
    std::string problem = {};
    bool stopped = false;
};

/** Works out the paths of a job and puts everything together; an operation without a path is a problem, for a part of a job is no job. */
Planning program_of(const Model &model, const Job &job, const Machine *machine, PathStore &store = paths(), const Stop &stop = &never_stop);

} // namespace core::cam
