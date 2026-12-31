// What the tests of the 3D view share: a window with a block in it that input is simulated on, and colour helpers for the
// pictures it draws (R-VIEW-001 to R-VIEW-003). Used by viewport_render_test, viewport_camera_test and viewport_pick_test.
#pragma once

#include "graphics.h"
#include "left_behind.h"
#include "start_window.h"
#include "viewport.h"

#include "../render/meshes.h"

#include <QGuiApplication>
#include <QNativeGestureEvent>
#include <QPointingDevice>
#include <QWheelEvent>
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <map>

using render::Item;
using render::Kind;
using render::StandardView;
using render::Vec2;
using render::Vec3;

inline double degrees(const Vec3 &a, const Vec3 &b) { return std::atan2(length(cross(a, b)), dot(a, b)) * 57.29577951308232; }

inline double apart(const QPointF &a, const Vec2 &b) { return std::hypot(a.x() - b.x, a.y() - b.y); }

// What a body holds, in mm³, from its triangles.
inline double volumeOf(const render::Body &body) {
    double sum = 0;
    for (std::size_t i = 0; i + 2 < body.triangles.size(); i += 3) {
        const auto at = [&](std::size_t n) {
            const auto &p = body.vertices[body.triangles[n]].position;
            return Vec3{p[0], p[1], p[2]};
        };
        sum += dot(at(i), cross(at(i + 1), at(i + 2))) / 6;
    }
    return sum;
}

// A window with a block from the core in it.
struct Opened {
    Project project;
    Settings settings{};
    StartWindow window{project, settings};
    Viewport &view = window.viewport();

    explicit Opened(const QByteArray &sizes = R"("width":40,"depth":20,"distance":10)", QSize size = {1280, 800}) {
        settings.setShowsGrid(false); // these tests read the bodies from the picture; viewport_grid_test has the ground grid
        project.create(QStringLiteral("print3d")); // otherwise the start screen shows
        if (!sizes.isEmpty()) {
            runCommand(project, "create_part", R"({"name":"Block"})");
            runCommand(project, "add_extrude", R"({"part":"part-1",)" + sizes + "}");
        }
        window.resize(size);
        window.show();
    }

    render::Size size() const { return {double(view.width()), double(view.height())}; }
    QPointF seen(const Vec3 &point) const {
        const auto at = view.camera().project(point, size()).at;
        return {at.x, at.y};
    }
    // Looks at a block of 40 mm in a fixed way, whatever the window did before.
    void look(StandardView from, const Vec3 &centre, double height, bool perspective = true) {
        const auto direction = render::direction(from);
        view.setCamera({centre, direction.azimuth, direction.elevation, height, perspective});
    }
    void mouse(QEvent::Type type, const QPointF &at, Qt::MouseButton button, Qt::MouseButtons buttons, Qt::KeyboardModifiers keys = {}) {
        QMouseEvent event(type, at, view.mapToGlobal(at), button, buttons, keys);
        QApplication::sendEvent(&view, &event);
    }
    void drag(Qt::MouseButton button, const QPointF &from, const QPointF &to, Qt::KeyboardModifiers keys = {}) {
        mouse(QEvent::MouseButtonPress, from, button, button, keys);
        for (int i = 1; i <= 10; ++i)
            mouse(QEvent::MouseMove, from + (to - from) * i / 10, Qt::NoButton, button, keys);
        mouse(QEvent::MouseButtonRelease, to, button, Qt::NoButton, keys);
    }
    void move(const QPointF &at) { mouse(QEvent::MouseMove, at, Qt::NoButton, Qt::NoButton); }
    void click(const QPointF &at, Qt::KeyboardModifiers keys = {}) {
        move(at);
        mouse(QEvent::MouseButtonPress, at, Qt::LeftButton, Qt::LeftButton, keys);
        mouse(QEvent::MouseButtonRelease, at, Qt::LeftButton, Qt::NoButton, keys);
    }
    void doubleClick(const QPointF &at) {
        click(at);
        mouse(QEvent::MouseButtonDblClick, at, Qt::LeftButton, Qt::LeftButton);
        mouse(QEvent::MouseButtonRelease, at, Qt::LeftButton, Qt::NoButton);
    }
    void wheel(const QPointF &at, int steps, Qt::KeyboardModifiers keys = {}) { wheelBy(at, {0, 120 * steps}, keys); }
    // A wheel as each system gives it: some turn its step sideways while Shift or Alt is held.
    void wheelBy(const QPointF &at, const QPoint &angle, Qt::KeyboardModifiers keys) {
        QWheelEvent event(at, view.mapToGlobal(at), {}, angle, Qt::NoButton, keys, Qt::NoScrollPhase, false);
        QApplication::sendEvent(&view, &event);
    }
    // One event of a two-finger drag; Qt on a Mac gives two eighths of a degree for a pixel.
    void finger(const QPointF &at, const QPoint &by, Qt::ScrollPhase phase, Qt::KeyboardModifiers keys = {}) {
        QWheelEvent event(at, view.mapToGlobal(at), by, by * 2, Qt::NoButton, keys, phase, false);
        QApplication::sendEvent(&view, &event);
    }
    // A whole two-finger drag.
    void fingers(const QPointF &at, const QPoint &by, Qt::KeyboardModifiers keys = {}) {
        finger(at, {}, Qt::ScrollBegin, keys);
        finger(at, by, Qt::ScrollUpdate, keys);
        finger(at, {}, Qt::ScrollEnd, keys);
    }
    void pinch(const QPointF &at, double by) {
        QNativeGestureEvent event(Qt::ZoomNativeGesture, QPointingDevice::primaryPointingDevice(), 2, at, at, view.mapToGlobal(at), by, {});
        QApplication::sendEvent(&view, &event);
    }
    const std::vector<Item> &selected() { return window.selection().items(); }
};

