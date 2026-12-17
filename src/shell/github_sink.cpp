#include "github_sink.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSslConfiguration>
#include <QSslSocket>
#include <QTimeZone>
#include <QTimer>

#include <algorithm>
#include <utility>

namespace {

/** Overwrites a secret before its memory is given back. */
void wipe(QByteArray &secret) {
    std::fill(secret.begin(), secret.end(), '\0');
    secret.clear();
}

} // namespace

GitHubSink::GitHubSink(CredentialStore &store, Options options, QObject *parent)
    : FeedbackSink(parent), m_store(store), m_options(std::move(options)) {
    m_network.setRedirectPolicy(QNetworkRequest::ManualRedirectPolicy); // a redirect would take the token elsewhere
    m_network.setAutoDeleteReplies(true);
}

GitHubSink::~GitHubSink() {
    if (m_reply) {
        disconnect(m_reply, nullptr, this, nullptr); // no signal from an object that is going away
        m_reply->abort();
    }
    wipe(m_token);
}

QString GitHubSink::tlsBackend() {
    static const QString chosen = [] {
#if defined(Q_OS_MACOS)
        const QString wanted = QStringLiteral("securetransport");
#elif defined(Q_OS_WIN)
        const QString wanted = QStringLiteral("schannel");
#else
        const QString wanted = QStringLiteral("openssl");
#endif
        // Before anything else touches TLS, even QSslSocket::availableBackends(), which starts the default one; only the
        // first choice counts. Never "cert-only", which can't connect.
        QSslSocket::setActiveBackend(wanted);
        const auto active = QSslSocket::activeBackend();
        return active == wanted && QSslSocket::supportsSsl() ? active : QString();
    }();
    return chosen;
}

void GitHubSink::send(const report::Report &report) {
    if (isBusy())
        return;
    m_cancelled = false;
    m_phase = Phase::Label;
    const auto later = [this](SendResult::Kind kind) { // after this call, like every other answer
        QTimer::singleShot(0, this, [this, kind] { finish(SendResult::of(kind)); });
    };
    if (m_options.api.scheme() != QLatin1StringView("https"))
        return later(SendResult::Refused); // R-APP-013 C4: before any request
    if (tlsBackend().isEmpty())
        return later(SendResult::NoConnection);
    if (!report::isRepository(repositoryPath().toStdString()))
        return later(SendResult::NotFound);
    const auto token = m_store.token();
    if (!token || token->isEmpty())
        return later(SendResult::TokenRefused);
    m_token = token->toUtf8();
    const QJsonObject issue{{QStringLiteral("title"), QString::fromStdString(report.title)},
                            {QStringLiteral("body"), QString::fromStdString(report.body)},
                            {QStringLiteral("labels"), QJsonArray{QString::fromUtf8(report::label)}}};
    m_issue = QJsonDocument(issue).toJson(QJsonDocument::Compact);
    m_reply = request("GET", QStringLiteral("/labels/") + QString::fromUtf8(report::label));
}

void GitHubSink::check(const QString &token) {
    if (isBusy())
        return;
    m_cancelled = false;
    m_phase = Phase::Check;
    if (m_options.api.scheme() != QLatin1StringView("https") || tlsBackend().isEmpty() ||
        !report::isRepository(repositoryPath().toStdString())) {
        QTimer::singleShot(0, this, [this] { finishCheck(TokenCheck::Unreachable); });
        return;
    }
    m_token = token.toUtf8();
    m_reply = request("GET", {});
}

void GitHubSink::cancel() {
    if (!isBusy())
        return;
    m_cancelled = true;
    if (m_reply)
        m_reply->abort(); // answered() follows and sees m_cancelled
}

QString GitHubSink::repositoryPath() const { return m_options.repository ? m_options.repository() : QString(); }

/** A request to the repository: `path` follows /repos/owner/name. */
QNetworkReply *GitHubSink::request(const QByteArray &verb, const QString &path, const QByteArray &body) {
    auto url = m_options.api;
    url.setPath(url.path() + QStringLiteral("/repos/") + repositoryPath() + path);
    QNetworkRequest request(url);
    request.setRawHeader("Accept", "application/vnd.github+json");
    request.setRawHeader("X-GitHub-Api-Version", "2022-11-28");
    request.setRawHeader("User-Agent", "HackCAD");
    request.setRawHeader("Authorization", "Bearer " + m_token);
    request.setTransferTimeout(static_cast<int>(m_options.timeout.count()));
    request.setAttribute(QNetworkRequest::CacheLoadControlAttribute, QNetworkRequest::AlwaysNetwork);
    if (!m_options.extraAuthorities.isEmpty()) {
        auto tls = QSslConfiguration::defaultConfiguration();
        tls.addCaCertificates(m_options.extraAuthorities);
        request.setSslConfiguration(tls);
    }
    if (!body.isEmpty())
        request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    auto *reply = m_network.sendCustomRequest(request, verb, body);
    connect(reply, &QNetworkReply::finished, this, [this, reply] { answered(reply); });
    return reply;
}

