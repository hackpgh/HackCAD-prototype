/**
 * @file
 * The drawn pages of the plans (R-WOOD-019 C1, C2): the whole project from three sides, the parts pulled apart with their numbers,
 * a part with its sizes, and the joints enlarged. How many pages each takes is known without drawing it.
 */
#pragma once

#include "core/assembly/scene.h"
#include "core/eval/evaluator.h"
#include "core/model.h"
#include "core/plans/page.h"
#include "core/plans/parts.h"

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace plans {

/** What all pages are made from. */
struct Work {
    const core::Model &model;
    const assembly::Scene &scene;
    const eval::Results &results; ///< Of the same model: the keys of its bodies.
    std::string size; ///< `Letter` or `Tabloid`.
    const std::function<bool()> &stop;
};

/** A page and the scale that its title block names, 0 for none or several. */
struct Drawing {
    Page page;
    double scale = 0;
};

/** The whole project from the front, the side and above with its outer sizes. */
Drawing overall(const Work &work);
/** The parts pulled apart, numbered in the order they are built, with their names; nothing when it was stopped. */
std::optional<Drawing> exploded(const Work &work);
/** A part from three sides with its sizes; `reference` says where its template is, empty for none. */
Drawing part_drawing(const Work &work, const Part &part, const std::string &reference);

/** One kind of joint, shown by the first one that can be made. */
struct Joinery {
    std::size_t joint = 0; ///< In Scene::joints.
    std::size_t count = 0; ///< How many of the kind there are.
};
/** The kinds of joints between parts that are made, in the order they were first used. */
std::vector<Joinery> kinds_of_joints(const assembly::Scene &scene);
inline constexpr std::size_t JOINTS_ON_A_PAGE = 4;
/** The joints from `first` on, as many as a page takes. */
Drawing joinery(const Work &work, const std::vector<Joinery> &kinds, std::size_t first);

/** Whether a part is left out of what is made: a reference or something bought. */
bool not_made(const assembly::Item &item);

/** The key of the shape of a body, for the lines that are kept. */
std::string key_of(const Work &work, const assembly::Item &item);
/** The texts with commas between them. */
std::string joined(const std::vector<std::string> &all);

} // namespace plans
