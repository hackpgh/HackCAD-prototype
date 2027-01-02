#include "core/carving/depths.h"

#include "core/carving/base64.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>

namespace core::carving {
namespace {

/** How many samples of a side are kept so that there are at most `most` in all. */
std::pair<std::size_t, std::size_t> kept_size(std::size_t width, std::size_t height, std::size_t most) {
    if (width <= most / height)
        return {width, height};
    const double share = std::sqrt(static_cast<double>(most) / (static_cast<double>(width) * static_cast<double>(height)));
    const auto less = [&](std::size_t side) { return std::max<std::size_t>(2, static_cast<std::size_t>(static_cast<double>(side) * share)); };
    const auto columns = less(width), rows = less(height);
    return {std::min(columns, most / rows), std::min(rows, most / std::min(columns, most / rows))};
}

/** The places of `count` samples that share a line of `samples`, both ends with them. */
std::vector<double> even_places(std::size_t samples, std::size_t count) {
    std::vector<double> places(count);
    for (std::size_t i = 0; i < count; ++i)
        places[i] = static_cast<double>(i * (samples - 1)) / static_cast<double>(count - 1);
    return places;
}

/** How wide the mean for a sample is when `samples` become `count`; 0 when all are kept. */
double reach(std::size_t samples, std::size_t count) {
    return count == samples ? 0 : 0.75 * static_cast<double>(samples - 1) / static_cast<double>(count - 1);
}

std::optional<double> number(const json::Value &value, const char *name) {
    const auto *found = value.member(name);
    const auto *is = found ? found->as<double>() : nullptr;
    return is ? std::optional(*is) : std::nullopt;
}

bool flag(const json::Value &value, const char *name) {
    const auto *found = value.member(name);
    const auto *is = found ? found->as<bool>() : nullptr;
    return is && *is;
}

} // namespace

std::vector<Mix> mixes(std::size_t samples, const std::vector<double> &places, double radius) {
    std::vector<Mix> all;
    all.reserve(places.size());
    const double last = static_cast<double>(samples - 1);
    for (const double wanted : places) {
        const double place = std::clamp(wanted, 0.0, last);
        const double around = std::min({radius, place, last - place});
        const auto first = static_cast<std::size_t>(std::floor(place - around));
        Mix mix{first, std::vector<double>(std::min(samples - 1, static_cast<std::size_t>(std::floor(place + around)) + 1) - first + 1)};
        // Places in pairs, one on each side with the same weight: their mean is the middle on every slope.
        const auto add = [&](double at, double weight) {
            const auto left = std::min(static_cast<std::size_t>(std::max(at, 0.0)), samples - 2);
            const double part = std::clamp(at - static_cast<double>(left), 0.0, 1.0);
            for (const auto &[sample, share] : {std::pair{left, 1 - part}, std::pair{left + 1, part}})
                if (share > 0)
                    mix.shares[std::min(sample - first, mix.shares.size() - 1)] += weight * share;
        };
        const auto pairs = around > 0 ? static_cast<int>(std::ceil(2 * around)) + 1 : 0;
        double sum = 1;
        add(place, 1);
        for (int i = 1; i <= pairs; ++i) {
            const double away = static_cast<double>(i) / (pairs + 1), weight = 1 - away * away;
            add(place - away * around, weight);
            add(place + away * around, weight);
            sum += 2 * weight;
        }
        for (auto &share : mix.shares)
            share /= sum;
        all.push_back(std::move(mix));
    }
    return all;
}

std::vector<double> mixed(const std::vector<double> &samples, std::size_t columns, const std::vector<Mix> &across, const std::vector<Mix> &down) {
    std::vector<double> result(across.size() * down.size()), line(columns);
    for (std::size_t row = 0; row < down.size(); ++row) {
        std::ranges::fill(line, 0);
        for (std::size_t i = 0; i < down[row].shares.size(); ++i) {
            const double share = down[row].shares[i];
            const auto *from = samples.data() + (down[row].first + i) * columns;
            for (std::size_t x = 0; x < columns; ++x)
                line[x] += share * from[x];
        }
        for (std::size_t column = 0; column < across.size(); ++column) {
            double sum = 0;
            for (std::size_t i = 0; i < across[column].shares.size(); ++i)
                sum += across[column].shares[i] * line[across[column].first + i];
            result[row * across.size() + column] = sum;
        }
    }
    return result;
}

Reducer::Reducer(std::size_t width, std::size_t height, std::size_t most) : width_(width), height_(height) {
    std::tie(columns_, rows_) = kept_size(width, height, most);
    across_ = mixes(width, even_places(width, columns_), reach(width, columns_));
    down_.resize(height);
    const auto down = mixes(height, even_places(height, rows_), reach(height, rows_));
    for (std::size_t row = 0; row < rows_; ++row)
        for (std::size_t i = 0; i < down[row].shares.size(); ++i)
            if (down[row].shares[i] > 0)
                down_[down[row].first + i].push_back({row, down[row].shares[i]});
    sums_.resize(columns_ * rows_);
    line_.resize(columns_);
}

void Reducer::add(std::size_t row, std::span<const std::uint16_t> pixels) {
    if (down_[row].empty())
        return;
    for (std::size_t column = 0; column < columns_; ++column) {
        const auto &mix = across_[column];
        double sum = 0;
        for (std::size_t i = 0; i < mix.shares.size(); ++i)
            sum += mix.shares[i] * pixels[mix.first + i];
        line_[column] = sum;
    }
    for (const auto &[to, share] : down_[row])
        for (std::size_t column = 0; column < columns_; ++column)
            sums_[to * columns_ + column] += share * line_[column];
}

Depths Reducer::take() {
    Depths made{.columns = columns_, .rows = rows_, .samples = {}, .across = static_cast<double>(width_), .down = static_cast<double>(height_)};
    made.samples.reserve(sums_.size());
    for (const double sum : sums_)
        made.samples.push_back(static_cast<std::uint16_t>(std::clamp(std::floor(sum + 0.5), 0.0, static_cast<double>(WHITE))));
    return made;
}

std::string kept_text(const Depths &depths) {
    std::string bytes;
    bytes.reserve(depths.samples.size() * 2);
    for (const auto sample : depths.samples) {
        bytes += static_cast<char>(static_cast<unsigned char>(sample >> 8));
        bytes += static_cast<char>(static_cast<unsigned char>(sample & 0xFF));
    }
    const auto count = [](std::size_t number) { return json::Value{static_cast<double>(number)}; };
    return json::write({json::Object{{"depths", {1.0}},
                                     {"columns", count(depths.columns)},
                                     {"rows", count(depths.rows)},
                                     {"across", {depths.across}},
                                     {"down", {depths.down}},
                                     {"levels", count(depths.levels)},
                                     {"coloured", {depths.coloured}},
                                     {"seeThrough", {depths.see_through}},
                                     {"samples", {to_base64(bytes)}}}});
}

std::optional<Depths> depths_from(const std::string &text) {
    const auto read = json::parse(text);
    if (!read || number(*read, "depths") != 1.0)
        return std::nullopt;
    const auto columns = number(*read, "columns"), rows = number(*read, "rows"), across = number(*read, "across"), down = number(*read, "down"),
               levels = number(*read, "levels");
    const auto side = [](const std::optional<double> &count) { return count && *count >= 2 && *count <= MOST_ACROSS && *count == std::floor(*count); };
    const auto size = [](const std::optional<double> &length) { return length && *length >= 1e-3 && *length <= 1e6; }; // else the height is no number
    if (!side(columns) || !side(rows) || *columns * *rows > static_cast<double>(MOST_SAMPLES) || !size(across) || !size(down) || !levels || *levels < 2 ||
        *levels > 65'536)
        return std::nullopt;
    const auto *samples = read->member("samples");
    const auto *packed = samples ? samples->as<std::string>() : nullptr;
    const auto bytes = packed ? from_base64(*packed) : std::nullopt;
    Depths depths{.columns = static_cast<std::size_t>(*columns),
                  .rows = static_cast<std::size_t>(*rows),
                  .samples = {},
                  .across = *across,
                  .down = *down,
                  .levels = static_cast<std::uint32_t>(*levels),
                  .coloured = flag(*read, "coloured"),
                  .see_through = flag(*read, "seeThrough")};
    if (!bytes || bytes->size() != depths.columns * depths.rows * 2)
        return std::nullopt;
    depths.samples.reserve(depths.columns * depths.rows);
    for (std::size_t i = 0; i < bytes->size(); i += 2)
        depths.samples.push_back(static_cast<std::uint16_t>(static_cast<unsigned char>((*bytes)[i]) << 8 | static_cast<unsigned char>((*bytes)[i + 1])));
    return depths;
}

json::Value report_json(const Depths &depths) {
    const auto count = [](std::size_t number) { return json::Value{static_cast<double>(number)}; };
    return {json::Object{{"across", {depths.across}},
                         {"down", {depths.down}},
                         {"columns", count(depths.columns)},
                         {"rows", count(depths.rows)},
                         {"levels", count(depths.levels)},
                         {"coloured", {depths.coloured}},
                         {"seeThrough", {depths.see_through}}}};
}

std::optional<Refusal> refused_size(std::uint64_t width, std::uint64_t height) {
    if (width < 2 || height < 2)
        return Refusal{"The picture is empty: it needs at least 2 x 2 pixels."};
    const auto size = std::to_string(width) + " x " + std::to_string(height) + " pixels";
    if (width > MOST_PIXELS / height)
        return Refusal{"The picture has " + size + ". HackCAD reads at most 100 million. Make it smaller in a picture editor."};
    if (std::max(width, height) > MOST_ACROSS)
        return Refusal{"The picture has " + size + ". HackCAD reads at most 65,535 to a side. Make it smaller in a picture editor."};
    return std::nullopt;
}

std::variant<Depths, Refusal> from_pixels(std::span<const unsigned char> rgb, std::size_t width, std::size_t height, std::size_t stride) {
    if (auto refusal = refused_size(width, height))
        return *refusal;
    if (stride < width * 3 || rgb.size() < stride * (height - 1) + width * 3)
        return Refusal{"The picture is incomplete."};
    Reducer reducer(width, height);
    std::vector<std::uint16_t> line(width);
    bool coloured = false;
    for (std::size_t y = 0; y < height; ++y) {
        const auto *from = rgb.data() + y * stride;
        for (std::size_t x = 0; x < width; ++x, from += 3) {
            coloured = coloured || from[0] != from[1] || from[1] != from[2];
            line[x] = grey_of(from[0] * 257U, from[1] * 257U, from[2] * 257U);
        }
        reducer.add(y, line);
    }
    auto made = reducer.take();
    made.levels = 256;
    made.coloured = coloured;
    return made;
}

} // namespace core::carving
