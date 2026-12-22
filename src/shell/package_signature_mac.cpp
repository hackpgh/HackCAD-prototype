// Package signatures checked by the Security framework of macOS (R-APP-019).
#include "cf_owned.h"
#include "package_signature.h"

#include <CoreFoundation/CoreFoundation.h>
#include <Security/Security.h>

#include <optional>
#include <string_view>

namespace package_signature {

namespace {

Owned<CFDataRef> data_of(std::string_view bytes) {
    return Owned<CFDataRef>(CFDataCreate(nullptr, reinterpret_cast<const UInt8 *>(bytes.data()), static_cast<CFIndex>(bytes.size())));
}

} // namespace

std::optional<bool> verify(std::string_view public_key, std::string_view message, std::string_view signature) {
    const auto point = point_of(public_key);
    if (!point)
        return false;
    Owned<CFMutableDictionaryRef> kind(CFDictionaryCreateMutable(nullptr, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks));
    CFDictionarySetValue(kind.object, kSecAttrKeyType, kSecAttrKeyTypeECSECPrimeRandom);
    CFDictionarySetValue(kind.object, kSecAttrKeyClass, kSecAttrKeyClassPublic);
    const auto pointData = data_of(*point);
    Owned<SecKeyRef> key(SecKeyCreateWithData(pointData.object, kind.object, nullptr));
    if (!key.object)
        return false;
    const auto messageData = data_of(message), signatureData = data_of(signature);
    return SecKeyVerifySignature(key.object, kSecKeyAlgorithmECDSASignatureMessageX962SHA256, messageData.object,
                                 signatureData.object, nullptr) == true;
}

} // namespace package_signature
