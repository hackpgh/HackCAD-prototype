// GitHub and the credential store stood in for, so that no test reaches the real GitHub or the real store (R-APP-013,
// R-APP-014). The server is tests/shell/fake_github.py on 127.0.0.1 with a certificate made for the test run.
#pragma once

#include "fake_reports.h"
#include "github_sink.h"

#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QSslCertificate>
#include <QTcpServer>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <chrono>
#include <memory>
#include <optional>
#include <vector>

/** One request the server saw. */
struct SeenRequest {
    QString method, path;
    QJsonObject body;
    QString auth; ///< SHA-256 of the Authorization header, never the header.
    QJsonObject headers; ///< The other headers, by their names in small letters.
};

/**
 * The fake GitHub. A test class starts it once (the first test that needs it) and shares it, so that a slow start is
 * paid once. verdict() says whether it runs; problem() says why not, with what is needed to find the cause on a
 * computer nobody can look at: the programs, the time waited, the state and exit code of the server, what it wrote,
 * the processes of earlier servers and whether Python alone starts and listens.
 */
class FakeGitHub {
public:
    enum class Verdict {
        Ready, ///< Listening.
        Skip,  ///< A tool was missing when the build was configured: the test cannot run here.
        Fail,  ///< The tools are there and the server did not start: the test fails, never skips.
    };

    /** How to start it. The defaults are the ones the tests use; the others prove the problem message. */
    struct Start {
        QStringList extra;                         ///< More arguments for fake_github.py.
        std::chrono::milliseconds wait{30000};     ///< How long to wait for "PORT n".
        std::chrono::milliseconds report{10000};   ///< When the server prints where it is stuck.
    };

    FakeGitHub() : FakeGitHub(Start{}) {}
    explicit FakeGitHub(const Start &how) {
        if constexpr (!HACKCAD_HAVE_OPENSSL) {
            m_verdict = Verdict::Skip;
            m_problem = QStringLiteral("no openssl program was found when the build was configured");
            return;
        }
        if (!m_dir.isValid()) {
            fail(QStringLiteral("no temporary folder: ") + m_dir.errorString());
            return;
        }
        const auto cert = path("cert.pem"), key = path("key.pem");
        QElapsedTimer clock;
        clock.start();
        QProcess openssl;
        // A certificate for this run only: 127.0.0.1, 2 days, trusted by the sink through Options::extraAuthorities.
        openssl.start(QStringLiteral(HACKCAD_OPENSSL),
                      {QStringLiteral("req"), QStringLiteral("-x509"), QStringLiteral("-newkey"), QStringLiteral("rsa:2048"),
                       QStringLiteral("-nodes"), QStringLiteral("-days"), QStringLiteral("2"), QStringLiteral("-subj"),
                       QStringLiteral("/CN=127.0.0.1"), QStringLiteral("-addext"),
                       QStringLiteral("subjectAltName=IP:127.0.0.1,DNS:localhost"), QStringLiteral("-addext"),
                       QStringLiteral("extendedKeyUsage=serverAuth"), QStringLiteral("-keyout"), key, QStringLiteral("-out"), cert});
        const bool made = openssl.waitForFinished(30000) && openssl.exitStatus() == QProcess::NormalExit && openssl.exitCode() == 0;
        m_opensslTime = clock.elapsed();
        if (!made) {
            fail(QStringLiteral("openssl could not make a certificate in %1 ms: %2, %3, exit code %4, %5\n  stderr: %6")
                            .arg(m_opensslTime)
                            .arg(QStringLiteral(HACKCAD_OPENSSL), stateName(openssl.state()))
                            .arg(openssl.exitCode())
                            .arg(openssl.errorString(), QString::fromLocal8Bit(openssl.readAllStandardError()).trimmed()));
            return;
        }
        QFile pem(cert);
        if (pem.open(QIODevice::ReadOnly))
            m_certificate = QSslCertificate(&pem, QSsl::Pem);
        setScenario(QJsonArray{});
        m_arguments = QStringList{QStringLiteral("-I"), QStringLiteral("-u"), QStringLiteral(HACKCAD_FAKE_GITHUB),
                                  QStringLiteral("--cert"), cert, QStringLiteral("--key"), key,
                                  QStringLiteral("--scenario"), path("scenario.json"), QStringLiteral("--log"),
                                  path("requests.jsonl"), QStringLiteral("--report-after"),
                                  QString::number(double(how.report.count()) / 1000.0)} +
                      how.extra;
        m_server.setProcessChannelMode(QProcess::SeparateChannels);
        m_server.setStandardInputFile(QProcess::nullDevice());
        clock.restart();
        m_server.start(QStringLiteral(HACKCAD_PYTHON), m_arguments);
        if (!m_server.waitForStarted(10000)) {
            fail(QStringLiteral("Python did not start"), clock.elapsed());
            return;
        }
        // Until the line comes, the server ends, or the time is up; waitForReadyRead may come back early.
        while (!m_server.canReadLine() && m_server.state() == QProcess::Running && clock.elapsed() < how.wait.count())
            m_server.waitForReadyRead(int(std::min<qint64>(200, how.wait.count() - clock.elapsed())));
        const auto line = m_server.canReadLine() ? QString::fromUtf8(m_server.readLine()).trimmed() : QString();
        if (!line.startsWith(QLatin1StringView("PORT "))) {
            fail(QStringLiteral("the fake server did not say its port"), clock.elapsed(), line);
            return;
        }
        m_port = line.mid(5).toInt();
        m_verdict = Verdict::Ready;
        qInfo("fake GitHub server ready in %lld ms on port %d (certificate %lld ms; %s; %s)", clock.elapsed(), m_port,
              m_opensslTime, HACKCAD_PYTHON, HACKCAD_OPENSSL);
    }

