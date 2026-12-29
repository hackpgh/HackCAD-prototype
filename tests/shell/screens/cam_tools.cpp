// The tool library (SCR-CAM-06) as it opens for a cut: twelve bits in the drawers of the space, those it does not have, and the tools of
// a job whose numbers skip one; and without a space folder (S1).
#include "screen_states.h"

#include "bit_library.h"
#include "cam_bits.h"
#include "cam_job.h"
#include "tool_library_dialog.h"

#include <QTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

const QString NO_SPACE = u"no space folder"_s;

void openTools(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>();
    const auto space = opened.folder->filePath(u"space"_s);
    opened.settings->setProfileFolder(opened.folder->filePath(u"member"_s));
    if (state != NO_SPACE) {
        if (!cam_bits::fill(space))
            return;
        opened.settings->setSpaceFolder(space);
    }
    auto bits = std::make_unique<BitLibrary>(*opened.settings);
    auto dialog = std::make_unique<ToolLibraryDialog>(*bits);
    bits->setParent(dialog.get());
    const auto &library = *bits.release();
    dialog->show();
    if (!QTest::qWaitFor([&] { return !library.isReading() && library.state() != u"waiting"_s; }, 30000))
        return;
    if (state != NO_SPACE) {
        dialog->offerUse();
        const auto tool = [](int number, const QString &name) { return CamTool{.number = number, .id = {}, .name = name, .kind = {}, .drawer = {}}; };
        dialog->showTools({tool(1, u"1/4 in flat upcut"_s), tool(2, u"60° V-bit"_s), tool(3, u"1/8 in flat"_s), tool(5, u"90° V-bit"_s)}, u"Tool numbers skip from T3 to T5"_s);
    }
    dialog->choose(u"carbide3d-201"_s);
    QCoreApplication::processEvents(); // the rows of the bit that was shown before are gone then
    opened.window = std::move(dialog);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-CAM-06"_s;
    screen.states = QStringList{NO_SPACE};
    screen.pictureStates = screen.states;
    screen.open = openTools;
    return screen;
}());

} // namespace
