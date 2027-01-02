/**
 * @file
 * The tools Revolve, Sweep and Loft: what they pick in the 3D view, their ghost, their panel, and the step they add (SCR-MODEL-13).
 */
#pragma once

#include "model_operation_mode.h"
#include "region_pick.h"
#include "revolve_axes.h"
#include "shape_panel.h"
#include "sketch_canvas.h"

#include <QPointF>
#include <QString>
#include <QStringList>

#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace render {
class Body;
} // namespace render

/**
 * One of the tools "revolve", "sweep" and "loft". While it is on, a click in the view picks what the tool takes next, the hint bar
 * asks for what is missing (S1), and a ghost shows the shape before it is added; Enter or OK adds one step, add_revolve, add_sweep or
 * add_loft, and selects it; Esc or Cancel leaves the project as it was. A step the core takes but cannot build is taken back after
 * the rebuild, and its reason stands in the panel.
 *
 * Revolve takes closed regions of one sketch and a line of it as the axis, chosen at once when the sketch has one construction line; the
 * X, Y and Z lines of the origin, drawn in the colours of the axis widget while the tool is on, and the x and y of the profile's sketch
 * can be clicked as the axis too, once the profile is picked. A click on what is not an axis, or on an axis outside the profile's plane,
 * makes the hint bar say what can be clicked.
 * Sweep takes a closed region, or a circle of the diameter in the panel, and connected curves of a sketch as its path. Loft takes
 * two or more regions, in the order of the list in the panel.
 */
class ShapeMode : public ModelOperationMode {
    Q_OBJECT
public:
    using Kind = ShapePanel::Kind;

    /** Joins the list of the host, and makes the tool of the kind work. */
    ShapeMode(Kind kind, const ModeHost &host);
    ~ShapeMode() override;

    Kind kind() const { return m_kind; }
    ShapePanel &panel() const { return *m_panel; }
    /** The picked regions of a revolve or a sweep. */
    const QStringList &regions() const { return m_regions; }
    /** The axis of a revolve, as the core names the line or the axis ("line-5", "origin-y", "x"); empty while there is none. */
    const QString &axis() const { return m_axis; }
    /** The curves of the path of a sweep. */
    const QStringList &path() const { return m_path; }
    /** What a click would pick, lit under the pointer: "sketch/region", "sketch/#curve" or "axis:origin-y"; nothing for none. */
    const std::optional<QString> &lit() const { return m_lit; }
    /** Whether a ghost of the shape is shown. */
    bool hasGhost() const { return m_ghost != nullptr; }
    /** Whether the ghost is red: the profile crosses the axis (S2), or a loft folds back on itself. */
    bool ghostIsWrong() const { return m_wrong; }

    std::optional<QString> hint() const override;
    bool hintIsNeeded() const override;
    MODEL_OPERATION_GUIDE_OVERRIDES

    void draw(render::View &view, const ViewColours &colours) override;
    void hover(const std::optional<QPointF> &at) override;
    bool click(const QPointF &at) override;

private:
    /** What a click at a point would pick. */
    struct Pick {
        std::optional<RegionHit> region;
        std::optional<CurveHit> curve;
        std::optional<RevolveAxis> axis;
    };

    void begin() override;
    void forget() override;
    void show() override;
    void readSketches() override;
    bool load(const QJsonObject &step) override;
    void refuse(const QString &reason) override;
    QString saying(const QString &name) const override;
    void clear();
    Pick pickAt(const QPointF &at) const;
    void pickRegion(const RegionHit &hit);
    void pickCurve(const CurveHit &hit);
    void pickAxis(const RevolveAxis &axis);
    std::optional<std::pair<render::Vec2, render::Vec2>> axisEnds(const SketchState &sketch) const;
    struct Lines;
    void outline();
    void outlineAxes(Lines &lines);
    void outlineSketches(Lines &lines);
    void outlineGhost(Lines &lines);
    bool readFields() override;
    std::optional<Command> command(QString *why) const override;
    const SketchState *sketchOf(const QString &id) const;
    QString missing() const;

    Kind m_kind;
    QString m_type; ///< The command it sends.
    ShapePanel *m_panel;
    std::vector<SketchState> m_sketches;
    QString m_sketch, m_part, m_axis, m_pathSketch;
    QStringList m_regions, m_path;
    std::optional<QString> m_lit; ///< What lies under the pointer, as "sketch/region", "sketch/#curve" or "axis:name".
    QString m_note;               ///< What the hint bar says after a click on what is not an axis; empty for none.
    std::vector<RevolveAxis> m_axes; ///< That Revolve offers, as last drawn.
    std::vector<std::pair<std::shared_ptr<const render::Body>, int>> m_axisLines; ///< Each with the colour of its axis.
    std::vector<std::shared_ptr<const render::Body>> m_all;
    std::shared_ptr<const render::Body> m_picked, m_hovered, m_ghost;
    bool m_wrong = false;
};
