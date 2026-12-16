/**
 * @file
 * The arrows that show how what is selected in a sketch can still move.
 */
#pragma once

#include "sketch_canvas.h"
#include "sketch_marks.h"
#include "sketch_picks.h"
#include "sketch_rules.h"
#include "sketch_targets.h"
#include "view_layer.h"
#include "viewport.h"

#include <QHash>
#include <QObject>
#include <QPointF>
#include <QPolygonF>
#include <QString>
#include <QStringList>

#include <optional>
#include <vector>

/**
 * Shows beside each selected shape an arrow with two heads for each way in which it can move, and a curved one when it can turn,
 * SCR-SKETCH-01.E7. They are no handles: what is under them gets every click (R-SKT-020 C5). The directions are those that the rules
 * were read with last; while something is dragged, the arrows go along with it.
 */
class SketchArrows : public QObject, public ViewLayer {
    Q_OBJECT
public:
    /** Not more at once; those of what was selected last come first. */
    static constexpr int MOST = 12;

    /** Works in a view, over the marks, which it keeps clear of. All must live longer. */
    SketchArrows(const SketchRules &rules, const SketchPicks &picks, const SketchMarks &marks, Viewport &viewport, QObject *parent);

    /** Shows the arrows of a sketch as it is now, or nothing. */
    void setSketch(const std::optional<SketchState> &sketch) { m_sketch = sketch; }

    /** One arrow. */
    struct Arrow {
        QStringList entities;  ///< What it is about.
        bool isTurn = false;
        QPointF from, to;      ///< Its tips, in the view.
        QPolygonF shape;       ///< In the view.
    };
    /** Those that were drawn last. */
    const std::vector<Arrow> &arrows() const { return m_arrows; }

    void draw(render::View &view, const ViewColours &colours) override;

private:
    render::Vec2 pivotOf(const SketchTarget &target, const SketchDirection &turn);

    const SketchRules &m_rules;
    const SketchPicks &m_picks;
    const SketchMarks &m_marks;
    Viewport &m_viewport;
    std::optional<SketchState> m_sketch;
    std::vector<Arrow> m_arrows;
    QHash<QString, SketchItem> m_pivots; ///< The points that shapes turn about, by the first entity, for while they are dragged.
};
