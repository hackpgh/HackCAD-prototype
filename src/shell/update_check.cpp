#include "update_check.h"

#include "github_sink.h"
#include "settings.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSslConfiguration>
#include <QSysInfo>
#include <QVersionNumber>

#include <utility>

UpdateCheck::UpdateCheck(Settings &settings, Options options, QObject *parent)
    : QObject(parent), m_settings(settings), m_options(std::move(options)) {
    m_network.setRedirectPolicy(QNetworkRequest::NoLessSafeRedirectPolicy);
    m_network.setAutoDeleteReplies(true);
}

UpdateCheck::~UpdateCheck() {
    if (m_reply) {
        disconnect(m_reply, nullptr, this, nullptr);
        m_reply->abort();
    }
}

QString UpdateCheck::systemType() {
#if defined(Q_OS_MACOS)
    const auto system = QStringLiteral("macos");
#elif defined(Q_OS_WIN)
    const auto system = QStringLiteral("windows");
#elif defined(Q_OS_LINUX)
    const auto system = QStringLiteral("linux");
#else
    const auto system = QSysInfo::productType();
#endif
    const auto cpu = QSysInfo::buildCpuArchitecture();
    return system + QLatin1Char('-') + (cpu == QLatin1StringView("x86_64") ? QStringLiteral("x64") : cpu);
}

bool UpdateCheck::isNewer(const QString &tag, const QString &version) {
    const auto offered = QVersionNumber::fromString(tag.startsWith(QLatin1Char('v')) ? tag.mid(1) : tag);
    const auto running = QVersionNumber::fromString(version);
    return !offered.isNull() && QVersionNumber::compare(offered, running) > 0;
}

bool UpdateCheck::start() {
    if (!m_settings.checksUpdates() || m_reply || m_options.api.scheme() != QLatin1StringView("https") ||
        GitHubSink::tlsBackend().isEmpty())
        return false;
    auto url = m_options.api;
    url.setPath(url.path() + QStringLiteral("/repos/") + m_options.repository + QStringLiteral("/releases/latest"));
    QNetworkRequest request(url);
    // Only these: the version and the kind of system, in the one header that every request has. The language would
    // say more about the member, so it is the same for everybody.
    request.setRawHeader("User-Agent", QStringLiteral("HackCAD/%1 (%2)").arg(m_options.version, m_options.system).toUtf8());
    request.setRawHeader("Accept", "application/vnd.github+json");
    request.setRawHeader("Accept-Language", "en");
    request.setTransferTimeout(static_cast<int>(m_options.timeout.count()));
    request.setAttribute(QNetworkRequest::CacheSaveControlAttribute, false);
    request.setAttribute(QNetworkRequest::CookieSaveControlAttribute, QNetworkRequest::Manual);
    request.setAttribute(QNetworkRequest::CookieLoadControlAttribute, QNetworkRequest::Manual);
    if (!m_options.extraAuthorities.isEmpty()) {
        auto tls = QSslConfiguration::defaultConfiguration();
        tls.addCaCertificates(m_options.extraAuthorities);
        request.setSslConfiguration(tls);
    }
    m_reply = m_network.get(request);
    connect(m_reply, &QNetworkReply::finished, this, [this, reply = m_reply] { answered(reply); });
    return true;
}

void UpdateCheck::answered(QNetworkReply *reply) {
    if (reply != m_reply)
        return;
    m_reply = nullptr;
    if (reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() == 200) {
        const auto release = QJsonDocument::fromJson(reply->readAll()).object();
        const auto tag = release.value(QStringLiteral("tag_name")).toString();
        const QUrl page(release.value(QStringLiteral("html_url")).toString());
        if (isNewer(tag, m_options.version))
            m_settings.setNewerVersion(tag.startsWith(QLatin1Char('v')) ? tag.mid(1) : tag,
                                       page.scheme() == QLatin1StringView("https") ? page : QUrl());
    }
    emit finished();
}
