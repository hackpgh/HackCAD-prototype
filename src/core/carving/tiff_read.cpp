#include "core/carving/picture.h"
#include "core/zip.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

// Baseline TIFF 6.0 with its LZW, and deflate: https://www.itu.int/itudoc/itu-t/com16/tiff-fx/docs/tiff6.pdf (checked 2027-01-01).

namespace core::carving {
namespace {

enum Tag : std::uint16_t {
    WIDTH = 256,
    HEIGHT = 257,
    BITS = 258,
    PACKED = 259,
    SHADES = 262,
    STRIPS = 273,
    CHANNELS = 277,
    STRIP_ROWS = 278,
    STRIP_SIZES = 279,
    PLANES = 284,
    PREDICTOR = 317,
    TILE_WIDTH = 322,
    EXTRA = 338,
    FORMAT = 339,
};
enum Packing : std::uint16_t { AS_IS = 1, LZW = 5, DEFLATE = 8, OLD_DEFLATE = 32946 };

Refusal other_kind(const std::string &what) {
    return {"HackCAD cannot read this kind of TIFF picture (" + what + "). Save it as a PNG picture with 16 bits."};
}

/** The bytes of the file, in its own order. */
class File {
  public:
    explicit File(std::string_view bytes) : bytes_(bytes), little_(bytes.front() == 'I') {}

    std::optional<std::uint32_t> number(std::uint64_t at, unsigned size) const {
        if (at > bytes_.size() || bytes_.size() - at < size)
            return std::nullopt;
        std::uint32_t value = 0;
        for (unsigned i = 0; i < size; ++i)
            value = value << 8 | static_cast<unsigned char>(bytes_[static_cast<std::size_t>(at) + (little_ ? size - 1 - i : i)]);
        return value;
    }
    bool little() const { return little_; }
    std::string_view bytes() const { return bytes_; }

  private:
    std::string_view bytes_;
    bool little_;
};

using Fields = std::map<std::uint16_t, std::vector<std::uint32_t>>;

/** The fields of the first picture that say how it is stored; the others may hold anything and are not looked at. */
std::variant<Fields, Refusal> fields_of(const File &file) {
    const auto start = file.number(4, 4);
    const auto count = start ? file.number(*start, 2) : std::nullopt;
    if (!count)
        return incomplete_picture();
    Fields fields;
    for (std::uint32_t i = 0; i < *count; ++i) {
        const std::uint64_t at = static_cast<std::uint64_t>(*start) + 2 + i * 12ULL;
        const auto tag = file.number(at, 2), type = file.number(at + 2, 2), values = file.number(at + 4, 4);
        if (!tag || !type || !values)
            return incomplete_picture();
        constexpr std::array KNOWN{WIDTH, HEIGHT, BITS, PACKED, SHADES, STRIPS, CHANNELS, STRIP_ROWS, STRIP_SIZES, PLANES, PREDICTOR, TILE_WIDTH, EXTRA, FORMAT};
        if (std::ranges::find(KNOWN, *tag) == KNOWN.end())
            continue;
        const unsigned size = *type == 3 ? 2 : *type == 4 ? 4 : 0;
        if (!size || !*values || *values > MOST_ACROSS)
            return damaged_picture();
        if (fields.contains(static_cast<std::uint16_t>(*tag))) // each once; thousands of long lists would keep the reader busy
            return damaged_picture();
        std::uint64_t from = at + 8;
        if (*values * size > 4) {
            const auto there = file.number(at + 8, 4);
            if (!there)
                return incomplete_picture();
            from = *there;
        }
        auto &list = fields[static_cast<std::uint16_t>(*tag)];
        for (std::uint32_t k = 0; k < *values; ++k) {
            const auto value = file.number(from + static_cast<std::uint64_t>(k) * size, size);
            if (!value)
                return incomplete_picture();
            list.push_back(*value);
        }
    }
    return fields;
}

/** Unpacks LZW into pieces for `take`, which answers whether to go on; false when it is damaged. Stops when `size` bytes are there. */
bool unpack_lzw(std::string_view packed, std::size_t size, const std::function<bool(std::string_view)> &take) {
    constexpr std::size_t PIECE = 1 << 16;
    std::string to;
    std::size_t given = 0;
    const auto give_on = [&] {
        given += to.size();
        const bool on = take(to);
        to.clear();
        return on;
    };
    constexpr unsigned CLEAR = 256, END = 257, MOST = 4096;
    struct Word {
        std::uint16_t before;
        std::uint16_t length;
        char first, last;
    };
    std::vector<Word> words(MOST);
    for (unsigned i = 0; i < 256; ++i)
        words[i] = {0, 1, static_cast<char>(i), static_cast<char>(i)};
    unsigned next = END + 1, bits = 9, before = MOST;
    std::uint32_t hold = 0;
    unsigned held = 0;
    for (const char byte : packed) {
        hold = hold << 8 | static_cast<unsigned char>(byte);
        held += 8;
        if (held < bits)
            continue;
        held -= bits;
        const unsigned code = (hold >> held) & ((1U << bits) - 1);
        if (code == END)
            break;
        if (code == CLEAR) {
            next = END + 1;
            bits = 9;
            before = MOST;
            continue;
        }
        if (code >= (before == MOST ? 256 : next + 1) || (code == next && next == MOST))
            return false;
        if (before != MOST && next < MOST) {
            words[next] = {static_cast<std::uint16_t>(before), static_cast<std::uint16_t>(words[before].length + 1), words[before].first,
                           code == next ? words[before].first : words[code].first};
            ++next;
        }
        const std::size_t start = to.size(), length = words[code].length;
        to.resize(start + length);
        unsigned word = code;
        for (std::size_t i = length; i-- > 0; word = words[word].before)
            to[start + i] = words[word].last;
        if (given + to.size() >= size) {
            to.resize(size - given);
            break;
        }
        if (to.size() >= PIECE && !give_on())
            return true;
        before = code;
        if (next + 1 >= (1U << bits) && bits < 12)
            ++bits;
    }
    give_on();
    return true;
}

/** How the picture is stored, after everything that is not read has been refused. */
struct Form {
    std::uint32_t width = 0, height = 0, bits = 8, channels = 1, packed = AS_IS, strip_rows = 0, alpha = 0;
    bool colours = false, white_is_zero = false, differences = false;
    std::vector<std::uint32_t> strips, sizes;

