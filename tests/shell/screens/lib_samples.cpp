// The sample gallery (SCR-LIB-03) on the start screen: a space with samples of four types, one of them chosen so that its details
// show; and a space folder that is not there ("offline", S2). "No samples yet" (S1) does not show while HackCAD has samples of its
// own, and no sample moves (E1, I2): there is no motion study to play.
#include "screen_states.h"

#include "left_behind.h"
#include "sample_gallery.h"
#include "start_screen.h"
#include "start_window.h"

#include <hackcad/hc_api.h>

#include <QAbstractButton>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QTest>

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

const QString OFFLINE = u"offline"_s;

// Publishes a project with one part to the space as its owner, and approves it.
bool publish(const QString &space, const QString &owner, const QString &title, const QString &type) {
    Project project;
    const QTemporaryDir folder;
    const auto file = folder.filePath(u"part.hackcad"_s);
    if (!project.create(type) || !runCommand(project, "create_part", R"({"name":"Part"})") || !project.save(file))
        return false;
    const QJsonObject publishing{{u"folder"_s, space},          {u"space"_s, true},
                                 {u"who"_s, owner},             {u"date"_s, u"2026-12-23"_s},
                                 {u"title"_s, title},           {u"description"_s, u"A sample of the space."_s},
                                 {u"type"_s, type}};
    if (!Project::publishSample(file, QJsonDocument(publishing).toJson(QJsonDocument::Compact)))
        return false;
    const QJsonObject approving{{u"do"_s, u"approve"_s}, {u"space"_s, space}, {u"id"_s, title.toLower().replace(u' ', u'-')}};
    return hc_change_samples(QJsonDocument(approving).toJson(QJsonDocument::Compact).constData()) == HC_OK;
}

void openState(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>();
    const QDir folder(opened.folder->path());
    opened.settings->setProfileFolder(folder.filePath(u"member"_s));
    const auto space = folder.filePath(u"space"_s);
    opened.settings->setSpaceFolder(space);
    if (state != OFFLINE &&
        (!publish(space, u"ada"_s, u"Pencil holder"_s, u"print3d"_s) || !publish(space, u"ben"_s, u"Step stool"_s, u"woodworking"_s) ||
         !publish(space, u"cy"_s, u"Blinky badge"_s, u"electronics"_s)))
        return;
    auto window = std::make_unique<StartWindow>(*opened.project, *opened.settings);
    window->startScreen().gallery().read();
    if (!QTest::qWaitFor([&window] { return !window->startScreen().isReading(); }, 20000))
        return;
    if (state.isEmpty()) {
        auto *card = window->findChild<QAbstractButton *>(u"sample-step-stool"_s);
        if (!card)
            return;
        card->click();
    }
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-LIB-03"_s;
    screen.states = QStringList{OFFLINE};
    screen.pictureStates = QStringList{OFFLINE};
    screen.open = openState;
    return screen;
}());

} // namespace
