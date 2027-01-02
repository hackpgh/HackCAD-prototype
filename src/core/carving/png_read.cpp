#include "core/carving/picture.h"
#include "core/zip.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

// The PNG format: https://www.w3.org/TR/png-3/ (checked 2027-01-01).

namespace core::carving {
namespace {

enum Kind : std::uint8_t { GREY = 0, RGB = 2, PALETTE = 3, GREY_ALPHA = 4, RGB_ALPHA = 6 };

struct Head {
    std::uint32_t width = 0, height = 0;
    unsigned bits = 0, kind = 0;
    bool interlaced = false;
};

unsigned at(std::string_view bytes, std::size_t i) { return static_cast<unsigned char>(bytes[i]); }
std::uint32_t number(std::string_view bytes, std::size_t i) { return at(bytes, i) << 24 | at(bytes, i + 1) << 16 | at(bytes, i + 2) << 8 | at(bytes, i + 3); }

/** Values for each pixel. */
unsigned channels(unsigned kind) {
    switch (kind) {
    case RGB: return 3;
    case GREY_ALPHA: return 2;
    case RGB_ALPHA: return 4;
    default: return 1;
    }
}

bool goes_together(unsigned bits, unsigned kind) {
    if (bits == 8)
        return kind == GREY || kind == RGB || kind == PALETTE || kind == GREY_ALPHA || kind == RGB_ALPHA;
    if (bits == 16)
        return kind == GREY || kind == RGB || kind == GREY_ALPHA || kind == RGB_ALPHA;
    return (bits == 1 || bits == 2 || bits == 4) && (kind == GREY || kind == PALETTE);
}

std::optional<Head> head_of(std::string_view data) {
    if (data.size() != 13)
        return std::nullopt;
    const Head head{number(data, 0), number(data, 4), at(data, 8), at(data, 9), at(data, 12) == 1};
    if (!goes_together(head.bits, head.kind) || at(data, 10) || at(data, 11) || at(data, 12) > 1)
        return std::nullopt;
    return head;
}

/** The colours that the pixels of a picture stand for. */
struct Colours {
    std::vector<Pixel> palette;
    std::optional<Pixel> clear; ///< The colour that is see-through, with the values as the file has them.
};

/** Where the pixels of a pass of an interlaced picture are. */
struct Pass {
    std::uint32_t x, y, across, down;
};
constexpr std::array<Pass, 7> PASSES{{{0, 0, 8, 8}, {4, 0, 8, 8}, {0, 4, 4, 8}, {2, 0, 4, 4}, {0, 2, 2, 4}, {1, 0, 2, 2}, {0, 1, 1, 2}}};
constexpr Pass WHOLE{0, 0, 1, 1};

/** Takes the unpacked bytes in pieces of any size and gives the pixels on. */
class Lines {
  public:
    Lines(const Head &head, const Colours &colours, Rows &rows) : head_(head), colours_(colours), rows_(rows), pixel_(channels(head.kind) * head.bits) {
        begin();
    }

    /** All bytes that the picture has. */
    std::uint64_t size() const {
        std::uint64_t sum = 0;
        for (std::size_t i = 0; i < passes(); ++i)
            if (const auto [columns, rows] = counts(pass(i)); columns && rows)
                sum += rows * ((static_cast<std::uint64_t>(columns) * pixel_ + 7) / 8 + 1);
        return sum;
    }
    bool done() const { return pass_ == passes(); }
    bool wrong() const { return wrong_; }

    /** False when a row names a filter that there is none of, and when all rows are there. */
    bool take(std::string_view piece) {
        while (!piece.empty() && !done()) {
            const auto now = std::min(piece.size(), line_.size() - held_);
            std::memcpy(line_.data() + held_, piece.data(), now);
            held_ += now;
            piece.remove_prefix(now);
            if (held_ == line_.size() && !end_line())
                return false;
        }
        return !done();
    }

