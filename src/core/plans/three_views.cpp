#include "core/drawing/dimension_layout.h"
#include "core/drawing/dimension_room.h"
#include "core/eval/key.h"
#include "core/plans/drawings.h"
#include "core/stock/cut.h"
#include "core/stock/library.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <map>
#include <numbers>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace plans {
namespace {

using core::drawing::Mark;
using core::drawing::Measured;
using core::drawing::Wish;
using Form = kernel::Shadow::Form;

constexpr double AROUND = 21;     ///< Room around the views for two tracks of dimensions (mm).
constexpr double SAME = 0.05;     ///< Up to this two places are one (mm of the model).
constexpr std::size_t MOST = 14;  ///< Places along one direction that get a dimension.

struct Kind {
    const char *name;
    int across, up; ///< The axes of the model that lie to the right and up in the view.
};
/** In the order in which they get the dimensions: a board from above first. */
constexpr std::array<Kind, 3> KINDS{Kind{"top", 0, 1}, Kind{"front", 0, 2}, Kind{"right", 1, 2}};

double side(const Vec3 &size, int axis) { return axis == 0 ? size.x : axis == 1 ? size.y : size.z; }

/** The views with their dimensions as wishes, still without places. */
struct Views {
    std::vector<DrawnView> drawn; ///< In the order of KINDS.
    std::vector<Wish> overall, more;
    std::size_t skipped = 0; ///< Sizes that are too many.
};

Wish length(const DrawnView &view, std::size_t number, const Point2 &from, const Point2 &to, bool level) {
    Wish wish{.measured = {}, .text = {}, .view = number, .paper = view.paper};
    wish.measured.first = {from};
    wish.measured.second = {to};
    wish.measured.way = level ? Point2{1, 0} : Point2{0, 1};
    wish.measured.points = true;
    wish.measured.value = level ? to.x - from.x : to.y - from.y;
    return wish;
}

/** The places in a view that a member measures to: the ends of its lines and the centres of its circles. */
std::vector<Point2> places_in(const DrawnView &view, bool hidden) {
    std::vector<Point2> result;
    for (const auto &[is_hidden, shape] : view.lines->marks) {
        if (is_hidden != hidden)
            continue;
        const auto &n = shape.numbers;
        if (shape.form == Form::line) {
            result.push_back({n[0], n[1]});
            result.push_back({n[2], n[3]});
        } else if (shape.form == Form::circle) {
            result.push_back({n[0], n[1]});
        } else if (shape.form == Form::arc) {
            for (const double angle : {n[3], n[4]})
                result.push_back({n[0] + n[2] * std::cos(angle), n[1] + n[2] * std::sin(angle)});
        }
    }
    return result;
}

/** The distances from the lower left corner of everything in the views, each once over all of them. */
void add_places(Views &views, const Vec3 &size) {
    std::array<std::vector<double>, 3> known;
    for (const bool hidden : {false, true})
        for (std::size_t i = 0; i < KINDS.size(); ++i) {
            const auto &view = views.drawn[i];
            const Point2 low{view.paper.middle.x - side(size, KINDS[i].across) / 2, view.paper.middle.y - side(size, KINDS[i].up) / 2};
            auto places = places_in(view, hidden);
            std::ranges::sort(places, [](const Point2 &a, const Point2 &b) { return a.x < b.x || (a.x == b.x && a.y < b.y); });
            for (const auto &at : places)
                for (const bool level : {true, false}) {
                    const int axis = level ? KINDS[i].across : KINDS[i].up;
                    const double value = level ? at.x - low.x : at.y - low.y;
                    auto &list = known[static_cast<std::size_t>(axis)];
                    if (value < SAME || value > side(size, axis) - SAME || std::ranges::any_of(list, [&](double one) { return std::abs(one - value) < SAME; }))
                        continue;
                    list.push_back(value);
                    if (list.size() > MOST)
                        ++views.skipped;
                    else
                        views.more.push_back(length(view, i, low, at, level));
                }
        }
}

/** The diameters of the circles and the radii of the arcs that are seen, equal ones of a view together. */
void add_round(Views &views) {
    for (std::size_t i = 0; i < views.drawn.size(); ++i) {
        std::vector<Wish> found;
        for (const auto &[hidden, shape] : views.drawn[i].lines->marks) {
            if (hidden || (shape.form != Form::circle && shape.form != Form::arc))
                continue;
            const auto &n = shape.numbers;
            const bool whole = shape.form == Form::circle;
            const auto same = std::ranges::find_if(found, [&](const Wish &one) { return (one.measured.form == Measured::Form::diameter) == whole && std::abs(one.measured.radius - n[2]) < SAME; });
            if (same != found.end()) {
                if (std::hypot(same->measured.centre.x - n[0], same->measured.centre.y - n[1]) > SAME)
                    ++same->measured.count;
                continue;
            }
            Wish wish{.measured = {}, .text = {}, .view = i, .paper = views.drawn[i].paper};
            wish.measured.form = whole ? Measured::Form::diameter : Measured::Form::radius;
            wish.measured.centre = {n[0], n[1]};
            wish.measured.radius = n[2];
            wish.measured.start = whole ? 0 : n[3];
            wish.measured.sweep = whole ? 2 * std::numbers::pi : core::drawing::sweep_of(shape);
            wish.measured.value = whole ? 2 * n[2] : n[2];
            found.push_back(std::move(wish));
        }
        views.more.insert(views.more.end(), found.begin(), found.end());
    }
}

core::drawing::Room room_of(const Page &page, const Views &views) {
    const auto area = page.area();
    core::drawing::Room room{.border = area, .views = {}, .labels = {}, .edges = {}, .lines = {}, .extensions = {}};
    for (const auto &view : views.drawn) {
        room.views.push_back(view.box);
        const auto edges = core::drawing::visible_edges(*view.lines, view.paper);
        room.edges.insert(room.edges.end(), edges.begin(), edges.end());
    }
    return room;
}

/** Puts the dimensions on the page; gives how many found no room. The overall sizes come first when they would not get any. */
std::size_t place(Page &page, Views &views, const core::Display &display) {
    const auto put = [&](const std::vector<std::vector<Wish> *> &groups, std::vector<core::drawing::Drawn> &drawn) {
        auto room = room_of(page, views);
        std::size_t lost = 0;
        for (auto *group : groups) {
            std::ranges::stable_sort(*group, core::drawing::goes_before);
            for (auto &wish : *group) {
                wish.text = core::drawing::label_text(wish.measured, display);
                const auto label = core::drawing::find_room(room, wish);
                if (label)
                    drawn.push_back(core::drawing::drawn(wish.measured, *label, wish.paper, wish.text));
                else
                    ++lost;
            }
        }
        return lost;
    };
    std::vector<Wish> all = views.more;
    all.insert(all.end(), views.overall.begin(), views.overall.end());
    std::vector<core::drawing::Drawn> together, apart;
    auto lost = put({&all}, together);
    if (lost > 0) {
        const auto left = put({&views.overall, &views.more}, apart);
        const auto shown = [&](const std::vector<core::drawing::Drawn> &drawn) {
            return std::ranges::count_if(views.overall, [&](const Wish &wish) { return std::ranges::any_of(drawn, [&](const auto &one) { return one.text == wish.text; }); });
        };
        if (shown(together) < static_cast<std::ptrdiff_t>(views.overall.size())) {
            together = std::move(apart);
            lost = left;
        }
    }
    for (const auto &one : together)
        page.dimension(one);
    return lost;
}

/** The three views at the largest scale at which they fit, in third angle for inches and first angle for mm (R-DRW-001 C7). */
std::optional<std::pair<Views, double>> put_views(Page &page, const Seen &seen, bool hidden, core::Units units) {
    const Vec3 size{seen.high.x - seen.low.x, seen.high.y - seen.low.y, seen.high.z - seen.low.z};
    const auto area = page.area();
    const Point2 all{size.x + size.y, size.y + size.z};
    const double scale = scale_that_fits(all, {area.width - 3 * AROUND, area.height - 3 * AROUND}, units);
    const double gap_x = (area.width - all.x * scale) / 3, gap_y = (area.height - all.y * scale) / 3;
    const bool third = units != core::Units::mm;
    const double front_x = third ? area.x + gap_x : area.x + 2 * gap_x + size.y * scale;
    const double right_x = third ? area.x + 2 * gap_x + size.x * scale : area.x + gap_x;
    const double front_y = third ? area.y + gap_y : area.y + 2 * gap_y + size.y * scale;
    const double top_y = third ? area.y + 2 * gap_y + size.z * scale : area.y + gap_y;
    Views views;
    for (const auto &kind : KINDS) {
        const bool right = kind.across == 1;
        const Point2 at{(right ? right_x : front_x) + side(size, kind.across) * scale / 2, (kind.up == 1 ? top_y : front_y) + side(size, kind.up) * scale / 2};
        auto view = draw(page, seen, kind.name, at, scale, hidden);
        if (!view)
            return std::nullopt;
        views.drawn.push_back(std::move(*view));
    }
    const auto corner = [&](std::size_t i, double x, double y) {
        const auto &middle = views.drawn[i].paper.middle;
        return Point2{middle.x + x * side(size, KINDS[i].across) / 2, middle.y + y * side(size, KINDS[i].up) / 2};
    };
    views.overall = {length(views.drawn[0], 0, corner(0, -1, -1), corner(0, 1, -1), true), length(views.drawn[0], 0, corner(0, -1, -1), corner(0, -1, 1), false),
                     length(views.drawn[1], 1, corner(1, -1, -1), corner(1, -1, 1), false)};
    return std::pair{std::move(views), scale};
}

/** The paper across or upright, whichever shows it larger; across when both are the same. */
Point2 better_paper(const std::string &size, const Vec3 &of, core::Units units) {
    double best = 0;
    Point2 result;
    for (const bool portrait : {false, true}) {
        const auto paper = *core::drawing::paper_of(size, portrait);
        const auto area = Page("", paper).area();
        const double scale = scale_that_fits({of.x + of.y, of.y + of.z}, {area.width - 3 * AROUND, area.height - 3 * AROUND - 15}, units);
        if (scale > best + 1e-9) {
            best = scale;
            result = paper;
        }
    }
    return result;
}

const char *NOT_DRAWN = "The lines of this drawing could not be computed.";

/** Says so in the middle of a page whose lines could not be computed. */
void say_not_drawn(Page &page) {
    const auto area = page.area();
    page.text({area.x + area.width / 2, area.y + area.height / 2}, NOT_DRAWN, 4, "middle");
}

} // namespace

