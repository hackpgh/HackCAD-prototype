// Sending a report to GitHub (R-APP-013), against tests/shell/fake_github.py; never the real GitHub.
#include "fake_github.h"
#include "tester_reports.h"

#include <QElapsedTimer>
#include <QSignalSpy>
#include <QTimeZone>
#include <QtTest>

namespace {

using Qt::StringLiterals::operator""_s;

/** The report of R-APP-012.TC-1. */
report::Report firstReport() {
    const report::Details details{"0.1.0", "214", "macOS 15.2, arm64", "Apple M2", "Metal 3", "Model"};
    return *report::build({"Fillet crashes", "It crashed when I added a fillet."}, details).report;
}

/** Sends and waits for the answer. */
SendResult sendTo(GitHubSink &sink, const report::Report &report = firstReport(), int wait = 20000) {
    QSignalSpy finished(&sink, &FeedbackSink::finished);
    sink.send(report);
    if (!finished.wait(wait))
        return SendResult::of(SendResult::Cancelled, -1);
    return finished.first().first().value<SendResult>();
}

const auto issuePath = u"/repos/hackpgh/HackCAD-prototype/issues"_s;
const auto labelPath = u"/repos/hackpgh/HackCAD-prototype/labels/tester-report"_s;
const auto labelsPath = u"/repos/hackpgh/HackCAD-prototype/labels"_s;

QJsonObject created57() {
    return {{u"number"_s, 57}, {u"html_url"_s, u"https://github.com/hackpgh/HackCAD-prototype/issues/57"_s}};
}

} // namespace


class GitHubSinkTest : public QObject {
    Q_OBJECT
private slots:
    void cleanupTestCase() { m_github.reset(); }

    // R-APP-013.TC-1
    void createsOneIssueWithTheLabel() {
        auto &server = github();
        REQUIRE_FAKE_GITHUB(server);
        FakeStore store;
        store.saved = u"ghp_TEST"_s;
        GitHubSink sink(store, server.options());
        const auto report = firstReport();
        for (const int labelStatus : {404, 403}) {
            server.clearRequests();
            server.setScenario({FakeGitHub::route(u"GET"_s, labelPath, labelStatus),
                                FakeGitHub::route(u"POST"_s, labelsPath, 201, {{u"name"_s, u"tester-report"_s}}),
                                FakeGitHub::route(u"POST"_s, issuePath, 201, created57())});
            const auto result = sendTo(sink, report);
            QCOMPARE(result.kind, SendResult::Created);
            QCOMPARE(result.number, 57);
            QCOMPARE(result.address, QUrl(u"https://github.com/hackpgh/HackCAD-prototype/issues/57"_s));
            const auto issues = server.issueRequests();
            QCOMPARE(issues.size(), 1);
            QCOMPARE(issues[0].path, issuePath);
            QCOMPARE(issues[0].body[u"title"_s].toString().toStdString(), report.title);
            QCOMPARE(issues[0].body[u"body"_s].toString().toStdString(), report.body);
            QCOMPARE(issues[0].body[u"labels"_s].toArray(), QJsonArray{u"tester-report"_s});
            bool madeLabel = false;
            for (const auto &request : server.requests())
                madeLabel |= request.method == u"POST"_s && request.path == labelsPath;
            QCOMPARE(madeLabel, labelStatus == 404); // R-APP-013.C3
        }
    }

    // R-APP-013.TC-1, with the recording sink in place of the GitHub one: the same report through the same call.
    void anotherSinkGetsTheSameReport() {
        Settings settings;
        FakeStore store;
        store.saved = u"ghp_TEST"_s;
        RecordingSink sink;
        TesterReports reports(settings, store, sink);
        reports.setDetails([] { return report::Details{"0.1.0", "214", "macOS 15.2, arm64", "Apple M2", "Metal 3", "Model"}; });
        reports.setDraft(u"Fillet crashes"_s, u"It crashed when I added a fillet."_s);
        QSignalSpy sent(&reports, &TesterReports::sent);
        reports.send();
        QVERIFY(sent.wait());
        QCOMPARE(sink.reports.size(), std::size_t(1));
        QCOMPARE(sink.reports[0].title, firstReport().title);
        QCOMPARE(sink.reports[0].body, firstReport().body);
    }

    // R-APP-013.TC-2
    void goesToTheConfiguredRepository() {
        auto &server = github();
        REQUIRE_FAKE_GITHUB(server);
        FakeStore store;
        store.saved = u"ghp_TEST"_s;
        server.setScenario({FakeGitHub::route(u"POST"_s, u"/repos/example/tools/issues"_s, 201, created57()),
                            FakeGitHub::route(u"*"_s, u"*"_s, 200)});
        GitHubSink sink(store, server.options(u"example/tools"_s));
        QCOMPARE(sendTo(sink).kind, SendResult::Created);
        const auto issues = server.issueRequests();
        QCOMPARE(issues.size(), 1);
        QCOMPARE(issues[0].path, u"/repos/example/tools/issues"_s);
    }

