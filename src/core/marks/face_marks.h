/**
 * @file
 * What a member says about single faces (R-MACH-006, R-DRW-011 C1): that a face will be machined, with its surface finish, and
 * that it is a datum. One mark holds both for its face, by the persistent name of the face (A-NAME-1), so that it stays through
 * changes. Whatever works on the machined faces, such as an allowance for a casting, asks marks_now() and takes those that are
 * machined() (R-MACH-006 C5).
 */
#pragma once

#include "core/attach/body.h"
#include "core/eval/plan.h"
#include "core/json.h"
#include "core/model.h"
#include "core/naming/reference.h"

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace core::marks {

/** The finish of a face when nobody says another one: Ra in micrometres (R-MACH-006 C1). */
inline constexpr double USUAL_FINISH = 3.2;

struct FaceMark {
    std::string id;            ///< Such as `face-mark-1`.
    attach::PartName face;
    double finish = 0;         ///< Ra in micrometres; 0 for a face that is not marked as machined.
    std::string datum = {};    ///< Its letter; empty for a face that is no datum.
    json::Object unknown = {}; ///< Fields that this version does not know; kept.

    bool machined() const { return finish > 0; }
};

/** The ID of the part that a face belongs to; empty when the step that made its body is gone. */
std::string part_of(const Model &model, const attach::PartName &face);

/** The marks of a model, in the order they were made. */
std::vector<FaceMark> marks_of(const Model &model);

/** Puts them into the model; those that say nothing any more are left out. */
void store(Model &model, const std::vector<FaceMark> &marks);

/** A mark with where its face is now. */
struct MarkNow {
    FaceMark mark;
    naming::Outcome::State state = naming::Outcome::State::lost; ///< `likely` when only something like it is there: such a guess shows nowhere.
    std::string body;                   ///< That holds the face now.
    std::vector<std::uint32_t> numbers; ///< Of the face, and of all its pieces when it was divided (C3); none when lost.
    std::string reason = {};            ///< Why it is lost, when a step is the cause.

    bool stands() const { return state == naming::Outcome::State::found; }
    bool has(std::string_view in, std::uint32_t number) const;
};

/** Where one face is now; the mark is empty but for the face. */
MarkNow face_now(const eval::Plan &plan, const attach::Bodies &bodies, const attach::PartName &face);

std::vector<MarkNow> marks_now(const Model &model, const eval::Plan &plan, const attach::Bodies &bodies);

/** What a face is called: the step that made it, and which of its faces it is. */
std::string face_words(const Model &model, const attach::PartName &face);

/** The finish as drawings and lists have it: `Ra 3.2`. */
std::string finish_text(double finish);

/** Notes what a face looks like now, when it is found, so that it is found again after the next change; whether that is new. */
bool note(attach::PartName &face, const MarkNow &now, const attach::Bodies &bodies);

/** Does so for all marks, from the bodies as they were before a command, and drops those of parts that it deleted. */
void settle(const Model &before, Model &after, const eval::Plan &plan, const attach::Bodies &bodies);

} // namespace core::marks