  private:
    std::size_t passes() const { return head_.interlaced ? PASSES.size() : 1; }
    const Pass &pass(std::size_t i) const { return head_.interlaced ? PASSES.at(i) : WHOLE; }
    std::pair<std::uint32_t, std::uint32_t> counts(const Pass &pass) const {
        const auto count = [](std::uint32_t side, std::uint32_t first, std::uint32_t step) { return side > first ? (side - first + step - 1) / step : 0; };
        return {count(head_.width, pass.x, pass.across), count(head_.height, pass.y, pass.down)};
    }

    /** Goes to the first row of the next pass that has pixels, from `pass_` on. */
    void begin() {
        for (; !done(); ++pass_) {
            const auto [columns, rows] = counts(pass(pass_));
            if (!columns || !rows)
                continue;
            columns_ = columns;
            left_ = rows;
            row_ = pass(pass_).y;
            line_.assign((static_cast<std::size_t>(columns) * pixel_ + 7) / 8 + 1, 0);
            above_.assign(line_.size(), 0);
            held_ = 0;
            return;
        }
    }

    bool end_line() {
        if (!unfiltered()) {
            wrong_ = true;
            return false;
        }
        const auto &here = pass(pass_);
        for (std::uint32_t i = 0; i < columns_; ++i)
            rows_.put(here.x + static_cast<std::size_t>(i) * here.across, pixel(i));
        rows_.end(row_);
        std::swap(line_, above_);
        held_ = 0;
        row_ += here.down;
        if (!--left_) {
            ++pass_;
            begin();
        }
        return true;
    }

    /** Puts back what the filter of the row took away. */
    bool unfiltered() {
        const std::size_t back = std::max(1U, pixel_ / 8);
        auto *line = line_.data();
        const auto *above = above_.data();
        const auto left = [&](std::size_t i) { return i > back ? line[i - back] : 0; };
        const auto corner = [&](std::size_t i) { return i > back ? above[i - back] : 0; };
        const auto add = [&](auto guess) {
            for (std::size_t i = 1; i < line_.size(); ++i)
                line[i] = static_cast<unsigned char>(line[i] + guess(i));
        };
        switch (line[0]) {
        case 0: return true;
        case 1: add(left); return true;
        case 2: add([&](std::size_t i) { return above[i]; }); return true;
        case 3: add([&](std::size_t i) { return (left(i) + above[i]) / 2; }); return true;
        case 4:
            add([&](std::size_t i) {
                const int a = left(i), b = above[i], c = corner(i), p = a + b - c;
                const int pa = std::abs(p - a), pb = std::abs(p - b), pc = std::abs(p - c);
                return pa <= pb && pa <= pc ? a : pb <= pc ? b : c;
            });
            return true;
        default: return false;
        }
    }

    Pixel pixel(std::uint32_t i) const {
        const auto *data = line_.data() + 1;
        std::array<std::uint32_t, 4> raw{};
        const auto count = channels(head_.kind);
        if (head_.bits == 16)
            for (unsigned c = 0; c < count; ++c) {
                const auto *value = data + (static_cast<std::size_t>(i) * count + c) * 2;
                raw.at(c) = static_cast<std::uint32_t>(value[0] << 8 | value[1]);
            }
        else if (head_.bits == 8)
            for (unsigned c = 0; c < count; ++c)
                raw.at(c) = data[static_cast<std::size_t>(i) * count + c];
        else {
            const auto bit = static_cast<std::size_t>(i) * head_.bits;
            raw[0] = (data[bit / 8] >> (8 - head_.bits - bit % 8)) & ((1U << head_.bits) - 1);
        }
        if (head_.kind == PALETTE) // a number beyond the palette is an error of the file that others show as black
            return raw[0] < colours_.palette.size() ? colours_.palette[raw[0]] : Pixel{};
        const auto full = [&](std::uint32_t value) { return value * (WHITE / ((1U << head_.bits) - 1)); };
        const bool grey = head_.kind == GREY || head_.kind == GREY_ALPHA;
        Pixel made{full(raw[0]), full(raw[grey ? 0 : 1]), full(raw[grey ? 0 : 2])};
        if (head_.kind == GREY_ALPHA || head_.kind == RGB_ALPHA)
            made.alpha = full(raw[grey ? 1 : 3]);
        else if (colours_.clear && colours_.clear->red == raw[0] && (grey || (colours_.clear->green == raw[1] && colours_.clear->blue == raw[2])))
            made.alpha = 0;
        return made;
    }

