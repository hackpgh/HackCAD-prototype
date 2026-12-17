/**
 * @file
 * The key of a result in the cache: a hash over all that the result depends on (A-EVAL-1 K2).
 */
#pragma once

#include <array>
#include <compare>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace eval {

/** A SHA-256 value: two different inputs never have the same one in practice, so nothing compares the inputs. */
struct Key {
    std::array<std::uint8_t, 32> bytes{};
    friend auto operator<=>(const Key &, const Key &) = default;
};

/** As 64 hexadecimal digits. */
std::string text_of(const Key &key);

/** The key that text_of() gave; nothing when the text is not 64 hexadecimal digits in small letters. */
std::optional<Key> key_from(std::string_view text);

/** Collects what a result depends on. Each piece is told apart from the next, so "ab", "c" is not "a", "bc". */
class Hasher {
  public:
    Hasher &add(std::string_view text);
    Hasher &add(double number); ///< By its bits, so the smallest difference counts; -0 is 0.
    Hasher &add(const Key &key);
    Hasher &add(std::uint64_t number);

    Key key() const;

  private:
    std::string collected_;
};

/** The SHA-256 of some bytes. */
Key sha256(std::string_view bytes);

} // namespace eval
