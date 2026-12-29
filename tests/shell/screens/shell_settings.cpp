// The settings (DLG-SHELL-03), page by page, and the page of the tester reports as the help opens it (DLG-HELP-02).
#include "screen_states.h"

#include "fake_reports.h"
#include "project_types.h"
#include "settings.h"
#include "settings_dialog.h"
#include "tester_reports.h"

#include <QCheckBox>
#include <QDir>
#include <QListWidget>
#include <QTemporaryDir>
#include <QUrl>
#include <QtTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

const QString FILES = u"page Files"_s;

void openState(Opened &opened, const QString &state, bool ofHelp) {
    if (state == FILES) { // a space folder that can be reached, so that "Ask for approval" can be switched (E8)
        opened.folder = std::make_unique<QTemporaryDir>();
        const QDir space(QDir(opened.folder->path()).filePath(u"space"_s));
        QDir().mkpath(space.filePath(u"library"_s));
        opened.settings->setSpaceFolder(space.path());
    }
    opened.types = std::make_unique<ProjectTypes>(*opened.settings);
    opened.store = std::make_unique<FakeStore>();
    opened.sink = std::make_unique<RecordingSink>();
    opened.reports = std::make_unique<TesterReports>(*opened.settings, *opened.store, *opened.sink);
    opened.window = std::make_unique<SettingsDialog>(*opened.settings, *opened.types, nullptr, opened.reports.get());
    const int page = ofHelp || state == u"page Tester reports" ? 4
                     : state.startsWith(u"page Network") ? 5
                     : state == u"page Tool library" ? 6
                     : state.isEmpty()             ? 0
                     : state == u"page Navigation" ? 1
                     : state == u"page Learning"   ? 2
                                                   : 3;
    if (state == u"page Network, newer version") // S5: what the check at the start found
        opened.settings->setNewerVersion(u"0.2.0"_s, QUrl(u"https://github.com/hackpgh/HackCAD-prototype/releases/tag/v0.2.0"_s));
    opened.window->findChild<QListWidget *>(u"settingsPages"_s)->setCurrentRow(page);
    if (const auto *ask = opened.window->findChild<QCheckBox *>(u"askForApproval"_s);
        state == FILES && !QTest::qWaitFor([ask] { return ask->isEnabled(); }))
        opened.window.reset();
    if (ofHelp) { // as in the mockup: a token was just saved
        opened.reports->saveToken(u"ghp_EXAMPLE"_s);
        if (!QTest::qWaitFor([&] { return opened.reports->tokenState() == TesterReports::TokenState::Saved; }))
            opened.window.reset();
    }
}

const ScreenRegistration settings([] {
    ScreenSetup screen;
    screen.id = u"DLG-SHELL-03"_s;
    screen.states = QStringList{u"page Navigation"_s, u"page Learning"_s, FILES, u"page Tester reports"_s, u"page Network"_s,
                                u"page Network, newer version"_s, u"page Tool library"_s};
    screen.open = [](Opened &opened, const QString &state) { openState(opened, state, false); };
    return screen;
}());

const ScreenRegistration help([] {
    ScreenSetup screen;
    screen.id = u"DLG-HELP-02"_s;
    screen.open = [](Opened &opened, const QString &state) { openState(opened, state, true); };
    return screen;
}());

} // namespace
