#include "core/carving/base64.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace core::carving {
namespace {

constexpr std::string_view LETTERS = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

/** The number of every letter, -1 for what is none. */
constexpr std::array<int, 256> numbers() {
    std::array<int, 256> all{};
    all.fill(-1);
    for (std::size_t i = 0; i < LETTERS.size(); ++i)
        all[static_cast<unsigned char>(LETTERS[i])] = static_cast<int>(i);
    return all;
}

} // namespace

std::string to_base64(std::string_view bytes) {
    std::string text;
    text.reserve((bytes.size() + 2) / 3 * 4);
    for (std::size_t i = 0; i < bytes.size(); i += 3) {
        std::uint32_t three = 0;
        for (std::size_t k = 0; k < 3; ++k)
            three = three << 8 | (i + k < bytes.size() ? static_cast<unsigned char>(bytes[i + k]) : 0U);
        for (std::size_t k = 0; k < 4; ++k)
            text += i + k > bytes.size() ? '=' : LETTERS[three >> (18 - 6 * k) & 63];
    }
    return text;
}

std::optional<std::string> from_base64(std::string_view text) {
    static constexpr auto NUMBERS = numbers();
    if (text.size() % 4)
        return std::nullopt;
    const std::size_t padding = text.ends_with("==") ? 2 : text.ends_with('=') ? 1 : 0;
    std::string bytes;
    bytes.reserve(text.size() / 4 * 3);
    for (std::size_t i = 0; i < text.size(); i += 4) {
        const std::size_t letters = i + 4 == text.size() ? 4 - padding : 4;
        std::uint32_t three = 0;
        for (std::size_t k = 0; k < 4; ++k) {
            const int number = k < letters ? NUMBERS[static_cast<unsigned char>(text[i + k])] : 0;
            if (number < 0)
                return std::nullopt;
            three = three << 6 | static_cast<std::uint32_t>(number);
        }
        for (std::size_t k = 0; k + 1 < letters; ++k)
            bytes += static_cast<char>(static_cast<unsigned char>(three >> (16 - 8 * k) & 0xFF));
        if (three & ((1U << (8 * (4 - letters))) - 1))
            return std::nullopt; // the same bytes have one text only
    }
    return bytes;
}

} // namespace core::carving