// How far two colours are apart at most, in one of red, green and blue.
inline int difference(QRgb a, QRgb b) {
    return std::max({std::abs(qRed(a) - qRed(b)), std::abs(qGreen(a) - qGreen(b)), std::abs(qBlue(a) - qBlue(b))});
}

// The colours of an image that cover more than a part of it, the most frequent first. Rounding may split one into two neighbours.
inline std::vector<std::pair<int, QRgb>> mainColours(const QImage &image, double part) {
    std::map<QRgb, int> counts;
    for (int y = 0; y < image.height(); ++y)
        for (int x = 0; x < image.width(); ++x)
            ++counts[image.pixel(x, y)];
    std::vector<std::pair<int, QRgb>> all, found;
    for (const auto &[colour, count] : counts)
        all.emplace_back(count, colour);
    std::sort(all.rbegin(), all.rend());
    for (const auto &[count, colour] : all) {
        const auto same = std::find_if(found.begin(), found.end(), [colour = colour](const auto &f) { return difference(f.second, colour) <= 2; });
        if (same == found.end())
            found.emplace_back(count, colour);
        else
            same->first += count;
    }
    std::erase_if(found, [&](const auto &f) { return f.first <= part * image.width() * image.height(); });
    return found;
}

// Whether a pixel within `reach` of a place has about this colour.
inline bool hasColour(const QImage &image, const QPointF &at, const QColor &colour, int reach = 1, int tolerance = 12) {
    for (int y = int(at.y()) - reach; y <= int(at.y()) + reach; ++y)
        for (int x = int(at.x()) - reach; x <= int(at.x()) + reach; ++x)
            if (image.valid(x, y) && difference(image.pixel(x, y), colour.rgb()) <= tolerance)
                return true;
    return false;
}

// A row of a test for each way to draw the bodies; its column is an int, "display".
inline void everyDisplay() {
    QTest::addColumn<int>("display");
    QTest::newRow("shaded") << int(render::Display::shaded);
    QTest::newRow("shaded with edges") << int(render::Display::shaded_edges);
    QTest::newRow("wireframe") << int(render::Display::wireframe);
    QTest::newRow("x-ray") << int(render::Display::xray);
}

// The box around all that is not background.
inline QRect shape(const QImage &image, const QColor &background) {
    QRect found;
    for (int y = 0; y < image.height(); ++y)
        for (int x = 0; x < image.width(); ++x)
            if (difference(image.pixel(x, y), background.rgb()) > 40)
                found |= QRect(x, y, 1, 1);
    return found;
}

inline double contrast(const QColor &a, const QColor &b) {
    const auto luminance = [](const QColor &colour) {
        const auto linear = [](double part) { return part <= 0.04045 ? part / 12.92 : std::pow((part + 0.055) / 1.055, 2.4); };
        return 0.2126 * linear(colour.redF()) + 0.7152 * linear(colour.greenF()) + 0.0722 * linear(colour.blueF());
    };
    const auto [dark, light] = std::minmax({luminance(a), luminance(b)});
    return (light + 0.05) / (dark + 0.05);
}

// The first slot of each: skipped, and not passed, on a computer without a graphics device (or failed, where one is required).
#define VIEWPORT_INIT_TEST_CASE(Class) \
void Class::initTestCase() { \
    const auto missing = missingGraphics(); \
    if (missing.isEmpty()) { \
        render::Renderer renderer; \
        QVERIFY(renderer.start({})); \
        qInfo() << "Drawing with" << renderer.device()->name.c_str() << (renderer.device()->software ? "(software)" : ""); \
        return; \
    } \
    if (graphicsRequired()) \
        QFAIL(qPrintable(missing)); \
    QSKIP(qPrintable(missing)); \
}