    ~FakeGitHub() { stop(); }
    FakeGitHub(const FakeGitHub &) = delete;
    FakeGitHub &operator=(const FakeGitHub &) = delete;

    Verdict verdict() const { return m_verdict; }
    QString problem() const { return m_problem; }

    /** Ready for the next test: no requests seen, and the empty scenario (every request 404). */
    void reset() {
        QFile::remove(path("gate"));
        QFile::remove(path("gate.answered"));
        clearRequests();
        setScenario(QJsonArray{});
    }
    QUrl url() const { return QUrl(QStringLiteral("https://127.0.0.1:%1").arg(m_port)); }
    QSslCertificate certificate() const { return m_certificate; }

    /** The answers from now on: a list of routes as fake_github.py reads them. */
    void setScenario(const QJsonArray &routes) {
        QFile file(path("scenario.json"));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(QJsonDocument(QJsonObject{{QStringLiteral("routes"), routes}}).toJson());
    }

    /** Switches the server off; it is not started again. */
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
                         line[QStringLiteral("auth")].toString(), line[QStringLiteral("headers")].toObject()});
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

    /** A route that answers with 201 only after openGate(), however long that takes. */
    QJsonObject gated() const {
        auto gated = route(QStringLiteral("*"), QStringLiteral("*"), 201, {{QStringLiteral("number"), 9}});
        gated[QStringLiteral("gate")] = path("gate");
        return gated;
    }
    /** Lets the gated routes answer. */
    void openGate() {
        QFile gate(path("gate"));
        QVERIFY(gate.open(QIODevice::WriteOnly));
    }
    /** How many requests the gated routes have answered, also when nobody waited any more. */
    int gatedAnswers() const {
        QFile answered(path("gate.answered"));
        return answered.open(QIODevice::ReadOnly) ? int(answered.readAll().count('\n')) : 0;
    }

    /** A route that closes the connection without an answer, as a GitHub out of reach. */
    static QJsonObject dropped() {
        return {{QStringLiteral("method"), QStringLiteral("*")}, {QStringLiteral("path"), QStringLiteral("*")},
                {QStringLiteral("drop"), true}};
    }

