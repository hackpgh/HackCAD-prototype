// Package signatures checked by OpenSSL's libcrypto, which Qt uses for HTTPS on Linux (R-APP-019). Opened with dlopen,
// as libsecret is: nothing is linked at build time, and without libcrypto no package can be checked, so none is installed.
#include "package_signature.h"

#include <dlfcn.h>

#include <cstddef>
#include <optional>
#include <string_view>

namespace package_signature {

namespace {

using PublicKey = void *(*)(void **, const unsigned char **, long);
using FreeKey = void (*)(void *);
using NewContext = void *(*)();
using FreeContext = void (*)(void *);
using Digest = const void *(*)();
using VerifyInit = int (*)(void *, void **, const void *, void *, void *);
using Verify = int (*)(void *, const unsigned char *, std::size_t, const unsigned char *, std::size_t);

/** The functions of libcrypto that a check needs, found once. */
struct Crypto {
    PublicKey publicKey = nullptr;
    FreeKey freeKey = nullptr;
    NewContext newContext = nullptr;
    FreeContext freeContext = nullptr;
    Digest sha256 = nullptr;
    VerifyInit verifyInit = nullptr;
    Verify verify = nullptr;

    Crypto() {
        void *library = dlopen("libcrypto.so.3", RTLD_NOW | RTLD_LOCAL);
        if (!library)
            return;
        publicKey = reinterpret_cast<PublicKey>(dlsym(library, "d2i_PUBKEY"));
        freeKey = reinterpret_cast<FreeKey>(dlsym(library, "EVP_PKEY_free"));
        newContext = reinterpret_cast<NewContext>(dlsym(library, "EVP_MD_CTX_new"));
        freeContext = reinterpret_cast<FreeContext>(dlsym(library, "EVP_MD_CTX_free"));
        sha256 = reinterpret_cast<Digest>(dlsym(library, "EVP_sha256"));
        verifyInit = reinterpret_cast<VerifyInit>(dlsym(library, "EVP_DigestVerifyInit"));
        verify = reinterpret_cast<Verify>(dlsym(library, "EVP_DigestVerify"));
    }
    bool complete() const { return publicKey && freeKey && newContext && freeContext && sha256 && verifyInit && verify; }
};

} // namespace

std::optional<bool> verify(std::string_view public_key, std::string_view message, std::string_view signature) {
    static const Crypto crypto; // stays open while the program runs
    if (!crypto.complete())
        return std::nullopt;
    if (!point_of(public_key)) // a P-256 key and nothing else
        return false;
    const auto *bytes = reinterpret_cast<const unsigned char *>(public_key.data());
    void *key = crypto.publicKey(nullptr, &bytes, static_cast<long>(public_key.size()));
    if (!key)
        return false;
    void *context = crypto.newContext();
    bool valid = false;
    if (context && crypto.verifyInit(context, nullptr, crypto.sha256(), nullptr, key) == 1)
        valid = crypto.verify(context, reinterpret_cast<const unsigned char *>(signature.data()), signature.size(),
                              reinterpret_cast<const unsigned char *>(message.data()), message.size()) == 1;
    if (context)
        crypto.freeContext(context);
    crypto.freeKey(key);
    return valid;
}

} // namespace package_signature
