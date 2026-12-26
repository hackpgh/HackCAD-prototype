// The process of each body (SCR-WOOD-09), in the whole window: a chip beside every body of the mill stand, the menu of a chip, the
// tree with the printed bodies only (S2), and the export by process over the window, with groups that have nothing to write (S3).
#include "screen_states.h"

#include "interface_scale.h"
#include "left_behind.h"
#include "model_tree.h"
#include "print_scenes.h"
#include "process_chips.h"
#include "process_export_dialog.h"
#include "project.h"
#include "selection.h"
#include "settings.h"
#include "start_window.h"
#include "waiting.h"

#include <QAbstractButton>
#include <QByteArray>
#include <QComboBox>
#include <QDir>
#include <QFileInfo>
#include <QLineEdit>
#include <QMenu>
#include <QSignalBlocker>
#include <QTest>
#include <QTreeWidget>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

const QString MENU = u"menu"_s, FILTERED = u"filtered"_s, EXPORT = u"by process"_s, ASKING = u"folder is there"_s;

struct Piece {
    const char *name, *process;
    int x, y, z, width, depth, height;
};

// The mill stand of the mockup: the mill on its cabinet, and what hangs beside it.
constexpr Piece PIECES[] = {{"Mill", "ref", 60, 60, 760, 380, 380, 420},          {"Cabinet", "cut", 0, 0, 0, 500, 500, 740},
                            {"Drawers", "cut", 520, 0, 0, 300, 500, 560},         {"Pod", "cut", 520, 60, 760, 260, 300, 180},
                            {"Pod face", "laser", 520, 50, 760, 260, 6, 180},     {"Controls", "bought", 560, 20, 820, 160, 24, 60},
                            {"Enclosure", "print", 860, 60, 0, 180, 140, 80},     {"Enclosure lid", "print", 860, 60, 100, 180, 140, 6},
                            {"Collet rack", "print", 860, 260, 0, 180, 80, 60}};

void makePieces(Project &project) {
    print_scenes::Blocks blocks(project);
    int count = 0;
    for (const auto &piece : PIECES) {
        const auto number = QByteArray::number(++count);
        runCommand(project, "create_part", R"({"name":")" + QByteArray(piece.name) + "\"}");
        blocks.add(piece.x, piece.y, piece.width, piece.depth, piece.height, piece.z, {}, {}, "part-" + number);
        if (qstrcmp(piece.process, "cut") != 0)
            runCommand(project, "set_process", R"({"bodies":["extrude-)" + number + R"("],"process":")" + piece.process + "\"}");
    }
    runCommand(project, "add_electronic_part", R"({"library":"resistor","prefix":"R","value":"220 ohm","pins":[{"number":"1"},{"number":"2"}]})");
}

// The dialog over the window, with a folder that is the same on every computer.
QWidget *showExport(Project &project, Settings &settings, Selection &selection, QWidget &window, const QString &folder, bool asks) {
    auto *dialog = new ProcessExportDialog(project, settings, selection, ExportDialog::systemWork(), &window);
    dialog->show();
    auto *field = dialog->findChild<QLineEdit *>(u"processFolder"_s);
    if (!QTest::qWaitFor([dialog] { return dialog->isPlanned(); }, 60000))
        return nullptr;
    if (asks) {
        const auto name = project.path().isEmpty() ? project.name() : QFileInfo(project.path()).completeBaseName();
        field->setText(folder);
        QDir(folder).mkpath(name);
        dialog->findChild<QAbstractButton *>(u"processExportAll"_s)->click();
        if (!QTest::qWaitFor([dialog] { return dialog->findChild<QWidget *>(u"processAsking"_s)->isVisible(); }, 60000))
            return nullptr;
    }
    const QSignalBlocker quiet(field); // another folder takes the question away
    field->setText(QDir::toNativeSeparators(QDir::rootPath() + u"Documents/HackCAD/exports"_s));
    settleLayout();
    dialog->move(window.mapToGlobal(QPoint((window.width() - dialog->width()) / 2, (window.height() - dialog->height()) / 2)));
    return dialog;
}

void openStand(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>(); // the member's own library: none
    opened.settings->setProfileFolder(opened.folder->path());
    auto &project = *opened.project;
    project.create(Project::Start{u"woodworking"_s, u"mill-stand"_s, {}, {}});
    makePieces(project);
    if (!project.waitForRebuild())
        return;
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->findChild<QTreeWidget *>(u"parts"_s)->setObjectName(u"SCR-WOOD-09.E1"_s); // the list of the chips, as the mockup names it
    if (state == FILTERED) {
        auto *filter = window->findChild<QComboBox *>(u"SCR-WOOD-09.E3"_s);
        filter->setCurrentIndex(filter->findData(u"print"_s));
        emit filter->activated(filter->currentIndex());
    } else {
        window->selection().set({{"extrude-5", render::Kind::body, 0}});
    }
    if (state == MENU)
        opened.popup = [window = window.get()]() -> QWidget * {
            for (auto *chip : window->findChild<ModelTree *>()->findChildren<ProcessChip *>())
                if (chip->body() == u"extrude-5"_s && chip->isVisible()) {
                    chip->click();
                    return window->findChild<QMenu *>(u"SCR-WOOD-09.E2"_s);
                }
            return nullptr;
        };
    if (state == EXPORT || state == ASKING)
        opened.popup = [window = window.get(), &settings = *opened.settings, &project, state, folder = opened.folder->path()] {
            return showExport(project, settings, window->selection(), *window, folder, state == ASKING);
        };
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-WOOD-09"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{MENU, FILTERED, EXPORT, ASKING};
    screen.pictureStates = QStringList{FILTERED, ASKING};
    screen.open = openStand;
    screen.morePictures = [](const QString &state, const QString &name, const QDir &pictures) {
        if (!state.isEmpty())
            return;
        setInterfaceScale(200); // the tree is folded away then, and comes over the view
        const auto opened = openScreen(u"SCR-WOOD-09"_s, state);
        pictureOf(opened, {1280, 800});
        if (auto *icon = opened.window->findChild<QAbstractButton *>(u"treeIcon"_s))
            icon->click();
        pictureOf(opened, {1280, 800}).save(pictures.filePath(name + u" with the tree at 200 %.png"_s));
        setInterfaceScale(100);
    };
    return screen;
}());

} // namespace
