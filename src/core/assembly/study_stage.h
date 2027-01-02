/**
 * @file
 * The parts of a project while a motion study moves them (R-MOT-008, R-MOT-010). It works on what the solver was given, so the project
 * itself stays as it is, and it keeps where all stood at each moment. study_run.h decides what is moved, and how far.
 */
#pragma once

#include "core/assembly/mates.h"
#include "core/assembly/motion_study.h"
#include "core/assembly/solver.h"
#include "core/kernel/motion.h"
#include "core/model.h"

#include <cstddef>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace assembly {

/** More movement than this is not kept for one study: moments, and places of parts in all of them. Our own limits. */
inline constexpr std::size_t MOST_MOMENTS = 12000, MOST_PLACES = 1'500'000;

class StudyStage {
  public:
    /** A free movement of a joint: the sub-assembly it belongs to, and where the solver has it. */
    struct Way {
        std::size_t crew = 0;
        solver::Way way;

        bool operator==(const Way &) const = default;
    };
    struct Wish {
        Way way;
        double value = 0;
    };
    /** The first movement that did not get to its value. */
    struct Missed {
        Way way;
        double value = 0; ///< Where it stands instead.
        std::string words;
    };

    explicit StudyStage(const core::Model &model);

    /** The joints that contradict each other as they are; empty when all are held. */
    const std::string &trouble() const { return trouble_; }

    const std::vector<Way> &ways() const { return ways_; } ///< Every one of every joint, in the order of the project.
    std::optional<Way> find(const JointWay &named) const;
    JointWay named(const Way &way) const;
    bool turns(const Way &way) const;
    /** What people read: the parts of the joint, and the movement where its joint has several. */
    std::string words(const Way &way) const;
    solver::Range range(const Way &way) const;
    double value(const Way &way) const;
    double at_rest(const Way &way) const;
    /** All that goes with a movement by links, itself first. */
    std::vector<std::pair<Way, solver::Carried>> with(const Way &way) const;

    /** Brings movements to values, as far as the joints let them. */
    std::optional<Missed> bring(const std::vector<Wish> &wishes);
    /** Puts all back to where they stand in the project. */
    void rest();

    /** Keeps where all stand now. */
    void keep();
    std::size_t kept() const { return kept_.size(); }
    std::size_t bodies() const;
    /** The instances that stood elsewhere at some moment, and where each of them stood at each; asked once, at the end. */
    std::pair<std::vector<std::string>, std::vector<std::vector<kernel::Motion>>> places() const;
    /** The values of a movement at each moment. */
    std::vector<double> values(const Way &way) const;

  private:
    struct Crew {
        Held held;
        std::vector<kernel::Motion> bodies; ///< At rest.
        std::vector<solver::Values> values;
    };
    struct Moment {
        std::vector<std::vector<kernel::Motion>> bodies; ///< Of each crew.
        std::vector<std::vector<solver::Values>> values;
    };

    const core::Model &model_;
    std::vector<Crew> crews_;
    std::vector<Way> ways_;
    std::vector<Moment> kept_;
    std::string trouble_;
};

} // namespace assembly
