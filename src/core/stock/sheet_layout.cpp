#include "core/stock/sheet_layout.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <numeric>
#include <optional>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace stock {
namespace {

constexpr double TOUCH = 0.001;                     ///< A part this much larger still fits, in mm.
constexpr std::size_t CUTS_SHOWN = 3;               ///< How many cuts are numbered (C3).
constexpr std::uint64_t MOST_WORK = 40'000'000;     ///< Looks at a free rectangle in all: a second or two. Not a time, so that every computer finds the same.

/** A rectangle of a sheet that is still whole. */
struct Free {
    std::size_t sheet = 0;
    double x = 0, y = 0, along = 0, across = 0;
};

/** What a panel is ordered by, the largest first. */
enum class Order { area, long_side, short_side, along, across, round };
/** Which free rectangle a panel goes into. */
enum class Fit { short_left, long_left, area_left, corner };
/** Which of its two cuts runs through the whole rectangle. */
enum class Split { shorter, longer, small_area, large_area, always_along, always_across };

constexpr std::array ORDERS{Order::area, Order::long_side, Order::short_side, Order::along, Order::across, Order::round};
constexpr std::array FITS{Fit::short_left, Fit::long_left, Fit::area_left, Fit::corner};
constexpr std::array SPLITS{Split::shorter, Split::longer, Split::small_area, Split::large_area, Split::always_along, Split::always_across};

double measure(const Panel &panel, Order order) {
    switch (order) {
    case Order::long_side:
        return std::max(panel.length, panel.width);
    case Order::short_side:
        return std::min(panel.length, panel.width);
    case Order::along:
        return panel.length;
    case Order::across:
        return panel.width;
    case Order::round:
        return panel.length + panel.width;
    default:
        return panel.length * panel.width;
    }
}

/** How good a place is: the least is the best. */
std::pair<double, double> cost(Fit fit, const Free &free, double along, double across) {
    const double a = free.along - along, b = free.across - across;
    switch (fit) {
    case Fit::short_left:
        return {std::min(a, b), std::max(a, b)};
    case Fit::long_left:
        return {std::max(a, b), std::min(a, b)};
    case Fit::area_left:
        return {free.along * free.across - along * across, std::min(a, b)};
    default:
        return {free.x, free.y};
    }
}

/** Whether the cut along the length runs through, for what is left beside the panel. */
bool through_along(Split split, const Free &free, double along, double across) {
    const double a = free.along - along, b = free.across - across;
    switch (split) {
    case Split::shorter:
        return a <= b;
    case Split::longer:
        return a > b;
    case Split::small_area:
        return along * b > across * a;
    case Split::large_area:
        return along * b <= across * a;
    default:
        return split == Split::always_along;
    }
}

/** Lays panels on sheets of one size, one after the other. */
class Packer {
  public:
    Packer(const std::vector<Panel> &panels, double length, double width, double kerf) : panels_(panels), length_(length), width_(width), kerf_(kerf) {}

    std::vector<Sheet> pack(const std::vector<std::size_t> &order, Fit fit, Split split) {
        free_.clear();
        sheets_.clear();
        for (const auto index : order) {
            auto place = best(index, fit);
            if (place.at == free_.size()) { // a new sheet, on which every panel of the order fits
                free_.push_back({.sheet = sheets_.size(), .x = 0, .y = 0, .along = length_, .across = width_});
                sheets_.emplace_back();
                place = best(index, fit);
            }
            lay(index, place.at, place.turned, split);
        }
        return std::move(sheets_);
    }

    std::uint64_t work() const { return work_; }

  private:
    struct Place {
        std::size_t at = 0; ///< Of the free rectangle; past the last one when there is none.
        bool turned = false;
    };

    Place best(std::size_t index, Fit fit) {
        const auto &panel = panels_[index];
        Place found{.at = free_.size()};
        auto least = std::tuple{std::numeric_limits<std::size_t>::max(), 0.0, 0.0};
        work_ += free_.size();
        for (std::size_t i = 0; i < free_.size(); ++i)
            for (const bool turned : {false, true}) {
                const double along = turned ? panel.width : panel.length, across = turned ? panel.length : panel.width;
                if ((turned && !panel.may_turn) || along > free_[i].along + TOUCH || across > free_[i].across + TOUCH)
                    continue;
                const auto [first, second] = cost(fit, free_[i], along, across);
                if (const auto now = std::tuple{free_[i].sheet, first, second}; now < least) {
                    least = now;
                    found = {.at = i, .turned = turned};
                }
            }
        return found;
    }

