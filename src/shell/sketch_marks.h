/**
 * @file
 * The marks of the rules of a sketch, in the 3D view.
 */
#pragma once

#include "settings.h"
#include "sketch_canvas.h"
#include "sketch_glyphs.h"
#include "sketch_rules.h"
#include "viewport.h"
#include "view_layer.h"

#include <QObject>
#include <QPointF>
#include <QRectF>
#include <QString>

#include <optional>
#include <vector>

class QKeyEvent;
class QMouseEvent;

/**
 * Shows each rule of the open sketch at its geometry, SCR-SKETCH-01.E5: a sign, or the size of a dimension, and a triangle beside what
 * fights others. The pointer on one lights all that it ties, a click chooses it, and Delete removes the chosen one (R-SKT-018).
 */
class SketchMarks : public QObject, public ViewLayer {
    Q_OBJECT
public:
    /** Works in a view. The rules must live longer. */
    SketchMarks(SketchRules &rules, Viewport &viewport, QObject *parent);

    /** Shows the rules of a sketch as it is now, or nothing. */
    void setSketch(const std::optional<SketchState> &sketch) { m_sketch = sketch; }
    /** Whether the pointer and the keys are for this now. */
    void setActive(bool active);
    /** Which marks there are. Those of rules that fight others are always there (R-SKT-018 C7). */
    void setFilter(MarkFilter filter);

    /** One mark. */
    struct Mark {
        QString rule; ///< Names the row; empty for what only says something about a shape.
        SketchSign sign;
        QRectF box; ///< In the view, since it was drawn.
    };
    /** Those that were drawn last. */
    const std::vector<Mark> &marks() const { return m_marks; }
    /** Puts the marks where the next picture has them, for what must know it before. */
    void layOut();
    /** Whether a mark is at a place. */
    bool covers(const QPointF &at) const { return m_active && find(at); }
    /** The mark of a rule at a place; null when there is none. */
    const Mark *find(const QPointF &at) const;

    void draw(render::View &view, const ViewColours &colours) override;
    void hover(const std::optional<QPointF> &at) override;
    bool press(const QMouseEvent &event, bool twice) override;
    bool release(const QMouseEvent &event) override;
    bool key(QKeyEvent &event) override;

signals:
    /** A mark was clicked, by the rule; with Shift it is chosen besides the others. */
    void clicked(const QString &rule, bool also);

private:
    void layOut(render::View &view);
    /** Where in the sketch the marks of a row stand. */
    std::vector<render::Vec2> placesOf(const SketchRow &row) const;

    SketchRules &m_rules;
    Viewport &m_viewport;
    std::optional<SketchState> m_sketch;
    MarkFilter m_filter = MarkFilter::All;
    std::vector<Mark> m_marks;
    QString m_pressed;
    bool m_active = false;
};
