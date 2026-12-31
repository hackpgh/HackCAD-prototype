/**
 * @file
 * The clamps on a blank, or the jaws of the vise, as see-through boxes in the view (R-CAM-022).
 */
#pragma once

#include "box_shape.h"
#include "vec.h"

#include <QJsonValue>
#include <QList>

#include <vector>

struct ViewColours;

/** A box in the model. */
struct SimulatedBox {
    render::Vec3 low, high;

    /** From a box of the core, with its fields `low` and `high`. */
    static SimulatedBox from(const QJsonValue &read);
    /** All boxes of a list of the core. */
    static QList<SimulatedBox> listFrom(const QJsonValue &read);
};

/** What holds the blank, ready to draw. */
class HoldShapes {
public:
    void set(const QList<SimulatedBox> &holds);
    void clear() { m_shapes.clear(); }
    void draw(render::View &view, const ViewColours &colours) const;

private:
    std::vector<BoxShape> m_shapes;
};
