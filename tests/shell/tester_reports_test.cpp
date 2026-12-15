// Help ▸ Report a problem, the report form (DLG-HELP-01) and the Tester reports page (DLG-HELP-02): R-APP-013.TC-4 and
// R-APP-014.TC-1 to TC-3. Against tests/shell/fake_github.py and a credential store in memory; never the real ones.
#include "fake_github.h"
#include "report_dialog.h"
#include "start_window.h"
#include "tester_reports.h"
#include "tester_reports_page.h"
#include "viewport.h"

#include <QAction>
#include <QDirIterator>
#include <QElapsedTimer>
#include <QLabel>
#include <QLineEdit>
#include <QMenuBar>
#include <QMutex>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTextEdit>
#include <QtTest>

#include <algorithm>
#include <chrono>
#include <functional>

namespace {

using Qt::StringLiterals::operator""_s;

/** Everything Qt was told to log during the test. */
QStringList logged;
QMutex loggedLock;
QtMessageHandler before = nullptr;

void keep(QtMsgType type, const QMessageLogContext &context, const QString &message) {
    {
        QMutexLocker locked(&loggedLock);
        logged.append(message);
    }
    before(type, context, message);
}

/** Files under `folder` changed since `since` that contain `secret`. */
QStringList filesWith(const QString &folder, const QByteArray &secret, const QDateTime &since) {
    QStringList found;
    if (folder.isEmpty())
        return found;
    for (QDirIterator at(folder, QDir::Files | QDir::Hidden, QDirIterator::Subdirectories); at.hasNext();) {
        const auto info = at.nextFileInfo();
        if (info.lastModified() < since || info.size() > 50 * 1024 * 1024)
            continue;
        QFile file(info.filePath());
        if (file.open(QIODevice::ReadOnly) && file.readAll().contains(secret))
            found << info.filePath();
    }
    return found;
}

template <typename T> T *part(QWidget &in, const char *name) {
    auto *found = in.findChild<T *>(QLatin1StringView(name));
    if (!found)
        qWarning() << "no" << name;
    return found;
}

/** Whether Help ▸ Report a problem is offered, as when the Help menu is opened. */
bool offersReports(StartWindow &window) {
    auto *action = window.findChild<QAction *>(u"helpReport"_s);
    return action && action->isVisible();
}

const auto createdRoutes = [] {
    return QJsonArray{FakeGitHub::route(u"POST"_s, u"/repos/hackpgh/HackCAD-prototype/issues"_s, 201,
                                        {{u"number"_s, 7}, {u"html_url"_s, u"https://github.com/hackpgh/HackCAD-prototype/issues/7"_s}}),
                      FakeGitHub::route(u"*"_s, u"*"_s, 200, {{u"name"_s, u"HackCAD-prototype"_s}})};
};

/** How long a busy computer may take for what has no limit of its own, in milliseconds. */
constexpr int LONG = 60000;

/** The app with a report typed in, ready to be sent. */
struct SendingForm {
    SendingForm(FeedbackSink &sink, CredentialStore &store) : reports(settings, store, sink), window(project, settings) {
        if (!project.create(u"print3d"_s))
            return;
        window.useTesterReports(reports);
        window.resize(1280, 720);
        window.show();
        window.reportProblem();
        form = window.reportDialog();
        title = part<QLineEdit>(*form, "DLG-HELP-01.E1");
        QTest::keyClicks(title, u"Fillet crashes"_s);
    }
    Project project;
    Settings settings;
    TesterReports reports;
    StartWindow window;
    ReportDialog *form = nullptr; ///< Null when there is no project.
    QLineEdit *title = nullptr;
};

/**
 * Sends the report, orbits the view while there is no answer yet, and cancels. Says what held the window; empty when
 * nothing did. `asked` says whether the request has arrived. The click, the longest time without a turn and Cancel
 * may take 500 ms each; a busy computer holds up one round, hardly all of five, so the best round counts.
 */
QString whatHolds(SendingForm &in, const std::function<bool()> &asked, int *rounds = nullptr) {
    constexpr qint64 LIMIT = 500;
    qint64 click = LIMIT, gap = LIMIT, cancel = LIMIT;
    auto *send = part<QPushButton>(*in.form, "DLG-HELP-01.E4");
    for (int round = 1; round <= 5 && std::max({click, gap, cancel}) >= LIMIT; ++round) {
        if (rounds)
            *rounds = round;
        QElapsedTimer clock;
        clock.start();
        send->click();
        const auto clicked = clock.restart();
        if (!in.reports.isSending())
            return u"sending was over when the click came back"_s;

        auto &view = in.window.viewport();
        const auto camera = view.camera();
        int turns = 0;
        qint64 longest = 0;
        QTimer orbit;
        QObject::connect(&orbit, &QTimer::timeout, &view, [&] {
            longest = std::max(longest, clock.restart());
            auto turned = view.camera();
            turned.orbit({}, 1, 0);
            view.setCamera(turned);
            ++turns;
        });
        orbit.start(20);
        const bool turned = QTest::qWaitFor([&] { return !in.reports.isSending() || (turns >= 10 && asked()); }, LONG);
        orbit.stop();
        if (!in.reports.isSending())
            return u"sending was over after %1 turns of the view, before there was an answer"_s.arg(turns);
        if (!turned || view.camera() == camera)
            return u"the view turned %1 times, and the request %2"_s.arg(turns).arg(asked() ? u"arrived"_s : u"did not arrive"_s);

        clock.restart();
        part<QPushButton>(*in.form, "DLG-HELP-01.E5")->click();
        if (!QTest::qWaitFor([&] { return !in.reports.isSending() && send->isEnabled(); }, LONG))
            return u"Cancel did not bring the form back"_s;
        const auto cancelled = clock.elapsed();
        qInfo("sending, round %d: the click took %lld ms, the longest time without a turn %lld ms, Cancel %lld ms", round, clicked,
              longest, cancelled);
        click = std::min(click, clicked);
        gap = std::min(gap, longest);
        cancel = std::min(cancel, cancelled);
    }
    if (click >= LIMIT)
        return u"the click on Send report took %1 ms or more in every round"_s.arg(LIMIT);
    if (gap >= LIMIT)
        return u"the window stood still for %1 ms or more in every round"_s.arg(LIMIT);
    if (cancel >= LIMIT)
        return u"Cancel took %1 ms or more in every round"_s.arg(LIMIT);
    return {};
}

} // namespace

class TesterReportsTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() {
        QStandardPaths::setTestModeEnabled(true); // the data folders of tests, not the member's
        before = qInstallMessageHandler(keep);
    }
    void cleanupTestCase() {
        m_github.reset();
        qInstallMessageHandler(before);
    }

    // R-APP-014.TC-1
    void theTokenIsWrittenNowhere() {
        auto &server = github();
        REQUIRE_FAKE_GITHUB(server);
        const auto since = QDateTime::currentDateTime().addSecs(-2);
        const QByteArray canary = "CANARY";
        const auto token = u"ghp_CANARY123"_s;
        const auto data = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        QDir(data).removeRecursively(); // an empty application data folder
        QVERIFY(QDir().mkpath(data));
        logged.clear();
        FakeStore store;
        {
            Project project;
            Settings settings(data + u"/settings.ini"_s);
            server.setScenario(createdRoutes());
            GitHubSink sink(store, server.options());
            TesterReports reports(settings, store, sink);
            StartWindow window(project, settings);
            window.useTesterReports(reports);
            TesterReportsPage page(reports);
            part<QLineEdit>(page, "DLG-HELP-02.E3")->setText(token);
            part<QPushButton>(page, "DLG-HELP-02.E4")->click();
            QTRY_COMPARE_WITH_TIMEOUT(reports.tokenState(), TesterReports::TokenState::Saved, 20000);
            QCOMPARE(store.saved, std::optional<QString>(token));
            QVERIFY(part<QLineEdit>(page, "DLG-HELP-02.E3")->text().isEmpty()); // never shown again

            window.reportProblem();
            auto *form = window.reportDialog();
            QVERIFY(form);
            QTest::keyClicks(part<QLineEdit>(*form, "DLG-HELP-01.E1"), u"Fillet crashes"_s);
            QTest::keyClicks(part<QPlainTextEdit>(*form, "DLG-HELP-01.E2"), u"It crashed."_s);
            QVERIFY(!part<QTextEdit>(*form, "DLG-HELP-01.E3")->toPlainText().contains(QLatin1StringView(canary)));
            QSignalSpy sent(&reports, &TesterReports::sent);
            part<QPushButton>(*form, "DLG-HELP-01.E4")->click();
            QVERIFY(sent.wait(20000));
            QCOMPARE(sent.last().first().value<SendResult>().kind, SendResult::Created);

            server.setScenario({FakeGitHub::route(u"*"_s, u"*"_s, 401, {{u"message"_s, u"Bad credentials"_s}})});
            QTest::keyClicks(part<QLineEdit>(*form, "DLG-HELP-01.E1"), u"Again"_s);
            part<QPushButton>(*form, "DLG-HELP-01.E4")->click();
            QVERIFY(sent.wait(20000));
            QCOMPARE(sent.last().first().value<SendResult>().kind, SendResult::TokenRefused);
            QVERIFY(!part<QLabel>(*form, "reportMessageText")->text().contains(QLatin1StringView(canary)));
            form->reject();
        } // the app closes

        for (const auto location : {QStandardPaths::AppDataLocation, QStandardPaths::AppConfigLocation,
                                    QStandardPaths::AppLocalDataLocation, QStandardPaths::CacheLocation,
                                    QStandardPaths::GenericConfigLocation, QStandardPaths::StateLocation}) {
            const auto found = filesWith(QStandardPaths::writableLocation(location), canary, since);
            QVERIFY2(found.isEmpty(), qPrintable(found.join(u", "_s)));
        }
        const auto inTemp = filesWith(QDir::tempPath(), canary, since);
        QVERIFY2(inTemp.isEmpty(), qPrintable(inTemp.join(u", "_s)));
        {
            QMutexLocker locked(&loggedLock);
            for (const auto &message : std::as_const(logged))
                QVERIFY2(!message.contains(QLatin1StringView(canary)), "the token was logged");
        }
        for (const auto &request : server.requests()) // only a hash of the header reached the server's log
            QVERIFY(!request.auth.contains(QLatin1StringView(canary)));

        // Then the store is gone, and the token is entered again.
        store.available = false;
        store.saved.reset();
        const int stores = store.stores;
        Settings settings;
        GitHubSink sink(store, server.options());
        TesterReports reports(settings, store, sink);
        TesterReportsPage page(reports);
        part<QLineEdit>(page, "DLG-HELP-02.E3")->setText(token);
        part<QPushButton>(page, "DLG-HELP-02.E4")->click();
        QCOMPARE(reports.tokenState(), TesterReports::TokenState::NoStore);
        QCOMPARE(store.stores, stores);
        QVERIFY(!store.saved);
        QCOMPARE(part<QLabel>(page, "reportTokenState")->text(), u"This computer has no safe place for the token, so reports are off"_s);
        QVERIFY(!reports.isOn());
    }

    // R-APP-014.TC-2
    void theMenuFollowsTheToken() {
        auto &server = github();
        REQUIRE_FAKE_GITHUB(server);
        Project project;
        Settings settings;
        FakeStore store;
        GitHubSink sink(store, server.options());
        TesterReports reports(settings, store, sink);
        StartWindow window(project, settings);
        window.useTesterReports(reports);
        TesterReportsPage page(reports);
        QList<bool> seen;
        const auto save = [&](const QString &token) {
            part<QLineEdit>(page, "DLG-HELP-02.E3")->setText(token);
            part<QPushButton>(page, "DLG-HELP-02.E4")->click();
            QTRY_VERIFY_WITH_TIMEOUT(reports.tokenState() != TesterReports::TokenState::Checking, 20000);
        };
        seen << offersReports(window);

        server.setScenario({FakeGitHub::route(u"*"_s, u"*"_s, 401)});
        save(u"ghp_REFUSED"_s);
        QCOMPARE(reports.tokenState(), TesterReports::TokenState::Refused);
        QCOMPARE(part<QLabel>(page, "reportTokenState")->text(), u"GitHub didn't accept this token"_s);
        seen << offersReports(window);

        server.setScenario({FakeGitHub::route(u"*"_s, u"*"_s, 200)});
        save(u"ghp_GOOD"_s);
        seen << offersReports(window);

        part<QPushButton>(page, "DLG-HELP-02.E5")->click();
        seen << offersReports(window);

        server.setScenario({FakeGitHub::dropped()}); // GitHub out of reach
        save(u"ghp_OFFLINE"_s);
        QCOMPARE(reports.tokenState(), TesterReports::TokenState::Offline);
        QCOMPARE(part<QLabel>(page, "reportTokenState")->text(), u"Can't check the token now. Save it anyway?"_s);
        part<QPushButton>(page, "reportTokenDontSave")->click();
        seen << offersReports(window);
        QVERIFY(!store.saved);
        save(u"ghp_OFFLINE"_s);
        part<QPushButton>(page, "reportTokenSaveAnyway")->click();
        seen << offersReports(window);
        QCOMPARE(store.saved, std::optional<QString>(u"ghp_OFFLINE"_s));

        QCOMPARE(seen, (QList<bool>{false, false, true, false, false, true}));
    }

    // R-APP-014.TC-3
    void theTextStaysAfterAFailure() {
        auto &server = github();
        REQUIRE_FAKE_GITHUB(server);
        server.setScenario({FakeGitHub::route(u"*"_s, u"*"_s, 503, {{u"message"_s, u"Unavailable"_s}})});
        Project project;
        Settings settings;
        FakeStore store;
        store.saved = u"ghp_TEST"_s;
        GitHubSink sink(store, server.options());
        TesterReports reports(settings, store, sink);
        StartWindow window(project, settings);
        window.useTesterReports(reports);
        window.reportProblem();
        auto *form = window.reportDialog();
        QVERIFY(form);
        auto *title = part<QLineEdit>(*form, "DLG-HELP-01.E1");
        auto *notes = part<QPlainTextEdit>(*form, "DLG-HELP-01.E2");
        auto *preview = part<QTextEdit>(*form, "DLG-HELP-01.E3");
        QTest::keyClicks(title, u"Fillet crashes"_s);
        QTest::keyClicks(notes, u"It crashed when I added a"_s);
        QTest::keyClicks(notes, u" fillet"_s);
        QVERIFY(preview->toPlainText().contains(u"added a fillet"_s));
        QVERIFY(preview->toPlainText().contains(u"Label: tester-report"_s));
        QVERIFY(preview->toPlainText().contains(u"Repository: hackpgh/HackCAD-prototype"_s));

        QSignalSpy sent(&reports, &TesterReports::sent);
        part<QPushButton>(*form, "DLG-HELP-01.E4")->click();
        QVERIFY(sent.wait(20000));
        QCOMPARE(sent.last().first().value<SendResult>().kind, SendResult::ServerError);
        QCOMPARE(part<QLabel>(*form, "reportMessageText")->text(), u"GitHub had a problem (503). Your text is safe"_s);

        form->reject();
        QVERIFY(!form->isVisible());
        window.reportProblem();
        QCOMPARE(title->text(), u"Fillet crashes"_s);
        QCOMPARE(notes->toPlainText(), u"It crashed when I added a fillet"_s);

        TesterReportsPage page(reports);
        auto *repository = part<QLineEdit>(page, "DLG-HELP-02.E2");
        repository->setText(u"nonsense"_s);
        emit repository->editingFinished();
        QVERIFY(!part<QLabel>(page, "reportRepositoryProblem")->isHidden());
        QCOMPARE(part<QLabel>(page, "reportRepositoryProblem")->text(), u"Use the form owner/name"_s);
        QCOMPARE(settings.reportRepository(), u"hackpgh/HackCAD-prototype"_s);
    }

    // R-APP-013.TC-4. The server answers only after the checks, so that a slow computer has all the time it needs, and
    // sending that waits for the answer never gets it.
    void sendingDoesNotHoldTheWindow() {
        auto &server = github();
        REQUIRE_FAKE_GITHUB(server);
        server.setScenario({server.gated()});
        FakeStore store;
        store.saved = u"ghp_TEST"_s;
        auto options = server.options();
        options.timeout = std::chrono::minutes(10); // a busy computer is no silent server
        GitHubSink sink(store, options);
        SendingForm sending(sink, store);
        QVERIFY(sending.form);
        QSignalSpy sent(&sending.reports, &TesterReports::sent);

        int rounds = 0;
        const auto problem = whatHolds(sending, [&] { return server.requests().size() >= rounds; }, &rounds);
        QVERIFY2(problem.isEmpty(), qPrintable(problem));
        QVERIFY(sending.form->isVisible());
        QCOMPARE(sending.title->text(), u"Fillet crashes"_s);
        QVERIFY(!sending.title->isReadOnly());

        QCOMPARE(server.gatedAnswers(), 0);
        server.openGate();
        QTRY_COMPARE_WITH_TIMEOUT(server.gatedAnswers(), int(server.requests().size()), LONG);
        QTest::qWait(200); // an answer that comes after Cancel changes nothing
        QCOMPARE(sent.size(), rounds);
        for (const auto &one : std::as_const(sent))
            QCOMPARE(one.first().value<SendResult>().kind, SendResult::Cancelled);
        QVERIFY(!part<QLabel>(*sending.form, "reportMessageText")->text().startsWith(u"Thanks"_s));
    }

    // The check above notices a sink that does hold the window (#161).
    void sendingThatHoldsTheWindowIsNoticed_data() {
        QTest::addColumn<BlockingSink::Fault>("fault");
        QTest::addColumn<QString>("problem");
        QTest::newRow("until the answer") << BlockingSink::Fault::UntilTheAnswer << u"sending was over when the click came back"_s;
        QTest::newRow("in the click") << BlockingSink::Fault::InTheClick << u"the click on Send report took"_s;
        QTest::newRow("after the click") << BlockingSink::Fault::AfterTheClick << u"the window stood still for"_s;
    }
    void sendingThatHoldsTheWindowIsNoticed() {
        QFETCH(const BlockingSink::Fault, fault);
        QFETCH(const QString, problem);
        FakeStore store;
        store.saved = u"ghp_TEST"_s;
        BlockingSink sink(fault);
        SendingForm sending(sink, store);
        QVERIFY(sending.form);
        const auto found = whatHolds(sending, [] { return true; });
        QVERIFY2(found.startsWith(problem), qPrintable(found));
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

QTEST_MAIN(TesterReportsTest)
#include "tester_reports_test.moc"
