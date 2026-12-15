// GitHub and the credential store stood in for, so that no test reaches the real GitHub or the real store (R-APP-013,
// R-APP-014). The server is tests/shell/fake_github.py on 127.0.0.1 with a certificate made for the test run.
#pragma once

#include "fake_reports.h"
#include "github_sink.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QSslCertificate>
#include <QTcpServer>
#include <QTemporaryDir>
#include <QtTest>

#include <optional>
#include <vector>

/** One request the server saw. */
struct SeenRequest {
    QString method, path;
    QJsonObject body;
    QString auth; ///< SHA-256 of the Authorization header, never the header.
};

/** The fake GitHub. skipReason() says why it could not start; the test then skips. */
class FakeGitHub {
public:
    FakeGitHub() {
        if (!m_dir.isValid()) {
            m_problem = QStringLiteral("no temporary folder");
            return;
        }
        const auto cert = path("cert.pem"), key = path("key.pem");
        QProcess openssl;
        // A certificate for this run only: 127.0.0.1, 2 days, trusted by the sink through Options::extraAuthorities.
        openssl.start(QStringLiteral(HACKCAD_OPENSSL),
                      {QStringLiteral("req"), QStringLiteral("-x509"), QStringLiteral("-newkey"), QStringLiteral("rsa:2048"),
                       QStringLiteral("-nodes"), QStringLiteral("-days"), QStringLiteral("2"), QStringLiteral("-subj"),
                       QStringLiteral("/CN=127.0.0.1"), QStringLiteral("-addext"),
                       QStringLiteral("subjectAltName=IP:127.0.0.1,DNS:localhost"), QStringLiteral("-addext"),
                       QStringLiteral("extendedKeyUsage=serverAuth"), QStringLiteral("-keyout"), key, QStringLiteral("-out"), cert});
        if (!openssl.waitForFinished(30000) || openssl.exitCode() != 0) {
            m_problem = QStringLiteral("openssl could not make a certificate: ") + QString::fromLocal8Bit(openssl.readAllStandardError());
            return;
        }
        QFile pem(cert);
        if (pem.open(QIODevice::ReadOnly))
            m_certificate = QSslCertificate(&pem, QSsl::Pem);
        setScenario(QJsonArray{});
        m_server.setProcessChannelMode(QProcess::SeparateChannels);
        m_server.start(QStringLiteral(HACKCAD_PYTHON),
                       {QStringLiteral(HACKCAD_FAKE_GITHUB), QStringLiteral("--cert"), cert, QStringLiteral("--key"), key,
                        QStringLiteral("--scenario"), path("scenario.json"), QStringLiteral("--log"), path("requests.jsonl")});
        if (!m_server.waitForStarted(10000)) {
            m_problem = QStringLiteral("Python did not start");
            return;
        }
        for (int i = 0; i < 100 && !m_server.canReadLine(); ++i)
            m_server.waitForReadyRead(100);
        const auto line = QString::fromUtf8(m_server.readLine()).trimmed();
        if (!line.startsWith(QLatin1StringView("PORT "))) {
            m_problem = QStringLiteral("the fake server did not start: ") + QString::fromLocal8Bit(m_server.readAllStandardError());
            return;
        }
        m_port = line.mid(5).toInt();
    }

    ~FakeGitHub() { stop(); }
    FakeGitHub(const FakeGitHub &) = delete;
    FakeGitHub &operator=(const FakeGitHub &) = delete;

    QString skipReason() const { return m_problem; }
    QUrl url() const { return QUrl(QStringLiteral("https://127.0.0.1:%1").arg(m_port)); }
    QSslCertificate certificate() const { return m_certificate; }

    /** The answers from now on: a list of routes as fake_github.py reads them. */
    void setScenario(const QJsonArray &routes) {
        QFile file(path("scenario.json"));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(QJsonDocument(QJsonObject{{QStringLiteral("routes"), routes}}).toJson());
    }

    /** Switches the server off. */
    void stop() {
        if (m_server.state() != QProcess::NotRunning) {
            m_server.kill();
            m_server.waitForFinished(5000);
        }
    }

    /** All requests so far. */
    QList<SeenRequest> requests() const {
        QList<SeenRequest> seen;
        QFile log(path("requests.jsonl"));
        if (!log.open(QIODevice::ReadOnly))
            return seen;
        while (!log.atEnd()) {
            const auto line = QJsonDocument::fromJson(log.readLine()).object();
            seen.append({line[QStringLiteral("method")].toString(), line[QStringLiteral("path")].toString(),
                         QJsonDocument::fromJson(line[QStringLiteral("body")].toString().toUtf8()).object(),
                         line[QStringLiteral("auth")].toString()});
        }
        return seen;
    }

    /** The requests that created an issue. */
    QList<SeenRequest> issueRequests() const {
        QList<SeenRequest> issues;
        for (const auto &request : requests()) {
            if (request.method == QLatin1StringView("POST") && request.path.endsWith(QLatin1StringView("/issues")))
                issues.append(request);
        }
        return issues;
    }

    /** Forgets the requests so far. */
    void clearRequests() { QFile::remove(path("requests.jsonl")); }

    /** Options of a sink for this server, with its certificate trusted. */
    GitHubSink::Options options(const QString &repository = QStringLiteral("hackpgh/HackCAD-prototype")) const {
        GitHubSink::Options options;
        options.api = url();
        options.repository = [repository] { return repository; };
        options.extraAuthorities = {m_certificate};
        return options;
    }

    /** A port where nothing listens. */
    static int closedPort() {
        QTcpServer server;
        server.listen(QHostAddress::LocalHost);
        const int port = server.serverPort();
        server.close();
        return port;
    }

    /** A route. */
    static QJsonObject route(const QString &method, const QString &path, int status, const QJsonObject &body = {},
                             const QJsonObject &headers = {}, double delay = 0) {
        return {{QStringLiteral("method"), method}, {QStringLiteral("path"), path},  {QStringLiteral("status"), status},
                {QStringLiteral("body"), body},     {QStringLiteral("headers"), headers}, {QStringLiteral("delay"), delay}};
    }

private:
    QString path(const char *name) const { return m_dir.filePath(QLatin1StringView(name)); }

    QString m_tls = GitHubSink::tlsBackend(); // chosen as the app does, before m_certificate starts the default one
    QTemporaryDir m_dir;
    QProcess m_server;
    QSslCertificate m_certificate;
    QString m_problem;
    int m_port = 0;
};

/** Skips the test when the fake server can't run here. */
#define REQUIRE_FAKE_GITHUB(server)                                                                                    \
    do {                                                                                                               \
        if (!(server).skipReason().isEmpty())                                                                          \
            QSKIP(qPrintable((server).skipReason()));                                                                  \
        if (GitHubSink::tlsBackend().isEmpty())                                                                        \
            QSKIP("Qt Network has no TLS on this computer");                                                           \
    } while (false)
