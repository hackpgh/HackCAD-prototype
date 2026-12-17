// Project ▸ From part (DLG-SKETCH-04): the plate's sketch open over a rail with eleven named features, three of them ticked, the pointer
// on "Mounting holes (4)"; and a part without named features.
#include "screen_states.h"

#include "left_behind.h"
#include "named_features_card.h"
#include "project.h"
#include "sketch_from_part.h"
#include "sketch_mode.h"
#include "start_window.h"
#include "tool_register.h"
#include "viewport.h"
#include "workspace_frame.h"

#include <QApplication>
#include <QCheckBox>
#include <QEnterEvent>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

QByteArray number(double value) { return QByteArray::number(value, 'g', 17); }
QByteArray pair(double x, double y) { return "[" + number(x) + "," + number(y) + "]"; }

QByteArray rectangle(double x0, double y0, double x1, double y1) {
    const QByteArray corners[] = {pair(x0, y0), pair(x1, y0), pair(x1, y1), pair(x0, y1)};
    QByteArray all;
    for (int i = 0; i < 4; ++i)
        all += QByteArray(i ? "," : "") + R"({"id":"line-)" + QByteArray::number(i + 1) + R"(","kind":"line","start":)" + corners[i] +
               R"(,"end":)" + corners[(i + 1) % 4] + "}";
    return all;
}

QByteArray circles(const QList<QPair<double, double>> &centres, double radius) {
    QByteArray all;
    for (qsizetype i = 0; i < centres.size(); ++i)
        all += QByteArray(i ? "," : "") + R"({"id":"circle-)" + QByteArray::number(i + 1) + R"(","kind":"circle","center":)" +
               pair(centres[i].first, centres[i].second) + R"(,"radius":)" + number(radius) + "}";
    return all;
}

// A sketch of these shapes in a part, extruded or cut whole; the extrude's id, or nothing.
struct Builder {
    Project &project;
    int sketches = 0, extrudes = 0;

    QString step(const char *part, const QByteArray &shapes, double distance, const QByteArray &more) {
        if (!runCommand(project, "add_sketch", R"({"part":")" + QByteArray(part) + R"(","entities":[)" + shapes + R"(],"constraints":[]})"))
            return {};
        const auto sketch = "sketch-" + QByteArray::number(++sketches);
        QByteArray names;
        const auto text = project.query(u"sketch"_s, R"({"sketch":")" + sketch + "\"}");
        for (const auto &region : QJsonDocument::fromJson(text.value_or(QByteArray())).object()[u"regions"_s].toArray())
            names += (names.isEmpty() ? "\"" : ",\"") + region[u"name"_s].toString().toUtf8() + "\"";
        if (!runCommand(project, "add_extrude", R"({"part":")" + QByteArray(part) + R"(","sketch":")" + sketch + R"(","regions":[)" + names +
                                                    "],\"distance\":" + number(distance) + more + "}"))
            return {};
        return u"extrude-"_s + QString::number(++extrudes);
    }
    bool cut(const char *part, const QByteArray &shapes, const char *name) {
        const auto made = step(part, shapes, 20, R"(,"operation":"cut")");
        return !made.isEmpty() &&
               runCommand(project, "rename_feature", R"({"feature":")" + made.toUtf8() + R"(","name":")" + QByteArray(name) + "\"}");
    }
};

// The plate's sketch first (sketch-1), then a rail of 160 x 20 x 20 under it with its eleven cuts, and a bare box beside it.
void openFromPart(Opened &opened, const QString &state) {
    auto &project = *opened.project;
    project.create(Project::Start{u"machining"_s, u"cast side plate"_s, {}, {}});
    runCommand(project, "set_units", R"({"units":"mm"})");
    runCommand(project, "create_part", R"({"name":"Side plate"})");
    Builder make{project};
    if (!runCommand(project, "add_sketch", R"({"part":"part-1","entities":[)" + rectangle(-20, -30, 180, 40) + R"(],"constraints":[]})"))
        return;
    ++make.sketches;
    runCommand(project, "create_part", R"({"name":"Y rail, C-beam"})");
    const bool made = !make.step("part-2", rectangle(0, -10, 160, 10), 20, {}).isEmpty() &&
        make.cut("part-2", rectangle(10, -9, 150, -8), "Outer V-slot, left") && make.cut("part-2", rectangle(10, 8, 150, 9), "Outer V-slot, right") &&
        make.cut("part-2", rectangle(10, -5, 150, -4), "Inner V-slot, left") && make.cut("part-2", rectangle(10, 4, 150, 5), "Inner V-slot, right") &&
        make.cut("part-2", rectangle(20, -1, 70, 1), "Top V-slot") && make.cut("part-2", rectangle(90, -1, 140, 1), "Bottom V-slot") &&
        make.cut("part-2", circles({{8, 0}}, 1.5), "End holes") &&
        make.cut("part-2", circles({{30, 2.5}, {30, -2.5}, {130, 2.5}, {130, -2.5}}, 0.8), "Mounting holes") &&
        make.cut("part-2", circles({{80, 0}}, 2), "Centre bore") && make.cut("part-2", rectangle(2, -3, 4, 3), "Left end") &&
        make.cut("part-2", rectangle(156, -3, 158, 3), "Right end");
    runCommand(project, "create_part", R"({"name":"Spacer block"})");
    if (!made || make.step("part-3", rectangle(0, 20, 20, 35), 10, {}).isEmpty())
        return;
    for (const char *feature : {"extrude-2", "extrude-3", "extrude-9"}) // S2: these are in the sketch already
        runCommand(project, "project_feature", R"({"feature":"sketch-1","named":")" + QByteArray(feature) + R"(","on":true})");
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    auto &view = window->viewport();
    window->frame().sketchMode().open(u"sketch-1"_s);
    if (!QTest::qWaitFor([&] { return !view.isMoving(); }))
        return;
    window->tools().start(u"project_from_part"_s);
    auto *tool = window->findChild<SketchFromPart *>();
    const bool bare = state == u"empty";
    const auto seen = view.camera().project(bare ? render::Vec3{10, 27.5, 10} : render::Vec3{100, 0, 20}, {double(view.width()), double(view.height())}).at;
    if (!tool || !tool->list(bare ? u"part-3"_s : u"part-2"_s, QPoint(int(seen.x), int(seen.y))))
        return;
    if (!bare)
        for (auto *row : tool->card().rows())
            if (row->text() == u"Mounting holes (4)") { // I2: the pointer on it lights the holes on the rail
                QEnterEvent enter(QPointF(4, 4), row->mapTo(window.get(), QPointF(4, 4)), row->mapToGlobal(QPointF(4, 4)));
                QApplication::sendEvent(row, &enter);
            }
    QApplication::processEvents();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"DLG-SKETCH-04"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{u"empty"_s};
    screen.pictureStates = QStringList{u"empty"_s};
    screen.open = openFromPart;
    return screen;
}());

} // namespace
