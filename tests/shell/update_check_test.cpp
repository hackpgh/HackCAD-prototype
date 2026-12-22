// The Network page and the update check (R-APP-020 C3, C5; DLG-SHELL-03.E6), against tests/shell/fake_github.py; never the
// real GitHub.
#include "fake_github.h"
#include "project_types.h"
#include "settings.h"
#include "settings_dialog.h"
#include "update_check.h"

#include <QCheckBox>
#include <QDesktopServices>
#include <QLabel>
#include <QPushButton>
#include <QSignalSpy>
#include <QtTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

const auto latestPath = u"/repos/hackpgh/HackCAD-prototype/releases/latest"_s;
const auto releasePage = u"https://github.com/hackpgh/HackCAD-prototype/releases/tag/v0.5.0"_s;

/** Stands in for the system's browser and counts what it was asked to open. */
class FakeBrowser : public QObject {
    Q_OBJECT
public:
    QList<QUrl> opened;
public slots:
    void open(const QUrl &url) { opened.append(url); }
};

} // namespace

class UpdateCheckTest : public QObject {
    Q_OBJECT
private slots:
    void init() {
        m_folder = std::make_unique<QTemporaryDir>();
        QVERIFY(m_folder->isValid());
    }
    void cleanupTestCase() { m_github.reset(); }

    // R-APP-020 C3, DLG-SHELL-03.E6: off at first, with the line under it; the choice is the member's and kept.
    void theNetworkPage() {
        {
            Settings settings(file());
            QVERIFY(!settings.checksUpdates());
            ProjectTypes types(settings);
            SettingsDialog dialog(settings, types);
            dialog.showSetting(u"checkUpdates"_s);
            dialog.show();
            auto *box = dialog.findChild<QCheckBox *>(u"checkUpdates"_s);
            QVERIFY(box && box->isVisible());
            QCOMPARE(box->text(), u"Check for updates"_s);
            QVERIFY(!box->isChecked());
            const auto *line = dialog.findChild<QLabel *>(u"sendsNothing"_s);
            QVERIFY(line && line->isVisible());
            QCOMPARE(line->text(), u"HackCAD sends nothing unless you ask it to"_s);
            QVERIFY(!dialog.findChild<QLabel *>(u"newerVersion"_s)->isVisible()); // nothing found yet
            QSignalSpy changes(&settings, &Settings::updateCheckChanged);
            box->click();
            QVERIFY(settings.checksUpdates());
            QCOMPARE(changes.count(), 1);
            settings.setChecksUpdates(false); // the box follows the setting
            QVERIFY(!box->isChecked());
            box->click();
        }
        Settings again(file());
        QVERIFY(again.checksUpdates());
    }

    // R-APP-020 C3: off, the check sends nothing at all.
    void offItSendsNothing() {
        auto &server = github();
        REQUIRE_FAKE_GITHUB(server);
        server.setScenario({FakeGitHub::route(u"*"_s, u"*"_s, 200, latest())});
        Settings settings(file());
        UpdateCheck check(settings, options(server));
        QVERIFY(!check.start());
        QTest::qWait(500);
        QCOMPARE(server.requests().size(), 0);
        QVERIFY(settings.newerVersion().isEmpty());
    }

    // R-APP-020 C3 (TC-2, its second part): turned on, one request with the version and the kind of system only.
    void onItAsksOnceWithTheVersionAndSystemOnly() {
        auto &server = github();
        REQUIRE_FAKE_GITHUB(server);
        server.setScenario({FakeGitHub::route(u"GET"_s, latestPath, 200, latest())});
        Settings settings(file());
        settings.setChecksUpdates(true);
        UpdateCheck check(settings, options(server));
        QSignalSpy finished(&check, &UpdateCheck::finished);
        QVERIFY(check.start());
        QVERIFY(!check.start()); // once
        QVERIFY(finished.wait(20000));
        const auto seen = server.requests();
        QCOMPARE(seen.size(), 1);
        QCOMPARE(seen[0].method, u"GET"_s);
        QCOMPARE(seen[0].path, latestPath); // no query
        QVERIFY(seen[0].body.isEmpty());
        QVERIFY(seen[0].auth.isEmpty()); // no account
        const auto &headers = seen[0].headers;
        QCOMPARE(headers[u"user-agent"_s].toString(), u"HackCAD/0.4.0 (%1)"_s.arg(UpdateCheck::systemType()));
        QCOMPARE(headers[u"accept-language"_s].toString(), u"en"_s); // the same for everybody
        const QStringList allowed{u"host"_s, u"user-agent"_s, u"accept"_s, u"accept-language"_s, u"accept-encoding"_s,
                                  u"connection"_s};
        for (auto it = headers.begin(); it != headers.end(); ++it)
            QVERIFY2(allowed.contains(it.key()), qPrintable(u"%1: %2"_s.arg(it.key(), it.value().toString())));
        QCOMPARE(settings.newerVersion(), u"0.5.0"_s);
        QCOMPARE(settings.newerVersionPage(), QUrl(releasePage));
    }

