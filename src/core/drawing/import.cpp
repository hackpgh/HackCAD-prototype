#include "core/drawing/import.h"

#include "core/drawing/dimension_room.h"
#include "core/drawing/sections.h"
#include "core/drawing/sizes.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace core::drawing {
namespace {

using Form = Measured::Form;
using kernel::Point2;

constexpr double SAME = 1e-4;
constexpr const char *NOWHERE = "No view of this sheet shows it at its true length";
constexpr const char *NO_ROOM = "No room beside this view · Move the views apart or choose a smaller scale";

/** A flat view that dimensions can go into. */
struct Flat {
    std::string kind;
    bool taken = false; ///< A section or a detail.
    kernel::Look look;
    OnPaper paper;
    std::shared_ptr<const ViewLines> lines;
    std::size_t place = 0;   ///< In Room::views.
    std::size_t holding = 0; ///< How many dimensions it has.
};

/** A size in a view. */
struct Sight {
    std::size_t view = 0; ///< In the list of flat views.
    Measured measured;
    On on = On::nothing;
};

/** Sizes that share a dimension: one, or equal round ones (C4). */
struct Group {
    std::vector<Source> sources;
    std::string name, text;
    std::vector<Sight> sights;
    bool machined = false;
};

/** How well the ends of a size, or its circle, are seen. */
On seen_on(const Measured &measured, const ViewLines &lines) {
    if (measured.form == Form::diameter || measured.form == Form::radius) {
        const double angle = measured.start + measured.sweep / 2;
        return line_at(lines, {measured.centre.x + measured.radius * std::cos(angle), measured.centre.y + measured.radius * std::sin(angle)});
    }
    if (measured.first.empty() || measured.second.empty())
        return On::nothing;
    const auto best = [&](const std::vector<Point2> &points) {
        On on = On::nothing;
        for (const auto &point : points)
            on = std::max(on, line_at(lines, point));
        return on;
    };
    return std::min(best(measured.first), best(measured.second));
}

bool same_points(const std::vector<Point2> &a, const std::vector<Point2> &b) {
    return std::any_of(a.begin(), a.end(), [&](const Point2 &one) {
        return std::any_of(b.begin(), b.end(), [&](const Point2 &other) { return std::hypot(one.x - other.x, one.y - other.y) <= SAME; });
    });
}

/** Whether a picked dimension shows a size already. */
bool same_size(const Measured &a, const Measured &b) {
    if (a.form != b.form || std::abs(a.value - b.value) > SAME)
        return false;
    if (a.form == Form::diameter || a.form == Form::radius)
        return std::hypot(a.centre.x - b.centre.x, a.centre.y - b.centre.y) <= SAME;
    return (same_points(a.first, b.first) && same_points(a.second, b.second)) || (same_points(a.first, b.second) && same_points(a.second, b.first));
}

/** What the sheet shows so far. */
struct Page {
    Room room;
    std::vector<Flat> views;
    std::vector<std::pair<std::string, Measured>> shown; ///< With the kinds of their views.
};

std::optional<Page> page_of(const Evaluated &evaluated, const Sheet &sheet, const std::function<bool()> &stop) {
    const auto paper = paper_of(sheet.size, sheet.portrait).value_or(Point2{});
    Page page;
    page.room.border = border_of(paper);
    page.room.labels.push_back(title_block_of(paper));
    for (const auto &view : sheet.views) {
        if (stop && stop())
            return std::nullopt;
        const auto place = place_in(evaluated, sheet, view.kind);
        const auto lines = place ? lines_of(*place, view) : kernel::Result<std::shared_ptr<const ViewLines>>(std::shared_ptr<const ViewLines>());
        if (!place || !lines)
            continue;
        const auto &on_paper = place->paper;
        const auto low = on_paper.at(place->box.first), high = on_paper.at(place->box.second);
        const auto edges = visible_edges(**lines, on_paper);
        page.room.edges.insert(page.room.edges.end(), edges.begin(), edges.end());
        if (place->outlook.flat())
            page.views.push_back({.kind = view.kind, .taken = view.taken.has_value(), .look = place->outlook.look, .paper = on_paper, .lines = *lines, .place = page.room.views.size()});
        page.room.views.push_back({.x = low.x, .y = low.y, .width = high.x - low.x, .height = high.y - low.y});
    }
    for (const auto &dimension : sheet.dimensions) {
        const auto view = std::find_if(page.views.begin(), page.views.end(), [&](const Flat &one) { return one.kind == dimension.view; });
        if (view == page.views.end())
            continue;
        const auto measured = shown(dimension, find(evaluated, sheet, dimension));
        take(page.room, drawn(measured, dimension.label, view->paper, label_text(measured, display_of(evaluated.model))));
        ++view->holding;
        page.shown.emplace_back(dimension.view, measured);
    }
    return page;
}

/** Where a size is seen at its true length. */
std::vector<Sight> sights_of(const ModelSize &size, const Page &page) {
    std::vector<Sight> sights;
    for (std::size_t i = 0; i < page.views.size(); ++i)
        if (auto measured = seen_in(size, page.views[i].look)) {
            const auto on = seen_on(*measured, *page.views[i].lines);
            if (page.views[i].taken && on == On::nothing)
                continue; // cut away, or outside the circle of a detail
            sights.push_back({.view = i, .measured = turned(std::move(*measured), 0), .on = on});
        }
    // A round size goes into a section only when no other view shows it, so that equal ones stay together (C4).
    const auto taken = [&](const Sight &sight) { return page.views[sight.view].taken; };
    if (size.plain.form != Form::straight && !std::all_of(sights.begin(), sights.end(), taken))
        std::erase_if(sights, taken);
    return sights;
}

bool on_sheet(const Sheet &sheet, const Page &page, const ModelSize &size, const std::vector<Sight> &sights) {
    const bool imported = std::any_of(sheet.dimensions.begin(), sheet.dimensions.end(), [&](const auto &one) {
        return std::find(one.sources.begin(), one.sources.end(), size.source) != one.sources.end();
    });
    return imported || std::any_of(sights.begin(), sights.end(), [&](const Sight &sight) {
               return std::any_of(page.shown.begin(), page.shown.end(), [&](const auto &one) {
                   return one.first == page.views[sight.view].kind && same_size(one.second, sight.measured);
               });
           });
}

/** The order in which the views of a group are tried (C2). */
void rank(std::vector<Sight> &sights, const Page &page) {
    std::stable_sort(sights.begin(), sights.end(), [&](const Sight &a, const Sight &b) {
        const auto &one = page.views[a.view], &other = page.views[b.view];
        if (a.on != b.on || one.taken != other.taken)
            return a.on != b.on ? a.on > b.on : other.taken; // a section takes only what the other views do not show as well
        return one.holding < other.holding;
    });
}

} // namespace

