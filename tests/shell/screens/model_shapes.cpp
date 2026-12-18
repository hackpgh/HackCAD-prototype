// The tools Sweep, Revolve and Loft with their profile picked (SCR-MODEL-13): the panel in the properties, before Enter. The
// mockup's state is a sweep of a round profile along two lines; "revolve" turns a rectangle about its one construction line, and
// "loft" has three squares picked, the last out of order.
#include "screen_states.h"

#include "left_behind.h"
#include "project.h"
#include "sketch_canvas.h"
#include "start_window.h"
#include "tool_register.h"
#include "viewport.h"

#include <QApplication>
#include <QtTest>

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

QByteArray line(int n, double ax, double ay, double bx, double by, bool construction = false) {
    return u"{\"id\":\"line-%1\",\"kind\":\"line\",%2\"start\":[%3,%4],\"end\":[%5,%6]}"_s.arg(n)
        .arg(construction ? u"\"construction\":true,"_s : QString())
        .arg(ax).arg(ay).arg(bx).arg(by)
        .toUtf8();
}

QByteArray square(double half) {
    return line(1, -half, -half, half, -half) + ',' + line(2, half, -half, half, half) + ',' + line(3, half, half, -half, half) + ','
           + line(4, -half, half, -half, -half);
}

QByteArray sketch(const QByteArray &entities, double height = 0) {
    return R"({"part":"part-1","constraints":[],"attachment":{"plane":"top","offset":)" + QByteArray::number(height) + R"(},"entities":[)"
           + entities + "]}";
}

void openShape(Opened &opened, const QString &state) {
    auto &project = *opened.project;
    project.create(Project::Start{u"print3d"_s, u"lamp"_s, {}, {}});
    runCommand(project, "set_units", R"({"units":"mm"})");
    runCommand(project, "create_part", R"({"name":"Shade"})");
    // Where each click goes, in the sketch it is in.
    QList<std::pair<QString, std::pair<double, double>>> clicks;
    QString tool;
    if (state == u"revolve") {
        tool = u"revolve"_s;
        if (!runCommand(project, "add_sketch", sketch(line(1, 10, 0, 20, 0) + ',' + line(2, 20, 0, 20, 30) + ',' + line(3, 20, 30, 10, 30)
                                                      + ',' + line(4, 10, 30, 10, 0) + ',' + line(5, 0, -5, 0, 35, true))))
            return;
        clicks = {{u"sketch-1"_s, {15, 15}}};
    } else if (state == u"loft") {
        tool = u"loft"_s;
        for (const auto &[half, height] : {std::pair{10.0, 0.0}, std::pair{4.0, 60.0}, std::pair{7.0, 30.0}})
            if (!runCommand(project, "add_sketch", sketch(square(half), height)))
                return;
        clicks = {{u"sketch-1"_s, {-9, -9}}, {u"sketch-2"_s, {0, 0}}, {u"sketch-3"_s, {-6, -6}}};
    } else {
        tool = u"sweep"_s;
        if (!runCommand(project, "add_sketch", sketch(line(1, 0, 0, 30, 0) + ',' + line(2, 30, 0, 30, 30))))
            return;
        clicks = {{u"sketch-1"_s, {15, 0}}, {u"sketch-1"_s, {30, 15}}};
    }
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    auto &view = window->viewport();
    if (!QTest::qWaitFor([&] { return !view.isMoving(); }))
        return;
    const auto direction = render::direction(render::StandardView::top);
    view.setCamera({{15, 15, 0}, direction.azimuth, direction.elevation, 60, false});
    QApplication::processEvents();
    window->tools().start(tool); // as R does over the view, or the button
    QApplication::processEvents();
    for (const auto &[id, at] : std::as_const(clicks)) {
        const auto seen = view.camera().project(readSketch(project, id)->place.at({at.first, at.second}),
            {double(view.width()), double(view.height())}).at;
        const QPointF point(seen.x, seen.y);
        QMouseEvent move(QEvent::MouseMove, point, view.mapToGlobal(point), Qt::NoButton, Qt::NoButton, {});
        QApplication::sendEvent(&view, &move);
        QMouseEvent press(QEvent::MouseButtonPress, point, view.mapToGlobal(point), Qt::LeftButton, Qt::LeftButton, {});
        QApplication::sendEvent(&view, &press);
        QMouseEvent release(QEvent::MouseButtonRelease, point, view.mapToGlobal(point), Qt::LeftButton, Qt::NoButton, {});
        QApplication::sendEvent(&view, &release);
        QApplication::processEvents();
    }
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-MODEL-13"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{u"revolve"_s, u"loft"_s};
    screen.pictureStates = QStringList{u"loft"_s};
    screen.open = openShape;
    return screen;
}());

} // namespace
