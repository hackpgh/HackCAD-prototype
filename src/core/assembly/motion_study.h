/**
 * @file
 * A motion study (R-MOT-008, R-MOT-010): what was asked of the movement of an assembly. It holds no result, because every part, joint
 * and parameter can change it; study_run.h works it out. motion_links.h has the motors that it turns.
 */
#pragma once

#include "core/json.h"
#include "core/model.h"

#include <cstddef>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace assembly {

/** One turn of a motor, all joints to their limits, all switches pressed, or values that a member gave over time. */
enum class StudyKind { turn, travel, press, custom };

/** A free movement of a joint. */
struct JointWay {
    std::string mate = {};    ///< Its ID.
    std::string freedom = {}; ///< As solver::freedoms() names it.

    bool operator==(const JointWay &) const = default;
};

/** Where a joint stands at a time: the value itself, not how far it moves. */
struct StudyKey {
    double time = 0;  ///< In seconds from the start.
    double value = 0; ///< In mm or degrees.
};
/** A joint that a custom study moves: evenly from one of its keys to the next. */
struct StudyRow {
    JointWay way = {};
    std::vector<StudyKey> keys = {}; ///< In rising order of time, at least one.
};

struct MotionStudy {
    std::string id = {};   ///< `study-` and a number.
    std::string name = {}; ///< As a member called it; empty for one named after what it does.
    StudyKind kind = StudyKind::travel;
    std::string mate = {}; ///< Of one turn: the ID of the joint with the motor; else empty.
    std::vector<JointWay> plots = {}; ///< The curves that are shown; none for the one that HackCAD picks.
    bool collisions = true; ///< Whether it looks for parts that hit each other (R-MOT-009).
    bool references = true; ///< Whether reference parts count in that.
    std::vector<StudyRow> rows = {}; ///< Of a custom one.
    json::Object unknown = {};       ///< Fields that a newer HackCAD wrote, kept.
};

/** Its name in files: `turn`, `travel`, `press` or `custom`. */
std::string_view name_of(StudyKind kind);
StudyKind study_kind_named(std::string_view name);

json::Object way_json(const JointWay &way);
json::Value to_json(const MotionStudy &study);
/** Reads what fits `motion_study` in the schema. */
MotionStudy motion_study_of(const json::Value &value);

/** Null when there is none with this ID. */
std::shared_ptr<const MotionStudy> find_study(const core::Model &model, std::string_view id);
/** What people read: the name that a member gave, else such as `One turn of Crank on Ground`. */
std::string study_name(const core::Model &model, const MotionStudy &study);

/** What people read of a free movement: the parts of its joint, and the movement where the joint has several. */
std::string way_words(const core::Model &model, const JointWay &way);

/** After every command: takes joints that are gone out of the studies, and studies out that have nothing left to move. */
void settle_studies(const core::Model &before, core::Model &after);
/** Joints were given new IDs, and the old ones are gone: the studies keep to them. */
void rename_in_studies(core::Model &model, const std::map<std::string, std::string> &became);

} // namespace assembly