private:
    QString path(const char *name) const { return m_dir.filePath(QLatin1StringView(name)); }

    static QString stateName(QProcess::ProcessState state) {
        switch (state) {
        case QProcess::NotRunning:
            return QStringLiteral("not running");
        case QProcess::Starting:
            return QStringLiteral("starting");
        case QProcess::Running:
            return QStringLiteral("still running");
        }
        return {};
    }

    static QString indented(const QString &text) {
        const auto trimmed = text.trimmed();
        return trimmed.isEmpty() ? QStringLiteral("nothing") : QStringLiteral("\n    ") + QString(trimmed).replace(QLatin1Char('\n'), QStringLiteral("\n    "));
    }

    /** Runs a program and returns what it wrote, with its exit code and the time it took. */
    static QString run(const QString &program, const QStringList &arguments, int wait = 15000) {
        QElapsedTimer clock;
        clock.start();
        QProcess process;
        process.setProcessChannelMode(QProcess::MergedChannels);
        process.setStandardInputFile(QProcess::nullDevice());
        process.start(program, arguments);
        const bool finished = process.waitForFinished(wait);
        if (!finished) {
            process.kill();
            process.waitForFinished(5000);
        }
        return QStringLiteral("%1 in %2 ms, exit code %3: %4")
            .arg(finished ? QStringLiteral("finished") : QStringLiteral("killed after waiting"))
            .arg(clock.elapsed())
            .arg(process.exitCode())
            .arg(QString::fromLocal8Bit(process.readAll()).trimmed());
    }

    /** Fails the start with everything that can tell why, and stops what is left of the server. */
    void fail(const QString &what, qint64 waited = -1, const QString &firstLine = {}) {
        m_verdict = Verdict::Fail;
        QStringList lines{what};
        if (waited < 0) {
            m_problem = what;
            return;
        }
        const auto state = m_server.state();
        lines << QStringLiteral("waited %1 ms for it, after %2 ms for the certificate").arg(waited).arg(m_opensslTime)
              << QStringLiteral("command: %1 %2").arg(QStringLiteral(HACKCAD_PYTHON), m_arguments.join(QLatin1Char(' ')));
#ifdef Q_OS_UNIX
        // Servers of earlier tests still there, or this one asleep (S) or busy (R), and for how long.
        QStringList processes;
        const auto table = run(QStringLiteral("ps"), {QStringLiteral("-axo"), QStringLiteral("pid,ppid,stat,etime,pcpu,command")});
        for (const auto &row : table.split(QLatin1Char('\n')))
            if (row.contains(QLatin1StringView("fake_github.py")))
                processes << row.trimmed();
        lines << QStringLiteral("fake servers running (ps pid,ppid,stat,etime,pcpu,command): ") +
                     (processes.isEmpty() ? QStringLiteral("none") : QStringLiteral("\n    ") + processes.join(QStringLiteral("\n    ")));
#endif
        if (state != QProcess::NotRunning) {
            m_server.kill(); // its output so far is read while it ends
            m_server.waitForFinished(5000);
        }
        lines << QStringLiteral("server: %1 when given up, exit code %2 (%3), %4")
                     .arg(stateName(state))
                     .arg(m_server.exitCode())
                     .arg(m_server.exitStatus() == QProcess::NormalExit ? QStringLiteral("normal exit") : QStringLiteral("crashed or killed"),
                          m_server.errorString())
              << QStringLiteral("stdout: ") + indented(firstLine + QString::fromUtf8(m_server.readAllStandardOutput()))
              << QStringLiteral("stderr: ") + indented(QString::fromLocal8Bit(m_server.readAllStandardError()));
        // Whether Python alone starts, has ssl, and may listen on 127.0.0.1.
        lines << QStringLiteral("python alone: ") +
                     run(QStringLiteral(HACKCAD_PYTHON),
                         {QStringLiteral("-I"), QStringLiteral("-c"),
                          QStringLiteral("import socket, ssl, sys; s = socket.socket(); s.bind(('127.0.0.1', 0)); s.listen(); "
                                         "print(sys.version.split()[0], ssl.OPENSSL_VERSION, 'listens on', s.getsockname()[1])")});
        m_problem = lines.join(QStringLiteral("\n  "));
    }

    QString m_tls = GitHubSink::tlsBackend(); // chosen as the app does, before m_certificate starts the default one
    QTemporaryDir m_dir;
    QProcess m_server;
    QSslCertificate m_certificate;
    QStringList m_arguments;
    Verdict m_verdict = Verdict::Fail;
    QString m_problem;
    qint64 m_opensslTime = 0;
    int m_port = 0;
};

/** Skips the test only when a tool was missing at configure time; fails it when the server or TLS is not there. */
#define REQUIRE_FAKE_GITHUB(server)                                                                                    \
    do {                                                                                                               \
        if ((server).verdict() == FakeGitHub::Verdict::Skip)                                                           \
            QSKIP(qPrintable((server).problem()));                                                                     \
        if ((server).verdict() != FakeGitHub::Verdict::Ready)                                                          \
            QFAIL(qPrintable((server).problem()));                                                                     \
        if (GitHubSink::tlsBackend().isEmpty())                                                                        \
            QFAIL("Qt Network has no TLS on this computer");                                                           \
        (server).reset();                                                                                              \
    } while (false)
