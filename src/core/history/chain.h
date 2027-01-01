/**
 * @file
 * What every step and sketch of a project is built from, also in other parts, and the loops that this must not have (R-SKT-044). A
 * step is built from what its settings name and from the steps before it on its body; what it takes from a body of another part, it
 * takes from that part as it is when it is finished.
 */
#pragma once

#include "core/eval/plan.h"
#include "core/model.h"
#include "core/refusal.h"

#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace core::history {

/** What each step is built from. The model must live longer and not change. */
class Chain {
  public:
    explicit Chain(const Model &model);

    /** A step that another one is built from, or a body of another part as all its steps leave it. */
    struct Link {
        std::string id;
        bool whole = false; ///< The finished body that starts with the step.

        friend auto operator<=>(const Link &, const Link &) = default;
    };

    /** A step with its part and its place there. */
    struct Step {
        std::shared_ptr<const Feature> feature; ///< Null when there is none.
        const Part *part = nullptr;
        std::size_t at = 0;
    };

    Step step(std::string_view id) const;

    const Part *part(std::string_view id) const;

    /** What a step is built from directly. */
    std::vector<Link> of(const std::string &id) const;

    /** The shortest way from a step to what `reached` says, both included; empty when there is none. Longer than one: the step itself does not count. */
    std::vector<Link> way(const std::string &from, const std::function<bool(const Link &)> &reached) const;

    /** Everything that a step is built from, through any number of others. */
    std::vector<Link> all(const std::string &from) const;

    /** A way as people read it: "Sketch 4 is built from Sketch 2, and that from Extrude 1 in Plate". */
    std::string words(const std::vector<Link> &way) const;

  private:
    std::map<std::string, const Part *, std::less<>> parts_;
    std::map<std::string, Step, std::less<>> steps_;
    std::map<std::string, std::vector<std::string>, std::less<>> bodies_; ///< The steps of each body, in their order.
    std::map<std::string, std::vector<std::string>, std::less<>> on_;     ///< The bodies that a step is on.
    std::map<std::string, std::vector<std::string>, std::less<>> taken_;  ///< The bodies that a step takes shapes from.
    std::map<std::string, std::vector<std::string>, std::less<>> faces_;  ///< The steps that made the faces of a joint.
};

/**
 * Why a sketch cannot be linked into a part, where a new step goes, which is at the rollback bar: the source is built from the part
 * there, or it comes later in the same part (R-SKT-044 C1, C2). None when it can, and when there is no such part.
 */
std::optional<std::string> link_loop(const Chain &chain, const std::string &source, const std::string &part);

/**
 * Refuses a change that would let a linked sketch or an interface be built from itself, whatever command makes it: a sketch that is
 * attached, projected or shown elsewhere, a joint on another face, another order. None when there is no loop, or it was there before.
 */
std::optional<Refusal> refuse_loop(const Model &before, const Model &after);

} // namespace core::history
