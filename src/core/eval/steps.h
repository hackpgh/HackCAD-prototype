/**
 * @file
 * The steps of a model, as they are computed: pure functions by type (A-EVAL-1 P3, K1).
 */
#pragma once

#include "core/eval/cache.h"
#include "core/kernel/kernel.h"
#include "core/model.h"
#include "core/naming/reference.h"

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace eval {

/** A step of a body with all that its result depends on. No formula is left in it, and no name that must be looked up. */
struct Step {
    std::string id;   ///< Of its feature, such as `extrude-1`. Its faces are named after it.
    std::string name; ///< As people read it. The result does not depend on it.
    std::string type;
    std::map<std::string, double> values;           ///< Lengths in mm, angles in degrees, whatever the units shown.
    std::map<std::string, std::string> references;  ///< What else is set: a name of a face, a choice.
    std::vector<std::string> uses = {};             ///< The bodies it takes shapes from, beside the one it changes.
    bool suppressed = false;                        ///< Passes on what it is given; also when its condition is off.
    std::string off = {};     ///< When it is off because of its condition: that condition, such as `magnets = yes` (R-PRM-012 C2).
    std::string because = {}; ///< The name of a sketch that it needs and that is off because of its condition (C4).
    /** The parts of the body before it that it works on, such as the edges of a fillet. Found again before it is computed. */
    std::vector<naming::Reference> picks = {};
    std::optional<kernel::Failure> problem = {};    ///< Why it cannot be computed, such as a formula without a value.
    /** Steps before it on its body that it makes again elsewhere, as a pattern does: it gets what each changed. */
    std::vector<std::string> repeats = {};
    /**
     * Steps before it, on any body, whose result it reads as that step left the body: the last one before a sketch whose
     * face it lies on, so the sketch is found where it was drawn whatever came after (R-SKT-006 C1). A step whose feature
     * stands on two bodies, as a split does, is named `id@body`.
     */
    std::vector<std::string> after = {};
    /** What it was built on that is not in a file of KiCad any longer, as a sentence; its failure says it too (R-ELEC-021 C6). */
    std::string missing = {};
    /** A shape that the project keeps, for a body that came from a file. The key has its hash, which `references` gives. */
    std::shared_ptr<const std::string> data = {};

    friend bool operator==(const Step &, const Step &) = default;
};

/** What a step is computed from: nothing but this may be read. */
struct Inputs {
    const Step &step;
    const Solid *body;                  ///< What the steps before it made; null for the first.
    std::vector<const Solid *> others;  ///< The shapes of `uses`, in its order.
    std::vector<naming::Outcome> picks = {}; ///< What became of the `picks` of the step, in their order; none is lost.
    const naming::Index *names = nullptr;    ///< Of the body; null when the step picks nothing.
    /** For each of `repeats`: the body before that step (null for the first) and after it. */
    std::vector<std::pair<const Solid *, const Solid *>> repeated = {};
    /** By the ID of each step of `after`: the body as that step left it. Read it with model_steps::solid_of(). */
    std::map<std::string, const Solid *, std::less<>> left = {};
};

struct Plan;

/** Puts the step of a feature into the plan: as a body of its own, or onto a body before it. */
using Place = void (*)(Plan &plan, Step step, std::string_view part);

/**
 * Fills in what a step takes from its feature beside its sizes: the regions of a sketch, the faces it picks, the body it
 * goes onto, which bodies it uses. It reads the model and the plan so far, and evaluates no shape: plan_of() runs on the
 * window's thread. A problem goes into Step::problem.
 */
using Read = void (*)(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);

/**
 * How one type of step is computed, and what plan_of() and the parameters need to know of a feature of the type
 * (A-EVAL-1 P3). A new type is one entry in registry(); nothing else names it.
 */
struct StepType {
    int version; ///< Of its code. Raise it when the same inputs give another result.
    std::function<kernel::Result<Solid>(const Inputs &)> evaluate;
    /**
     * The settings of its feature that are lengths in mm, which a formula, a parameter or an edit in place can give.
     * plan_of() works them out into Step::values, and params::size_of() reads them. When several cannot be worked out,
     * the step tells of the first.
     */
    std::vector<std::string> sizes = {};
    Place place = nullptr; ///< Where plan_of() puts its step. Null only in types that tests feed plans written by hand.
    Read read = nullptr;   ///< What else plan_of() takes from its feature; null for nothing.
    /** Those of `sizes` that may be below 0 when a formula gives them, as a push into the body; not within 0.001 mm of 0. */
    std::vector<std::string> either_way = {};
    /** Settings that are plain numbers, such as counts, which a formula can give: plan_of() works them out into Step::values
     * whatever they come to, and the step says what it cannot use. */
    std::vector<std::string> numbers = {};
};

using Registry = std::map<std::string, StepType, std::less<>>;

/** The types that HackCAD has. */
const Registry &registry();

/**
 * Computes one step. Whatever is thrown, by the kernel or by HackCAD, becomes a failure. A fault that ends the program,
 * such as a wild pointer or a full stack in the kernel, does not.
 * A face without a name gets a weak one, and is counted (R-HIST-004 C9).
 * @param probed receives whether the failure is one that a test asked for
 */
kernel::Result<Solid> run(const StepType &type, const Inputs &inputs, bool *probed = nullptr);

/**
 * For tests: called before each step that is really computed, by whatever thread computes it. It may take its time,
 * count, or return the failure that the step is to have. Null for none. Set it only while nothing is computed.
 */
using Probe = std::function<std::optional<kernel::Failure>(const Step &)>;
void set_probe(Probe probe);

} // namespace eval
