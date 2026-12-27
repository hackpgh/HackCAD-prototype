// The turning template (DLG-WOOD-02): the table leg on two Letter pages and on Tabloid pages.
#include "screen_states.h"

#include "table_leg.h"
#include "turning_template_dialog.h"

#include <QComboBox>

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

const QString LETTER = u"Letter"_s, TABLOID = u"Tabloid"_s;

void openTemplate(Opened &opened, const QString &state) {
    auto &project = *opened.project;
    opened.folder = std::make_unique<QTemporaryDir>();
    opened.settings->setProfileFolder(opened.folder->path());
    project.create(Project::Start{u"woodworking"_s, u"table leg"_s, {}, {}});
    if (!table_leg::turned(project))
        return;
    TurningTemplateDialog::Work work;
    work.askFile = [](QWidget &, const QString &) { return QString(); };
    work.print = [](QWidget &, const QList<PaperPage> &, const QString &) { return true; };
    auto dialog = std::make_unique<TurningTemplateDialog>(project, *opened.settings, u"stock_cut-1"_s, std::move(work));
    const auto isRead = [&] { return QTest::qWaitFor([&] { return !dialog->isReading(); }, 20000); };
    if (!isRead())
        return;
    if (state == TABLOID) {
        dialog->findChild<QComboBox *>(u"templatePaper"_s)->setCurrentIndex(1);
        if (!isRead())
            return;
    }
    opened.window = std::move(dialog);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"DLG-WOOD-02"_s;
    screen.states = QStringList{LETTER, TABLOID};
    screen.pictureStates = screen.states;
    screen.open = openTemplate;
    return screen;
}());

} // namespace