    // R-APP-013.TC-3: each failure is one of the five, and nothing is sent twice.
    void failures_data() {
        QTest::addColumn<int>("status");
        QTest::addColumn<int>("expected");
        QTest::newRow("401") << 401 << int(SendResult::TokenRefused);
        QTest::newRow("403") << 403 << int(SendResult::TokenRefused);
        QTest::newRow("404") << 404 << int(SendResult::NotFound);
        QTest::newRow("503") << 503 << int(SendResult::ServerError);
    }
    void failures() {
        QFETCH(int, status);
        QFETCH(int, expected);
        auto &server = github();
        REQUIRE_FAKE_GITHUB(server);
        FakeStore store;
        store.saved = u"ghp_TEST"_s;
        server.setScenario({FakeGitHub::route(u"*"_s, u"*"_s, status, {{u"message"_s, u"no"_s}})});
        GitHubSink sink(store, server.options());
        const auto result = sendTo(sink);
        QCOMPARE(int(result.kind), expected);
        QVERIFY(server.issueRequests().size() <= 1);
    }

    // R-APP-013.TC-3: 429 with a reset time, on a simulated clock; and 403 when the rate limit is used up.
    void waitsUntilTheResetTime() {
        auto &server = github();
        REQUIRE_FAKE_GITHUB(server);
        FakeStore store;
        store.saved = u"ghp_TEST"_s;
        const QDateTime reset(QDate(2026, 12, 14), QTime(15, 10), QTimeZone::UTC);
        auto options = server.options();
        options.now = [] { return QDateTime(QDate(2026, 12, 14), QTime(15, 0), QTimeZone::UTC); };
        GitHubSink sink(store, options);
        const QJsonObject limited{{u"x-ratelimit-remaining"_s, u"0"_s},
                                  {u"x-ratelimit-reset"_s, QString::number(reset.toSecsSinceEpoch())}};
        for (const int status : {429, 403}) {
            server.clearRequests();
            server.setScenario({FakeGitHub::route(u"*"_s, u"*"_s, status, {}, limited)});
            const auto result = sendTo(sink);
            QCOMPARE(result.kind, SendResult::RateLimited);
            QCOMPARE(result.waitUntil, reset);
            QCOMPARE(server.requests().size(), 1); // stopped at once, and not tried again
        }
        server.setScenario({FakeGitHub::route(u"*"_s, u"*"_s, 429, {}, {{u"retry-after"_s, u"90"_s}})});
        QCOMPARE(sendTo(sink).waitUntil, QDateTime(QDate(2026, 12, 14), QTime(15, 1, 30), QTimeZone::UTC));
    }

    // R-APP-013.TC-3: a server that never answers. The sink gives up after its timeout, 15 s unless told otherwise;
    // here 1 s, so that the test does not take 15 s.
    void givesUpOnASilentServer() {
        QCOMPARE(GitHubSink::Options().timeout, std::chrono::milliseconds(15000));
        auto &server = github();
        REQUIRE_FAKE_GITHUB(server);
        FakeStore store;
        store.saved = u"ghp_TEST"_s;
        server.setScenario({FakeGitHub::route(u"*"_s, u"*"_s, 200, {}, {}, 30)});
        auto options = server.options();
        options.timeout = std::chrono::milliseconds(1000);
        GitHubSink sink(store, options);
        QElapsedTimer clock;
        clock.start();
        QCOMPARE(sendTo(sink).kind, SendResult::NoConnection);
        QVERIFY2(clock.elapsed() >= 900 && clock.elapsed() < 10000, qPrintable(QString::number(clock.elapsed())));
        QCOMPARE(server.issueRequests().size(), 0);
    }

    // R-APP-013.TC-3: a closed port, an untrusted certificate and an http:// address.
    void noConnectionAndNoPlainHttp() {
        auto &server = github();
        REQUIRE_FAKE_GITHUB(server);
        FakeStore store;
        store.saved = u"ghp_TEST"_s;
        server.setScenario({FakeGitHub::route(u"*"_s, u"*"_s, 201, created57())});

        auto closed = server.options();
        closed.api = QUrl(u"https://127.0.0.1:%1"_s.arg(FakeGitHub::closedPort()));
        GitHubSink toClosed(store, closed);
        QCOMPARE(sendTo(toClosed).kind, SendResult::NoConnection);

        auto untrusted = server.options();
        untrusted.extraAuthorities.clear(); // the system does not know the test's certificate
        GitHubSink toUntrusted(store, untrusted);
        QCOMPARE(sendTo(toUntrusted).kind, SendResult::NoConnection);
        QCOMPARE(server.requests().size(), 0); // nothing got through the handshake

        auto plain = server.options();
        plain.api.setScheme(u"http"_s);
        GitHubSink toPlain(store, plain);
        QCOMPARE(sendTo(toPlain).kind, SendResult::Refused);
        QCOMPARE(server.requests().size(), 0);
    }