    std::size_t row_size() const { return static_cast<std::size_t>(width) * channels * (bits / 8); }
};

std::variant<Form, Refusal> form_of(const Fields &fields) {
    const auto first = [&](Tag tag, std::uint32_t otherwise) {
        const auto found = fields.find(tag);
        return found == fields.end() ? otherwise : found->second.front();
    };
    Form form;
    form.width = first(WIDTH, 0);
    form.height = first(HEIGHT, 0);
    if (auto refusal = refused_size(form.width, form.height))
        return *refusal;
    form.bits = first(BITS, 1);
    form.channels = first(CHANNELS, 1);
    form.packed = first(PACKED, AS_IS);
    const auto shades = first(SHADES, 1);
    form.colours = shades == 2;
    form.white_is_zero = shades == 0;
    if (fields.contains(TILE_WIDTH))
        return other_kind("stored in tiles");
    if (const auto all = fields.find(BITS); all != fields.end() && !std::ranges::all_of(all->second, [&](auto bits) { return bits == form.bits; }))
        return other_kind("different bits for each colour");
    if (form.bits != 8 && form.bits != 16)
        return other_kind(std::to_string(form.bits) + " bits");
    if (const auto all = fields.find(FORMAT); all != fields.end() && !std::ranges::all_of(all->second, [](auto format) { return format == 1; }))
        return other_kind("numbers that are not whole");
    if (shades > 2)
        return other_kind("its kind of colours");
    const std::uint32_t needed = form.colours ? 3 : 1;
    if (form.channels < needed || form.channels > needed + 1)
        return other_kind(std::to_string(form.channels) + " values for each pixel");
    if (form.channels > 1 && first(PLANES, 1) != 1)
        return other_kind("colours stored apart");
    if (form.channels > needed)
        form.alpha = first(EXTRA, 0);
    if (form.packed != AS_IS && form.packed != LZW && form.packed != DEFLATE && form.packed != OLD_DEFLATE)
        return other_kind("its compression");
    const auto predictor = form.packed == AS_IS ? 1 : first(PREDICTOR, 1);
    if (predictor != 1 && predictor != 2)
        return other_kind("its compression");
    form.differences = predictor == 2;
    form.strip_rows = std::min(first(STRIP_ROWS, form.height), form.height);
    const auto strips = fields.find(STRIPS), sizes = fields.find(STRIP_SIZES);
    if (!form.strip_rows || strips == fields.end() || sizes == fields.end())
        return damaged_picture();
    form.strips = strips->second;
    form.sizes = sizes->second;
    const auto count = (form.height + form.strip_rows - 1) / form.strip_rows;
    if (form.strips.size() != count || form.sizes.size() != count)
        return damaged_picture();
    return form;
}

/** Gives the pixels of a row on. */
void give(const Form &form, const std::string &line, bool little, std::size_t row, Rows &rows) {
    const unsigned bytes = form.bits / 8;
    const auto value = [&](std::size_t i) -> std::uint32_t {
        const auto at = [&](std::size_t k) { return static_cast<std::uint32_t>(static_cast<unsigned char>(line[k])); };
        return bytes == 1 ? at(i) : little ? at(i * 2 + 1) << 8 | at(i * 2) : at(i * 2) << 8 | at(i * 2 + 1);
    };
    std::array<std::uint32_t, 4> now{};
    const std::uint32_t most = bytes == 1 ? 255 : WHITE, scale = WHITE / most;
    for (std::size_t x = 0; x < form.width; ++x) {
        for (std::size_t c = 0; c < form.channels; ++c) {
            const auto read = value(x * form.channels + c);
            now.at(c) = form.differences ? (now.at(c) + read) & most : read;
        }
        Pixel pixel;
        if (form.colours)
            pixel = {now[0] * scale, now[1] * scale, now[2] * scale};
        else {
            const auto grey = (form.white_is_zero ? most - now[0] : now[0]) * scale;
            pixel = {grey, grey, grey};
        }
        if (form.alpha == 2) // 1 is already mixed with black, and 0 says nothing
            pixel.alpha = now.at(form.channels - 1) * scale;
        rows.put(x, pixel);
    }
    rows.end(row);
}

} // namespace

std::variant<Depths, Refusal> read_tiff(std::string_view bytes, const Progress &progress) {
    const File file(bytes);
    const auto fields = fields_of(file);
    if (const auto *refusal = std::get_if<Refusal>(&fields))
        return *refusal;
    const auto read = form_of(std::get<Fields>(fields));
    if (const auto *refusal = std::get_if<Refusal>(&read))
        return *refusal;
    const auto &form = std::get<Form>(read);
    std::uint64_t all = 0;
    for (std::size_t i = 0; i < form.strips.size(); ++i) {
        if (form.strips[i] > bytes.size() || form.sizes[i] > bytes.size() - form.strips[i])
            return incomplete_picture();
        all += form.sizes[i];
    }
    if (all > bytes.size()) // strips that share their bytes would take for ever
        return damaged_picture();
    Rows rows(form.width, form.height);
    std::string rest; // the start of a row
    for (std::size_t i = 0; i < form.strips.size(); ++i) {
        const std::size_t top = i * form.strip_rows, size = form.row_size() * std::min<std::size_t>(form.strip_rows, form.height - top);
        const auto packed = bytes.substr(form.strips[i], form.sizes[i]);
        std::size_t row = top;
        bool stopped = false;
        // Takes the unpacked bytes in pieces, as a strip may be the whole picture.
        const auto take = [&](std::string_view piece) {
            if (piece.empty())
                stopped = progress && progress(static_cast<double>(row) / form.height);
            while (!piece.empty()) {
                const auto now = std::min(piece.size(), form.row_size() - rest.size());
                rest += piece.substr(0, now);
                piece.remove_prefix(now);
                if (rest.size() < form.row_size())
                    continue;
                give(form, rest, file.little(), row++, rows);
                rest.clear();
                if (row % 64 == 0 && progress && progress(static_cast<double>(row) / form.height)) {
                    stopped = true;
                    return false;
                }
            }
            return !stopped;
        };
        rest.clear();
        bool sound = true;
        if (form.packed == AS_IS)
            take(packed.substr(0, size));
        else if (form.packed == LZW)
            sound = unpack_lzw(packed, size, take);
        else
            sound = zip::inflate(after_zlib_head(packed), size, take);
        if (stopped || (progress && progress(static_cast<double>(row) / form.height)))
            return stopped_picture();
        if (row - top != size / form.row_size())
            return sound ? incomplete_picture() : damaged_picture();
    }
    return rows.take(1U << form.bits);
}

} // namespace core::carving
