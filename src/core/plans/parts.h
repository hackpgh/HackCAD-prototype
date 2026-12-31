/**
 * @file
 * The parts that the plans show (R-WOOD-019 C1): each cut body lies with its length to the right and its thickness up, and equal ones,
 * by stock, size, grain and form, are one part that is made several times. Mirrored parts are not equal.
 */
#pragma once

#include "core/kernel/motion.h"
#include "core/model.h"
#include "core/plans/page.h"
#include "core/stock/cut_list.h"

#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace plans {

struct Part {
    std::vector<std::string> bodies; ///< The equal ones, in history order.
    std::vector<std::string> names;  ///< Of these bodies.
    std::size_t count = 0;           ///< How often it is made: a body of a pattern has several, each as often as its part is placed.
    std::shared_ptr<const core::Source> stock;
    bool grain = false;
    std::string note;                ///< What joints add to its length.
    bool turned = false;             ///< On a lathe, so that it has a turning template.
    kernel::Shape shape;             ///< Lying, with its lower left front corner at the origin.
    std::string key;                 ///< The same while the shape is.
    Vec3 size;                       ///< Its length, width and thickness.
};

/** The parts that are cut and have a shape, in history order; nothing when it was stopped. */
std::optional<std::vector<Part>> parts_of(const core::Model &model, const std::function<bool()> &stop);

} // namespace plans
