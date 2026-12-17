/**
 * @file
 * SHA-256 as FIPS 180-4 defines it. Written here because no library that HackCAD has offers a hash of 128 bits or more.
 */
#include "core/eval/key.h"

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace eval {
namespace {

constexpr std::array<std::uint32_t, 64> ROUND = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};

using State = std::array<std::uint32_t, 8>;

/** Takes 64 bytes into the state. */
void take(State &state, const std::uint8_t *block) {
    std::array<std::uint32_t, 64> w{};
    for (std::size_t i = 0; i < 16; ++i)
        for (std::size_t j = 0; j < 4; ++j)
            w[i] = (w[i] << 8) | block[4 * i + j];
    for (std::size_t i = 16; i < 64; ++i) {
        const auto a = std::rotr(w[i - 15], 7) ^ std::rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
        const auto b = std::rotr(w[i - 2], 17) ^ std::rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + a + w[i - 7] + b;
    }
    auto [a, b, c, d, e, f, g, h] = state;
    for (std::size_t i = 0; i < 64; ++i) {
        const auto one = h + (std::rotr(e, 6) ^ std::rotr(e, 11) ^ std::rotr(e, 25)) + ((e & f) ^ (~e & g)) + ROUND[i] + w[i];
        const auto two = (std::rotr(a, 2) ^ std::rotr(a, 13) ^ std::rotr(a, 22)) + ((a & b) ^ (a & c) ^ (b & c));
        h = g, g = f, f = e, e = d + one;
        d = c, c = b, b = a, a = one + two;
    }
    const State add = {a, b, c, d, e, f, g, h};
    for (std::size_t i = 0; i < 8; ++i)
        state[i] += add[i];
}

/** Eight bytes, the lowest first, on every computer. */
void append(std::string &to, std::uint64_t number) {
    for (int i = 0; i < 8; ++i)
        to.push_back(static_cast<char>(static_cast<unsigned char>(number >> (8 * i))));
}

} // namespace

Key sha256(std::string_view bytes) {
    std::string padded(bytes);
    padded.push_back(static_cast<char>(0x80));
    padded.append((120 - padded.size() % 64) % 64, '\0');
    const auto bits = static_cast<std::uint64_t>(bytes.size()) * 8;
    for (int i = 7; i >= 0; --i)
        padded.push_back(static_cast<char>(static_cast<unsigned char>(bits >> (8 * i))));

    State state = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    for (std::size_t at = 0; at < padded.size(); at += 64) {
        std::array<std::uint8_t, 64> block{};
        for (std::size_t i = 0; i < 64; ++i)
            block[i] = static_cast<std::uint8_t>(padded[at + i]);
        take(state, block.data());
    }
    Key key;
    for (std::size_t i = 0; i < 32; ++i)
        key.bytes[i] = static_cast<std::uint8_t>(state[i / 4] >> (24 - 8 * (i % 4)));
    return key;
}

std::string text_of(const Key &key) {
    std::string text;
    for (const auto byte : key.bytes)
        for (const int digit : {byte >> 4, byte & 15})
            text.push_back("0123456789abcdef"[digit]);
    return text;
}

std::optional<Key> key_from(std::string_view text) {
    if (text.size() != 64)
        return std::nullopt;
    const auto digit = [](char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; };
    Key key;
    for (std::size_t i = 0; i < key.bytes.size(); ++i) {
        const int high = digit(text[2 * i]), low = digit(text[2 * i + 1]);
        if (high < 0 || low < 0)
            return std::nullopt;
        key.bytes[i] = static_cast<std::uint8_t>(high * 16 + low);
    }
    return key;
}

Hasher &Hasher::add(std::string_view text) {
    collected_.push_back('t');
    append(collected_, text.size());
    collected_.append(text);
    return *this;
}

Hasher &Hasher::add(double number) {
    collected_.push_back('n');
    append(collected_, std::bit_cast<std::uint64_t>(number == 0 ? 0.0 : number));
    return *this;
}

Hasher &Hasher::add(const Key &key) {
    collected_.push_back('k');
    for (const auto byte : key.bytes)
        collected_.push_back(static_cast<char>(byte));
    return *this;
}

Hasher &Hasher::add(std::uint64_t number) {
    collected_.push_back('i');
    append(collected_, number);
    return *this;
}

Key Hasher::key() const { return sha256(collected_); }

} // namespace eval
