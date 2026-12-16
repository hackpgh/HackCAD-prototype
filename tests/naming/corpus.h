// The corpus of R-HIST-007: models as they are saved after each step, edits of them, and where each chosen part must be
// afterwards. That place is stated as geometry, so a wrong name cannot confirm itself.
#pragma once

#include "steps.h"

#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace corpus {

/** Where a chosen part is: every part of its sort with this form, direction and centre. What is not given may be anything. */
struct At {
    std::string form;             ///< As kernel::name(Form); empty when the part must be gone.
    char axis = 0;                ///< 'x', 'y' or 'z': the direction of the part runs along it.
    std::optional<double> x = {}, y = {}, z = {};
    std::optional<double> size = {}; ///< The length of an edge, where two with one centre are told apart.
};
/** "flat part across z at Z = 21". */
std::string words(const At &place);

/** A step, and where what it picks must be in the body before it. */
struct Step {
    eval::Step step;
    std::vector<At> places = {};
};

using Sizes = std::map<std::string, double>;

/** The six kinds that every type of step needs (C8). */
enum class Kind { resize, divide, merge, draw_again, reorder, suppress };
const char *name(Kind kind);

/** An edit: sizes of a model that get other values. A model has sizes for its variants too, as `slot` for one more step. */
struct Edit {
    Kind kind;
    std::string type; ///< The type of step that is edited, or whose faces are.
    std::string words;
    Sizes changes;
};

struct Model {
    std::string name;
    Sizes sizes;
    std::function<std::vector<Step>(const Sizes &)> make;
    std::vector<Edit> edits;
};

/** The models that HackCAD is tested with. */
std::vector<Model> models();

struct Row {
    int edits = 0, rebuilt = 0, right = 0, marked = 0, lost = 0, wrong = 0;
};

struct Report {
    int saved = 0;                   ///< Models, one after each step.
    Row all;
    std::map<std::string, Row> kinds;  ///< By "outline resize".
    std::map<std::string, Row> models; ///< By the name of the model, all its steps together.
    std::vector<std::string> wrong;  ///< What was found elsewhere: the model, the edit, the step and both places.
    std::vector<std::string> failed; ///< Edits with a failed step.
    std::vector<std::string> faults; ///< Of the corpus itself: a model that does not build, a place where nothing is.

    bool passes() const; ///< C4 and C5.
    std::string text() const;
};

/** Applies each edit to the model as saved after each of its steps. */
Report run(const std::vector<Model> &models, const naming::Resolver &resolve = &naming::resolve);

/** What differs from the text of the last accepted run, a line each; empty when nothing does. */
std::string difference(const Report &report, const std::string &accepted);

/** "fillet: merge" for each kind of edit that a type of step does not have. */
std::vector<std::string> gaps(const std::vector<Model> &models);

} // namespace corpus