bool GitHubSink::isWaiting(const QNetworkReply &reply, int status) const {
    return status == 429 || (status == 403 && (reply.rawHeader("x-ratelimit-remaining") == "0" || reply.hasRawHeader("retry-after")));
}

QDateTime GitHubSink::waitUntil(const QNetworkReply &reply) const {
    bool ok = false;
    const auto after = reply.rawHeader("retry-after").toLongLong(&ok);
    if (ok)
        return m_options.now().addSecs(after);
    const auto reset = reply.rawHeader("x-ratelimit-reset").toLongLong(&ok);
    if (ok)
        return QDateTime::fromSecsSinceEpoch(reset, QTimeZone::UTC);
    return m_options.now().addSecs(60);
}

void GitHubSink::answered(QNetworkReply *reply) {
    if (reply != m_reply)
        return;
    m_reply = nullptr;
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (m_phase == Phase::Check) {
        if (m_cancelled || status == 0 || status >= 500 || isWaiting(*reply, status))
            return finishCheck(TokenCheck::Unreachable);
        if (status == 401 || status == 403)
            return finishCheck(TokenCheck::Refused);
        return finishCheck(status == 200 ? TokenCheck::Accepted : TokenCheck::NotFound);
    }
    if (m_cancelled)
        return finish(SendResult::of(SendResult::Cancelled));
    if (status == 0)
        return finish(SendResult::of(SendResult::NoConnection)); // also a timeout, or a certificate that is not trusted
    SendResult failed;
    failed.status = status;
    if (isWaiting(*reply, status)) {
        failed.kind = SendResult::RateLimited;
        failed.waitUntil = waitUntil(*reply);
        return finish(failed);
    }
    if (status == 401)
        return finish(SendResult::of(SendResult::TokenRefused, status));

    switch (m_phase) {
    case Phase::Label:
        if (status == 404) { // the repository may lack the label; a missing repository shows at the issue
            m_phase = Phase::CreateLabel;
            const QJsonObject label{{QStringLiteral("name"), QString::fromUtf8(report::label)},
                                    {QStringLiteral("color"), QStringLiteral("d93f0b")},
                                    {QStringLiteral("description"), QStringLiteral("Sent from HackCAD by a tester")}};
            m_reply = request("POST", QStringLiteral("/labels"), QJsonDocument(label).toJson(QJsonDocument::Compact));
            return;
        }
        return postIssue(); // there, or it can't be known: the issue is created in any case (R-APP-013 C3)
    case Phase::CreateLabel:
        return postIssue(); // even if the label could not be made
    case Phase::Issue:
        break;
    case Phase::Idle:
    case Phase::Check:
        return;
    }

    if (status == 201) {
        const auto issue = QJsonDocument::fromJson(reply->readAll()).object();
        auto created = SendResult::of(SendResult::Created, status);
        created.number = issue.value(QStringLiteral("number")).toInt();
        created.address = QUrl(issue.value(QStringLiteral("html_url")).toString());
        if (created.number > 0)
            return finish(created);
        failed.kind = SendResult::ServerError;
    } else if (status == 403) {
        failed.kind = SendResult::TokenRefused;
    } else if (status == 404 || status == 410) {
        failed.kind = SendResult::NotFound;
    } else {
        failed.kind = SendResult::ServerError;
    }
    finish(failed);
}

void GitHubSink::postIssue() {
    m_phase = Phase::Issue;
    m_reply = request("POST", QStringLiteral("/issues"), m_issue);
}

void GitHubSink::finish(SendResult result) {
    m_phase = Phase::Idle;
    wipe(m_token);
    m_issue.clear();
    emit finished(result);
}

void GitHubSink::finishCheck(TokenCheck result) {
    m_phase = Phase::Idle;
    wipe(m_token);
    emit checked(result);
}
