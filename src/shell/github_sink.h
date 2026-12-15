/**
 * @file
 * Problem reports as GitHub issues (A-RPT-1 P3, R-APP-013).
 */
#pragma once

#include "credential_store.h"
#include "feedback_sink.h"

#include <QByteArray>
#include <QDateTime>
#include <QList>
#include <QNetworkAccessManager>
#include <QSslCertificate>
#include <QUrl>

#include <chrono>
#include <functional>

class QNetworkReply;

/**
 * Sends a report as one issue labelled tester-report, creating the label first when the repository lacks it. HTTPS only,
 * with the system's certificate checks; gives up after the timeout and never tries again by itself.
 */
class GitHubSink : public FeedbackSink {
    Q_OBJECT
public:
    /** Where and how. The tests give their own server, clock and certificate. */
    struct Options {
        QUrl api = QUrl(QStringLiteral("https://api.github.com"));
        std::function<QString()> repository;                ///< owner/name, asked at each send.
        std::chrono::milliseconds timeout{15000};           ///< Without an answer for this long, there is no connection.
        QList<QSslCertificate> extraAuthorities;            ///< Trusted beside the system's; only tests have any.
        std::function<QDateTime()> now = [] { return QDateTime::currentDateTimeUtc(); }; ///< For Retry-After.
    };

    /** A sink that reads the token from the store at each send. The store must live longer. */
    GitHubSink(CredentialStore &store, Options options, QObject *parent = nullptr);
    ~GitHubSink() override;

    void send(const report::Report &report) override;
    void check(const QString &token) override;
    void cancel() override;
    bool isBusy() const override { return m_phase != Phase::Idle; }

    /** The TLS of this system that Qt Network uses; empty when there is none. */
    static QString tlsBackend();

private:
    enum class Phase { Idle, Label, CreateLabel, Issue, Check };

    QNetworkReply *request(const QByteArray &verb, const QString &path, const QByteArray &body = {});
    void answered(QNetworkReply *reply);
    void postIssue();
    void finish(SendResult result);
    void finishCheck(TokenCheck result);
    QString repositoryPath() const;
    bool isWaiting(const QNetworkReply &reply, int status) const;
    QDateTime waitUntil(const QNetworkReply &reply) const;

    CredentialStore &m_store;
    Options m_options;
    QNetworkAccessManager m_network;
    Phase m_phase = Phase::Idle;
    QNetworkReply *m_reply = nullptr;
    bool m_cancelled = false;
    QByteArray m_token;
    QByteArray m_issue; ///< The JSON of the issue to create.
};
