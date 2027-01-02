#include "core/zip.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace zip {
namespace {

constexpr std::uint32_t LOCAL = 0x04034b50, CENTRAL = 0x02014b50, END = 0x06054b50;
constexpr std::size_t LOCAL_SIZE = 30, CENTRAL_SIZE = 46, END_SIZE = 22;
constexpr std::uint16_t ENCRYPTED = 1, SIZES_FOLLOW = 8;

/** A little-endian number in the bytes; the caller makes sure that it is there. */
std::uint32_t number(std::string_view bytes, std::size_t at, int size) {
    std::uint32_t result = 0;
    for (int i = size - 1; i >= 0; --i)
        result = result << 8 | static_cast<unsigned char>(bytes[at + static_cast<std::size_t>(i)]);
    return result;
}

/** Two of them. */
std::uint16_t half(std::string_view bytes, std::size_t at) { return static_cast<std::uint16_t>(number(bytes, at, 2)); }

/** Adds a little-endian number. */
void add(std::string &out, std::uint32_t value, int size) {
    for (int i = 0; i < size; ++i)
        out += static_cast<char>(static_cast<unsigned char>(value >> (8 * i)));
}

/** Whether a name is absolute or leads out of the archive, on any system. */
bool leaves(const std::string &name) {
    if (name.empty() || name.front() == '/' || name.front() == '\\' || name.find('\0') != std::string::npos ||
        (name.size() > 1 && name[1] == ':'))
        return true;
    for (std::size_t from = 0; from <= name.size();) {
        const auto to = std::min(name.find_first_of("/\\", from), name.size());
        if (name.compare(from, to - from, "..") == 0)
            return true;
        from = to + 1;
    }
    return false;
}

/** Codes of different lengths, such that no code begins another (RFC 1951, 3.2.2). */
class Codes {
  public:
    static constexpr int LONGEST = 15;
    /** Codes up to this length are looked up at once. */
    static constexpr int QUICK = 9;

    /** From the length of the code of each symbol, 0 for symbols without one. */
    explicit Codes(const std::vector<int> &lengths) : symbols_(lengths.size()) {
        for (const int length : lengths)
            ++count_[static_cast<std::size_t>(length)];
        count_[0] = 0;
        std::array<std::size_t, LONGEST + 2> next{};
        for (std::size_t i = 1; i <= LONGEST; ++i) {
            next[i + 1] = next[i] + static_cast<std::size_t>(count_[i]);
            space_ = space_ * 2 - count_[i];
            if (space_ < 0)
                return;
        }
        for (std::size_t symbol = 0; symbol < lengths.size(); ++symbol)
            if (lengths[symbol])
                symbols_[next[static_cast<std::size_t>(lengths[symbol])]++] = static_cast<int>(symbol);
        fill_quick();
    }

    /** Whether the lengths asked for more codes than there are. */
    bool too_many() const { return space_ < 0; }

    /** A symbol and how many bits its code has. */
    struct Found {
        std::int16_t symbol = 0;
        std::int16_t length = 0; ///< 0 for codes that are longer than QUICK, and for no code.
    };

    /** The symbol whose code the next bits begin with, the first bit lowest. */
    Found quick(std::uint64_t bits) const { return quick_[bits & ((1U << QUICK) - 1)]; }

    /** Reads one symbol with a function that gives the next bit, or -1 at the end; -1 for no symbol. */
    template <typename Bit> int read(Bit bit) const {
        int code = 0, first = 0, index = 0;
        for (std::size_t length = 1; length <= LONGEST; ++length) {
            const int next = bit();
            if (next < 0)
                return -1;
            code |= next;
            if (code - count_[length] < first)
                return symbols_[static_cast<std::size_t>(index + code - first)];
            index += count_[length];
            first = (first + count_[length]) << 1;
            code <<= 1;
        }
        return -1;
    }

