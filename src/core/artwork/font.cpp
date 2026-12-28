#include "core/artwork/font.h"

#include "core/artwork/outlines.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>
#include <utility>
#include <vector>

namespace core::artwork {
namespace {

constexpr unsigned char BYTES[] = {
#include "font.inc" // made by CMake: data/fonts/Inter-Bold.ttf with a zero at the end
};

constexpr int DEEPEST = 6;          ///< Characters made of characters.
constexpr std::uint32_t MOST_POINTS = 20'000;

struct Point {
    kernel::Point2 at;
    bool on = false;
};

kernel::Point2 middle(const kernel::Point2 &a, const kernel::Point2 &b) { return {(a.x + b.x) / 2, (a.y + b.y) / 2}; }

/** The outline through the points of a contour: those that are off the line pull a curve of the second degree to them. */
kernel::Outline outline_of(const std::vector<Point> &points) {
    if (points.size() < 2)
        return {};
    const auto first = std::ranges::find_if(points, &Point::on);
    const auto start = first == points.end() ? middle(points.back().at, points.front().at) : first->at;
    const auto from = first == points.end() ? std::size_t{0} : static_cast<std::size_t>(first - points.begin()) + 1;
    const auto count = first == points.end() ? points.size() : points.size() - 1;
    kernel::Outline outline;
    auto here = start;
    std::optional<kernel::Point2> pull;
    const auto go = [&](const kernel::Point2 &to) {
        if (pull) {
            const auto part = [&](const kernel::Point2 &end) {
                return kernel::Point2{(end.x + 2 * pull->x) / 3, (end.y + 2 * pull->y) / 3};
            };
            outline.push_back(kernel::Bezier{{here, part(here), part(to), to}});
        } else if (!(here == to))
            outline.push_back(kernel::Line{here, to});
        pull.reset();
        here = to;
    };
    for (std::size_t i = 0; i < count; ++i) {
        const auto &point = points[(from + i) % points.size()];
        if (point.on)
            go(point.at);
        else {
            if (pull)
                go(middle(*pull, point.at));
            pull = point.at;
        }
    }
    go(start);
    return outline;
}

} // namespace

std::uint32_t Font::number(std::size_t at, int bytes) const {
    if (at > bytes_.size() || bytes_.size() - at < static_cast<std::size_t>(bytes))
        return 0;
    std::uint32_t value = 0;
    for (int i = 0; i < bytes; ++i)
        value = value << 8 | static_cast<unsigned char>(bytes_[at + static_cast<std::size_t>(i)]);
    return value;
}

double Font::whole(std::size_t at) const { return static_cast<std::int16_t>(number(at, 2)); }

Font::Table Font::table(std::string_view name) const {
    const auto count = number(4, 2);
    for (std::uint32_t i = 0; i < count; ++i) {
        const std::size_t entry = 12 + 16 * std::size_t{i};
        if (entry + 16 > bytes_.size())
            break;
        if (std::string_view(bytes_).substr(entry, 4) != name)
            continue;
        const std::size_t start = number(entry + 8, 4), length = number(entry + 12, 4);
        if (start <= bytes_.size() && length <= bytes_.size() - start)
            return {start, length};
    }
    return {};
}

std::optional<Font> Font::read(std::string bytes) {
    Font font;
    font.bytes_ = std::move(bytes);
    const auto head = font.table("head"), most = font.table("maxp"), across = font.table("hhea"), all = font.table("cmap"), system = font.table("OS/2");
    font.places_ = font.table("loca");
    font.shapes_ = font.table("glyf");
    font.widths_ = font.table("hmtx");
    if (head.length < 54 || most.length < 6 || across.length < 36 || !font.places_.length || !font.shapes_.length || !font.widths_.length)
        return std::nullopt;
    font.glyphs_ = font.number(most.start + 4, 2);
    font.wide_ = font.number(across.start + 34, 2);
    font.long_places_ = font.number(head.start + 50, 2) != 0;
    // The table of Unicode characters: the one that has them all, else the one of the first 65536.
    for (const std::uint32_t wanted : {12U, 4U})
        for (std::uint32_t i = 0; i < font.number(all.start + 2, 2) && !font.characters_.length; ++i) {
            const auto entry = all.start + 4 + 8 * std::size_t{i};
            const auto system_id = font.number(entry, 2);
            const std::size_t start = all.start + font.number(entry + 4, 4);
            if ((system_id == 0 || system_id == 3) && font.number(start, 2) == wanted && start < font.bytes_.size())
                font.characters_ = {start, font.bytes_.size() - start};
        }
    if (!font.characters_.length || !font.glyphs_)
        return std::nullopt;
    font.capital_ = system.length >= 90 && font.number(system.start, 2) >= 2 ? font.whole(system.start + 88) : 0;
    if (font.capital_ <= 0) { // an old font does not say how high its capitals are
        font.capital_ = 1;
        std::vector<kernel::Outline> capital;
        font.outlines_of(font.index_of(U'H'), {}, 0, capital);
        Box box;
        for (const auto &outline : capital)
            box.add(box_of(outline));
        if (box.empty() || box.high.y <= 0)
            return std::nullopt;
        font.capital_ = box.high.y;
    }
    return font;
}

std::uint32_t Font::index_of(char32_t character) const {
    const auto at = characters_.start;
    const auto code = static_cast<std::uint32_t>(character);
    if (number(at, 2) == 12) {
        const auto groups = std::min<std::uint32_t>(number(at + 12, 4), 0x10000);
        for (std::uint32_t i = 0; i < groups; ++i) {
            const auto group = at + 16 + 12 * std::size_t{i};
            const auto first = number(group, 4), last = number(group + 4, 4);
            if (code >= first && code <= last) {
                const auto index = number(group + 8, 4) + (code - first);
                return index < glyphs_ ? index : 0;
            }
        }
        return 0;
    }
    if (code > 0xFFFF)
        return 0;
    const std::size_t twice = number(at + 6, 2); // twice the number of ranges
    for (std::size_t i = 0; i < twice; i += 2) {
        if (code > number(at + 14 + i, 2))
            continue;
        const auto first = number(at + 16 + twice + i, 2), shift = number(at + 16 + 2 * twice + i, 2);
        const auto place = at + 16 + 3 * twice + i;
        const auto offset = number(place, 2);
        if (code < first)
            return 0;
        auto index = offset ? number(place + offset + 2 * std::size_t{code - first}, 2) : code;
        if (index || !offset)
            index = (index + shift) & 0xFFFF;
        return index < glyphs_ ? index : 0;
    }
    return 0;
}

void Font::outlines_of(std::uint32_t index, const Placed &placed, int depth, std::vector<kernel::Outline> &outlines) const {
    if (depth > DEEPEST || index >= glyphs_ || outlines.size() > MOST_POINTS)
        return;
    const auto place = [&](std::uint32_t i) {
        return long_places_ ? std::size_t{number(places_.start + 4 * std::size_t{i}, 4)} : 2 * std::size_t{number(places_.start + 2 * std::size_t{i}, 2)};
    };
    const auto from = place(index), to = place(index + 1);
    if (to <= from + 10 || to > shapes_.length)
        return; // a space has no outline
    std::size_t at = shapes_.start + from;
    const auto contours = static_cast<std::int16_t>(number(at, 2));
    at += 10;
    const auto moved = [&](double x, double y) {
        return kernel::Point2{placed.xx * x + placed.yx * y + placed.dx, placed.xy * x + placed.yy * y + placed.dy};
    };
    if (contours < 0) {
        for (int part = 0; part < 64; ++part) {
            const auto flags = number(at, 2), other = number(at + 2, 2);
            at += 4;
            Placed inner;
            const bool words = flags & 1;
            double dx = words ? whole(at) : static_cast<std::int8_t>(number(at, 1)), dy = words ? whole(at + 2) : static_cast<std::int8_t>(number(at + 1, 1));
            at += words ? 4 : 2;
            if (!(flags & 2)) // placed by points that meet: no font of today does
                dx = dy = 0;
            const auto part_of = [&](std::size_t where) { return whole(where) / 16384; };
            if (flags & 8)
                inner.xx = inner.yy = part_of(at), at += 2;
            else if (flags & 0x40)
                inner.xx = part_of(at), inner.yy = part_of(at + 2), at += 4;
            else if (flags & 0x80)
                inner.xx = part_of(at), inner.xy = part_of(at + 2), inner.yx = part_of(at + 4), inner.yy = part_of(at + 6), at += 8;
            const auto shift = moved(dx, dy);
            outlines_of(other, {placed.xx * inner.xx + placed.yx * inner.xy, placed.xy * inner.xx + placed.yy * inner.xy,
                                placed.xx * inner.yx + placed.yx * inner.yy, placed.xy * inner.yx + placed.yy * inner.yy, shift.x, shift.y},
                        depth + 1, outlines);
            if (!(flags & 0x20))
                break;
        }
        return;
    }
    std::vector<std::uint32_t> ends;
    for (int i = 0; i < contours; ++i, at += 2)
        ends.push_back(number(at, 2));
    const auto count = ends.empty() ? 0 : ends.back() + 1;
    if (!count || count > MOST_POINTS || !std::ranges::is_sorted(ends))
        return;
    at += 2 + number(at, 2); // the instructions for screens
    std::vector<std::uint32_t> flags;
    while (flags.size() < count && at < bytes_.size()) {
        const auto flag = number(at++, 1);
        for (auto times = flag & 8 ? number(at++, 1) + 1 : 1; times && flags.size() < count; --times)
            flags.push_back(flag);
    }
    if (flags.size() < count)
        return;
    std::vector<double> x(count), y(count);
    const auto read = [&](std::vector<double> &values, std::uint32_t is_short, std::uint32_t is_same) {
        double value = 0;
        for (std::uint32_t i = 0; i < count; ++i) {
            if (flags[i] & is_short)
                value += (flags[i] & is_same ? 1 : -1) * static_cast<double>(number(at++, 1));
            else if (!(flags[i] & is_same))
                value += whole(at), at += 2;
            values[i] = value;
        }
    };
    read(x, 2, 16);
    read(y, 4, 32);
    std::uint32_t first = 0;
    for (const auto last : ends) {
        std::vector<Point> points;
        for (auto i = first; i <= last; ++i)
            points.push_back({moved(x[i], y[i]), (flags[i] & 1) != 0});
        first = last + 1;
        if (auto outline = outline_of(points); !outline.empty())
            outlines.push_back(std::move(outline));
    }
}

Glyph Font::glyph(char32_t character) const {
    const auto index = index_of(character);
    const double size = 1 / capital_;
    Glyph glyph;
    outlines_of(index, {size, 0, 0, size, 0, 0}, 0, glyph.outlines);
    if (wide_)
        glyph.advance = number(widths_.start + 4 * std::size_t{std::min(index, wide_ - 1)}, 2) * size;
    return glyph;
}

std::string_view built_in_font_file() { return {reinterpret_cast<const char *>(BYTES), sizeof BYTES - 1}; }

const Font &built_in_font() {
    static const Font font = *Font::read(std::string(built_in_font_file()));
    return font;
}

} // namespace core::artwork
