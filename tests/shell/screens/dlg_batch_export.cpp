// The Batch export dialog (DLG-PARAM-04) as in its mockup, with a name that cannot work, with files that are there already, while it
// works and when it is done, with a variant left out.
#include "screen_states.h"

#include "batch_export_dialog.h"
#include "left_behind.h"
#include "project.h"
#include "settings.h"
#include "variant_bins.h"

#include <QAbstractButton>
#include <QCheckBox>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QThread>
#include <QtTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

const QString UNKNOWN = u"unknown name"_s, TWICE = u"same name twice"_s, EXIST = u"files exist"_s, WORKING = u"working"_s,
              FINISHED = u"finished"_s;

// Work that writes no file, for the picture to be the same everywhere; while it works it waits for Cancel.
ExportDialog::Work workFor(const QString &state) {
    auto work = ExportDialog::systemWork();
    work.write = [state](hc_export &made, const ExportOptions &options, const ExportProgress &progress) {
        if (state == WORKING) {
            while (!progress(0, 0.5))
                QThread::msleep(1);
            return ExportEnd{.files = {}, .stopped = true, .problem = {}, .message = {}};
        }
        return ExportEnd{.files = planExport(made, options).value_or(QList<ExportFile>()), .stopped = false, .problem = {}, .message = {}};
    };
    work.showFolder = [](const QString &) {};
    return work;
}

void openBatch(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>();
    opened.settings->setProfileFolder(opened.folder->path());
    auto &project = *opened.project;
    project.create(Project::Start{u"print3d"_s, u"bit-bins"_s, {}, {}});
    if (!makeBins(project, {.wall = state == FINISHED, .baseplate = true, .fifth = state == FINISHED}) || !project.waitForRebuild())
        return;
    auto dialog = std::make_unique<BatchExportDialog>(project, *opened.settings, workFor(state));
    const auto shown = QDir::toNativeSeparators(QDir::rootPath() + u"Documents/HackCAD/prints"_s);
    auto &folder = *dialog->findChild<QLineEdit *>(u"batchFolder"_s);
    folder.setText(shown);
    dialog->findChild<QAbstractButton *>(u"batch3mf"_s)->click();
    auto &name = *dialog->findChild<QLineEdit *>(u"DLG-PARAM-04.E3"_s);
    name.setText(state == UNKNOWN ? u"bin-{units_w}"_s : state == TWICE ? u"bin-{units_h}"_s : u"bin-{units_x}x{units_y}x{units_h}"_s);
    dialog->findChild<QCheckBox *>(u"include:part-2"_s)->setChecked(true);
    dialog->findChild<QLineEdit *>(u"includeName:part-2"_s)->setText(u"baseplate-{plate_x}x{plate_y}"_s);
    auto &start = *dialog->findChild<QAbstractButton *>(u"DLG-PARAM-04.E7"_s);
    if (state == EXIST) {
        folder.setText(opened.folder->path());
        if (!QFile(QDir(opened.folder->path()).filePath(u"bin-2x1x3.3mf"_s)).open(QIODevice::WriteOnly))
            return;
        start.click();
        folder.setText(shown); // the question stays
    }
    if (state == WORKING || state == FINISHED) {
        folder.setText(opened.folder->path());
        start.click();
        const auto ready = [&] {
            return state == FINISHED ? dialog->isFinished() : dialog->findChild<QLabel *>(u"batchWorking"_s)->text().contains(u" of "_s);
        };
        if (!QTest::qWaitFor(ready, 30000))
            return;
        folder.setText(shown);
    }
    opened.window = std::move(dialog);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"DLG-PARAM-04"_s;
    screen.states = QStringList{UNKNOWN, TWICE, EXIST, WORKING, FINISHED};
    screen.pictureStates = screen.states;
    screen.open = openBatch;
    return screen;
}());

} // namespace
