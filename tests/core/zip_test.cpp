// Archives, our own and those of other programs (R-APP-004 C5, C6).
#include "core/zip.h"

#include <algorithm>
#include <random>

#include <gtest/gtest.h>

#include "temporary.h"

namespace {

using Entries = std::vector<zip::Entry>;

Entries entries(const std::string &bytes) {
    auto read = zip::read(bytes);
    const auto *refusal = std::get_if<core::Refusal>(&read);
    EXPECT_FALSE(refusal) << refusal->reason;
    return refusal ? Entries() : std::get<Entries>(std::move(read));
}

// Why something was refused; empty when it was not.
template <typename T> std::string reason(const std::variant<T, core::Refusal> &result) {
    const auto *refusal = std::get_if<core::Refusal>(&result);
    return refusal ? refusal->reason : "";
}

// An entry whose data is deflate.
zip::Entry deflated(const std::string &data, const std::string &content) {
    auto result = zip::pack("a", content);
    result.method = 8;
    result.data = data;
    return result;
}

} // namespace

TEST(zip, what_is_written_reads_back_the_same) {
    const std::string binary("\0\xFF\r\n\x1A", 5);
    Entries first{zip::pack("a.json", "{}"), zip::pack("f\xC3\xB6lder/", ""), zip::pack("f\xC3\xB6lder/b.bin", binary)};
    first[2].time = 1234;
    first[2].attributes = 0x81A40000;
    const auto bytes = zip::write(first);
    const auto second = entries(bytes);
    ASSERT_EQ(second.size(), 3u);
    EXPECT_EQ(second[1].name, first[1].name);
    EXPECT_EQ(std::get<std::string>(zip::unpack(second[2], 5)), binary);
    EXPECT_EQ(zip::write(second), bytes);
    EXPECT_EQ(zip::write(first), bytes);
    EXPECT_EQ(entries(bytes.substr(0, bytes.size() - 2) + std::string("\3\0abc", 5)).size(), 3u) << "with a comment";
    EXPECT_TRUE(entries(zip::write({})).empty());
    EXPECT_EQ(zip::crc32("123456789"), 0xCBF43926u);
}

// Made with Python's zlib: zlib.compressobj(level, zlib.DEFLATED, -15).
TEST(zip, unpacks_every_kind_of_deflate) {
    const std::string stored("\1\5\0\xFA\xFFhello", 10), fixed("\xCBH\xCD\xC9\xC9W\xC8@\x90\0", 10);
    EXPECT_EQ(std::get<std::string>(zip::unpack(deflated(stored, "hello"), 5)), "hello");
    EXPECT_EQ(std::get<std::string>(zip::unpack(deflated(fixed, "hello hello hello"), 99)), "hello hello hello");
    for (std::size_t size = 0; size < fixed.size(); ++size)
        EXPECT_NE(reason(zip::unpack(deflated(fixed.substr(0, size), "hello hello hello"), 99)), "") << size;
    EXPECT_NE(reason(zip::unpack(deflated("\7", ""), 99)), "") << "a kind of block that does not exist";
    EXPECT_NE(reason(zip::unpack(deflated(fixed, "hello hello hell"), 99)), "") << "more than it says";
    EXPECT_NE(reason(zip::unpack(deflated(fixed, "hello hello hello!"), 99)), "") << "less than it says";

    // Blocks with codes of their own, as other programs write them.
    const auto other = entries(bytes_of(HACKCAD_SAMPLES "/rezipped.hackcad"));
    const auto ours = entries(bytes_of(HACKCAD_SAMPLES "/v0.hackcad"));
    ASSERT_EQ(other.size(), 3u);
    for (std::size_t i = 0; i < 2; ++i) {
        EXPECT_EQ(other[i].method, 8);
        EXPECT_LT(other[i].data.size(), ours[i].data.size());
        EXPECT_EQ(std::get<std::string>(zip::unpack(other[i], 99999)), ours[i].data);
        EXPECT_NE(reason(zip::unpack(other[i], 10)), "") << "over the limit";
    }
}

