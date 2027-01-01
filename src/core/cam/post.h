/**
 * @file
 * From a job to the files that a machine runs (A-CAM-3): everything is checked anew each time, the files are written and read back, and
 * only then does anybody get them (R-CAM-023, R-CAM-024).
 */
#pragma once

#include "core/cam/gcode_header.h"
#include "core/cam/post_files.h"
#include "core/cam/post_rules.h"
#include "core/json.h"

#include <cstddef>
#include <functional>
#include <string>
#include <vector>

namespace core::cam {

/** A bit as somebody has to put it in. */
struct FittedBit {
    int number = 1;
    std::string name, drawer;
    double speed = 0; ///< In rpm.
    double out = 0;   ///< How far it has to stick out of its holder, in mm.
};

/** A file of a job. */
struct PostFile {
    std::string name, text;
    std::vector<std::string> heading;
    std::string setup;                ///< Its ID.
    int number = 1;                   ///< Among the files of its setup.
    std::vector<FittedBit> bits = {}; ///< In the order they are fitted.
    double seconds = 0;
};

/** How much room a setup needs around its zero, in mm. */
struct Clearance {
    std::string setup;
    double right = 0, left = 0, back = 0, front = 0, up = 0, down = 0;
    double raised = 0; ///< How much higher everything is, in a dry run.
};

/** What somebody asks for. Nothing of it leaves out a check (R-CAM-023 C9). */
struct Wish {
    Written written = {};
    bool dry_run = true;
};

struct Posting {
    std::vector<Reason> reasons = {}; ///< Why there are no files; with one of them there are none.
    std::vector<PostFile> files = {};
    std::size_t stem = 0;             ///< How long the first part of their names is, which all of them have.
    std::vector<Clearance> room = {};
    std::vector<std::string> notes = {}; ///< What nobody checked, and what to know before running them.
    std::string untested = {};           ///< What untested() says of the machine; empty when a test confirms it.
    bool dry_run = true, by_hand = false, measures = false;
    bool stopped = false;
};

/**
 * Checks a job and writes its files, in memory.
 * @param proof of the last simulation, or null
 * @param damage changes a written file before it is read back, for the tests of that
 */
Posting post(const Model &model, const Job &job, const std::vector<Machine> &machines, Proof *proof, const Wish &wish, const Stop &stop = &never_stop, const std::function<void(std::string &)> &damage = {});

/** As `post_report` in the schema. */
json::Value to_json(const Posting &posting, Units units);

} // namespace core::cam
