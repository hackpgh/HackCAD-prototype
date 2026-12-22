// Taking apart the bytes of P-256 keys and signatures; the checks themselves are the system's (package_signature_*.cpp).
#include "package_signature.h"

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

namespace package_signature {

namespace {

/** SubjectPublicKeyInfo of an EC key on prime256v1, up to its point: what every P-256 public key starts with. */
constexpr unsigned char P256_PREFIX[] = {0x30, 0x59, 0x30, 0x13, 0x06, 0x07, 0x2a, 0x86, 0x48, 0xce, 0x3d, 0x02, 0x01,
                                         0x06, 0x08, 0x2a, 0x86, 0x48, 0xce, 0x3d, 0x03, 0x01, 0x07, 0x03, 0x42, 0x00};
constexpr std::size_t POINT = 65;
constexpr std::size_t NUMBER = 32;

/** One INTEGER of a DER signature at `at`, as 32 bytes; moves `at` past it. */
std::optional<std::string> number(std::string_view der, std::size_t &at) {
    if (at + 2 > der.size() || der[at] != 0x02)
        return std::nullopt;
    const auto length = static_cast<unsigned char>(der[at + 1]);
    if (length == 0 || length > NUMBER + 1 || at + 2 + length > der.size())
        return std::nullopt;
    auto bytes = der.substr(at + 2, length);
    at += 2 + length;
    while (bytes.size() > NUMBER && bytes.front() == '\0')
        bytes.remove_prefix(1);
    if (bytes.size() > NUMBER)
        return std::nullopt;
    return std::string(NUMBER - bytes.size(), '\0') + std::string(bytes);
}

} // namespace

std::optional<std::string> point_of(std::string_view public_key) {
    const std::string_view prefix(reinterpret_cast<const char *>(P256_PREFIX), sizeof P256_PREFIX);
    if (public_key.size() != prefix.size() + POINT || !public_key.starts_with(prefix) || public_key[prefix.size()] != 0x04)
        return std::nullopt;
    return std::string(public_key.substr(prefix.size()));
}

std::optional<std::string> raw_of(std::string_view signature) {
    if (signature.size() < 8 || signature[0] != 0x30 || static_cast<unsigned char>(signature[1]) != signature.size() - 2)
        return std::nullopt;
    std::size_t at = 2;
    const auto r = number(signature, at);
    const auto s = number(signature, at);
    if (!r || !s || at != signature.size())
        return std::nullopt;
    return *r + *s;
}

} // namespace package_signature
