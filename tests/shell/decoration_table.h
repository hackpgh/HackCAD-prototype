// A panel of 200 x 200 x 19.05 mm in a woodworking project in inches, looked at from above, with mouse and keys, for the tests of what
// is put on a face: text, drawings and scales (viewport_artwork_test) and inlays (viewport_inlay_test), and for the pictures of these screens.
#pragma once

#include "app_window.h"
#include "edge_pick.h"
#include "joinery_table.h"
#include "selection.h"
#include "tool_register.h"
#include "value_field.h"
#include "viewport.h"
#include "waiting.h"

#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFile>
#include <QJsonArray>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMimeData>
#include <QMouseEvent>
#include <QScrollArea>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>

#include <cmath>
#include <utility>
#include <vector>

namespace decoration_table {

using namespace Qt::StringLiterals;
using joinery_table::run;

constexpr double TOP = 19.05; ///< Height of the face, in mm.

// The panel and the mouse in a window that somebody else has.
struct TableWindow {
    Project &project;
    StartWindow &window;
    Viewport &view = window.viewport();
    QTemporaryDir folder;

    TableWindow(Project &project, StartWindow &window) : project(project), window(window) {}

    // The panel, with a width, a depth and a thickness.
    bool panel(double width, double depth, double thick = TOP, const QString &name = u"Panel"_s) const {
        return run(project, u"create_part"_s, {{u"name"_s, name}}) &&
               run(project, u"add_extrude"_s, {{u"part"_s, u"part-1"_s}, {u"width"_s, width}, {u"depth"_s, depth}, {u"distance"_s, thick}}) && rebuilt(project);
    }
    // Straight from above, so that the whole panel is in the picture.
    void look(double height = 260) {
        const auto direction = render::direction(render::StandardView::top);
        view.setCamera({{100, 100, 0}, direction.azimuth, direction.elevation, height, false});
        settleLayout();
    }
    QPointF seen(double x, double y, double z = TOP) const {
        const auto at = view.camera().project({x, y, z}, {double(view.width()), double(view.height())}).at;
        return {at.x, at.y};
    }
    void mouse(QEvent::Type type, const QPointF &place, Qt::MouseButton button, Qt::MouseButtons buttons) const {
        QMouseEvent event(type, place, view.mapToGlobal(place), button, buttons, {});
        QApplication::sendEvent(&view, &event);
    }
    void click(const QPointF &at) const {
        mouse(QEvent::MouseMove, at, Qt::NoButton, Qt::NoButton);
        mouse(QEvent::MouseButtonPress, at, Qt::LeftButton, Qt::LeftButton);
        mouse(QEvent::MouseButtonRelease, at, Qt::LeftButton, Qt::NoButton);
    }
    void drag(const QPointF &from, const QPointF &to) const {
        mouse(QEvent::MouseMove, from, Qt::NoButton, Qt::NoButton);
        mouse(QEvent::MouseButtonPress, from, Qt::LeftButton, Qt::LeftButton);
        for (int i = 1; i <= 10; ++i)
            mouse(QEvent::MouseMove, from + (to - from) * i / 10, Qt::NoButton, Qt::LeftButton);
        mouse(QEvent::MouseButtonRelease, to, Qt::LeftButton, Qt::NoButton);
    }
    QString hint() const { return window.findChild<QLabel *>(u"hint"_s)->text(); }

    // A closed polygon in a sketch on the top face (whose middle is zero of the sketch), or an open one whose last line ends `gap` before the first; false when it failed.
    bool draw(const std::vector<std::pair<double, double>> &points, double gap = 0) {
        QJsonArray lines;
        for (std::size_t i = 0; i < points.size(); ++i) {
            const auto &from = points[i], &to = points[(i + 1) % points.size()];
            const bool last = i + 1 == points.size();
            lines.append(QJsonObject{{u"id"_s, u"line-%1"_s.arg(i + 1)}, {u"kind"_s, u"line"_s}, {u"start"_s, QJsonArray{from.first - 100, from.second - 100}},
                                     {u"end"_s, QJsonArray{to.first - 100 + (last ? gap : 0), to.second - 100}}});
        }
        return run(project, u"add_sketch"_s,
                   {{u"part"_s, u"part-1"_s}, {u"attachment"_s, QJsonObject{{u"face"_s, top()}}}, {u"entities"_s, lines}, {u"constraints"_s, QJsonArray()}}) &&
               rebuilt(project);
    }
    // The top face as a reference.
    QJsonObject top() const {
        const auto &region = project.parts().first().features.first();
        return {{u"feature"_s, region.id}, {u"path"_s, region.id + u"/region(line-1,line-2,line-3,line-4)/end"_s}};
    }
    // A file with this text, to drop or to choose.
    QString file(const QString &name, const QByteArray &text) const {
        QFile out(folder.filePath(name));
        if (!out.open(QIODevice::WriteOnly) || out.write(text) != text.size())
            return {};
        return out.fileName();
    }
    // Drops a file on the view; whether something took it.
    bool drop(const QString &path, const QPointF &at) const {
        QMimeData data;
        data.setUrls({QUrl::fromLocalFile(path)});
        QDragEnterEvent enter(at, Qt::CopyAction, &data, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(&view, &enter);
        QDropEvent drop(at, Qt::CopyAction, &data, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(&view, &drop);
        settleLayout(); // the file is read after the drop
        return enter.isAccepted() && drop.isAccepted();
    }
};

struct TableApp {
    AppWindow app;
    explicit TableApp(const QString &type) : app({}, type) {}
};

// The panel in a window of its own.
struct Table : TableApp, TableWindow {
    explicit Table(const QString &type = u"woodworking"_s, double thick = TOP, double side = 200) : TableApp(type), TableWindow(app.project, app.window) {
        app.settings.setShowsGrid(false);
        TableWindow::panel(side, side, thick);
        look();
    }
};

// Whether all fields of a panel are to be seen at the usual width of Properties, not cut off at a side.
inline bool isWholeIn(const QWidget &panel) {
    const auto *scroll = panel.findChild<QScrollArea *>();
    return scroll && scroll->widget()->width() <= scroll->viewport()->width();
}

inline void type(ValueField &field, const QString &text) {
    field.line()->setFocus();
    field.line()->selectAll();
    QTest::keyClicks(field.line(), text);
    QTest::keyClick(field.line(), Qt::Key_Tab);
}

inline std::vector<std::pair<double, double>> star(double across) {
    // The compass rose of the design: four long points, four short ones and the notches between them.
    std::vector<std::pair<double, double>> points;
    for (int i = 0; i < 16; ++i) {
        const double r = (i % 2 ? 0.316 : i % 4 ? 0.634 : 1) * across / 2, angle = 0.39269908169872414 * i;
        points.emplace_back(100 + r * std::cos(angle), 100 + r * std::sin(angle));
    }
    return points;
}

inline QJsonObject maple(double thick = 3.175) {
    return {{u"id"_s, u"maple-1-8"_s}, {u"name"_s, u"Maple 1/8 in"_s}, {u"form"_s, u"board"_s}, {u"material"_s, u"Maple"_s},
            {u"values"_s, QJsonObject{{u"thickness"_s, thick}, {u"width"_s, 152.4}, {u"length"_s, 609.6}}}};
}

} // namespace decoration_table