  private:
    /** Puts the short codes into the table, each with all bits that can follow it. */
    void fill_quick() {
        std::uint32_t code = 0;
        std::size_t index = 0;
        for (int length = 1; length <= QUICK; ++length, code <<= 1)
            for (int i = 0; i < count_[static_cast<std::size_t>(length)]; ++i, ++code, ++index) {
                std::uint32_t turned = 0;
                for (int bit = 0; bit < length; ++bit)
                    turned |= (code >> bit & 1U) << (length - 1 - bit);
                for (std::uint32_t at = turned; at < quick_.size(); at += 1U << length)
                    quick_[at] = {static_cast<std::int16_t>(symbols_[index]), static_cast<std::int16_t>(length)};
            }
    }

    std::array<Found, 1U << QUICK> quick_{};
    std::array<int, LONGEST + 1> count_{};
    std::vector<int> symbols_;
    int space_ = 1;
};

/** Unpacks deflate (RFC 1951). Every function returns false at the first thing that is wrong. */
class Inflater {
  public:
    /** How far back a copy can reach. */
    static constexpr std::size_t WINDOW = 32'768;

    /**
     * Unpacks into `out` until there were `size` bytes; more than that is a fault. With `take`, which says whether to go on, `out` is
     * handed over in pieces and stays small.
     */
    Inflater(std::string_view in, std::string &out, std::uint64_t size, const std::function<bool(std::string_view)> *take = nullptr)
        : in_(in), out_(out), size_(size), take_(take) {}

    /** All blocks. */
    bool run() {
        int blocks = 0;
        for (bool last = false; !last;) {
            if (take_ && ++blocks % 1024 == 0 && !(*take_)({})) // blocks can be empty, and then nothing else asks
                return false;
            const int flag = bits(1), type = bits(2);
            if (flag < 0 || type < 0 || type == 3)
                return false;
            last = flag == 1;
            if (!(type == 0 ? stored() : type == 1 ? compressed(fixed_lengths(), std::vector<int>(30, 5)) : dynamic()))
                return false;
        }
        return given_ + out_.size() - kept_ == size_ && (!take_ || hand_over(0));
    }

  private:
    /** Loads what is there, so that at least 57 bits are ready unless the end is near. */
    void fill() {
        for (; held_ <= 56 && at_ < in_.size(); held_ += 8)
            hold_ |= std::uint64_t{static_cast<unsigned char>(in_[at_++])} << held_;
    }

    /** The next bits as a number, at most 15; -1 at the end. */
    int bits(int count) {
        if (held_ < count)
            fill();
        if (held_ < count)
            return -1;
        const auto result = static_cast<int>(hold_ & ((std::uint64_t{1} << count) - 1));
        hold_ >>= count;
        held_ -= count;
        return result;
    }

    /** The next symbol. */
    int symbol(const Codes &codes) {
        if (held_ < Codes::LONGEST)
            fill();
        if (const auto found = codes.quick(hold_); found.length && found.length <= held_) {
            hold_ >>= found.length;
            held_ -= found.length;
            return found.symbol;
        }
        return codes.read([this] { return bits(1); });
    }

    /** How many bytes may still come. */
    std::uint64_t room() const { return size_ - given_ - (out_.size() - kept_); }

    /** Hands over what was not handed over yet and keeps the last bytes for copies. */
    bool hand_over(std::size_t keep) {
        const auto fresh = std::string_view(out_).substr(kept_);
        given_ += fresh.size();
        if (!fresh.empty() && !(*take_)(fresh))
            return false;
        out_.erase(0, out_.size() - std::min(keep, out_.size()));
        kept_ = out_.size();
        return true;
    }

    /** Hands over when there is a good piece. */
    bool pass_on() { return !take_ || out_.size() < 8 * WINDOW || hand_over(WINDOW); }

