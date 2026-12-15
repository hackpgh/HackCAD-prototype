/**
 * @file
 * Where a tester's GitHub token is kept: the system's credential store, and nowhere else (R-APP-014 C1, C2).
 */
#pragma once

#include <QString>

#include <memory>
#include <optional>

/**
 * The token for problem reports, in the Keychain, the Credential Manager or the Secret Service. Reading it may make the
 * system ask the member, so the app asks hasToken() at start and reads it only to send or to check it.
 */
class CredentialStore {
public:
    virtual ~CredentialStore() = default;

    /** Whether this computer has a store that can be used now. Without one no token can be saved. */
    virtual bool isAvailable() = 0;
    /** Whether a token is saved, without reading it. */
    virtual bool hasToken() = 0;
    /** The token; nothing when none is saved or the store can't be used. */
    virtual std::optional<QString> token() = 0;
    /** Saves the token in place of any other; false when that failed, and then nothing is saved. */
    virtual bool store(const QString &token) = 0;
    /** Forgets the token. */
    virtual void remove() = 0;

    /** The store of this system. */
    static std::unique_ptr<CredentialStore> system();
};