std::optional<Import> import_of(const Evaluated &evaluated, const Sheet &sheet, const std::function<bool()> &stop) {
    auto page = page_of(evaluated, sheet, stop);
    if (!page)
        return std::nullopt;
    const auto display = display_of(evaluated.model);
    Import result;
    std::vector<Group> groups;
    std::map<std::string, std::size_t> equal; // round ones by their label and their views
    for (const auto &part : evaluated.model.parts) {
        if (std::find(sheet.parts.begin(), sheet.parts.end(), part->id) == sheet.parts.end())
            continue;
        for (const auto &size : sizes_of(evaluated.model, evaluated.plan, evaluated.bodies, *part)) {
            if (stop && stop())
                return std::nullopt;
            auto sights = sights_of(size, *page);
            if (on_sheet(sheet, *page, size, sights))
                continue;
            if (sights.empty()) {
                result.unplaced.push_back({size.source, size.name, label_text(size.plain, display), size.reason.empty() ? NOWHERE : size.reason});
                continue;
            }
            const auto &measured = sights.front().measured;
            if (measured.form == Form::diameter || measured.form == Form::radius) {
                auto one = measured;
                one.count = 1;
                std::string key = label_text(one, display);
                for (const auto &sight : sights)
                    key += "|" + page->views[sight.view].kind;
                const auto [place, fresh] = equal.emplace(key, groups.size());
                if (!fresh) {
                    auto &group = groups[place->second];
                    group.sources.push_back(size.source);
                    group.machined = group.machined || size.machined;
                    for (std::size_t i = 0; i < sights.size(); ++i)
                        group.sights[i].measured.count += sights[i].measured.count;
                    group.text = label_text(group.sights.front().measured, display);
                    continue;
                }
            }
            groups.push_back({.sources = {size.source}, .name = size.name, .text = label_text(measured, display), .sights = std::move(sights), .machined = size.machined});
        }
    }
    const auto wish_of = [&](const Group &group, const Sight &sight) {
        const auto &view = page->views[sight.view];
        return Wish{.measured = sight.measured, .text = group.text, .view = view.place, .paper = view.paper, .machined = group.machined};
    };
    std::stable_sort(groups.begin(), groups.end(), [&](const Group &a, const Group &b) {
        return goes_before(wish_of(a, a.sights.front()), wish_of(b, b.sights.front()));
    });
    for (auto &group : groups) {
        if (stop && stop())
            return std::nullopt;
        rank(group.sights, *page);
        bool placed = false;
        for (const auto &sight : group.sights) {
            const auto label = find_room(page->room, wish_of(group, sight));
            if (!label)
                continue;
            auto &view = page->views[sight.view];
            ++view.holding;
            result.dimensions.push_back({.id = {}, .view = view.kind, .of = {}, .sources = group.sources, .turn = 0, .label = *label, .last = sight.measured});
            placed = true;
            break;
        }
        if (!placed)
            for (const auto &source : group.sources)
                result.unplaced.push_back({source, group.name, group.text, NO_ROOM});
    }
    return result;
}

} // namespace core::drawing
