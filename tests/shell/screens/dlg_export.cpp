// The Export dialog (DLG-EXPORT-01) as it is while bodies are chosen, written, refused and saved, and as 3MF for a missing slicer.
#include "screen_states.h"

#include "export_dialog.h"
#include "left_behind.h"
#include "settings.h"

#include <QAbstractButton>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QThread>
#include <QtTest>

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

const QString NOTHING = u"nothing to export"_s, LIST = u"bodies listed"_s, LARGE = u"larger than the bed"_s, OPEN = u"not closed"_s,
              WORKING = u"working"_s, REFUSED = u"cannot save"_s, SAVED = u"saved"_s, STEP = u"STEP file"_s,
              SLICER = u"3MF and no slicer"_s;

// Work that touches no file, for the picture to be the same everywhere.
ExportDialog::Work workFor(const QString &state) {
    auto work = ExportDialog::systemWork();
    work.findSlicer = [](const Settings &, const QString &) { return QString(); }; // S6 on every computer
    if (state == OPEN)
        work.make = [](const std::shared_ptr<hc_export> &taken, const std::atomic<bool> &stop) {
            auto report = makeExport(taken, stop);
            report.bodies.first().openEdges = {{{0, 0, 0}, {1, 0, 0}}};
            return report;
        };
    work.write = [state](hc_export &made, const ExportOptions &options, const ExportProgress &progress) {
        if (state == REFUSED)
            return ExportEnd{.files = {}, .stopped = false, .problem = u"the disk is full"_s, .message = {}};
        while (state == WORKING && !progress(1, 0.4))
            QThread::msleep(1);
        return ExportEnd{.files = planExport(made, options).value_or(QList<ExportFile>()), .stopped = false, .problem = {}, .message = {}};
    };
    return work;
}

bool addBody(Project &project, const QByteArray &name, int part, const QByteArray &size) {
    return runCommand(project, "create_part", R"({"name":")" + name + "\"}") &&
           runCommand(project, "add_extrude", R"({"part":"part-)" + QByteArray::number(part) + "\"," + size + "}");
}

bool addRound(Project &project, const QByteArray &name, int part) {
    const QByteArray in = R"({"part":"part-)" + QByteArray::number(part) + "\",";
    return runCommand(project, "create_part", R"({"name":")" + name + "\"}") &&
           runCommand(project, "add_sketch",
                      in + R"("entities":[{"id":"circle-1","kind":"circle","center":[80,0],"radius":25}],"constraints":[]})") &&
           runCommand(project, "add_extrude", in + R"("sketch":"sketch-1","regions":["circle-1"],"distance":30})");
}

void openState(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>();
    opened.settings->setProfileFolder(opened.folder->path());
    opened.project->create(u"print3d"_s);
    if (state != NOTHING &&
        !(addBody(*opened.project, "Front", 1, R"("width":80,"depth":60,"distance":10)") && addRound(*opened.project, "Back", 2) &&
          addBody(*opened.project, "Lid", 3,
                  state == LARGE ? R"("width":262,"depth":60,"distance":4)" : R"("width":60,"depth":60,"distance":4)")))
        return;
    if (state == LARGE && !choosePrinter(*opened.project, *opened.settings, u"prusa-mk4"_s))
        return;
    if (state == SLICER && // S10: Front and Lid have no slot of their own
        !(choosePrinter(*opened.project, *opened.settings, u"bambu-p1s-ams"_s) &&
          runCommand(*opened.project, "set_slot", R"({"body":"extrude-2","slot":2})")))
        return;
    if (!opened.project->waitForRebuild())
        return;
    QList<ExportDialog::Choice> bodies;
    const auto view = QJsonDocument::fromJson(*opened.project->query(u"export"_s)).object();
    for (const auto &body : view[u"bodies"].toArray())
        bodies << ExportDialog::Choice{.id = body[u"id"].toString(), .name = body[u"name"].toString(), .chosen = true};
    auto dialog = std::make_unique<ExportDialog>(*opened.project, *opened.settings, bodies, false, workFor(state));
    dialog->findChild<QLineEdit *>(u"exportFolder"_s)->setText(QDir::toNativeSeparators(QDir::rootPath() + u"Models/Arcade"_s));
    const auto wait = [&dialog](const QString &label, const QString &text) {
        return QTest::qWaitFor(
            [&] {
                const auto *found = dialog->findChild<QLabel *>(label);
                return found && found->text().contains(text);
            },
            15000);
    };
    if (state != NOTHING && !wait(u"exportCount"_s, u"triangles ·"_s))
        return;
    if (state == LIST)
        dialog->findChild<QAbstractButton *>(u"changeBodies"_s)->click();
    if (state == STEP)
        dialog->findChild<QAbstractButton *>(u"format-step"_s)->click();
    if (state == SLICER) {
        dialog->findChild<QAbstractButton *>(u"format-3mf"_s)->click();
        dialog->findChild<QAbstractButton *>(u"saveAndOpen"_s)->click();
    }
    if (state == WORKING || state == REFUSED || state == SAVED)
        dialog->findChild<QAbstractButton *>(u"exportFiles"_s)->click();
    if ((state == REFUSED && !wait(u"cannotSave"_s, {})) || (state == SAVED && !wait(u"exportSaved"_s, {})) ||
        (state == SLICER && !wait(u"slicerMissing"_s, {})))
        return;
    opened.window = std::move(dialog);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"DLG-EXPORT-01"_s;
    screen.states = QStringList{NOTHING, LIST, LARGE, OPEN, WORKING, REFUSED, SAVED, STEP, SLICER};
    screen.pictureStates = screen.states;
    screen.open = openState;
    return screen;
}());

} // namespace
