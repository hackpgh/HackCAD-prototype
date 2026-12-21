// The Import dialog (DLG-EXPORT-04) as it is while a file is read, read, partly read and refused; and the dialog that moves a
// reference (DLG-EXPORT-05).
#include "imported.h"
#include "screen_states.h"

#include "import_dialog.h"
#include "import_mode.h"
#include "imported_bodies.h"
#include "move_reference_dialog.h"

#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QThread>
#include <QtTest>

#include <array>
#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

const QString READING = u"reading"_s, PART = u"a STEP file"_s, REFUSED = u"cannot read"_s, PARTLY = u"some faces missing"_s,
              TINY = u"very small"_s, WRONG = u"not a length"_s;

// An angle bracket, 80 by 40 by 12 mm: two blocks side by side.
QByteArray bracket() {
    constexpr std::array<std::array<int, 4>, 6> SIDES{{{0, 2, 3, 1}, {4, 5, 7, 6}, {0, 1, 5, 4}, {2, 6, 7, 3}, {0, 4, 6, 2}, {1, 3, 7, 5}}};
    QByteArray text;
    int first = 1;
    const auto block = [&](double width, double y, double depth) {
        for (int corner = 0; corner < 8; ++corner)
            text += "v " + QByteArray::number((corner & 1) != 0 ? width : 0.0) + ' ' + QByteArray::number((corner & 2) != 0 ? y + depth : y) + ' ' +
                    QByteArray::number((corner & 4) != 0 ? 12.0 : 0.0) + '\n';
        for (const auto &side : SIDES) {
            text += 'f';
            for (const int corner : side)
                text += ' ' + QByteArray::number(first + corner);
            text += '\n';
        }
        first += 8;
    };
    block(80, 0, 12);
    block(12, 12, 28);
    return text;
}

ImportRead answer(const QString &path, const QString &state, const ImportProgress &progress) {
    while (state == READING && !progress(0.4))
        QThread::msleep(1);
    if (state == READING)
        return {};
    if (state == REFUSED)
        return {.import = nullptr, .report = {}, .mesh = nullptr, .problem = u"The file ends too early: its end is missing."_s};
    hc_import *read = nullptr;
    if (hc_read_import(path.toUtf8().constData(), nullptr, nullptr, &read) != HC_OK)
        return {.import = nullptr, .report = {}, .mesh = nullptr, .problem = QString::fromUtf8(hc_last_error())};
    auto found = importOf(std::shared_ptr<hc_import>(read, &hc_free_import));
    if (state == PART || state == PARTLY) { // the dialog only shows what the report says
        found.report.format = ImportReport::Format::Step;
        found.report.faces = 140;
        found.report.failed = state == PARTLY ? 2 : 0;
        found.report.surfaces = state == PARTLY ? 1 : 0;
    }
    return found;
}

void openImport(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>();
    opened.project->create(u"print3d"_s);
    const bool isStep = state == PART || state == PARTLY;
    const auto path = opened.folder->filePath(state == TINY ? u"dice.stl"_s : u"bracket.obj"_s);
    if (!putFile(path, state == TINY ? cubeStl(0.5) : bracket()))
        return;
    auto dialog = std::make_unique<ImportDialog>(
        *opened.project, isStep ? opened.folder->filePath(u"bracket.step"_s) : path,
        [state, path](const QString &, const ImportProgress &progress) { return answer(path, state, progress); });
    const auto isDone = [&] {
        return dialog->findChild<QPushButton *>(u"DLG-EXPORT-04.E5"_s)->isEnabled() || dialog->findChild<QLabel *>(u"importProblem"_s);
    };
    if (state != READING && !QTest::qWaitFor(isDone, 15000))
        return;
    opened.window = std::move(dialog);
}

void openMove(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>();
    opened.project->create(u"print3d"_s);
    ImportedBody body;
    body.id = u"import-1"_s;
    body.at = {1, 0, 0, 0, 1, 0, 0, 0, 1, 20, 0, -12};
    auto dialog = std::make_unique<MoveReferenceDialog>(*opened.project, body);
    if (state == WRONG) {
        auto *field = dialog->findChild<QLineEdit *>(u"moveY"_s);
        field->setText(u"right"_s);
        dialog->accept();
    }
    opened.window = std::move(dialog);
}

const ScreenRegistration imports([] {
    ScreenSetup screen;
    screen.id = u"DLG-EXPORT-04"_s;
    screen.states = QStringList{READING, PART, REFUSED, PARTLY, TINY};
    screen.pictureStates = screen.states;
    screen.open = openImport;
    return screen;
}());

const ScreenRegistration moves([] {
    ScreenSetup screen;
    screen.id = u"DLG-EXPORT-05"_s;
    screen.states = QStringList{WRONG};
    screen.pictureStates = screen.states;
    screen.open = openMove;
    return screen;
}());

} // namespace