std::string joined(const std::vector<std::string> &all) {
    std::string result;
    for (const auto &one : all)
        result += (result.empty() ? "" : ", ") + one;
    return result;
}

std::string key_of(const Work &work, const assembly::Item &item) {
    const auto *report = work.results.body(item.id);
    return report && report->key ? eval::text_of(*report->key) : std::string();
}

bool not_made(const assembly::Item &item) { return item.process == "ref" || item.process == "bought"; }

Drawing overall(const Work &work) {
    Seen seen;
    for (const auto &item : work.scene.items)
        if (item.process != "ref")
            seen.add(item.solid->shape, key_of(work, item));
    const Vec3 size{seen.high.x - seen.low.x, seen.high.y - seen.low.y, seen.high.z - seen.low.z};
    Drawing result{.page = Page("Overall", better_paper(work.size, size, work.model.units))};
    result.page.say({joined({stock::length_text(size.x, work.model.units) + " wide", stock::length_text(size.y, work.model.units) + " deep",
                             stock::length_text(size.z, work.model.units) + " high"})});
    if (auto views = put_views(result.page, seen, false, work.model.units)) {
        result.scale = views->second;
        place(result.page, views->first, core::display_of(work.model));
    } else {
        say_not_drawn(result.page);
    }
    return result;
}