    const Head &head_;
    const Colours &colours_;
    Rows &rows_;
    unsigned pixel_; ///< Bits for each pixel.
    std::size_t pass_ = 0, held_ = 0;
    std::uint32_t columns_ = 0, left_ = 0, row_ = 0;
    std::vector<unsigned char> line_, above_; ///< With the number of the filter in front.
    bool wrong_ = false;
};

bool take_palette(std::string_view data, Colours &colours) {
    if (data.empty() || data.size() % 3 || data.size() > 768)
        return false;
    for (std::size_t i = 0; i < data.size(); i += 3)
        colours.palette.push_back({at(data, i) * 257, at(data, i + 1) * 257, at(data, i + 2) * 257});
    return true;
}

void take_clear(std::string_view data, const Head &head, Colours &colours) {
    const auto value = [&](std::size_t i) { return at(data, i * 2) << 8 | at(data, i * 2 + 1); };
    if (head.kind == PALETTE)
        for (std::size_t i = 0; i < std::min(data.size(), colours.palette.size()); ++i)
            colours.palette[i].alpha = at(data, i) * 257;
    else if (head.kind == GREY && data.size() == 2)
        colours.clear = Pixel{value(0), value(0), value(0)};
    else if (head.kind == RGB && data.size() == 6)
        colours.clear = Pixel{value(0), value(1), value(2)};
}

} // namespace

std::variant<Depths, Refusal> read_png(std::string bytes, const Progress &progress) {
    std::optional<Head> head;
    Colours colours;
    std::size_t place = PNG_HEAD.size(), packed = 0; // the packed pixels are moved together at the start of `bytes`
    bool ended = false;
    while (!ended) {
        if (bytes.size() - place < 12)
            return incomplete_picture();
        const std::string_view all = bytes;
        const std::size_t size = number(all, place);
        if (size > all.size() - place - 12)
            return incomplete_picture();
        const auto type = all.substr(place + 4, 4), data = all.substr(place + 8, size);
        if (zip::crc32(all.substr(place + 4, size + 4)) != number(all, place + 8 + size))
            return damaged_picture();
        if (!head) {
            head = type == "IHDR" ? head_of(data) : std::nullopt;
            if (!head)
                return damaged_picture();
            if (auto refusal = refused_size(head->width, head->height))
                return *refusal;
        } else if (type == "PLTE") {
            if (!colours.palette.empty() || packed || !take_palette(data, colours))
                return damaged_picture();
        } else if (type == "tRNS" && !packed) {
            take_clear(data, *head, colours);
        } else if (type == "IDAT") {
            std::memmove(bytes.data() + packed, data.data(), size); // never past `place`: its own head was 8 bytes long
            packed += size;
        } else if (type == "IEND") {
            ended = true;
        } else if (type == "IHDR" || !(at(type, 0) & 32)) { // one that a reader has to know
            return damaged_picture();
        }
        place += size + 12;
        if (progress && progress(0))
            return stopped_picture();
    }
    if (!head || !packed || (head->kind == PALETTE && colours.palette.empty()))
        return damaged_picture();
    const auto stream = after_zlib_head(std::string_view(bytes).substr(0, packed));
    if (stream.empty())
        return damaged_picture();
    Rows rows(head->width, head->height);
    Lines lines(*head, colours, rows);
    const auto size = lines.size();
    std::uint64_t taken = 0;
    bool stopped = false;
    const bool whole = zip::inflate(stream, size, [&](std::string_view piece) {
        taken += piece.size();
        stopped = progress && progress(static_cast<double>(taken) / static_cast<double>(size));
        return !stopped && lines.take(piece);
    });
    if (stopped)
        return stopped_picture();
    if (!lines.done())
        return whole && !lines.wrong() ? incomplete_picture() : damaged_picture();
    const auto levels = head->kind == PALETTE ? static_cast<std::uint32_t>(std::max<std::size_t>(2, colours.palette.size())) : 1U << head->bits;
    return rows.take(levels);
}

} // namespace core::carving
