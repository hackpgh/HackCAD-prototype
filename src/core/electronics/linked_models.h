/**
 * @file
 * The bodies of the parts of a linked board (R-ELEC-020 C3): the STEP files that its footprints name, brought into the frame of the part
 * and kept as one text each, so that the project needs neither the files nor their places.
 */
#pragma once

#include "core/electronics/linked.h"
#include "core/kernel/kernel.h"
#include "core/kernel/step.h"
#include "core/refusal.h"

#include <cstddef>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace core::electronics {

/** The most different files of 3D models that are read for one board. */
inline constexpr std::size_t MOST_MODELS = 200;
/** The most bytes of all texts that a board brings into a project. */
inline constexpr std::size_t MOST_SHAPE_BYTES = 100'000'000;

/**
 * The bytes of a model by the path that a footprint has for it. Refused with the `kind` of a LeftOut: `model_missing`, `model_outside`,
 * `model_format`, `model_embedded` or `model_large`.
 */
using FindModel = std::function<std::variant<std::string, Refusal>(const std::string &path)>;

/** A model as a footprint names it: first turned about x, y and z, then shifted. */
struct ModelWish {
    std::string path;
    kernel::Vec3 offset, turn, scale{1, 1, 1};
    int line = 0;
};

/** Reads each model once, however many parts have it. */
class LinkedModels {
  public:
    LinkedModels(FindModel find, kernel::Watch watch);

    struct Body {
        std::string hash;
        double height = 0; ///< Of its highest point above the board.
    };
    /** The body of a part with these models. Nothing when none could be read; why is added to `left_out`, with the name of the part. */
    std::optional<Body> body_of(const std::vector<ModelWish> &models, const std::string &part, std::vector<LeftOut> &left_out);

    /** Keeps a shape that is in the frame of its part. Nothing when it cannot be kept, or when there is too much already. */
    std::optional<Body> keep(const kernel::Shape &shape);

    /** The texts of all shapes by their hash. */
    std::map<std::string, std::string> shapes;

  private:
    std::size_t bytes_ = 0; ///< Of `shapes`.
    struct File {
        std::optional<kernel::Shape> shape;
        std::string problem; ///< The kind of a LeftOut; empty when it was read.
    };
    const File &file(const std::string &path);

    FindModel find_;
    kernel::Watch watch_;
    std::map<std::string, File> files_;
    std::map<std::string, Body> bodies_; ///< By the models and how they are placed.
};

} // namespace core::electronics
