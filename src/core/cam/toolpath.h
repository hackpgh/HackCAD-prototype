/**
 * @file
 * The toolpath of an operation (R-CAM-009 to R-CAM-012): what it cuts in the body as it is now, where the bit goes, how long that
 * takes, and what the member has to know. Nothing of it is kept in the project (R-CAM-001 C5).
 */
#pragma once

#include "core/cam/choice.h"
#include "core/cam/feeds.h"
#include "core/cam/job.h"
#include "core/cam/material.h"
#include "core/cam/path.h"
#include "core/cam/workpiece.h"
#include "core/eval/key.h"
#include "core/model.h"

#include <functional>
#include <list>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

namespace core::cam {

/** The paths that were worked out last, each by everything it comes from: a change elsewhere in the part does not work it out again (R-CAM-012 C2). */
class PathStore {
  public:
    /** The path with a key, worked out when it is not there. One that was stopped is not kept. */
    std::shared_ptr<const Path> get(const eval::Key &key, const std::function<Path()> &make);
    /** How many have been worked out so far. */
    int made() const;

  private:
    struct Kept {
        eval::Key key;
        std::shared_ptr<const Path> path;
    };
    static constexpr std::size_t MOST = 256;
    mutable std::mutex mutex_;
    std::list<Kept> kept_; ///< The one that was used last comes first.
    int made_ = 0;
};
/** The one that the views share. */
PathStore &paths();

/** How far an operation is. */
enum class Progress {
    ready,
    problem,   ///< There is no path; `problem` says why (R-CAM-012 C6).
    needs_bit,
    not_built, ///< This HackCAD has no toolpath for this type.
    off
};

/** What came out for an operation. */
struct Toolpath {
    Progress progress = Progress::not_built;
    std::string problem = {};
    std::vector<std::string> warnings = {};
    std::vector<Unreached> unreached = {};       ///< In the coordinates of the setup.
    std::vector<std::shared_ptr<const Path>> paths = {}; ///< One after the other.
    std::vector<double> floors = {};             ///< How deep each of them goes.
    Numbers numbers = {};
    std::optional<double> seconds = {};          ///< About how long it takes; nothing without a feed.
    int layers = 0;
    int tabs = 0;
    double depth = 0;                            ///< How far the bit goes below the top of the blank, as the panel shows it (R-CAM-040).
    bool stopped = false;
};

/** What every operation of a job shares. */
struct Shop {
    const Model &model;
    const Job &job;
    Material material;
    Limits limits;
    double thickness = 0; ///< Of the blank.
    bool tapping = false; ///< Whether the machine says that it can tap (R-CAM-013 C6).
    PathStore &store;
    const std::function<bool()> &stop;
};

/** Whether there are toolpaths for a type of operation. */
bool has_toolpath(const std::string &type);

/** What an operation cuts, or why that cannot be found. */
struct Target {
    json::Array geometry = {}; ///< With the names as they are now.
    Chosen chosen = {};
    std::string problem = {};
};
/** Finds the faces and edges of an operation in the body of its job (R-HIST-005 C4). */
Target target_of(const attach::Body &body, const json::Array &geometry);

/** The room for an operation in the body as it is now. */
Room room_of(const Operation &operation, const Workpiece &piece, const Chosen &chosen, double radius);

/** What the room asks of a bit: its narrowest place, its tightest round corner and its depth (R-CAM-006 C1). */
void ask_of_room(Need &need, const Room &room, const Workpiece &piece);

/** The same, read off the body for what the operation cuts, with the settings that it is given with. Returns why it cannot be cut, or nothing. */
std::string ask_of_body(Need &need, const Model &model, const Workpiece &piece, const Operation &operation, const Bit *bit = nullptr);

/** Tabs as the settings of an operation have them, or the usual ones for a blank (R-CAM-011 C2). */
TabWish tabs_in(const json::Object &settings, double thickness);

/** Why the tabs that somebody typed for a contour cannot be there (R-CAM-011 C6); empty when they can, or when that is not known yet. */
std::string tabs_problem(const Shop &shop, const Operation &operation, const Workpiece &piece);

/** The body of a job as it lies in one of its setups; nothing while it cannot be built or the blank does not hold it. */
std::optional<Workpiece> workpiece_in(const Model &model, const Job &job, const Setup &setup);

/** The side of a contour that leaves the part whole; empty when the shape does not say. */
std::string side_for(const Operation &operation, const Workpiece &piece);

/** Works out the path of an operation. */
Toolpath toolpath(const Shop &shop, const Operation &operation, const Workpiece &piece);

} // namespace core::cam
