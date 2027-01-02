/**
 * @file
 * The shape of a library part on the pointer, on its way into the open sketch (R-LIB-019 C3).
 */
#pragma once

#include "overlay_use.h"
#include "seen_from.h"
#include "sketch_canvas.h"
#include "sketch_tool.h"
#include "viewport.h"

#include <QPointF>
#include <QString>

#include <optional>

class Project;
class SketchPicks;

/**
 * Carries the shape of a part, held at its middle: it follows the pointer and goes onto points of the sketch, R turns it, M mirrors it, a
 * click or Enter puts it into the sketch as one step of undo, as a copy or as a reference, and Esc adds nothing. As a family of
 * sketch tools it is on until then, so that nothing else in the sketch changes.
 */
class ShapePlacing : public SketchToolObject {
    Q_OBJECT
public:
    /** The ID of its state, which no button of the sketch bar has. */
    static constexpr QLatin1StringView PLACE{"place_shape"};

    /** Works in a view. All must live longer. */
    ShapePlacing(Project &project, SketchPicks &picks, Viewport &viewport, QObject *parent);

    /** Puts a shape on the pointer, which is at a point of the view, or in the middle of the view until the pointer moves. */
    void begin(const PartShape &shape, OverlayUse use, const std::optional<QPointF> &at);

    bool has(const QString &tool) const override { return tool == PLACE; }
    QString active() const override { return m_held ? QString(PLACE) : QString(); }
    SKETCH_STATE_TOOL_OVERRIDES // use() does nothing: it begins only with a shape

    VIEW_LAYER_KEY_OVERRIDES

private:
    /** The shape on the pointer. */
    struct Held {
        PartShape shape;
        OverlayUse use;
        render::Vec2 at;       ///< Where its middle is, in the axes of the sketch.
        int turns = 0;         ///< Quarter turns to the left, after the mirror.
        bool mirrored = false; ///< Left for right.
    };
    void place();
    void end();

    Project &m_project;
    SketchPicks &m_picks;
    Viewport &m_viewport;
    std::optional<SketchState> m_sketch;
    std::optional<Held> m_held;
    bool m_isPressed = false;
};
