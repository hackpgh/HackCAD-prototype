// A board that is linked from a KiCad file (SCR-ELEC-04) in the whole window: reloaded with two parts moved and a hole added, as in the
// mockup, and up to date (S1), missing (S2), changed to something that can't be read (S3), and with four copper layers (S5).
#include "screen_states.h"

#include "board_mode.h"
#include "board_page.h"
#include "board_paper.h"
#include "import_reader.h"
#include "imported.h"
#include "joinery_table.h"
#include "linked_boards.h"
#include "project.h"
#include "settings.h"
#include "start_window.h"
#include "tool_register.h"
#include "waiting.h"

#include "hackcad/hc_api.h"

#include "../../core/kicad/kicad_board.h"

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTest>

#include <functional>
#include <memory>
#include <string>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

const QString UP_TO_DATE = u"up to date"_s, MISSING = u"missing"_s, UNREADABLE = u"unreadable"_s, LAYERS = u"layers"_s;

/** As the app reads it, but in this process: these files are known to be sound or are refused before the kernel sees them. */
BoardRead readHere(const QString &path, const ImportProgress & /*progress*/) {
    hc_import *read = nullptr;
    const char *text = nullptr;
    if (hc_read_board(path.toUtf8().constData(), "2026-12-31T14:32:05", nullptr, nullptr, &read) != HC_OK)
        return {.file = {}, .problem = QString::fromUtf8(hc_last_error())};
    const std::unique_ptr<hc_import, decltype(&hc_free_import)> owned(read, &hc_free_import);
    if (hc_pack_import(read, &text) != HC_OK)
        return {.file = {}, .problem = QString::fromUtf8(hc_last_error())};
    return {.file = QJsonDocument::fromJson(text).object(), .problem = {}};
}

void openLinked(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>();
    opened.settings->setProfileFolder(opened.folder->filePath(u"profile"_s));
    auto &project = *opened.project;
    project.create(Project::Start{u"electronics"_s, u"pocket-arcade"_s, {}, {}});
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    settleLayout();

    const auto path = opened.folder->filePath(u"pocket-arcade.kicad_pcb"_s);
    const auto write = [&path](const std::string &text) { return putFile(path, QByteArray::fromStdString(text)); };
    auto board = kicad_board::pocket_arcade();
    board.copper = state == LAYERS ? 4 : 2;
    auto &mode = *window->findChild<BoardMode *>();
    auto &links = mode.links();
    links.setRead(readHere);
    const auto waitFor = [&](const std::function<bool()> &is) {
        return QTest::qWaitFor([&] { return is() && !links.isBusy(); }, 30000) && project.waitForRebuild(60000) &&
               QTest::qWaitFor([&] { return !mode.isReading(); }, 30000);
    };
    if (!write(board.text()))
        return;
    links.link(path);
    if (!waitFor([&] { return links.all().size() == 1; }))
        return;
    if (!joinery_table::run(project, u"rename_part"_s, {{u"part"_s, links.all().first().part}, {u"name"_s, u"Controller board"_s}}) || !waitFor([] { return true; }))
        return;

    using Notice = LinkedBoard::Notice;
    const auto says = [&links](Notice notice) { return [&links, notice] { return links.all().first().notice == notice; }; };
    bool isThere = true;
    if (state == MISSING) {
        isThere = QFile::remove(path) && waitFor(says(Notice::Missing));
    } else if (state == UNREADABLE) {
        const auto text = board.text();
        isThere = write(text.substr(0, text.size() / 2)) && waitFor(says(Notice::Unreadable));
    } else if (state.isEmpty()) {
        board.part("SW1").y += 4;
        board.part("J1").x += 4;
        board.holes.push_back({"H5", 150, 112, 3.2});
        isThere = write(board.text()) && waitFor(says(Notice::Reloaded));
    }
    if (!isThere)
        return;
    settleLayout();
    mode.page().paper().fit();
    settleLayout();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-ELEC-04"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{UP_TO_DATE, MISSING, UNREADABLE, LAYERS};
    screen.pictureStates = screen.states;
    screen.open = openLinked;
    return screen;
}());

} // namespace
