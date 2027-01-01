/**
 * @file
 * The view `artwork`: what a panel tells about a text, a drawing or a scale.
 */
#include "core/artwork/artwork.h"
#include "core/artwork/scale.h"
#include "core/artwork/words.h"
#include "core/attach/attachment.h"
#include "core/eval/model_artwork.h"
#include "core/eval/plan.h"

#include <algorithm>
#include <cstddef>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::artwork {
namespace {

/** The most points that the small picture of a drawing has. */
constexpr std::size_t MOST_POINTS = 20'000;

json::Value point_json(const kernel::Point2 &point) { return {json::Array{{point.x}, {point.y}}}; }

/** An outline as points for the picture, as long as there is room for more. */
void add_line(json::Array &lines, const kernel::Outline &outline, bool open, std::size_t &points) {
    if (points >= MOST_POINTS)
        return;
    json::Array line;
    for (const auto &point : points_of(outline, 6))
        line.push_back(point_json(point));
    if (open && !outline.empty())
        line.push_back(point_json(end_of(outline.back())));
    points += line.size();
    lines.push_back({json::Object{{"open", {open}}, {"points", {std::move(line)}}}});
}

json::Value counted_json(const Counted &all) {
    json::Array open;
    for (const auto &[from, to] : all.open)
        open.push_back({json::Object{{"from", point_json(from)}, {"to", point_json(to)}}});
    return {json::Object{{"closed", {static_cast<double>(all.closed)}}, {"open", {std::move(open)}}}};
}

json::Value read_artwork(const Session &session, const json::Value &args) {
    const auto model = session.document().snapshot();
    const auto &id = *args.member("feature")->as<std::string>();
    const auto plan = eval::plan_of(*model);
    for (const auto &body : plan.bodies)
        for (const auto &step : body.steps) {
            if (step.id != id || step.type != eval::model_artwork::TYPE)
                continue;
            json::Object result;
            const auto source = step.references.find("source");
            if (source != step.references.end() && source->second == "drawing" && step.data)
                if (const auto drawing = drawing_from(*step.data))
                    result.emplace("report", report_json(*drawing));
            if (source != step.references.end() && source->second == "scale") {
                const auto rule = eval::model_artwork::rule_of(step);
                if (const auto why = problem_of(rule); !why.empty())
                    return {json::Object{{"problem", {why}}}};
                const auto marks = marks_of(rule);
                json::Array ticks, numbers;
                for (const auto &tick : marks.ticks)
                    ticks.push_back({json::Object{{"at", {tick.at}}, {"length", {tick.length}}}});
                for (const auto &number : marks.numbers)
                    numbers.push_back({json::Object{{"at", {number.at}}, {"text", {number.text}}}});
                result.emplace("ticks", json::Value{std::move(ticks)});
                result.emplace("numbers", json::Value{std::move(numbers)});
            }
            return {std::move(result)};
        }
    return {json::Object{{"problem", {id + " is no text, drawing or scale."}}}};
}

// trace: R-SKT-042.C8
json::Value read_text(const Session & /*session*/, const json::Value &args) {
    const auto *font = args.member("font"), *align = args.member("align");
    const auto text = worded(args, font ? *font->as<std::string>() : std::string(BUILT_IN_FONT), align_from(align ? *align->as<std::string>() : "left").value_or(Align::left));
    if (const auto *refused = std::get_if<Refusal>(&text))
        return {json::Object{{"problem", {refused->reason}}}};
    const auto &all = std::get<Worded>(text);
    json::Array outlines;
    const auto add = [&](const kernel::Outline &outline) {
        json::Array line;
        for (const auto &point : points_of(outline, 6))
            line.push_back(point_json(point));
        outlines.push_back({std::move(line)});
    };
    for (const auto &shape : all.shapes) {
        add(shape.outer);
        for (const auto &hole : shape.holes)
            add(hole);
    }
    return {json::Object{{"outlines", {std::move(outlines)}}, {"missing", texts_json(all.missing)}}};
}

} // namespace

// trace: R-FEAT-027.C4, C11
json::Value report_json(const Drawing &drawing) {
    const auto plain = counted(drawing, false), joined = counted(drawing, true);
    json::Array lines;
    std::size_t points = 0;
    const auto shapes = shapes_of(drawing, false);
    for (const auto &shape : shapes) {
        add_line(lines, shape.outer, false, points);
        for (const auto &hole : shape.holes)
            add_line(lines, hole, false, points);
    }
    for (const auto &line : plain.open_lines)
        add_line(lines, line, true, points);
    std::vector<std::string> unread;
    for (const auto &one : drawing.unread)
        unread.push_back(named(one));
    const auto box = box_of(drawing);
    return {json::Object{{"width", {box.empty() ? 0 : box.width()}},
                         {"height", {box.empty() ? 0 : box.height()}},
                         {"hasUnits", {drawing.has_units}},
                         {"texts", {static_cast<double>(drawing.texts)}},
                         {"unread", texts_json(unread)},
                         {"asDrawn", counted_json(plain)},
                         {"gapsClosed", counted_json(joined)},
                         {"lines", {std::move(lines)}}}};
}

std::vector<NamedView> views() { return {{"artwork", &read_artwork}, {"text_outlines", &read_text}}; }

} // namespace core::artwork