    // R-APP-013.C6: the tester stops it.
    void stopsWhenCancelled() {
        auto &server = github();
        REQUIRE_FAKE_GITHUB(server);
        FakeStore store;
        store.saved = u"ghp_TEST"_s;
        server.setScenario({FakeGitHub::route(u"*"_s, u"*"_s, 201, created57(), {}, 5)});
        GitHubSink sink(store, server.options());
        QSignalSpy finished(&sink, &FeedbackSink::finished);
        sink.send(firstReport());
        QVERIFY(sink.isBusy());
        QTest::qWait(300);
        sink.cancel();
        QTRY_COMPARE_WITH_TIMEOUT(finished.size(), 1, 2000);
        QCOMPARE(finished.first().first().value<SendResult>().kind, SendResult::Cancelled);
        QVERIFY(!sink.isBusy());
    }

    // R-APP-014.C4: the token is checked against the repository before it is kept.
    void checksAToken() {
        auto &server = github();
        REQUIRE_FAKE_GITHUB(server);
        FakeStore store;
        GitHubSink sink(store, server.options());
        const auto check = [&](int status) {
            server.setScenario({FakeGitHub::route(u"GET"_s, u"/repos/hackpgh/HackCAD-prototype"_s, status)});
            QSignalSpy checked(&sink, &FeedbackSink::checked);
            sink.check(u"ghp_TEST"_s);
            return checked.wait(20000) ? checked.first().first().value<TokenCheck>() : TokenCheck::Unreachable;
        };
        QCOMPARE(check(200), TokenCheck::Accepted);
        QCOMPARE(check(401), TokenCheck::Refused);
        QCOMPARE(check(404), TokenCheck::NotFound);
        QCOMPARE(check(503), TokenCheck::Unreachable);
        QVERIFY(!store.saved); // checking stores nothing
    }

    // The fake server itself (#151): where the tools are, a start that fails is a failure that says why, never a skip.
    void aServerThatEndsSaysWhy() {
        FakeGitHub::Start how;
        how.extra = {u"--fail-for-test"_s, u"ended on purpose"_s};
        FakeGitHub broken(how);
        if (broken.verdict() == FakeGitHub::Verdict::Skip)
            QSKIP(qPrintable(broken.problem()));
        QCOMPARE(broken.verdict(), FakeGitHub::Verdict::Fail);
        const auto problem = broken.problem();
        qInfo().noquote() << "the message, as a failing test shows it:" << problem;
        for (const auto &part : {u"did not say its port"_s, u"waited "_s, QStringLiteral(HACKCAD_PYTHON), u"not running"_s,
                                 u"exit code 3"_s, u"ended on purpose"_s, u"python alone: finished"_s, u"listens on"_s})
            QVERIFY2(problem.contains(part), qPrintable(part + u" is not in: "_s + problem));
    }
    void aServerThatHangsSaysWhere() {
        FakeGitHub::Start how;
        how.extra = {u"--hang-for-test"_s};
        how.wait = std::chrono::milliseconds(4000);
        how.report = std::chrono::milliseconds(1000);
        QElapsedTimer clock;
        clock.start();
        FakeGitHub hung(how);
        if (hung.verdict() == FakeGitHub::Verdict::Skip)
            QSKIP(qPrintable(hung.problem()));
        QCOMPARE(hung.verdict(), FakeGitHub::Verdict::Fail);
        const auto problem = hung.problem();
        qInfo().noquote() << "the message, as a failing test shows it:" << problem;
        for (const auto &part : {u"still running when given up"_s, u"imported http.server and ssl"_s, u"Timeout"_s, u"in main"_s})
            QVERIFY2(problem.contains(part), qPrintable(part + u" is not in: "_s + problem));
#ifdef Q_OS_UNIX
        QVERIFY2(problem.contains(u"--hang-for-test"_s), qPrintable(problem)); // the process table names it
#endif
        QVERIFY2(clock.elapsed() < 30000, qPrintable(QString::number(clock.elapsed())));
    }

private:
    /** The fake GitHub of this class, started by the first test that needs it (fake_github.h). */
    FakeGitHub &github() {
        if (!m_github)
            m_github = std::make_unique<FakeGitHub>();
        return *m_github;
    }
    std::unique_ptr<FakeGitHub> m_github;
};

QTEST_MAIN(GitHubSinkTest)
#include "github_sink_test.moc"