    /** A block that is not compressed. */
    bool stored() {
        auto from = at_ - static_cast<std::size_t>(held_ / 8); // what is left of a byte is skipped
        if (in_.size() < 4 || from > in_.size() - 4)
            return false;
        const std::size_t length = half(in_, from);
        if ((length ^ half(in_, from + 2)) != 0xFFFF)
            return false;
        from += 4;
        if (length > in_.size() - from || length > room())
            return false;
        out_.append(in_.substr(from, length));
        at_ = from + length;
        hold_ = 0;
        held_ = 0;
        return pass_on();
    }

    /** The code lengths for text that every reader knows. */
    static std::vector<int> fixed_lengths() {
        std::vector<int> result(288, 8);
        std::fill(result.begin() + 144, result.begin() + 256, 9);
        std::fill(result.begin() + 256, result.begin() + 280, 7);
        return result;
    }

    /** A block that brings its own codes. */
    bool dynamic() {
        static constexpr std::array<std::size_t, 19> ORDER{16, 17, 18, 0, 8,  7, 9,  6, 10, 5,
                                                           11, 4,  12, 3, 13, 2, 14, 1, 15};
        const int texts = bits(5) + 257, distances = bits(5) + 1, count = bits(4) + 4;
        if (texts < 257 || distances < 1 || count < 4 || texts > 286 || distances > 30)
            return false;
        std::vector<int> lengths(19, 0);
        for (int i = 0; i < count; ++i)
            if ((lengths[ORDER[static_cast<std::size_t>(i)]] = bits(3)) < 0)
                return false;
        const Codes codes(lengths);
        const auto wanted = static_cast<std::size_t>(texts + distances);
        lengths.clear();
        while (!codes.too_many() && lengths.size() < wanted) {
            const int next = symbol(codes);
            if (next < 0)
                return false;
            if (next < 16) {
                lengths.push_back(next);
                continue;
            }
            if (next == 16 && lengths.empty())
                return false;
            const int repeated = next == 16 ? lengths.back() : 0;
            const int more = bits(next == 16 ? 2 : next == 17 ? 3 : 7);
            if (more < 0)
                return false;
            lengths.insert(lengths.end(), static_cast<std::size_t>(more + (next == 18 ? 11 : 3)), repeated);
        }
        if (lengths.size() != wanted)
            return false;
        const auto middle = lengths.begin() + texts;
        return compressed({lengths.begin(), middle}, {middle, lengths.end()});
    }