// What a large picture needs: nothing of it is held but the last bytes that a copy can reach.
TEST(zip, unpacks_in_pieces) {
    const auto index = entries(bytes_of(HACKCAD_SAMPLES "/rezipped.hackcad"))[0];
    const auto whole = std::get<std::string>(zip::unpack(index, 99999));
    std::string got;
    const auto take = [&got](std::string_view piece) {
        got += piece;
        return true;
    };
    EXPECT_TRUE(zip::inflate(index.data, whole.size(), take));
    EXPECT_EQ(got, whole);
    EXPECT_FALSE(zip::inflate(index.data, whole.size() - 1, take)) << "more than it says";
    EXPECT_FALSE(zip::inflate(index.data, whole.size() + 1, take)) << "less than it says";
    EXPECT_FALSE(zip::inflate(std::string_view(index.data).substr(0, index.data.size() / 2), whole.size(), take)) << "cut off";

    // Forty blocks of 60,000 bytes that are stored as they are, each with its length and the opposite of it.
    std::string packed, expected;
    for (int block = 0; block < 40; ++block) {
        const std::string content(60'000, static_cast<char>('a' + block % 26));
        packed += std::string(1, block == 39 ? '\1' : '\0') + "\x60\xEA\x9F\x15" + content;
        expected += content;
    }
    got.clear();
    std::size_t pieces = 0, largest = 0;
    EXPECT_TRUE(zip::inflate(packed, expected.size(), [&](std::string_view piece) {
        ++pieces;
        largest = std::max(largest, piece.size());
        return take(piece);
    }));
    EXPECT_TRUE(got == expected);
    EXPECT_GT(pieces, 5u);
    EXPECT_LT(largest, 400'000u);
    EXPECT_EQ(zip::crc32(got.substr(1000), zip::crc32(got.substr(0, 1000))), zip::crc32(got)) << "the checksum goes on from piece to piece";

    pieces = 0;
    EXPECT_FALSE(zip::inflate(packed, expected.size(), [&pieces](std::string_view) { return ++pieces < 2; })) << "stopped";
    EXPECT_EQ(pieces, 2u);

    std::string hollow; // blocks that hold nothing
    for (int block = 0; block < 10'000; ++block)
        hollow += std::string("\0\0\0\xFF\xFF", 5);
    pieces = 0;
    EXPECT_FALSE(zip::inflate(hollow, 9, [&pieces](std::string_view) { return ++pieces < 3; })) << "stopped";
    EXPECT_EQ(pieces, 3u);
}

TEST(zip, refuses_archives_that_are_not_right) {
    for (const std::string name : {"../a", "a/../../b", "..", "/a", "\\a", "a\\..\\b", "C:\\a", "c:a", "", "a/.."})
        EXPECT_NE(reason(zip::read(zip::write({zip::pack(name, "x")}))).find("leads out"), std::string::npos) << name;
    for (const std::string name : {"..a", "a..", "a/...", ".a/b.."})
        EXPECT_EQ(reason(zip::read(zip::write({zip::pack(name, "x")}))), "") << name;
    EXPECT_NE(reason(zip::read(zip::write({zip::pack("a", "x"), zip::pack("a", "y")}))).find("twice"),
              std::string::npos);
    EXPECT_NE(reason(zip::read("")), "");
    EXPECT_NE(reason(zip::read(std::string(100000, 'x'))), "");

    auto locked = zip::pack("a", "x"), strange = locked, damaged = locked;
    locked.flags |= 1;
    strange.method = 12;
    damaged.data = "y";
    EXPECT_NE(reason(zip::unpack(locked, 9)).find("cannot read"), std::string::npos);
    EXPECT_NE(reason(zip::unpack(strange, 9)).find("cannot read"), std::string::npos);
    EXPECT_NE(reason(zip::unpack(damaged, 9)).find("damaged"), std::string::npos);

    // An index that says the same bytes belong to many entries would otherwise fill the memory.
    const std::string large(100000, 'x');
    auto bomb = zip::write({zip::pack("a", large), zip::pack("b", large)});
    const auto index = bomb.rfind("PK\1\2");
    bomb[index + 42] = bomb[index + 43] = bomb[index + 44] = '\0'; // "b" now starts where "a" does
    EXPECT_NE(reason(zip::read(bomb)), "");
}

// The memory checks of the CI run look on (A-FILE-1 K6).
TEST(zip, damaged_archives_never_do_harm) {
    std::mt19937 random(1);
    for (const auto *name : {"/v0.hackcad", "/rezipped.hackcad"}) {
        const auto good = bytes_of(std::string(HACKCAD_SAMPLES) + name);
        for (int i = 0; i < 5000; ++i) {
            auto bad = good;
            for (auto n = 1 + random() % 4; n > 0; --n)
                bad[random() % bad.size()] = static_cast<char>(random());
            if (i % 10 == 0)
                bad.resize(random() % bad.size());
            const auto read = zip::read(bad);
            if (const auto *list = std::get_if<Entries>(&read))
                for (const auto &entry : *list)
                    if (const auto content = zip::unpack(entry, 100000); std::holds_alternative<std::string>(content)) {
                        EXPECT_LE(std::get<std::string>(content).size(), 100000u);
                    }
        }
    }
}
