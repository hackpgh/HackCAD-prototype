// The Sketches panel (SCR-SKETCH-06) of a pocket arcade: four sketches in two parts, "Button grid 2×2" selected with Use here
// under the list; the same with a sketch open (E4); the copy of the grid being placed on the case (E6); a new project (S1) and filters that hide everything (S2).
#include "screen_states.h"

#include "camera.h"
#include "left_behind.h"
#include "project.h"
#include "sketch_copy_mode.h"
#include "sketch_mode.h"
#include "start_window.h"
#include "viewport.h"
#include "workspace_frame.h"

#include <QApplication>
#include <QComboBox>
#include <QList>
#include <QMouseEvent>
#include <QPointF>
#include <QPushButton>
#include <QTabWidget>
#include <QTest>
#include <QTreeWidget>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

const QString PLACING = u"placing"_s, EMPTY = u"empty"_s, NO_MATCH = u"no match"_s, SKETCH_OPEN = u"a sketch open"_s;

QByteArray outline(double width, double depth) {
    QByteArray lines;
    const double x[] = {0, width, width, 0}, y[] = {0, 0, depth, depth};
    for (int i = 0; i < 4; ++i)
        lines += QByteArray(i ? "," : "") + R"({"id":"line-)" + QByteArray::number(i + 1) + R"(","kind":"line","start":[)" +
                 QByteArray::number(x[i]) + ',' + QByteArray::number(y[i]) + R"(],"end":[)" + QByteArray::number(x[(i + 1) % 4]) + ',' +
                 QByteArray::number(y[(i + 1) % 4]) + "]}";
    return lines;
}

QByteArray holes(const QList<QPointF> &centres, double radius) {
    QByteArray all;
    for (qsizetype i = 0; i < centres.size(); ++i)
        all += QByteArray(i ? "," : "") + R"({"id":"circle-)" + QByteArray::number(i + 1) + R"(","kind":"circle","center":[)" +
               QByteArray::number(centres[i].x()) + ',' + QByteArray::number(centres[i].y()) + R"(],"radius":)" + QByteArray::number(radius) + '}';
    return all;
}

bool sketch(Project &project, const char *part, const QByteArray &entities, int number, const char *name) {
    return runCommand(project, "add_sketch", R"({"part":")" + QByteArray(part) + R"(","entities":[)" + entities + R"(],"constraints":[]})") &&
           runCommand(project, "rename_feature", R"({"feature":"sketch-)" + QByteArray::number(number) + R"(","name":")" + name + "\"}");
}

// The case is a box of 80 x 50 x 20 mm made from its openings' outline; the grid and the board are in the main board.
bool fill(Project &project) {
    project.create(Project::Start{u"print3d"_s, u"pocket arcade"_s, {}, {}});
    return runCommand(project, "create_part", R"({"name":"Case"})") && runCommand(project, "create_part", R"({"name":"Main board"})") &&
           sketch(project, "part-1", outline(80, 50), 1, "Case openings") &&
           runCommand(project, "add_extrude", R"({"part":"part-1","sketch":"sketch-1","regions":["line-1+line-2+line-3+line-4"],"distance":"20"})") &&
           sketch(project, "part-1", holes({{20, 25}, {14, 25}, {26, 25}}, 2), 2, "Speaker holes") &&
           sketch(project, "part-2", holes({{0, 6}, {6, 0}, {0, -6}, {-6, 0}}, 2.5), 3, "Button grid 2×2") &&
           sketch(project, "part-2", outline(60, 40), 4, "Board outline");
}

void openPanel(Opened &opened, const QString &state) {
    if (state != EMPTY && !fill(*opened.project))
        return;
    if (state == EMPTY)
        opened.project->create(u"print3d"_s);
    auto window = std::make_unique<StartWindow>(*opened.project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    window->frame().setWorkspace(WorkspaceFrame::Model);
    window->findChild<QTabWidget *>(u"SCR-SHELL-02.E5"_s)->setCurrentIndex(1); // the Sketches tab
    // from above, the selected grid in the middle: its label in the view stays where it is when the letters grow
    const auto above = render::direction(render::StandardView::top);
    window->viewport().setCamera({{0, 0, 0}, above.azimuth, above.elevation, 160, false});
    auto *cards = window->findChild<QTreeWidget *>(u"sketches"_s);
    if (state == SKETCH_OPEN) { // E4: the board's outline is edited while the grid is selected
        window->frame().sketchMode().open(u"sketch-4"_s);
        if (!QTest::qWaitFor([&] { return !window->viewport().isMoving(); }))
            return;
    }
    for (int i = 0; state != EMPTY && i < cards->topLevelItemCount(); ++i)
        if (cards->topLevelItem(i)->data(0, Qt::UserRole).toString() == u"sketch-3"_s)
            cards->setCurrentItem(cards->topLevelItem(i));
    if (state == NO_MATCH) { // the main board's sketches that are used: none, only the case's outline is
        auto *part = window->findChild<QComboBox *>(u"sketchPart"_s);
        part->setCurrentIndex(part->findText(u"Main board"_s));
        QTest::mouseClick(window->findChild<QPushButton *>(u"sketchUsed"_s), Qt::LeftButton);
    }
    if (state == PLACING) {
        auto &view = window->viewport();
        QTest::mouseClick(window->findChild<QPushButton *>(u"useCopy"_s), Qt::LeftButton);
        const auto top = view.camera().project({30, 20, 20}, {double(view.width()), double(view.height())}).at;
        const QPointF at(top.x, top.y);
        for (const auto type : {QEvent::MouseButtonPress, QEvent::MouseButtonRelease}) {
            QMouseEvent click(type, at, view.mapToGlobal(at), Qt::LeftButton, type == QEvent::MouseButtonPress ? Qt::LeftButton : Qt::NoButton, {});
            QApplication::sendEvent(&view, &click);
        }
        const auto *copying = window->frame().modes().find<SketchCopyMode>();
        if (!copying || !QTest::qWaitFor([copying] { return copying->isPlacing(); }, 5000))
            return;
    }
    QApplication::processEvents();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-SKETCH-06"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{PLACING, EMPTY, NO_MATCH, SKETCH_OPEN};
    screen.pictureStates = QStringList{EMPTY, NO_MATCH};
    screen.open = openPanel;
    return screen;
}());

} // namespace
