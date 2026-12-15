// A credential store and a feedback sink in memory, for tests of tester reports; never the computer's own store or GitHub.
#pragma once

#include "credential_store.h"
#include "feedback_sink.h"

#include <QTimer>

#include <optional>
#include <vector>

/** A credential store in memory, which can be told to be missing. */
class FakeStore : public CredentialStore {
public:
    bool available = true;
    std::optional<QString> saved;
    int stores = 0; ///< How often store() was asked.

    bool isAvailable() override { return available; }
    bool hasToken() override { return available && saved.has_value(); }
    std::optional<QString> token() override { return available ? saved : std::nullopt; }
    bool store(const QString &token) override {
        ++stores;
        if (!available)
            return false;
        saved = token;
        return true;
    }
    void remove() override { saved.reset(); }
};

/** A sink that keeps what it is given and answers as told. */
class RecordingSink : public FeedbackSink {
public:
    std::vector<report::Report> reports;
    SendResult answer = [] {
        auto created = SendResult::of(SendResult::Created, 201);
        created.number = 1;
        return created;
    }();
    TokenCheck checkAnswer = TokenCheck::Accepted;

    void send(const report::Report &report) override {
        reports.push_back(report);
        QTimer::singleShot(0, this, [this] { emit finished(answer); });
    }
    void check(const QString &) override {
        QTimer::singleShot(0, this, [this] { emit checked(checkAnswer); });
    }
    void cancel() override {}
    bool isBusy() const override { return false; }
};
