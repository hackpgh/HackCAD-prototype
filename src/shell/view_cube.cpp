#include "view_cube.h"

#include "interface_scale.h"
#include "theme.h"

#include <QPainter>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>

namespace {

using render::StandardView;
using render::Vec3;

constexpr double CORNER = 4.5; // radius in pixels at 100 %; a click a little beside it counts too

/** A side of the cube: outward, and the two directions in which its name is written. */
struct Side {
    StandardView view;
    const char *name;
    Vec3 outward, right, up;
};
constexpr std::array<Side, 6> SIDES{{
    {StandardView::front, QT_TRANSLATE_NOOP("ViewCube", "Front"), {0, -1, 0}, {1, 0, 0}, {0, 0, 1}},
    {StandardView::back, QT_TRANSLATE_NOOP("ViewCube", "Back"), {0, 1, 0}, {-1, 0, 0}, {0, 0, 1}},
    {StandardView::left, QT_TRANSLATE_NOOP("ViewCube", "Left"), {-1, 0, 0}, {0, -1, 0}, {0, 0, 1}},
    {StandardView::right, QT_TRANSLATE_NOOP("ViewCube", "Right"), {1, 0, 0}, {0, 1, 0}, {0, 0, 1}},
    {StandardView::top, QT_TRANSLATE_NOOP("ViewCube", "Top"), {0, 0, 1}, {1, 0, 0}, {0, 1, 0}},
    {StandardView::bottom, QT_TRANSLATE_NOOP("ViewCube", "Bottom"), {0, 0, -1}, {1, 0, 0}, {0, -1, 0}},
}};

/** The corners come after the sides in the numbers of the parts. */
Vec3 cornerOf(int part) {
    const int bits = part - int(SIDES.size());
    return {bits & 1 ? 1.0 : -1.0, bits & 2 ? 1.0 : -1.0, bits & 4 ? 1.0 : -1.0};
}
constexpr int PARTS = int(SIDES.size()) + 8;

/** Whether a part is on the near side of the cube; a corner is when one of its three sides is. */
bool isSeen(int part, const Vec3 &back) {
    if (part < int(SIDES.size()))
        return dot(SIDES[std::size_t(part)].outward, back) > 0.05;
    const Vec3 corner = cornerOf(part);
    return std::any_of(SIDES.begin(), SIDES.end(),
                       [&](const Side &side) { return dot(side.outward, corner) > 0 && dot(side.outward, back) > 0.05; });
}

render::Direction directionOf(int part) {
    if (part < int(SIDES.size()))
        return render::direction(SIDES[std::size_t(part)].view);
    const Vec3 c = cornerOf(part);
    return render::corner(int(c.x), int(c.y), int(c.z));
}

} // namespace

ViewCube::ViewCube(QWidget *parent) : QWidget(parent) { setScaledFixedSize(*this, {78, 78}); }

void ViewCube::setCamera(const render::Camera &camera) {
    if (camera.azimuth == m_camera.azimuth && camera.elevation == m_camera.elevation && camera.tilt == m_camera.tilt)
        return;
    m_camera = camera;
    update();
}

QPointF ViewCube::place(const Vec3 &point) const {
    const double scale = (width() / 2.0 - scaled(CORNER + 1)) / std::sqrt(3.0); // a corner can point straight at the side
    return {width() / 2.0 + dot(point, m_camera.right()) * scale, height() / 2.0 - dot(point, m_camera.up()) * scale};
}

int ViewCube::partAt(const QPointF &at) const {
    const Vec3 back = m_camera.back();
    for (int part = int(SIDES.size()); part < PARTS; ++part) {
        if (isSeen(part, back) && QLineF(place(cornerOf(part)), at).length() <= scaled(CORNER + 1.5))
            return part;
    }
    for (int part = 0; part < int(SIDES.size()); ++part) {
        const Side &side = SIDES[std::size_t(part)];
        if (!isSeen(part, back))
            continue;
        const QPolygonF shape{{place(side.outward - side.right - side.up), place(side.outward + side.right - side.up),
                               place(side.outward + side.right + side.up), place(side.outward - side.right + side.up)}};
        if (shape.containsPoint(at, Qt::OddEvenFill))
            return part;
    }
    return -1;
}

bool ViewCube::hover(const std::optional<QPointF> &at) {
    const int part = at ? partAt(*at) : -1;
    if (part == m_hovered)
        return false;
    m_hovered = part;
    update();
    return true;
}

std::optional<render::Direction> ViewCube::directionAt(const QPointF &at) const {
    const int part = partAt(at);
    return part < 0 ? std::nullopt : std::optional(directionOf(part));
}

std::optional<QPointF> ViewCube::placeOf(const render::Direction &direction) const {
    for (int part = 0; part < PARTS; ++part) {
        const auto mine = directionOf(part);
        if (mine.azimuth != direction.azimuth || mine.elevation != direction.elevation)
            continue;
        const auto at = place(part < int(SIDES.size()) ? SIDES[std::size_t(part)].outward : cornerOf(part));
        return partAt(at) == part ? std::optional(at) : std::nullopt;
    }
    return std::nullopt;
}

void ViewCube::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const auto colours = viewColours(palette());
    const Vec3 back = m_camera.back();
    for (int part = 0; part < int(SIDES.size()); ++part) {
        const Side &side = SIDES[std::size_t(part)];
        const double facing = dot(side.outward, back);
        if (!isSeen(part, back))
            continue;
        const bool current = facing > 0.9999;
        // A face that is seen at an angle is darker.
        auto ground = part == m_hovered ? colours.hoverFace : current ? colours.cubeCurrent : colours.cube;
        if (part != m_hovered && !current)
            ground = ground.darker(int(100 + 22 * (1 - facing)));
        painter.setPen(current ? QPen(colours.accent, scaled(2.0)) : QPen(colours.cubeEdge, scaled(1.0)));
        painter.setBrush(ground);
        painter.drawPolygon(QPolygonF{{place(side.outward - side.right - side.up), place(side.outward + side.right - side.up),
                                       place(side.outward + side.right + side.up), place(side.outward - side.right + side.up)}});
        if (facing < 0.25)
            continue; // too narrow to read
        painter.save();
        const QPointF middle = place(side.outward), right = place(side.outward + side.right) - middle,
                      up = place(side.outward + side.up) - middle;
        const double scale = (width() / 2.0 - scaled(CORNER + 1)) / std::sqrt(3.0);
        painter.setTransform(QTransform(right.x() / scale, right.y() / scale, -up.x() / scale, -up.y() / scale, middle.x(), middle.y()), true);
        auto font = painter.font();
        font.setPixelSize(scaled(11));
        painter.setFont(font);
        painter.setPen(colours.cubeText);
        painter.drawText(QRectF(-scale, -scale, 2 * scale, 2 * scale), Qt::AlignCenter, tr(side.name));
        painter.restore();
    }
    for (int part = int(SIDES.size()); part < PARTS; ++part) {
        if (!isSeen(part, back))
            continue;
        const bool hovered = part == m_hovered;
        painter.setPen(QPen(hovered ? colours.accent : colours.cubeEdge, scaled(1.0)));
        painter.setBrush(hovered ? colours.hoverFace : colours.corner);
        const double radius = scaled(hovered ? CORNER : CORNER - 1.3);
        painter.drawEllipse(place(cornerOf(part)), radius, radius);
    }
}