    /** Puts a panel into the corner of a free rectangle and cuts it free. */
    void lay(std::size_t index, std::size_t at, bool turned, Split split) {
        const auto &panel = panels_[index];
        const auto free = free_[at];
        free_.erase(free_.begin() + static_cast<std::ptrdiff_t>(at));
        const double along = turned ? panel.width : panel.length, across = turned ? panel.length : panel.width;
        auto &sheet = sheets_[free.sheet];
        sheet.panels.push_back({.panel = index, .x = free.x, .y = free.y, .along = along, .across = across, .turned = turned});

        const double right = free.along - along, above = free.across - across;
        const bool through = through_along(split, free, along, across);
        const double cut_x = free.x + along + std::min(kerf_, right) / 2, cut_y = free.y + across + std::min(kerf_, above) / 2;
        const double end_x = free.x + (through ? free.along : along), end_y = free.y + (through ? across : free.across);
        const auto cut_along = [&] {
            if (above > TOUCH)
                sheet.cuts.push_back({.x1 = free.x, .y1 = cut_y, .x2 = end_x, .y2 = cut_y});
        };
        const auto cut_across = [&] {
            if (right > TOUCH)
                sheet.cuts.push_back({.x1 = cut_x, .y1 = free.y, .x2 = cut_x, .y2 = end_y});
        };
        if (through) {
            cut_along();
            cut_across();
        } else {
            cut_across();
            cut_along();
        }
        const auto keep = [&](const Free &rest) {
            if (rest.along > TOUCH && rest.across > TOUCH)
                free_.push_back(rest);
        };
        keep({.sheet = free.sheet, .x = free.x + along + kerf_, .y = free.y, .along = right - kerf_, .across = end_y - free.y});
        keep({.sheet = free.sheet, .x = free.x, .y = free.y + across + kerf_, .along = end_x - free.x, .across = above - kerf_});
    }

    const std::vector<Panel> &panels_;
    double length_, width_, kerf_;
    std::vector<Free> free_;
    std::vector<Sheet> sheets_;
    std::uint64_t work_ = 0;
};

double area(const Sheet &sheet) {
    return std::accumulate(sheet.panels.begin(), sheet.panels.end(), 0.0, [](double sum, const Placed &one) { return sum + one.along * one.across; });
}

/** Fewer sheets are better, then less on the last one, which leaves the largest rest. */
bool better(const std::vector<Sheet> &one, const std::vector<Sheet> &other) {
    if (one.size() != other.size())
        return one.size() < other.size();
    return area(one.back()) < area(other.back()) - 1;
}

/** Numbers that look random and are the same everywhere. */
class Numbers {
  public:
    std::size_t below(std::size_t count) {
        state_ = state_ * 6364136223846793005U + 1442695040888963407U;
        return static_cast<std::size_t>((state_ >> 33U) % count);
    }

  private:
    std::uint64_t state_ = 81;
};

/** A size without its unit, along the length first: `60 × 11 1/4`. */
std::string size_text(double length, double width, core::Units units) { return plain_length(length, units) + " × " + plain_length(width, units); }

json::Value sheet_json(const Sheet &sheet, const StockSheets &all, const Sizes &sold, core::Units units) {
    json::Array parts, cuts;
    for (const auto &one : sheet.panels) {
        const auto &piece = all.pieces[one.panel];
        parts.push_back({json::Object{{"name", {piece.name}},
                                      {"body", {piece.body}},
                                      {"x", {one.x}},
                                      {"y", {one.y}},
                                      {"along", {one.along}},
                                      {"across", {one.across}},
                                      {"turned", {one.turned}},
                                      {"grain", {piece.grain}},
                                      {"size", {size_text(piece.size.length, piece.size.width, units)}}}});
    }
    for (std::size_t i = 0; i < std::min(sheet.cuts.size(), CUTS_SHOWN); ++i) {
        const auto &cut = sheet.cuts[i];
        cuts.push_back({json::Array{{cut.x1}, {cut.y1}, {cut.x2}, {cut.y2}}});
    }
    return {json::Object{{"used", {std::round(100 * area(sheet) / (sold.length * sold.width))}}, {"parts", {std::move(parts)}}, {"cuts", {std::move(cuts)}}}};
}

} // namespace

