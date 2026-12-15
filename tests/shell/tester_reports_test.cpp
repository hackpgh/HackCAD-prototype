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

    // R-APP-013.TC-4
    void sendingDoesNotHoldTheWindow() {
        auto &server = github();
        REQUIRE_FAKE_GITHUB(server);
        server.setScenario({FakeGitHub::route(u"*"_s, u"*"_s, 201, {{u"number"_s, 9}}, {}, 5)});
        Project project;
        QVERIFY(project.create(u"print3d"_s));
        Settings settings;
        FakeStore store;
        store.saved = u"ghp_TEST"_s;
        GitHubSink sink(store, server.options());
        TesterReports reports(settings, store, sink);
        StartWindow window(project, settings);
        window.useTesterReports(reports);
        window.resize(1280, 720);
        window.show();
        window.reportProblem();
        auto *form = window.reportDialog();
        auto *title = part<QLineEdit>(*form, "DLG-HELP-01.E1");
        QTest::keyClicks(title, u"Fillet crashes"_s);
        QSignalSpy sent(&reports, &TesterReports::sent);

        auto &view = window.viewport();
        const auto camera = view.camera();
        int turns = 0;
        QTimer orbit;
        connect(&orbit, &QTimer::timeout, &view, [&view, &turns] {
            auto turned = view.camera();
            turned.orbit({}, 1, 0);
            view.setCamera(turned);
            ++turns;
        });
        QElapsedTimer clock;
        clock.start();
        part<QPushButton>(*form, "DLG-HELP-01.E4")->click();
        QVERIFY(reports.isSending());
        QVERIFY(clock.elapsed() < 500); // the click came back at once
        orbit.start(50);
        QTest::qWait(1000);
        orbit.stop();
        QVERIFY2(turns >= 10, qPrintable(QString::number(turns)));
        QVERIFY(!(view.camera() == camera));

        part<QPushButton>(*form, "DLG-HELP-01.E5")->click();
        clock.restart();
        QTRY_VERIFY_WITH_TIMEOUT(!reports.isSending() && part<QPushButton>(*form, "DLG-HELP-01.E4")->isEnabled(), 500);
        QVERIFY(clock.elapsed() <= 500);
        QVERIFY(form->isVisible());
        QCOMPARE(title->text(), u"Fillet crashes"_s);
        QVERIFY(!title->isReadOnly());
        QTest::qWait(4500); // past the moment the server answers
        QCOMPARE(sent.size(), 1);
        QCOMPARE(sent.first().first().value<SendResult>().kind, SendResult::Cancelled);
        QVERIFY(!part<QLabel>(*form, "reportMessageText")->text().startsWith(u"Thanks"_s));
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
