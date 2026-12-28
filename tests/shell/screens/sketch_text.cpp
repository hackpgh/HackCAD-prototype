// Text in a sketch (SCR-SKETCH-05): the word of the mockup before OK, no words yet (S1), a character the font lacks (S2) and a text whose
// font this computer does not have (S3).
#include "screen_states.h"
#include "sketch_window.h"

#include "font_letters.h"
#include "sketch_text.h"
#include "sketch_text_panel.h"
#include "text_fields.h"
#include "waiting.h"

#include <QComboBox>
#include <QFontDatabase>
#include <QLineEdit>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

const QString EMPTY = u"empty"_s, LACKS = u"missing letter"_s, NOT_HERE = u"font not installed"_s;

void openText(Opened &opened, const QString &state) {
    auto &project = *opened.project;
    project.create(Project::Start{u"print3d"_s, u"pocket arcade"_s, {}, {}});
    runCommand(project, "set_units", R"({"units":"mm"})");
    runCommand(project, "create_part", R"({"name":"Case"})");
    auto window = openSketchWindow(opened, R"({"id":"line-1","kind":"line","start":[-30,-12],"end":[30,-12]},{"id":"line-2","kind":"line","start":[30,-12],"end":[30,14]},
        {"id":"line-3","kind":"line","start":[30,14],"end":[-30,14]},{"id":"line-4","kind":"line","start":[-30,14],"end":[-30,-12]})", {});
    if (!window)
        return;
    auto &view = window->viewport();
    auto &mode = window->frame().sketchMode();
    auto &panel = *window->findChild<SketchTextPanel *>();
    const auto write = [&](const QString &words) {
        auto &line = panel.text().words();
        line.selectAll();
        line.insert(words);
        emit line.textEdited(line.text());
    };
    if (state == NOT_HERE) {
        const QByteArray letters = R"([{"char":"T","advance":1,"outlines":[[[0,0,0.8,0],[0.8,0,0.8,1],[0.8,1,0,1],[0,1,0,0]]]}])";
        if (!runCommand(project, "add_sketch_text", R"({"feature":"sketch-1","words":"T","font":"Workshop Stencil","letters":)" + letters + R"(,"at":[0,0],"height":10})"))
            return;
        settleLayout();
        if (font_letters::isInstalled(u"Workshop Stencil"_s) || mode.sketch()->texts.empty())
            return;
        mode.text().edit(mode.sketch()->texts.front().line);
        settleLayout();
        write(u"TOAST"_s);
    } else {
        mode.useTool(u"text"_s);
        const auto at = view.camera().project(mode.sketch()->place.at({0, -4}), {double(view.width()), double(view.height())}).at;
        for (const auto type : {QEvent::MouseMove, QEvent::MouseButtonPress, QEvent::MouseButtonRelease}) {
            const auto button = type == QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton;
            QMouseEvent event(type, {at.x, at.y}, view.mapToGlobal(QPointF(at.x, at.y)), button, type == QEvent::MouseButtonPress ? Qt::LeftButton : Qt::NoButton, {});
            QApplication::sendEvent(&view, &event);
        }
        settleLayout();
        panel.alignButton(u"centre"_s).click();
        if (state == LACKS) {
            static const int id = QFontDatabase::addApplicationFont(QStringLiteral(HACKCAD_TEST_FONTS "/boxes.ttf"));
            if (id < 0)
                return;
            font_letters::choose(panel.text().font(), u"HackCAD Test Boxes"_s);
        }
        if (state != EMPTY)
            write(state == LACKS ? u"Maß"_s : u"POCKET"_s);
    }
    settleLayout();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-SKETCH-05"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{EMPTY, LACKS, NOT_HERE};
    screen.pictureStates = screen.states;
    screen.open = openText;
    return screen;
}());

} // namespace
