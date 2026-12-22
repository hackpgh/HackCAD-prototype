/**
 * @file
 * Checks the signature of a library or update package with the system's own cryptography (R-APP-019): ECDSA on the
 * curve P-256 with SHA-256, as `openssl dgst -sha256 -sign` makes it. macOS checks it with its Security framework,
 * Windows with CNG (bcrypt.dll), Linux with the OpenSSL that Qt uses there, opened with dlopen. HackCAD has no
 * cryptography of its own: this file only takes the bytes apart that the systems want in different forms.
 *
 * No Qt: the tests of the core use it too.
 */
#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace package_signature {

/**
 * Whether `signature` (DER, as OpenSSL writes it) was made over `message` with the private half of `public_key`
 * (SubjectPublicKeyInfo DER of a P-256 key). Nothing when this computer cannot check signatures at all.
 */
std::optional<bool> verify(std::string_view public_key, std::string_view message, std::string_view signature);

/** The point of a P-256 public key, 0x04 then X and Y (65 bytes); nothing for any other key. */
std::optional<std::string> point_of(std::string_view public_key);

/** A DER signature as its two numbers of 32 bytes each, r then s; nothing when it is no such signature. */
std::optional<std::string> raw_of(std::string_view signature);

} // namespace package_signature