std::optional<Packed> packed(const std::vector<Panel> &panels, double length, double width, double kerf, const std::function<bool()> &stop) {
    Packed result;
    std::vector<std::size_t> fitting;
    for (std::size_t i = 0; i < panels.size(); ++i) {
        const auto fits = [&](double along, double across) { return along <= length + TOUCH && across <= width + TOUCH; };
        if (fits(panels[i].length, panels[i].width) || (panels[i].may_turn && fits(panels[i].width, panels[i].length)))
            fitting.push_back(i);
        else
            result.too_large.push_back(i);
    }
    if (fitting.empty())
        return stop && stop() ? std::nullopt : std::optional(std::move(result));

    Packer packer(panels, length, width, kerf);
    const auto attempt = [&](const std::vector<std::size_t> &order, Fit fit, Split split) {
        auto sheets = packer.pack(order, fit, split);
        if (result.sheets.empty() || better(sheets, result.sheets))
            result.sheets = std::move(sheets);
    };
    for (const auto by : ORDERS) {
        auto order = fitting;
        std::ranges::stable_sort(order, [&](std::size_t a, std::size_t b) { return measure(panels[a], by) > measure(panels[b], by); });
        for (const auto fit : FITS)
            for (const auto split : SPLITS) {
                if (stop && stop())
                    return std::nullopt;
                attempt(order, fit, split);
            }
    }
    // Other orders, while fewer sheets are thinkable.
    double needed = 0;
    for (const auto index : fitting)
        needed += panels[index].length * panels[index].width;
    const auto least = static_cast<std::size_t>(std::ceil(needed / (length * width) - 1e-9));
    Numbers numbers;
    auto order = fitting;
    std::ranges::stable_sort(order, [&](std::size_t a, std::size_t b) { return measure(panels[a], Order::area) > measure(panels[b], Order::area); });
    while (result.sheets.size() > least && order.size() > 2 && packer.work() < MOST_WORK) {
        if (stop && stop())
            return std::nullopt;
        auto other = order;
        for (std::size_t swaps = 1 + numbers.below(other.size()); swaps > 0; --swaps)
            std::swap(other[numbers.below(other.size())], other[numbers.below(other.size())]);
        attempt(other, FITS[numbers.below(FITS.size())], SPLITS[numbers.below(SPLITS.size())]);
    }
    return result;
}

std::optional<std::vector<StockSheets>> sheet_layout(const Pieces &pieces, const CutSettings &settings, const std::function<bool()> &stop) {
    std::vector<StockSheets> all;
    for (const auto &piece : each_made(pieces.all)) {
        if (!piece.stock || form_of(*piece.stock) != "sheet")
            continue;
        auto found = std::ranges::find(all, piece.stock->id, [](const StockSheets &one) { return one.stock->id; });
        if (found == all.end())
            found = all.insert(all.end(), {.stock = piece.stock, .pieces = {}, .layout = {}});
        found->pieces.push_back(piece);
    }
    for (auto &one : all) {
        std::vector<Panel> panels;
        for (const auto &piece : one.pieces)
            panels.push_back({.length = piece.size.length, .width = piece.size.width, .may_turn = !(settings.keep_grain && piece.grain)});
        const auto sold = values_of(*one.stock);
        auto layout = packed(panels, sold.length, sold.width, settings.kerf, stop);
        if (!layout)
            return std::nullopt;
        one.layout = std::move(*layout);
    }
    return all;
}

json::Value read_sheet_layout(const core::Model &model, const json::Value & /*args*/, const std::function<bool()> &stop) {
    const auto pieces = pieces_of(model);
    const auto settings = settings_of(model);
    const auto layout = sheet_layout(pieces, settings, stop);
    if (!layout)
        return {};
    json::Array stocks;
    for (const auto &one : *layout) {
        const auto sold = values_of(*one.stock);
        json::Array sheets, too_large;
        for (const auto &sheet : one.layout.sheets)
            sheets.push_back(sheet_json(sheet, one, sold, model.units));
        for (const auto index : one.layout.too_large) {
            const auto &piece = one.pieces[index];
            if (piece.again)
                continue;
            too_large.push_back({json::Object{{"name", {piece.name}},
                                              {"body", {piece.body}},
                                              {"size", {plain_length(piece.size.length, model.units) + " × " + length_text(piece.size.width, model.units)}}}});
        }
        stocks.push_back({json::Object{{"stock", stock_json(*one.stock)},
                                       {"length", {sold.length}},
                                       {"width", {sold.width}},
                                       {"shown", json::Value{json::Object{{"length", shown_length(sold.length, model.units)}, {"width", shown_length(sold.width, model.units)}}}},
                                       {"sheets", {std::move(sheets)}},
                                       {"tooLarge", {std::move(too_large)}}}});
    }
    return {json::Object{{"key", {layout_key(pieces, settings)}}, {"stocks", {std::move(stocks)}}, {"settings", to_json(settings, model.units)}}};
}

} // namespace stock
