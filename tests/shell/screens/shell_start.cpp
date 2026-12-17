// The start screen (SCR-SHELL-01) with a project being made.
#include "screen_states.h"

#include "settings.h"
#include "start_window.h"

#include <QAbstractButton>
#include <QDateTime>
#include <QLineEdit>

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

void openState(Opened &opened, const QString &) {
    opened.folder = std::make_unique<QTemporaryDir>();
    // Fixed dates long ago, so that two start screens read the same whatever the time of day, midnight and New Year included:
    // the screen counts from the real clock, and 'Today 19:33' would be 'Today 19:34' a minute later.
    const QDateTime now(QDate(2020, 6, 30), QTime(10, 0));
    const std::pair<QString, int> files[] = {{u"desk organizer"_s, 210}, {u"Glowforge tray"_s, 45}, {u"cam slider"_s, 12},
                                             {u"flying toaster"_s, 5}, {u"bit bins"_s, 3}, {u"bookshelf"_s, 1}, {u"phone stand"_s, 0}};
    for (const auto &[name, days] : files) // the oldest first
        opened.settings->addRecent(opened.folder->filePath(u"HackCAD/"_s + name + u".hackcad"_s), now.addDays(-days));
    auto window = std::make_unique<StartWindow>(*opened.project, *opened.settings);
    window->findChild<QAbstractButton *>(u"type-print3d"_s)->click();
    window->findChild<QAbstractButton *>(u"add-motion"_s)->click();
    window->findChild<QLineEdit *>(u"projectName"_s)->setText(u"phone stand"_s);
    opened.window = std::move(window);
}

const ScreenRegistration reg([] {
    ScreenSetup screen;
    screen.id = u"SCR-SHELL-01"_s;
    screen.open = openState;
    return screen;
}());

} // namespace
