// Runs motion studies of a project and looks up what came of them, for their tests.
#pragma once

#include "core/assembly/motion_study.h"
#include "core/assembly/study_run.h"

#include "../four_bars.h"

#include <algorithm>
#include <memory>
#include <stdexcept>
#include <string>

namespace study_work {

using link_work::Machine;
using link_work::number;
using mate_work::in_quotes;
using mate_work::shifted;

/** Adds a study to a project; its ID. */
inline std::string add(mate_work::Bench &bench, const std::string &args) {
    bench.act("add_study", args);
    return bench.model().studies.back()->id;
}
inline assembly::StudyRun ran(const core::Model &model, const std::string &study) { return *assembly::run_study(model, *assembly::find_study(model, study), [] { return false; }); }
inline assembly::StudyRun ran(const mate_work::Bench &bench, const std::string &study) { return ran(bench.model(), study); }
inline std::string key(const mate_work::Bench &bench, const std::string &study) {
    const auto model = bench.model();
    return assembly::study_key(model, *assembly::find_study(model, study));
}

/** What a joint did; its first movement. */
inline const assembly::Track &track(const assembly::StudyRun &run, const std::string &joint) {
    const auto found = std::ranges::find_if(run.tracks, [&](const auto &one) { return one.way.mate == joint; });
    if (found == run.tracks.end())
        throw std::runtime_error("no track of " + joint + ": " + run.problem);
    return *found;
}

/** The linkage of the lamp: a crank of 6 mm with a motor of 60 rpm, a rocker whose length is the parameter rocker_l, and one turn of it. */
struct Lamp : link_work::FourBars {
    std::string length, study;
    Lamp() : FourBars(6, 30, 18, 28) {
        mate_work::run(*this, params_fixtures::add("rocker_l", "18 mm"));
        const auto now = model();
        length = now.parameters.back()->id;
        for (const auto &part : now.parts)
            if (part->name == "Rocker")
                act("edit_extrude", R"({"feature":)" + in_quotes(part->features.front()->id) + R"(,"width":"rocker_l"})");
        act("add_drive", R"({"mate":)" + in_quotes(crank) + R"(,"speed":60})");
        study = add(*this, R"({"kind":"turn"})");
    }
};

/** A carriage that a belt moves between 0 and 500 mm, at 100, and a pan axis between -45 and 45 degrees, at 10. */
struct Slide : Machine {
    std::string motor, slider, pan;
    Slide() {
        motor = wheel(900, 900);
        slider = slide(limits("travel", 0, 500));
        pan = wheel(600, 600, limits("turn", -45, 45));
        link("belt", motor, slider, R"(,"sizes":{"teeth":20,"pitch":2})");
        act("add_drive", R"({"mate":)" + in_quotes(motor) + R"(,"speed":60})");
        bring(slider, 100);
        bring(pan, 10);
    }
};

} // namespace study_work
