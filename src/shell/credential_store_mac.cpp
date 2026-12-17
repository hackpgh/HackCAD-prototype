// The token in the macOS Keychain, as a generic password of this user.
#include "credential_store.h"

#include <CoreFoundation/CoreFoundation.h>
#include <Security/Security.h>

#include <memory>
#include <optional>

namespace {

constexpr auto service = "HackCAD tester reports";
constexpr auto account = "GitHub token";

/** A CoreFoundation object that is released at the end. */
template <typename T> struct Owned {
    T object = nullptr;
    ~Owned() {
        if (object)
            CFRelease(object);
    }
    Owned() = default;
    explicit Owned(T made) : object(made) {}
    Owned(const Owned &) = delete;
    Owned &operator=(const Owned &) = delete;
    Owned(Owned &&other) noexcept : object(other.object) { other.object = nullptr; }
    Owned &operator=(Owned &&) = delete;
};

Owned<CFStringRef> cfString(const char *text) { return Owned<CFStringRef>(CFStringCreateWithCString(nullptr, text, kCFStringEncodingUTF8)); }

/** A query for our item, to which more can be added. */
Owned<CFMutableDictionaryRef> query() {
    Owned<CFMutableDictionaryRef> found(
        CFDictionaryCreateMutable(nullptr, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks));
    const auto name = cfString(service), who = cfString(account);
    CFDictionarySetValue(found.object, kSecClass, kSecClassGenericPassword);
    CFDictionarySetValue(found.object, kSecAttrService, name.object);
    CFDictionarySetValue(found.object, kSecAttrAccount, who.object);
    return found;
}

class KeychainStore : public CredentialStore {
public:
    bool isAvailable() override { return true; }

    bool hasToken() override {
        auto ask = query();
        CFDictionarySetValue(ask.object, kSecReturnAttributes, kCFBooleanTrue); // not the data: no question to the member
        CFDictionarySetValue(ask.object, kSecMatchLimit, kSecMatchLimitOne);
        Owned<CFTypeRef> attributes;
        return SecItemCopyMatching(ask.object, &attributes.object) == errSecSuccess;
    }

    std::optional<QString> token() override {
        auto ask = query();
        CFDictionarySetValue(ask.object, kSecReturnData, kCFBooleanTrue);
        CFDictionarySetValue(ask.object, kSecMatchLimit, kSecMatchLimitOne);
        Owned<CFTypeRef> data;
        if (SecItemCopyMatching(ask.object, &data.object) != errSecSuccess || !data.object ||
            CFGetTypeID(data.object) != CFDataGetTypeID())
            return std::nullopt;
        const auto bytes = static_cast<CFDataRef>(data.object);
        return QString::fromUtf8(reinterpret_cast<const char *>(CFDataGetBytePtr(bytes)), CFDataGetLength(bytes));
    }

    bool store(const QString &token) override {
        remove();
        auto utf8 = token.toUtf8();
        Owned<CFDataRef> data(CFDataCreate(nullptr, reinterpret_cast<const UInt8 *>(utf8.constData()), utf8.size()));
        utf8.fill('\0'); // the copy in memory is wiped once the Keychain has its own
        auto item = query();
        CFDictionarySetValue(item.object, kSecValueData, data.object);
        CFDictionarySetValue(item.object, kSecAttrAccessible, kSecAttrAccessibleWhenUnlocked); // not copied to other Macs
        return SecItemAdd(item.object, nullptr) == errSecSuccess;
    }

    void remove() override {
        auto item = query();
        SecItemDelete(item.object);
    }
};

} // namespace

std::unique_ptr<CredentialStore> CredentialStore::system() { return std::make_unique<KeychainStore>(); }
