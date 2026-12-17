// Split view (SCR-MODEL-03): a block with three pockets in seven steps, the split open on step 4, the second pocket.
#include "screen_states.h"

#include "left_behind.h"
#include "project.h"
#include "split_view.h"
#include "start_window.h"
#include "step_views.h"
#include "viewport.h"
#include "workspace_frame.h"

#include <QApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

QByteArray number(double value) { return QByteArray::number(value, 'g', 17); }

QByteArray rectangle(double x, double y, double w, double h) {
    const auto corner = [](double cx, double cy) { return "[" + number(cx) + "," + number(cy) + "]"; };
    const QByteArray corners[] = {corner(x, y), corner(x + w, y), corner(x + w, y + h), corner(x, y + h)};
    QByteArray all;
    for (int i = 0; i < 4; ++i)
        all += QByteArray(i ? "," : "") + R"({"id":"line-)" + QByteArray::number(i + 1) + R"(","kind":"line","start":)" + corners[i] +
               R"(,"end":)" + corners[(i + 1) % 4] + "}";
    return all;
}

bool sketch(Project &project, const QByteArray &entities) {
    return runCommand(project, "add_sketch", R"({"part":"part-1","entities":[)" + entities + R"(],"constraints":[]})");
}

// A pocket from the top of the block down.
bool cut(Project &project, const QByteArray &sketch, double depth) {
    const auto text = project.query(u"sketch"_s, R"({"sketch":")" + sketch + "\"}");
    const auto regions = QJsonDocument::fromJson(text.value_or(QByteArray())).object()[u"regions"_s].toArray();
    return !regions.isEmpty() &&
           runCommand(project, "add_extrude", R"({"part":"part-1","sketch":")" + sketch + R"(","regions":[")" +
                                                  regions[0][u"name"_s].toString().toUtf8() +
                                                  R"("],"operation":"cut","reverse":true,"offset":-20,"distance":)" + number(depth) + "}");
}

void openSplit(Opened &opened, const QString &) {
    auto &project = *opened.project;
    project.create(Project::Start{u"machining"_s, u"pocketed block"_s, {}, {}});
    runCommand(project, "set_units", R"({"units":"mm"})");
    runCommand(project, "create_part", R"({"name":"Block"})");
    if (!runCommand(project, "add_extrude", R"({"part":"part-1","width":60,"depth":40,"distance":20})") ||
        !sketch(project, rectangle(6, 6, 14, 10)) || !sketch(project, rectangle(26, 6, 14, 10)) || !cut(project, "sketch-1", 4) ||
        !cut(project, "sketch-2", 6) || !sketch(project, rectangle(6, 22, 34, 10)) || !cut(project, "sketch-3", 3))
        return;
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    auto &view = window->viewport();
    if (!QTest::qWaitFor([&] { return !view.isMoving(); }))
        return;
    auto *views = window->frame().modes().find<StepViews>();
    if (!views || !QTest::qWaitFor([&] { return views->pictures().shapes().steps.size() == 7 && !views->pictures().isReading(); }))
        return;
    (void)QTest::qWaitFor([&] { // the pictures of the history bar
        for (const auto &step : views->pictures().shapes().steps)
            if (const auto picture = views->pictures().picture(step.id); step.isBuilt() && (picture.image.isNull() || picture.pending))
                return false;
        return true;
    }, 10000);
    views->split().open(u"extrude-2"_s); // as V does over step 4 of the history bar
    QApplication::processEvents();
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-MODEL-03"_s;
    screen.needsGraphics = true;
    screen.open = openSplit;
    return screen;
}());

} // namespace
