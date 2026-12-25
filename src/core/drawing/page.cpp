#include "core/drawing/page.h"

#include "core/drawing/layout.h"

#include <algorithm>
#include <functional>
#include <memory>
#include <optional>

namespace core::drawing {

std::optional<Page> page_of(const Evaluated &evaluated, const Sheet &sheet, const std::function<bool()> &stop) {
    const auto paper = paper_of(sheet.size, sheet.portrait).value_or(kernel::Point2{});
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
        const auto on_paper = place->paper;
        const auto low = on_paper.at(place->box.first), high = on_paper.at(place->box.second);
        const auto edges = visible_edges(**lines, on_paper);
        page.room.edges.insert(page.room.edges.end(), edges.begin(), edges.end());
        if (place->outlook.flat())
            page.views.push_back({.kind = view.kind, .taken = view.taken.has_value(), .place = *place, .lines = *lines, .in_room = page.room.views.size()});
        page.room.views.push_back({.x = low.x, .y = low.y, .width = high.x - low.x, .height = high.y - low.y});
    }
    for (const auto &dimension : sheet.dimensions) {
        const auto view = std::find_if(page.views.begin(), page.views.end(), [&](const Flat &one) { return one.kind == dimension.view; });
        if (view == page.views.end())
            continue;
        const auto measured = shown(dimension, find(evaluated, sheet, dimension));
        take(page.room, drawn(measured, dimension.label, view->place.paper, label_text(measured, display_of(evaluated.model))));
        ++view->holding;
        page.shown.emplace_back(dimension.view, measured);
    }
    return page;
}

} // namespace core::drawing