    // Not newer, or no answer: nothing is shown.
    void anOlderOrNoAnswerShowsNothing() {
        auto &server = github();
        REQUIRE_FAKE_GITHUB(server);
        server.setScenario({FakeGitHub::route(u"GET"_s, latestPath, 200, latest(u"v0.4.0"_s))});
        Settings settings(file());
        settings.setChecksUpdates(true);
        UpdateCheck check(settings, options(server));
        QSignalSpy finished(&check, &UpdateCheck::finished);
        QVERIFY(check.start());
        QVERIFY(finished.wait(20000));
        QVERIFY(settings.newerVersion().isEmpty());
        server.setScenario({FakeGitHub::dropped()});
        UpdateCheck again(settings, options(server));
        QSignalSpy finishedAgain(&again, &UpdateCheck::finished);
        QVERIFY(again.start());
        QVERIFY(finishedAgain.wait(20000));
        QVERIFY(settings.newerVersion().isEmpty());
    }

    void versionsAndSystems() {
        QVERIFY(UpdateCheck::isNewer(u"v0.5.0"_s, u"0.4.0"_s));
        QVERIFY(UpdateCheck::isNewer(u"v1.0.0"_s, u"0.9.9"_s));
        QVERIFY(!UpdateCheck::isNewer(u"v0.4.0"_s, u"0.4.0"_s));
        QVERIFY(!UpdateCheck::isNewer(u"v0.3.9"_s, u"0.4.0"_s));
        QVERIFY(!UpdateCheck::isNewer(u"latest"_s, u"0.4.0"_s));
        QVERIFY(QRegularExpression(u"^(macos|windows|linux|[a-z]+)-(arm64|x64|[a-z0-9_]+)$"_s).match(UpdateCheck::systemType()).hasMatch());
    }

    // R-APP-020 C5 (TC-3 as built): an address opens in the system's browser once, and only when it is clicked.
    void theReleasePageOpensOnlyOnAClick() {
        FakeBrowser browser;
        QDesktopServices::setUrlHandler(u"https"_s, &browser, "open");
        {
            Settings settings(file());
            ProjectTypes types(settings);
            SettingsDialog dialog(settings, types);
            dialog.showSetting(u"checkUpdates"_s);
            dialog.show();
            settings.setNewerVersion(u"0.5.0"_s, QUrl(releasePage));
            const auto *newer = dialog.findChild<QLabel *>(u"newerVersion"_s);
            QVERIFY(newer->isVisible());
            QCOMPARE(newer->text(), u"HackCAD 0.5.0 is out"_s);
            auto *open = dialog.findChild<QPushButton *>(u"openReleasePage"_s);
            QVERIFY(open->isVisible());
            QTest::qWait(100);
            QCOMPARE(browser.opened.size(), 0); // shown, not opened
            open->click();
            QCOMPARE(browser.opened, QList<QUrl>{QUrl(releasePage)});
        }
        QDesktopServices::unsetUrlHandler(u"https"_s);
    }

private:
    QString file() const { return m_folder->filePath(u"settings.ini"_s); }
    static QJsonObject latest(const QString &tag = u"v0.5.0"_s) {
        return {{u"tag_name"_s, tag}, {u"html_url"_s, releasePage}};
    }
    static UpdateCheck::Options options(const FakeGitHub &server) {
        UpdateCheck::Options options;
        options.api = server.url();
        options.version = u"0.4.0"_s;
        options.extraAuthorities = {server.certificate()};
        options.timeout = std::chrono::milliseconds(5000);
        return options;
    }
    FakeGitHub &github() {
        if (!m_github)
            m_github = std::make_unique<FakeGitHub>();
        return *m_github;
    }
    std::unique_ptr<FakeGitHub> m_github;
    std::unique_ptr<QTemporaryDir> m_folder;
};

QTEST_MAIN(UpdateCheckTest)
#include "update_check_test.moc"
