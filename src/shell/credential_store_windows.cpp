// The token in the Windows Credential Manager, as a generic credential of this user on this computer.
#include "credential_store.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <wincred.h>

#include <string>

namespace {

const wchar_t *const target = L"HackCAD tester reports";

class CredentialManagerStore : public CredentialStore {
public:
    bool isAvailable() override { return true; }

    bool hasToken() override {
        PCREDENTIALW found = nullptr;
        const bool has = CredReadW(target, CRED_TYPE_GENERIC, 0, &found);
        if (found) {
            SecureZeroMemory(found->CredentialBlob, found->CredentialBlobSize);
            CredFree(found);
        }
        return has;
    }

    std::optional<QString> token() override {
        PCREDENTIALW found = nullptr;
        if (!CredReadW(target, CRED_TYPE_GENERIC, 0, &found))
            return std::nullopt;
        auto text = QString::fromUtf8(reinterpret_cast<const char *>(found->CredentialBlob),
                                      static_cast<qsizetype>(found->CredentialBlobSize));
        SecureZeroMemory(found->CredentialBlob, found->CredentialBlobSize);
        CredFree(found);
        return text;
    }

    bool store(const QString &token) override {
        auto utf8 = token.toUtf8();
        CREDENTIALW credential{};
        credential.Type = CRED_TYPE_GENERIC;
        credential.TargetName = const_cast<wchar_t *>(target);
        credential.CredentialBlobSize = static_cast<DWORD>(utf8.size());
        credential.CredentialBlob = reinterpret_cast<LPBYTE>(utf8.data());
        credential.Persist = CRED_PERSIST_LOCAL_MACHINE; // this user on this computer, not roaming
        std::wstring user = L"GitHub token";
        credential.UserName = user.data();
        const bool stored = CredWriteW(&credential, 0);
        SecureZeroMemory(utf8.data(), static_cast<SIZE_T>(utf8.size()));
        return stored;
    }

    void remove() override { CredDeleteW(target, CRED_TYPE_GENERIC, 0); }
};

} // namespace

std::unique_ptr<CredentialStore> CredentialStore::system() { return std::make_unique<CredentialManagerStore>(); }
