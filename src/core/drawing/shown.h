/**
 * @file
 * What the views and commands of the module `drawing` share: the bodies that a view shows, and what is drawn as numbers on paper.
 */
#pragma once

#include "core/drawing/layout.h"
#include "core/drawing/lines.h"
#include "core/drawing/sheet.h"
#include "core/drawing/title_block.h"
#include "core/eval/evaluator.h"
#include "core/json.h"
#include "core/kernel/kernel.h"
#include "core/kernel/hidden_lines.h"
#include "core/kernel/project.h"
#include "core/model.h"

#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace core::drawing {

/** The bodies of some parts that views show, with their keys and the box around them. */
struct Gathered {
    std::vector<kernel::Shape> shapes;
    std::vector<std::string> keys;
    std::vector<std::string> ids; ///< Of the bodies: the steps that made them.
    kernel::Vec3 low, high;
    bool deleted = false;    ///< None of the parts is left.
    std::string failed = {}; ///< The step of a body that could not be built; empty when all are.
};

/** The bodies of a model; nothing when it was stopped. */
std::optional<eval::Results> evaluated(const Model &model, const std::function<bool()> &stop);

bool has_part(const Model &model, const std::string &id);

/** The bodies of those parts that views show (R-DRW-002 C5): no merged ones, no references unless `refs` asks for them. */
Gathered gather(const Model &model, const eval::Results &results, const std::vector<std::string> &parts, bool refs);

/** The middle of the box around them. */
kernel::Vec3 middle(const Gathered &gathered);

/** Where a view of a sheet puts what it sees of these bodies. */
OnPaper paper_of(const Sheet &sheet, const SheetView &view, const kernel::Look &look, const Gathered &gathered);

/** The sheet of a model with an ID; null when there is none. */
const Sheet *sheet_named(const Model &model, const std::string &id);

json::Value number(double value);
json::Value text(std::string value);
json::Array numbers_json(const std::vector<double> &numbers);
json::Value rect_json(const Rect &rect);
/** The size of a sheet. */
json::Value paper_json(const kernel::Point2 &paper);
/** A field of some arguments that is text; null when there is none. */
const std::string *text_member(const json::Value &args, std::string_view name);

/** The numbers of a shape of a view on paper. */
std::vector<double> numbers_on_paper(const kernel::Shadow &shape, const OnPaper &paper);
/** The name of its form as views have it. */
std::string form_name(kernel::Shadow::Form form);

/** How far centre lines go past what they go through, in mm on paper. */
inline constexpr double CENTRE_PAST = 2;
/** The centre marks and centre lines of a view (R-DRW-002 C4), the lines this far past what they go through, in mm on paper. */
json::Array centres_json(const ViewLines &lines, const OnPaper &paper, double past);
/** How the lines are drawn on paper at every scale (R-DRW-002 C2). */
json::Value styles_json();
/** The title block of a sheet of that size with these cells, four in a row, the upper row first. */
json::Value title_json(const std::vector<TitleCell> &cells, const kernel::Point2 &paper);

} // namespace core::drawing
