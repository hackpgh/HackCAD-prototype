#include "spikes/auto_place/picture.h"

#include "core/electronics/board.h"
#include "core/electronics/copper.h"
#include "core/electronics/layout.h"
#include "core/electronics/placed.h"

#include <cstddef>
#include <format>
#include <string>
#include <string_view>
#include <vector>

namespace auto_place {
namespace {

std::string line(const std::vector<Point2> &points, std::string_view colour, double width, std::string_view more = "") {
    std::string at;
    for (const auto &point : points)
        at += std::format("{:.2f},{:.2f} ", point.x, -point.y);
    return std::format(R"(<polyline points="{}" fill="none" stroke="{}" stroke-width="{}" stroke-linecap="round" stroke-linejoin="round"{}/>)", at, colour, width, more) + "\n";
}

std::string disc(Point2 at, double radius, std::string_view colour) {
    return std::format(R"(<circle cx="{:.2f}" cy="{:.2f}" r="{:.2f}" fill="{}"/>)", at.x, -at.y, radius, colour) + "\n";
}

} // namespace

std::string picture(const Board &board, const Run &run) {
    const double width = board.bench.width, height = board.bench.height;
    const auto &layout = *run.model.layouts.back();
    std::string result = std::format(R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="{:.1f} {:.1f} {:.1f} {:.1f}" font-family="sans-serif" text-anchor="middle">)",
                                     (-width / 2) - 2, (-height / 2) - 2, width + 4, height + 4) + "\n";
    result += std::format(R"(<rect x="{}" y="{}" width="{}" height="{}" rx="{}" fill="#f6f1e4" stroke="#444" stroke-width="0.4"/>)", -width / 2, -height / 2, width, height,
                          layout.board.corner) + "\n";
    std::string names;
    for (std::size_t i = 0; i < run.places.size(); ++i) {
        const auto &item = board.bench.items[i];
        const auto place = run.places[i];
        auto outline = item.turns[std::size_t(place.turn)].outline;
        for (auto &point : outline)
            point = {point.x + place.at.x, point.y + place.at.y};
        outline.push_back(outline.front());
        result += line(outline, item.fixed ? "#333" : "#8a8a8a", item.fixed ? 0.6 : 0.3);
        for (const auto &pad : item.turns[std::size_t(place.turn)].pads)
            result += disc({pad.at.x + place.at.x, pad.at.y + place.at.y}, pad.radius, pad.net < 0 ? "#d8cfb8" : "#b9a36a");
        names += std::format(R"(<text x="{:.2f}" y="{:.2f}" font-size="3" fill="#111" stroke="#f6f1e4" stroke-width="0.5" paint-order="stroke">{}</text>)", place.at.x,
                             1 - place.at.y, item.part) + "\n";
    }
    for (const bool top : {false, true})
        for (const auto &trace : layout.board.traces)
            if (trace.top == top)
                result += line(trace.points, top ? "#c0392b" : "#1f5fa8", trace.width);
    for (const auto &via : layout.board.vias)
        result += disc(via.at, via.size / 2, "#555");
    for (const auto &jumper : layout.board.jumpers) {
        result += disc(jumper.from, jumper.size / 2, "#1e8449") + disc(jumper.to, jumper.size / 2, "#1e8449");
        result += line({jumper.from, jumper.to}, "#1e8449", 0.8);
    }
    const auto parts = core::electronics::placed_parts(run.model, layout);
    for (const auto &open : core::electronics::differences(run.model, parts, core::electronics::copper_of(layout, parts)).open)
        if (open.start && open.end)
            result += line({*open.start, *open.end}, "#d35400", 0.4, R"( stroke-dasharray="1.5 1")");
    return result + names + "</svg>\n";
}

} // namespace auto_place
