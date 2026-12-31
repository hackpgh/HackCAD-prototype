/**
 * @file
 * Export by process (R-FAB-003): the bodies that are made, grouped by how they are made, and the files of each group. A group has a
 * maker for its files; one without a maker is listed with the files it will have, and nothing is written for it.
 */
#pragma once

#include "core/cutting/contours.h"
#include "core/eval/evaluator.h"
#include "core/exchange/shapes.h"
#include "core/exchange/three_mf_write.h"
#include "core/json.h"
#include "core/model.h"

#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace core::exchange {

/** The file with the plans, which the window draws (R-WOOD-019 C5). */
inline constexpr const char *PLANS = "plans.pdf";

/** The name of the group for the wiring list; the others have the name of their process. */
inline constexpr const char *ELECTRONICS = "electronics";

/** A body of a group. */
struct Made {
    Source source;
    std::string part;  ///< The ID of its part.
    std::string stock; ///< The name of the stock that it is made from; empty when none is chosen.
    std::size_t count = 1;   ///< How often it is made: as its part is placed (assembly::Placings), or printed (print::quantity_of()).
    bool not_placed = false; ///< Its part stands nowhere in the assembly.
};

/** The bodies of one process, or the wiring of the project. */
struct ProcessGroup {
    std::string process;
    std::vector<Made> bodies;
};

/** What an export by process starts from. Nothing in it changes, so that any thread may work on it. */
struct ProcessJob {
    std::shared_ptr<const Model> model;
    std::vector<ProcessGroup> groups; ///< Those that the project has, in the order cut, laser, print, cnc, cast, electronics (C1).
    std::string project;              ///< The name for the folder and the files.
    Quality quality{};
    Slicer slicer = Slicer::prusa;
    std::shared_ptr<std::string> plans = std::make_shared<std::string>(); ///< The bytes of PLANS, empty until they are drawn.
};

/** Asked now and then; true stops the work. */
using Stopped = std::function<bool()>;

/** Bytes, or a message why there are none. */
using Bytes = std::variant<std::string, json::Value>;

/** A file that a group will have. */
struct ProcessFile {
    std::string name; ///< With its ending.
    std::function<Bytes(const Stopped &)> bytes = {}; ///< None for a file that nothing makes yet.
};

/** What becomes of a group: its files, and a message when they cannot be written (C4). */
struct ProcessPlan {
    std::vector<ProcessFile> files;
    std::optional<json::Value> problem = {};
    bool later = false; ///< HackCAD has no maker for these files yet.
};

/** Works out the files of a group. */
using Maker = std::function<ProcessPlan(const ProcessJob &, const ProcessGroup &, const Stopped &)>;
/** The makers by the name of their group. */
using Makers = std::map<std::string, Maker>;

/** The contours that are cut out of a sheet for a body, or a message why there are none. */
using Outline = std::function<std::variant<cutting::Flat, json::Value>(const Source &)>;
/** Those round the largest flat face of a body, seen from outside; its other side when only that one is engraved. */
std::variant<cutting::Flat, json::Value> sheet_outline(const Source &body);

/** One DXF for each sheet stock, with the parts side by side at true size (C3). */
Maker laser_maker(Outline outline = &sheet_outline);
/** The makers that HackCAD has: cut, laser, print, cnc and electronics. */
const Makers &built_in_makers();

/** Takes the bodies that are made (R-FAB-002 C1) as a rebuild left them. */
ProcessJob take_by_process(std::shared_ptr<const Model> model, const eval::Results *built, const std::string &project, const Quality &quality, Slicer slicer);

/** The files of every group, in the order of the groups; nothing when it was stopped. */
std::optional<std::vector<ProcessPlan>> plan_by_process(const ProcessJob &job, const Makers &makers, const Stopped &stopped = {});

/** How writing ended. */
struct ProcessEnd {
    bool stopped = false;                 ///< Before anything was written.
    bool exists = false;                  ///< The folder of the project is there and may not be used; nothing was written.
    std::vector<ProcessPlan> groups = {}; ///< With the files that were written, or the problem that kept them from it.
};

/**
 * Writes the files of the groups that have no problem into `<folder>/<project>/<process>` (C2). All bytes are made before the first is
 * written, and the files of a group are written all or none. A file of the same name is replaced; every other one stays (C5).
 * @param replace whether the folder of the project may be there already
 */
ProcessEnd write_by_process(const ProcessJob &job, const std::vector<ProcessPlan> &plan, const std::string &folder, bool replace, const Stopped &stopped = {});

/** As `process_export` in the schema says. */
json::Value to_json(const ProcessJob &job, const std::vector<ProcessPlan> &plan);

} // namespace core::exchange