Drawing part_drawing(const Work &work, const Part &part, const std::string &reference) {
    const auto units = work.model.units;
    Drawing result{.page = Page(part.names.front(), better_paper(work.size, part.size, units))};
    Seen seen;
    seen.add(part.shape, part.key);
    const auto count = "Make " + std::to_string(part.count);
    std::vector<std::string> lines{count + " · " + stock::length_text(part.size.z, units) + " thick × " + stock::length_text(part.size.y, units) + " wide × " +
                                   stock::length_text(part.size.x, units) + " long" + (part.stock ? " · " + part.stock->name : "") + (part.grain ? " · Grain along the length" : "")};
    if (part.names.size() > 1)
        lines.push_back("For " + joined(part.names));
    if (!part.note.empty())
        lines.push_back("The length includes " + part.note);
    if (!reference.empty())
        lines.push_back(reference);
    const auto draw_with = [&](std::size_t lost) {
        Page page(part.names.front(), result.page.paper());
        auto said = lines;
        if (lost > 0)
            said.push_back(std::to_string(lost) + (lost == 1 ? " size has" : " sizes have") + " no room here · Add a drawing sheet for them");
        page.say(said);
        auto views = put_views(page, seen, true, units);
        std::size_t now = 0;
        if (views) {
            result.scale = views->second;
            add_places(views->first, part.size);
            add_round(views->first);
            now = place(page, views->first, core::display_of(work.model)) + views->first.skipped;
        } else {
            say_not_drawn(page);
        }
        result.page = std::move(page);
        return now;
    };
    if (const auto lost = draw_with(0); lost > 0)
        draw_with(lost); // again below a line that says so; it may be off by one that lost its place to that line
    return result;
}

} // namespace plans
