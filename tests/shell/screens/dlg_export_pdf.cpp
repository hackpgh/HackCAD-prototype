// The PDF options (DLG-EXPORT-03) as they are with the four sheets of the mockup, no sheet, a dimension that lost its hole and a file
// that cannot be written.
#include "screen_states.h"

#include "drawing_page.h"
#include "left_behind.h"
#include "pdf_dialog.h"
#include "sheet_import.h"

#include <QDir>
#include <QPushButton>
#include <QtTest>

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

const QString NO_SHEETS = u"no sheets"_s, LOST = u"dimension to review"_s, REFUSED = u"cannot write"_s;

// A bracket with a hole, large enough to be drawn at 1:4, on four sheets.
bool drawBracket(Project &project) {
    if (!runCommand(project, "create_part", R"({"name":"Bracket"})") ||
        !runCommand(project, "add_extrude", R"({"part":"part-1","width":400,"depth":200,"distance":60})") ||
        !runCommand(project, "add_hole",
                    R"({"part":"part-1","kind":"simple","size":"custom","diameter":40,"through":true,"face":{"feature":"extrude-1",)"
                    R"("path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"},"positions":[{"x":100,"y":100}]})"))
        return false;
    for (int sheet = 0; sheet < 4; ++sheet)
        if (!runCommand(project, "add_sheet",
                        R"({"parts":["part-1"],"size":"Letter","projection":"third","layout":"plain","scale":0.25,)"
                        R"("views":[{"kind":"front","x":90,"y":80},{"kind":"top","x":90,"y":145},{"kind":"right","x":185,"y":80},)"
                        R"({"kind":"iso","x":205,"y":155}],"date":"2026-12-22"})"))
            return false;
    return true;
}

// Puts the sizes on the first sheet and takes the hole away.
bool loseTheHole(Project &project) {
    QWidget view;
    DrawingPage page(project, view, false);
    page.showPage(true);
    SheetImport sizes(project, page);
    const auto isRead = [&] { return QTest::qWaitFor([&] { return !page.isReading() && !sizes.isRunning(); }, 20000); };
    if (!isRead())
        return false;
    sizes.start();
    return isRead() && runCommand(project, "suppress_steps", R"({"features":["hole-1"],"suppressed":true})") && project.waitForRebuild();
}

void openPdf(Opened &opened, const QString &state) {
    auto &project = *opened.project;
    opened.folder = std::make_unique<QTemporaryDir>();
    opened.settings->setProfileFolder(opened.folder->path());
    project.create(Project::Start{u"print3d"_s, u"bracket"_s, {}, {}});
    if ((state != NO_SHEETS && !drawBracket(project)) || (state == LOST && !loseTheHole(project)))
        return;
    PdfDialog::Work work;
    const auto taken = opened.folder->filePath(u"bracket.pdf"_s); // never a file: a folder of that name, which nothing can replace
    if (state == REFUSED && !QDir().mkdir(taken))
        return;
    work.askFile = [state, taken](QWidget &, const QString &) { return state == REFUSED ? taken : QString(); };
    auto dialog = std::make_unique<PdfDialog>(project, *opened.settings, QString(), std::move(work));
    if (!QTest::qWaitFor([&] { return !dialog->isReading(); }, 20000))
        return;
    if (state == REFUSED)
        dialog->findChild<QPushButton *>(u"DLG-EXPORT-03.E4"_s)->click();
    opened.window = std::move(dialog);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"DLG-EXPORT-03"_s;
    screen.states = QStringList{NO_SHEETS, LOST, REFUSED};
    screen.pictureStates = screen.states;
    screen.open = openPdf;
    return screen;
}());

} // namespace