    /** The content of a block: bytes, and copies of what came before. */
    bool compressed(const std::vector<int> &text_lengths, const std::vector<int> &distance_lengths) {
        static constexpr std::array<int, 29> LENGTH{3,  4,  5,  6,  7,  8,  9,  10, 11,  13,  15,  17,  19,  23, 27,
                                                    31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
        static constexpr std::array<int, 29> LENGTH_BITS{0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2,
                                                         2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
        static constexpr std::array<int, 30> DISTANCE{1,   2,   3,   4,   5,   7,    9,    13,   17,   25,
                                                      33,  49,  65,  97,  129, 193,  257,  385,  513,  769,
                                                      1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
        const Codes texts(text_lengths), distances(distance_lengths);
        if (texts.too_many() || distances.too_many())
            return false;
        while (true) {
            const int next = symbol(texts);
            if (next == 256)
                return true;
            if (next < 0 || next > 285)
                return false;
            if (next < 256) {
                if (!room())
                    return false;
                out_ += static_cast<char>(static_cast<unsigned char>(next));
                if (!pass_on())
                    return false;
                continue;
            }
            const auto l = static_cast<std::size_t>(next - 257);
            const int more_length = bits(LENGTH_BITS[l]);
            const int d = symbol(distances);
            if (more_length < 0 || d < 0 || d > 29)
                return false;
            const int more_distance = bits(d < 4 ? 0 : d / 2 - 1);
            if (more_distance < 0)
                return false;
            const auto length = static_cast<std::size_t>(LENGTH[l] + more_length);
            const auto distance = static_cast<std::size_t>(DISTANCE[static_cast<std::size_t>(d)] + more_distance);
            if (distance > out_.size() || length > room())
                return false;
            for (std::size_t i = 0; i < length; ++i) // one by one: the copy may reach into itself
                out_ += out_[out_.size() - distance];
            if (!pass_on())
                return false;
        }
    }

    std::string_view in_;
    std::string &out_;
    std::uint64_t size_;
    const std::function<bool(std::string_view)> *take_;
    std::uint64_t given_ = 0; ///< How many bytes were handed over.
    std::size_t kept_ = 0;    ///< How many of those `out_` still has.
    std::size_t at_ = 0;      ///< The next byte to load.
    std::uint64_t hold_ = 0;  ///< Bits that are loaded and not read, the next one lowest.
    int held_ = 0;            ///< How many.
};

/** The refusal of an archive that contradicts itself. */
core::Refusal damaged() { return {"the zip file is damaged"}; }

} // namespace

std::uint32_t crc32(std::string_view bytes, std::uint32_t before) {
    static const auto table = [] {
        std::array<std::uint32_t, 256> result{};
        for (std::uint32_t i = 0; i < 256; ++i) {
            result[i] = i;
            for (int n = 0; n < 8; ++n)
                result[i] = result[i] >> 1 ^ (result[i] & 1 ? 0xEDB88320u : 0u);
        }
        return result;
    }();
    std::uint32_t result = ~before;
    for (const char c : bytes)
        result = table[(result ^ static_cast<unsigned char>(c)) & 0xFF] ^ result >> 8;
    return ~result;
}

std::variant<std::vector<Entry>, core::Refusal> read(std::string_view bytes) {
    // The index is at the end, before a comment of up to 65,535 bytes.
    if (bytes.size() < END_SIZE)
        return core::Refusal{"it is not a zip file"};
    auto end = bytes.size() - END_SIZE;
    const auto earliest = end > 0xFFFF ? end - 0xFFFF : 0;
    while (number(bytes, end, 4) != END)
        if (end-- == earliest)
            return core::Refusal{"it is not a zip file"};
    const std::size_t count = half(bytes, end + 10), size = number(bytes, end + 12, 4);
    std::size_t at = number(bytes, end + 16, 4);
    if (at == 0xFFFFFFFF || count == 0xFFFF)
        return core::Refusal{"the zip file is too large"};
    if (half(bytes, end + 4) || half(bytes, end + 6) || half(bytes, end + 8) != count || at > end || size > end - at)
        return damaged();

    std::vector<Entry> result;
    std::set<std::string> names;
    std::size_t packed = 0;
    const auto index_end = at + size;
    for (std::size_t i = 0; i < count; ++i) {
        if (index_end - at < CENTRAL_SIZE || number(bytes, at, 4) != CENTRAL)
            return damaged();
        Entry entry;
        entry.made_by = half(bytes, at + 4);
        entry.flags = half(bytes, at + 8);
        entry.method = half(bytes, at + 10);
        entry.time = half(bytes, at + 12);
        entry.date = half(bytes, at + 14);
        entry.crc = number(bytes, at + 16, 4);
        const std::size_t length = number(bytes, at + 20, 4);
        entry.size = number(bytes, at + 24, 4);
        const std::size_t name_size = half(bytes, at + 28);
        const std::size_t extra = std::size_t{half(bytes, at + 30)} + half(bytes, at + 32);
        entry.attributes = number(bytes, at + 38, 4);
        const std::size_t local = number(bytes, at + 42, 4);
        if (index_end - at - CENTRAL_SIZE < name_size + extra)
            return damaged();
        entry.name = bytes.substr(at + CENTRAL_SIZE, name_size);
        at += CENTRAL_SIZE + name_size + extra;

        if (leaves(entry.name))
            return core::Refusal{"its entry \"" + entry.name + "\" leads out of the file"};
        if (!names.insert(entry.name).second)
            return core::Refusal{"its entry \"" + entry.name + "\" is there twice"};
        if (local > end || end - local < LOCAL_SIZE || number(bytes, local, 4) != LOCAL)
            return damaged();
        const auto from = local + LOCAL_SIZE + half(bytes, local + 26) + half(bytes, local + 28);
        packed += length;
        // Together they cannot be longer than the file; otherwise many entries could share the same bytes.
        if (from > end || length > end - from || packed > bytes.size() || half(bytes, local + 26) != name_size ||
            bytes.substr(local + LOCAL_SIZE, name_size) != entry.name)
            return damaged();
        entry.data = bytes.substr(from, length);
        result.push_back(std::move(entry));
    }
    return result;
}

std::variant<std::string, core::Refusal> unpack(const Entry &entry, std::size_t limit) {
    if (entry.size > limit)
        return core::Refusal{entry.name + " is too large"};
    if ((entry.flags & ENCRYPTED) || (entry.method != 0 && entry.method != 8))
        return core::Refusal{entry.name + " is packed in a way HackCAD cannot read"};
    std::string result;
    if (entry.method == 0) {
        result = entry.data;
    } else {
        // Deflate makes at most 1,032 bytes of one, so a false size does not reserve much.
        result.reserve(std::min<std::size_t>(entry.size, entry.data.size() * 1032));
        if (!Inflater(entry.data, result, entry.size).run())
            return core::Refusal{entry.name + " is damaged"};
    }
    if (result.size() != entry.size || crc32(result) != entry.crc)
        return core::Refusal{entry.name + " is damaged"};
    return result;
}

bool inflate(std::string_view packed, std::uint64_t size, const std::function<bool(std::string_view)> &take) {
    std::string out;
    return Inflater(packed, out, size, &take).run();
}

Entry pack(std::string name, std::string content) {
    Entry result;
    result.name = std::move(name);
    if (content.size() >= 0xFFFFFFFF)
        throw std::length_error("A project file cannot be larger than 4 GB.");
    result.size = static_cast<std::uint32_t>(content.size());
    result.crc = crc32(content);
    result.data = std::move(content);
    return result;
}

std::string write(const std::vector<Entry> &entries) {
    std::size_t total = END_SIZE;
    for (const auto &entry : entries)
        total += LOCAL_SIZE + CENTRAL_SIZE + 2 * entry.name.size() + entry.data.size();
    if (total >= 0xFFFFFFFF || entries.size() >= 0xFFFF)
        throw std::length_error("A project file cannot be larger than 4 GB.");
    std::string result, index;
    result.reserve(total);
    for (const auto &entry : entries) {
        std::string common; // the same in front of the content and in the index
        add(common, 20, 2);
        add(common, entry.flags & ~std::uint32_t{SIZES_FOLLOW}, 2); // the sizes are in front here
        add(common, entry.method, 2);
        add(common, entry.time, 2);
        add(common, entry.date, 2);
        add(common, entry.crc, 4);
        add(common, static_cast<std::uint32_t>(entry.data.size()), 4);
        add(common, entry.size, 4);
        add(common, static_cast<std::uint32_t>(entry.name.size()), 2);
        add(common, 0, 2);

        add(index, CENTRAL, 4);
        add(index, entry.made_by, 2);
        index += common;
        add(index, 0, 4); // no comment, first disk
        add(index, 0, 2); // no internal attributes
        add(index, entry.attributes, 4);
        add(index, static_cast<std::uint32_t>(result.size()), 4);
        index += entry.name;

        add(result, LOCAL, 4);
        result += common;
        result += entry.name;
        result += entry.data;
    }
    const auto at = static_cast<std::uint32_t>(result.size());
    result += index;
    add(result, END, 4);
    add(result, 0, 4);
    add(result, static_cast<std::uint32_t>(entries.size()), 2);
    add(result, static_cast<std::uint32_t>(entries.size()), 2);
    add(result, static_cast<std::uint32_t>(index.size()), 4);
    add(result, at, 4);
    add(result, 0, 2);
    return result;
}

} // namespace zip
