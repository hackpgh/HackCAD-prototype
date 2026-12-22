// Package signatures checked by CNG, the cryptography of Windows in bcrypt.dll (R-APP-019).
#include "package_signature.h"

#include <windows.h>

#include <bcrypt.h>

#include <array>
#include <cstring>
#include <optional>
#include <string>
#include <string_view>

namespace package_signature {

namespace {

constexpr ULONG NUMBER = 32;

/** An algorithm of CNG, closed at the end. */
struct Algorithm {
    BCRYPT_ALG_HANDLE handle = nullptr;
    explicit Algorithm(LPCWSTR name) {
        if (!BCRYPT_SUCCESS(BCryptOpenAlgorithmProvider(&handle, name, nullptr, 0)))
            handle = nullptr;
    }
    ~Algorithm() {
        if (handle)
            BCryptCloseAlgorithmProvider(handle, 0);
    }
    Algorithm(const Algorithm &) = delete;
    Algorithm &operator=(const Algorithm &) = delete;
};

/** A key of CNG, destroyed at the end. */
struct Key {
    BCRYPT_KEY_HANDLE handle = nullptr;
    Key() = default;
    ~Key() {
        if (handle)
            BCryptDestroyKey(handle);
    }
    Key(const Key &) = delete;
    Key &operator=(const Key &) = delete;
};

} // namespace

std::optional<bool> verify(std::string_view public_key, std::string_view message, std::string_view signature) {
    const auto point = point_of(public_key);
    auto raw = raw_of(signature);
    if (!point || !raw)
        return false;
    const Algorithm ecdsa(BCRYPT_ECDSA_P256_ALGORITHM), sha(BCRYPT_SHA256_ALGORITHM);
    if (!ecdsa.handle || !sha.handle)
        return std::nullopt;
    // The public key as CNG wants it: its header, then X and Y without the 0x04 in front.
    std::string blob(sizeof(BCRYPT_ECCKEY_BLOB), '\0');
    const BCRYPT_ECCKEY_BLOB header{.dwMagic = BCRYPT_ECDSA_PUBLIC_P256_MAGIC, .cbKey = NUMBER};
    std::memcpy(blob.data(), &header, sizeof header);
    blob += point->substr(1);
    Key key;
    if (!BCRYPT_SUCCESS(BCryptImportKeyPair(ecdsa.handle, nullptr, BCRYPT_ECCPUBLIC_BLOB, &key.handle,
                                            reinterpret_cast<PUCHAR>(blob.data()), static_cast<ULONG>(blob.size()), 0)))
        return false;
    std::string text(message);
    std::array<UCHAR, NUMBER> digest{};
    if (!BCRYPT_SUCCESS(BCryptHash(sha.handle, nullptr, 0, reinterpret_cast<PUCHAR>(text.data()), static_cast<ULONG>(text.size()),
                                   digest.data(), static_cast<ULONG>(digest.size()))))
        return std::nullopt;
    return BCRYPT_SUCCESS(BCryptVerifySignature(key.handle, nullptr, digest.data(), static_cast<ULONG>(digest.size()),
                                                reinterpret_cast<PUCHAR>(raw->data()), static_cast<ULONG>(raw->size()), 0));
}

} // namespace package_signature
