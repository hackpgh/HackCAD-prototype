/**
 * @file
 * A rule of a sketch that cannot hold beside the others: the card about it in the 3D view.
 */
#pragma once

#include "sketch_canvas.h"
#include "sketch_clash_card.h"
#include "sketch_rules.h"
#include "view_layer.h"
#include "viewport.h"

#include <QObject>
#include <QRect>

#include <memory>
#include <optional>

class SketchMarks;

/**
 * Shows the card while SketchRules has a question, beside what is red, and what a choice would make of the shapes. The camera stays
 * free; whatever else the pointer does in the view does nothing until there is an answer (UXR-SKETCH-003 C3).
 */
class SketchClash : public QObject, public ViewLayer {
    Q_OBJECT
public:
    /** Works in a view. The rules and their marks must live longer. */
    SketchClash(SketchRules &rules, SketchMarks &marks, Viewport &viewport, QObject *parent);

    void setSketch(const std::optional<SketchState> &sketch) { m_sketch = sketch; }
    /** Puts the focus into the card; false when there is none. */
    bool enter();

    void draw(render::View &view, const ViewColours &colours) override;
    bool press(const QMouseEvent &event, bool twice) override;
    bool click(const QPointF &) override { return isAsking(); }
    bool key(QKeyEvent &event) override;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    bool isAsking() const { return m_rules.question().has_value(); }
    void read();
    void preview(int way);
    void place();
    void placeAnew();
    void placeLater();

    SketchRules &m_rules;
    SketchMarks &m_marks;
    Viewport &m_viewport;
    std::optional<SketchState> m_sketch;
    std::shared_ptr<const render::Body> m_ghost; ///< Where the shapes would be with the way out that the pointer is on.
    QRect m_place; ///< Where the card is; it stays there while the camera moves, if that is good enough.
    SketchClashCard m_card; ///< In the view, which has not gone yet when this does.
};
