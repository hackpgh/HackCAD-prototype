// Publish as template (DLG-LIB-01) for a bin with three parameters, beside a space library that asks for approval: as in the
// mockup, with the height ticked as a setting others can change and two sizes; and a project without parameters (S1). Snap
// points, footprint steps and the picture (E5, E6, E8) are not built.
#include "screen_states.h"

#include "left_behind.h"
#include "library_rail.h"
#include "publish_dialog.h"

#include <hackcad/hc_api.h>

#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPushButton>
#include <QTableWidget>
#include <QTest>

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

const QString NO_PARAMETERS = u"no parameters"_s;

// The rail the dialog reads the shelves from, made before the dialog and gone after it.
struct RailFirst {
    std::unique_ptr<LibraryRail> rail;
};

class Publishing : private RailFirst, public PublishDialog {
public:
    Publishing(const Project &project, std::unique_ptr<LibraryRail> made)
        : RailFirst{std::move(made)}, PublishDialog(project, *RailFirst::rail) {}
};

bool built(const PublishDialog &dialog) { return QTest::qWaitFor([&dialog] { return !dialog.isBuilding(); }, 20000); }

void openState(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>();
    const QDir folder(opened.folder->path());
    QDir().mkpath(folder.filePath(u"profile/library"_s));
    QDir().mkpath(folder.filePath(u"space/library"_s));
    const auto asking = QJsonDocument(QJsonObject{{u"do"_s, u"askForApproval"_s}, {u"space"_s, folder.filePath(u"space"_s)}, {u"ask"_s, true}});
    if (hc_change_space_library(asking.toJson(QJsonDocument::Compact).constData()) != HC_OK) // off until the space turns it on
        return;
    opened.settings->setProfileFolder(folder.filePath(u"profile"_s));
    opened.settings->setSpaceFolder(folder.filePath(u"space"_s));
    auto &project = *opened.project;
    project.create(Project::Start{u"print3d"_s, u"box"_s, {}, {}});
    if (state != NO_PARAMETERS) {
        addValue(project, "units_x", "2", "number");
        addValue(project, "units_h", "3", "number");
        addValue(project, "unit_h", "7 mm", "length");
    }
    const QByteArray height = state == NO_PARAMETERS ? "21" : "units_h * unit_h";
    if (!runCommand(project, "create_part", R"({"name":"Gridfinity bin"})") ||
        !runCommand(project, "add_extrude", R"({"part":"part-1","width":"83.5","depth":"41.5","distance":")" + height + "\"}"))
        return;
    opened.types = std::make_unique<ProjectTypes>(*opened.settings);
    auto rail = std::make_unique<LibraryRail>(project, *opened.types, *opened.settings);
    rail->showShelves({});
    if (!QTest::qWaitFor([&rail] { return !rail->isReading() && rail->parts(); }, 20000))
        return;
    auto dialog = std::make_unique<Publishing>(project, std::move(rail));
    if (!built(*dialog))
        return;
    if (state.isEmpty()) {
        auto *settings = dialog->findChild<QTableWidget *>(u"DLG-LIB-01.E3"_s);
        for (int row = 0; row < settings->rowCount(); ++row)
            if (settings->item(row, 0)->text() == u"units_h")
                settings->item(row, 0)->setCheckState(Qt::Checked);
        if (!built(*dialog))
            return;
        for (int i = 0; i < 2; ++i)
            dialog->findChild<QPushButton *>(u"addSize"_s)->click();
        if (!built(*dialog))
            return;
    }
    opened.window = std::move(dialog);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"DLG-LIB-01"_s;
    screen.states = QStringList{NO_PARAMETERS};
    screen.open = openState;
    return screen;
}());

} // namespace
