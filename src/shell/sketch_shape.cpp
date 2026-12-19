#include "sketch_shape.h"

#include <QKeySequence>

#include <cstddef>
#include <limits>
#include <optional>
#include <vector>

using render::Vec2;

namespace {

bool is(const QString &tool, const char *name) { return tool == QLatin1String(name); }

} // namespace

QString SketchShape::name() const {
    if (tangent)
        return QStringLiteral("tangent_arc");
    if (centred && canBeCentred())
        return QLatin1String("centred_") + tool;
    return tool;
}

bool SketchShape::isClosedBy(const Vec2 &point, double reach) const {
    return is(tool, "spline") && points.size() > 2 && length(point - points.front()) <= reach;
}

std::size_t SketchShape::needed() const {
    if (is(tool, "spline"))
        return std::numeric_limits<std::size_t>::max();
    return (is(tool, "arc") && !tangent) || is(tool, "slot") || is(tool, "ellipse") ? 3 : 2;
}

QList<SketchShape::Size> SketchShape::sizes() const {
    if (points.empty())
        return {};
    if (tangent || is(tool, "arc"))
        return tangent || centred || points.size() > 1 ? QList<Size>{{tr("Radius")}} : QList<Size>{};
    if (is(tool, "line"))
        return {{tr("Length")}};
    if (is(tool, "circle"))
        return {{tr("Diameter")}};
    if (is(tool, "rectangle") && across)
        return {{tr("Width")}, {tr("From the edge to the middle")}};
    if (is(tool, "rectangle"))
        return {{tr("Width")}, {tr("Height")}};
    if (is(tool, "slot"))
        return {{tr("Length")}, {tr("Width")}};
    if (is(tool, "polygon"))
        return {{tr("Width")}, {tr("Sides"), true, 3, 64}}; // as the core allows
    if (is(tool, "ellipse"))
        return {{tr("Long axis")}, {tr("Short axis")}};
    return {};
}

std::optional<std::vector<Vec2>> SketchShape::finished(const Vec2 &next, bool allTyped) const {
    auto all = points;
    all.push_back(next);
    if (all.size() + 1 == needed() && allTyped && (is(tool, "slot") || is(tool, "ellipse"))) {
        const auto way = next - points[0];
        all.push_back(next + Vec2{-way.y, way.x}); // only the side counts, as both sizes are typed
    }
    if (all.size() < needed() && !is(tool, "spline"))
        return {};
    return all;
}

QString SketchShape::hint(bool isGoingOn) const {
    const auto stage = points.size();
    const auto control = QKeySequence(Qt::CTRL).toString(QKeySequence::NativeText).remove(QLatin1Char('+'));
    if (tangent)
        return tr("Let go where the arc ends");
    if (is(tool, "spline"))
        return stage == 0  ? tr("Click where the spline starts")
               : stage < 3 ? tr("Click the next point · Double-click or Enter ends the spline")
                           : tr("Click the next point, or the first one to close it · Double-click or Enter ends the spline");
    if (is(tool, "line"))
        return isGoingOn    ? tr("Click the next point, or drag from the last one for an arc · Double-click or Esc ends the lines")
               : stage == 0 ? tr("Click where the line starts, or drag from the end of a line for an arc")
                            : tr("Click where the line ends, or type its length");
    if (is(tool, "rectangle") && across && stage > 0)
        return tr("A slot right across the face: click, or type its width, then how far its middle is from the edge");
    if (is(tool, "rectangle"))
        return stage == 0 && centred ? tr("Click the centre")
               : stage == 0          ? tr("Click a corner, or hold %1 and click the centre").arg(control)
               : centred             ? tr("Click a corner, or type the width and the height")
                                     : tr("Click the opposite corner, or type the width and the height");
    if (is(tool, "circle"))
        return stage == 0 ? tr("Click the centre") : tr("Click a point of the circle, or type its diameter");
    if (is(tool, "arc") && centred)
        return stage == 0   ? tr("Click the centre")
               : stage == 1 ? tr("Click where the arc starts, or type its radius")
                            : tr("Click where the arc ends");
    if (is(tool, "arc"))
        return stage == 0   ? tr("Click where the arc starts, or hold %1 and click its centre").arg(control)
               : stage == 1 ? tr("Click a point on the way")
                            : tr("Click where the arc ends");
    if (is(tool, "slot"))
        return stage == 0   ? tr("Click the centre of one end")
               : stage == 1 ? tr("Click the centre of the other end, or type the length and the width")
                            : tr("Click how wide it is, or type it");
    if (is(tool, "polygon"))
        return stage == 0 ? tr("Click the centre") : tr("Click a corner, or type the width and the number of sides");
    if (is(tool, "ellipse"))
        return stage == 0   ? tr("Click the centre")
               : stage == 1 ? tr("Click the end of the long axis, or type both axes")
                            : tr("Click how wide it is, or type the short axis");
    return {};
}
