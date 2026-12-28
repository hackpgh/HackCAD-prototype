#include "core/plans/page.h"

#include "core/drawing/dimension_layout.h"
#include "core/drawing/shown.h"
#include "core/eval/key.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace plans {
namespace {

using core::drawing::number;
using core::drawing::numbers_json;
using core::drawing::rect_json;

constexpr double TITLE = 5, SMALL = 3, STEP = 4.6; ///< Heights of letters, and from one line of the heading to the next (mm).
constexpr double INSET = 3;                        ///< From the frame to what is written.
constexpr double LETTER = 0.52;                    ///< How wide a letter is on average, per height.

} // namespace

bool Seen::add(const kernel::Shape &shape, const std::string &key, const kernel::Motion &motion) {
    const auto made = kernel::placed(shape, motion);
    if (!made)
        return false;
    const auto box = kernel::bounding_box(made->shape);
    if (!box)
        return false;
    eval::Hasher hash;
    hash.add(key);
    for (const double one : motion.turn)
        hash.add(one);
    hash.add(motion.shift.x).add(motion.shift.y).add(motion.shift.z);
    if (shapes.empty()) {
        low = box->low;
        high = box->high;
    } else {
        low = {std::min(low.x, box->low.x), std::min(low.y, box->low.y), std::min(low.z, box->low.z)};
        high = {std::max(high.x, box->high.x), std::max(high.y, box->high.y), std::max(high.z, box->high.z)};
    }
    shapes.push_back(made->shape);
    keys.push_back(eval::text_of(hash.key()));
    return true;
}

std::string shortened(const std::string &text, double width, double height) {
    const auto most = static_cast<std::size_t>(std::max(1.0, width / (height * LETTER)));
    std::size_t letters = 0, end = 0; // counted as code points, so that none is cut in two
    for (std::size_t i = 0; i < text.size(); ++i)
        if ((static_cast<unsigned char>(text[i]) & 0xC0U) != 0x80U && letters++ == most - 1)
            end = i;
    return letters <= most ? text : text.substr(0, end) + "…";
}

Page::Page(std::string title, const Point2 &paper) : title_(std::move(title)), paper_(paper) {
    const auto border = core::drawing::border_of(paper);
    top_ = border.y + border.height - INSET - TITLE;
    text({border.x + INSET, top_}, shortened(title_, border.width - 2 * INSET, TITLE), TITLE, "left", true);
    top_ -= INSET;
}

void Page::say(const std::vector<std::string> &lines) {
    const auto border = core::drawing::border_of(paper_);
    for (const auto &line : lines) {
        top_ -= STEP - 1;
        text({border.x + INSET, top_}, shortened(line, border.width - 2 * INSET, SMALL), SMALL);
        top_ -= 1;
    }
    top_ -= 1;
}

Rect Page::area() const {
    const auto border = core::drawing::border_of(paper_), block = core::drawing::title_block_of(paper_);
    const double low = block.y + block.height;
    return {.x = border.x, .y = low, .width = border.width, .height = top_ - low};
}

void Page::view(const std::string &kind, const OnPaper &paper, const Rect &box, const core::drawing::ViewLines &lines) {
    json::Array marks;
    for (const auto &mark : lines.marks)
        marks.push_back({json::Object{{"style", core::drawing::text(mark.hidden ? "hidden" : "visible")},
                                      {"form", core::drawing::text(core::drawing::form_name(mark.shape.form))},
                                      {"numbers", {numbers_json(core::drawing::numbers_on_paper(mark.shape, paper))}}}});
    views_.push_back({json::Object{{"kind", core::drawing::text(kind)}, {"x", number(paper.x)}, {"y", number(paper.y)}, {"scale", number(paper.scale)}, {"state", core::drawing::text("ok")},
                                   {"message", core::drawing::text("")}, {"box", rect_json(box)}, {"lines", {std::move(marks)}},
                                   {"centres", {core::drawing::centres_json(lines, paper, core::drawing::CENTRE_PAST)}}}});
}

void Page::dimension(const core::drawing::Drawn &drawn) {
    auto one = core::drawing::to_json(drawn);
    one.insert_or_assign("state", core::drawing::text("ok"));
    dimensions_.push_back({std::move(one)});
}

void Page::text(const Point2 &at, const std::string &text, double height, const char *align, bool bold) {
    texts_.push_back({json::Object{{"x", number(at.x)}, {"y", number(at.y)}, {"text", core::drawing::text(text)}, {"height", number(height)}, {"align", core::drawing::text(align)}, {"bold", {bold}}}});
}

void Page::line(const Point2 &from, const Point2 &to) { lines_.push_back({numbers_json({from.x, from.y, to.x, to.y})}); }

void Page::ring(const Point2 &centre, double radius, const std::string &number_in) {
    rings_.push_back({json::Object{{"x", number(centre.x)}, {"y", number(centre.y)}, {"radius", number(radius)}, {"text", core::drawing::text(number_in)}}});
}

json::Object Page::drawn() const {
    return {{"paper", core::drawing::paper_json(paper_)}, {"views", {views_}}, {"dimensions", {dimensions_}}, {"texts", {texts_}},
            {"leaders", {lines_}}, {"rings", {rings_}}, {"styles", core::drawing::styles_json()}};
}

json::Object Page::json(const std::vector<core::drawing::TitleCell> &cells) const {
    auto result = drawn();
    result.emplace("border", rect_json(core::drawing::border_of(paper_)));
    result.emplace("titleBlock", core::drawing::title_json(cells, paper_));
    return result;
}

json::Object Page::bare(const Rect &clip) const {
    auto result = drawn();
    result.emplace("clip", rect_json(clip));
    return result;
}

std::optional<DrawnView> draw(Page &page, const Seen &seen, const std::string &kind, const Point2 &at, double scale, bool hidden, const core::drawing::Special &special) {
    const auto look = special.look ? special.look : core::drawing::look_of(kind);
    const auto lines = core::drawing::lines_of(seen.shapes, {.bodies = seen.keys, .kind = kind, .hidden = hidden, .smooth = false, .special = special});
    if (!lines)
        return std::nullopt;
    auto [low, high] = core::drawing::seen_box(*look, seen.low, seen.high);
    if (special.ring) {
        const auto &[centre, radius] = *special.ring;
        low = {centre.x - radius, centre.y - radius};
        high = {centre.x + radius, centre.y + radius};
    }
    DrawnView result{.kind = kind, .paper = {.x = at.x, .y = at.y, .scale = scale, .middle = {(low.x + high.x) / 2, (low.y + high.y) / 2}}, .box = {}, .lines = *lines};
    const auto corner = result.paper.at(low);
    result.box = {.x = corner.x, .y = corner.y, .width = (high.x - low.x) * scale, .height = (high.y - low.y) * scale};
    page.view(kind, result.paper, result.box, **lines);
    return result;
}

double scale_that_fits(const Point2 &size, const Point2 &room, core::Units units) {
    double smallest = 1;
    for (const double scale : core::drawing::scales_for(units)) {
        smallest = scale;
        if (size.x * scale <= room.x + 1e-6 && size.y * scale <= room.y + 1e-6)
            return scale;
    }
    return std::min(smallest, std::min(room.x / std::max(size.x, 1e-6), room.y / std::max(size.y, 1e-6)));
}

} // namespace plans
