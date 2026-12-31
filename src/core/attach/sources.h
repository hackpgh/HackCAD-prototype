/**
 * @file
 * Where a sketch finds the edges that it projects, and when it has to look again (R-SKT-026 C4, C10). A step that is made from a
 * sketch may take away or shorten the very edge that the sketch holds on to, so the bodies are looked at as they stood before the sketch.
 */
#pragma once

#include "core/attach/body.h"
#include "core/model.h"

#include <cstddef>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace core::attach {

/** The bodies that a sketch projects edges from. */
class Sources {
  public:
    /** Only these, as they are. */
    Sources(Bodies now) : now_(std::move(now)) {} // NOLINT(google-explicit-constructor): bodies are sources
    /** Those of a model as they stood before one of its sketches, and `now` for an edge that only a later step has made. */
    Sources(const Model &model, const Feature &sketch, Bodies now);

    /** The body that has an edge; without the edge the body as it is now, and null when there is none. */
    std::shared_ptr<const Body> of(const PartName &edge) const;
    /** A body as the sketch found it. */
    std::shared_ptr<const Body> body(const std::string &feature) const;

  private:
    Bodies now_, before_;
    std::shared_ptr<const Model> cut_; ///< What `before_` reads.
    const Part *own_ = nullptr;        ///< The part of the sketch in it; the bodies of all others are the same before and now.
};

/** Which steps a command has changed: those of a part from the first changed one on may have made another body. */
class Changes {
  public:
    Changes(const Model &before, const Model &after);

    /**
     * Whether a body may be another one than before for a sketch: a step of its part has changed or is back from behind the
     * rollback bar, or the sketch itself is back. A step after the sketch counts only when the body was made after it too.
     * What stands behind the bar now is not looked for.
     */
    bool reach(const std::string &body, const std::string &sketch) const;
    /** Whether a sketch stands before the rollback bar now. */
    bool shows(const std::string &sketch) const;

  private:
    struct Extent {
        std::size_t first, was_built, is_built; ///< The first step that has changed, and how many are built before and now.
    };
    std::vector<Extent> parts_;
    std::map<std::string, std::pair<std::size_t, std::size_t>> places_; ///< The part and the step of a feature.
};

} // namespace core::attach
