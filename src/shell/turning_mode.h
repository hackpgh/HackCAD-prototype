/**
 * @file
 * The tool Turning profile: a click on a face of a square blank opens the sketch of its half outline (R-WOOD-013).
 */
#pragma once

#include "sketch_note.h"
#include "view_layer.h"
#include "workspace_mode.h"

#include <QObject>
#include <QPointF>

#include <optional>

namespace render {
struct Item;
}

/**
 * The tool "turning" (SCR-WOOD-06.I1): starts at the selected face of a blank, or asks for one. The sketch that it opens is one like
 * any other, with the axis of the blank as its centre line; the section Turning profile in Properties turns the blank to it. The step
 * of a turned part opens the same sketch again.
 */
class TurningMode : public QObject, public WorkspaceMode, public ViewLayer {
    Q_OBJECT
public:
    explicit TurningMode(const ModeHost &host);

    /** Starts at this face, as from its menu. */
    void startOn(const render::Item &face);

    std::optional<QString> hint() const override;
    bool hintIsNeeded() const override { return m_isOn; }
    bool hintFades() const override;
    bool press(const QMouseEvent &event, bool twice) override;
    bool release(const QMouseEvent &event) override;

private:
    void begin();
    void end();
    void take(const render::Item &face);

    ModeHost m_host;
    SketchNote m_note{this}; ///< Why a face cannot be taken.
    bool m_isOn = false;
    std::optional<QPointF> m_pressed;
};
