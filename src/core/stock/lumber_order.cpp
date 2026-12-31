#include "core/stock/lumber_order.h"

#include "core/params/stock_sizes.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace stock {
namespace {

constexpr double INCH = 25.4;
constexpr double BOARD_FOOT = 144 * INCH * INCH * INCH; ///< In mm³.
constexpr double LEAST_SOLD = INCH;            ///< Rough lumber thinner than this is measured as if it had it (NHLA rule 16).
constexpr double BY_THE_PIECE = 0.75 * INCH;   ///< Rough stock thinner than this is bought by the piece (C5).
constexpr double LONGER = INCH;                ///< A rough board is this much longer than its part (C2).
constexpr double LARGER = 2 * INCH;            ///< A piece has 1 in more on every side (C5).
constexpr double CLOSE = 0.01;                 ///< In mm.

/** The thickness that a rough board is sold as, such as 1 in for 4/4. */
double sold_thickness(const core::Source &stock) {
    const auto entry = entry_of(stock);
    return entry.nominal.thickness > 0 ? entry.nominal.thickness : entry.actual.thickness;
}

/** The sizes by which the board feet of a ready board are counted: its nominal ones where they are known (C2). */
double board_feet(const core::Source &stock, double length) {
    const auto entry = entry_of(stock);
    const auto real = values_of(stock);
    return (entry.nominal.thickness > 0 ? entry.nominal.thickness : real.thickness) * (entry.nominal.width > 0 ? entry.nominal.width : real.width) * length / BOARD_FOOT;
}

Bought rough_lumber(Bought line, const std::vector<Piece> &pieces, const CutSettings &settings) {
    const bool by_the_piece = sold_thickness(*line.stock) < BY_THE_PIECE - CLOSE;
    const auto sold = values_of(*line.stock);
    line.buy = by_the_piece ? Buy::pieces : Buy::feet;
    for (const auto &piece : pieces) {
        if (piece.size.length > sold.length + CLOSE && sold.length > 0 && !piece.again)
            line.too_large.push_back(piece.name);
        if (!by_the_piece) {
            line.net += rough_feet(piece);
            continue;
        }
        const Blank blank{.count = 1, .width = piece.size.width + LARGER, .length = piece.size.length + LARGER};
        const auto same = std::ranges::find_if(line.blanks, [&](const Blank &one) { return std::abs(one.width - blank.width) < CLOSE && std::abs(one.length - blank.length) < CLOSE; });
        if (same == line.blanks.end())
            line.blanks.push_back(blank);
        else
            ++same->count;
        ++line.count;
    }
    if (!by_the_piece) {
        line.exact = line.net * (1 + settings.waste / 100);
        line.count = static_cast<std::size_t>(std::max(1.0, std::round(line.exact)));
    }
    return line;
}

Bought ready_boards(Bought line, const std::vector<Piece> &pieces, const CutSettings &settings) {
    const auto sold = values_of(*line.stock);
    std::vector<double> lengths;
    for (const auto &piece : pieces) {
        const bool too_large = piece.size.length > sold.length + CLOSE || piece.size.width > sold.width + CLOSE;
        if (!too_large)
            lengths.push_back(piece.size.length);
        else if (!piece.again)
            line.too_large.push_back(piece.name);
    }
    line.buy = Buy::lengths;
    line.count = lengths_for(std::move(lengths), sold.length, settings.kerf);
    line.net = line.exact = static_cast<double>(line.count) * board_feet(*line.stock, sold.length);
    return line;
}

const char *text_of(Buy buy) {
    switch (buy) {
    case Buy::pieces:
        return "pieces";
    case Buy::lengths:
        return "lengths";
    case Buy::sheets:
        return "sheets";
    default:
        return "feet";
    }
}

/** What one of it is: a sheet by its width and length, a board by its length; empty for rough lumber. */
std::string size_text(const Bought &line, core::Units units) {
    const auto sold = values_of(*line.stock);
    if (line.buy == Buy::sheets)
        return plain_length(sold.width, units) + " × " + length_text(sold.length, units);
    return line.buy == Buy::lengths ? length_text(sold.length, units) : std::string();
}

} // namespace

double rough_feet(const Piece &piece) {
    const double sold = sold_thickness(*piece.stock);
    const double width = core::params::milled_square(*piece.stock) ? sold : piece.size.width;
    return std::max(sold, LEAST_SOLD) * width * (piece.size.length + LONGER) / BOARD_FOOT;
}

std::size_t lengths_for(std::vector<double> parts, double length, double kerf) {
    std::ranges::sort(parts, std::greater<>());
    std::vector<double> left; // of each board, less the cut before its next part
    for (const double part : parts) {
        const auto board = std::ranges::find_if(left, [&](double one) { return part <= one + CLOSE / 10; });
        if (board == left.end())
            left.push_back(length - part - kerf);
        else
            *board -= part + kerf;
    }
    return left.size();
}

std::vector<Bought> lumber_order(const Pieces &pieces, const CutSettings &settings, const std::function<bool()> &stop) {
    const auto sheets = sheet_layout(pieces, settings, stop);
    if (!sheets)
        return {};
    std::vector<Bought> order;
    std::vector<std::vector<Piece>> parts;
    for (const auto &piece : each_made(pieces.all)) {
        if (!piece.stock)
            continue;
        const auto at = static_cast<std::size_t>(std::ranges::find(order, piece.stock->id, [](const Bought &one) { return one.stock->id; }) - order.begin());
        if (at == order.size()) {
            order.push_back({.stock = piece.stock});
            parts.emplace_back();
        }
        parts[at].push_back(piece);
    }
    for (std::size_t i = 0; i < order.size(); ++i) {
        auto &line = order[i];
        line.parts = parts[i].size();
        const auto form = form_of(*line.stock);
        const auto laid = std::ranges::find(*sheets, line.stock->id, [](const StockSheets &one) { return one.stock->id; });
        if (laid != sheets->end()) {
            line.buy = Buy::sheets;
            line.count = laid->layout.sheets.size();
            for (const auto index : laid->layout.too_large)
                if (!laid->pieces[index].again)
                    line.too_large.push_back(laid->pieces[index].name);
        } else {
            line = form == "rough" ? rough_lumber(std::move(line), parts[i], settings) : ready_boards(std::move(line), parts[i], settings);
        }
    }
    return order;
}

json::Value read_lumber_order(const core::Model &model, const json::Value & /*args*/, const std::function<bool()> &stop) {
    const auto settings = settings_of(model);
    json::Array stocks;
    for (const auto &line : lumber_order(pieces_of(model), settings, stop)) {
        json::Array blanks, too_large;
        for (const auto &blank : line.blanks)
            blanks.push_back({json::Object{{"count", {static_cast<double>(blank.count)}},
                                           {"width", shown_length(blank.width, model.units)},
                                           {"length", shown_length(blank.length, model.units)}}});
        for (const auto &name : line.too_large)
            too_large.push_back({name});
        stocks.push_back({json::Object{{"stock", stock_json(*line.stock)},
                                       {"buy", {std::string(text_of(line.buy))}},
                                       {"parts", {static_cast<double>(line.parts)}},
                                       {"count", {static_cast<double>(line.count)}},
                                       {"net", {line.net}},
                                       {"exact", {line.exact}},
                                       {"size", {size_text(line, model.units)}},
                                       {"blanks", {std::move(blanks)}},
                                       {"tooLarge", {std::move(too_large)}}}});
    }
    return {json::Object{{"stocks", {std::move(stocks)}}, {"settings", to_json(settings, model.units)}}};
}

} // namespace stock
