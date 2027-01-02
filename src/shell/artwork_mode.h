/**
 * @file
 * The tools Text and Engrave: words, drawings, sketches and scales on a face (SCR-MODEL-14, R-FEAT-027 to R-FEAT-029).
 */
#pragma once

#include "artwork_panel.h"
#include "model_operation_mode.h"

#include <QJsonObject>
#include <QPointF>
#include <QString>

#include <functional>
#include <optional>

/**
 * A click picks the face, also a curved one, where the artwork then lies around the place that was clicked; for a scale a click on a round
 * edge sets zero to its centre. On a flat face the artwork can be dragged, and snaps to the middle. An SVG or DXF file that is dropped on
 * a face starts the tool with it (I1).
 */
class ArtworkMode : public ModelOperationMode {
    Q_OBJECT
public:
    /** Joins the list of the host, and makes the tools "text" and "engrave" work. */
    explicit ArtworkMode(const ModeHost &host);
    ~ArtworkMode() override;

    ArtworkPanel &panel() const { return *m_panel; }
    /** The face it goes on, as the core names it; empty while none is picked. */
    const QJsonObject &face() const { return m_face; }
    /** The ghost of the step. */
    const PreviewGhost &shownGhost() const { return ghost(); }
    /** Starts the tool with a file, on the face at a place of the view. */
    void bringIn(const QString &path, const QPointF &at);

    MODEL_OPERATION_PUBLIC_OVERRIDES
    MODEL_OPERATION_GUIDE_OVERRIDES
    bool press(const QMouseEvent &event, bool twice) override;
    bool move(const QMouseEvent &event) override;
    bool release(const QMouseEvent &event) override;

private:
    MODEL_OPERATION_STEP_OVERRIDES
    bool load(const QJsonObject &step) override;
    void readSketches() override;
    void pickFace(const render::Item &face, const render::Vec3 &at);
    bool pickOpening(const QPointF &at);
    void useSketch(const QString &sketch);
    void allow();
    std::optional<render::Vec2> onFace(const QPointF &at) const;
    void drag(const QPointF &at);

    /** While the artwork is dragged: the marks and the position it had, and the place on the face that was grabbed. */
    struct Dragged {
        QJsonObject marks;
        QPointF from;
        render::Vec2 grabbed;
    };

    ArtworkPanel *m_panel;
    std::function<void()> m_showModel;
    QJsonObject m_face;
    std::optional<render::Item> m_shown; ///< The face in the view; none for a step that is opened again.
    std::optional<render::Vec3> m_at;    ///< On a face that is not flat: the place that was clicked.
    std::optional<Dragged> m_dragged;
};
