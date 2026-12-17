// The token in the Secret Service, through libsecret, which is opened at run time and never linked (LGPL; see
// docs/dependencies.md). Without libsecret, or without a running secret service, there is no store.
#include "credential_store.h"

#include <dlfcn.h>

#include <cstddef>
#include <cstring>
#include <memory>
#include <optional>

namespace {

// The parts of libsecret and GLib that are used, as their headers declare them.
struct GError {
    unsigned domain;
    int code;
    char *message;
};
enum SecretSchemaAttributeType { SECRET_SCHEMA_ATTRIBUTE_STRING = 0 };
struct SecretSchemaAttribute {
    const char *name;
    SecretSchemaAttributeType type;
};
struct SecretSchema {
    const char *name;
    int flags;
    SecretSchemaAttribute attributes[32];
    int reserved;
    void *reserved1, *reserved2, *reserved3, *reserved4, *reserved5, *reserved6, *reserved7;
};
using Store = int (*)(const SecretSchema *, const char *collection, const char *label, const char *password, void *cancellable,
                      GError **, ...);
using Lookup = char *(*)(const SecretSchema *, void *cancellable, GError **, ...);
using Clear = int (*)(const SecretSchema *, void *cancellable, GError **, ...);
using Free = void (*)(char *);
using ErrorFree = void (*)(GError *);

const SecretSchema schema{"org.hackpgh.HackCAD.TesterReports", 0, {{"purpose", SECRET_SCHEMA_ATTRIBUTE_STRING}, {nullptr, {}}},
                          0, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr};
constexpr auto purpose = "tester reports";

class SecretServiceStore : public CredentialStore {
public:
    SecretServiceStore() {
        m_library = dlopen("libsecret-1.so.0", RTLD_NOW | RTLD_LOCAL);
        m_glib = dlopen("libglib-2.0.so.0", RTLD_NOW | RTLD_LOCAL);
        if (!m_library || !m_glib)
            return;
        m_store = reinterpret_cast<Store>(dlsym(m_library, "secret_password_store_sync"));
        m_lookup = reinterpret_cast<Lookup>(dlsym(m_library, "secret_password_lookup_sync"));
        m_clear = reinterpret_cast<Clear>(dlsym(m_library, "secret_password_clear_sync"));
        m_free = reinterpret_cast<Free>(dlsym(m_library, "secret_password_free"));
        m_errorFree = reinterpret_cast<ErrorFree>(dlsym(m_glib, "g_error_free"));
    }
    ~SecretServiceStore() override {
        if (m_library)
            dlclose(m_library);
        if (m_glib)
            dlclose(m_glib);
    }
    SecretServiceStore(const SecretServiceStore &) = delete;
    SecretServiceStore &operator=(const SecretServiceStore &) = delete;

    bool isAvailable() override {
        if (!m_store || !m_lookup || !m_clear || !m_free || !m_errorFree)
            return false;
        GError *error = nullptr; // a lookup that finds nothing is fine; one that can't reach the service is not
        if (char *found = m_lookup(&schema, nullptr, &error, "purpose", purpose, nullptr))
            wipe(found);
        return !failed(error);
    }

    bool hasToken() override { return token().has_value(); } // the Secret Service asks nobody for an unlocked item

    std::optional<QString> token() override {
        if (!m_lookup)
            return std::nullopt;
        GError *error = nullptr;
        char *found = m_lookup(&schema, nullptr, &error, "purpose", purpose, nullptr);
        if (failed(error) || !found)
            return std::nullopt;
        auto text = QString::fromUtf8(found);
        wipe(found);
        return text;
    }

    bool store(const QString &token) override {
        if (!isAvailable())
            return false;
        auto utf8 = token.toUtf8();
        GError *error = nullptr;
        const bool stored = m_store(&schema, nullptr, "HackCAD tester reports", utf8.constData(), nullptr, &error, "purpose", purpose,
                                    nullptr) &&
                            !failed(error);
        std::memset(utf8.data(), 0, static_cast<std::size_t>(utf8.size()));
        return stored;
    }

    void remove() override {
        if (!m_clear)
            return;
        GError *error = nullptr;
        m_clear(&schema, nullptr, &error, "purpose", purpose, nullptr);
        failed(error);
    }

private:
    bool failed(GError *error) {
        if (!error)
            return false;
        m_errorFree(error);
        return true;
    }
    void wipe(char *secret) {
        std::memset(secret, 0, std::strlen(secret));
        m_free(secret);
    }

    void *m_library = nullptr, *m_glib = nullptr;
    Store m_store = nullptr;
    Lookup m_lookup = nullptr;
    Clear m_clear = nullptr;
    Free m_free = nullptr;
    ErrorFree m_errorFree = nullptr;
};

} // namespace

std::unique_ptr<CredentialStore> CredentialStore::system() { return std::make_unique<SecretServiceStore>(); }
