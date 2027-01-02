/**
 * @file
 * The tool Inlay: a pocket in a face and the insert that fits into it, in one step (SCR-WOOD-07, R-WOOD-015).
 */
#pragma once

#include "inlay_panel.h"
#include "model_operation_mode.h"
#include "region_pick.h"
#include "sketch_canvas.h"

#include <QJsonObject>
#include <QPointF>
#include <QString>

#include <memory>
#include <optional>
#include <vector>

/**
 * A click picks the closed shape of a sketch, which goes into the face that the sketch lies on, or into another flat face that is clicked
 * then; a drawing file that is dropped on a face is the shape too. A sketch with nothing closed is taken as well, to show where its gap is.
 */
class InlayMode : public ModelOperationMode {
    Q_OBJECT
public:
    /** Joins the list of the host, and makes the tool "inlay" work. */
    explicit InlayMode(const ModeHost &host);
    ~InlayMode() override;

    InlayPanel &panel() const { return *m_panel; }
    /** The sketch and its closed shape; the shape is empty in a sketch that has none. */
    const QString &sketch() const { return m_sketch; }
    const QString &region() const { return m_region; }
    /** The face it goes on, as the core names it; empty while none is picked. */
    const QJsonObject &face() const { return m_face; }
    /** The loose ends of the sketch that is picked, when it has no closed shape. */
    const std::vector<render::Vec3> &looseEnds() const { return m_ends; }
    /** The ghost of the step. */
    const PreviewGhost &shownGhost() const { return ghost(); }

    MODEL_OPERATION_PUBLIC_OVERRIDES
    MODEL_OPERATION_GUIDE_OVERRIDES
    void hover(const std::optional<QPointF> &at) override;

private:
    MODEL_OPERATION_STEP_OVERRIDES
    bool load(const QJsonObject &step) override;
    void readSketches() override;
    void pickShape(const QString &sketch, const QString &region);
    bool pickFace(const render::Item &face);
    void bringIn(const QString &path, const QPointF &at);
    void outline();

    InlayPanel *m_panel;
    std::vector<SketchState> m_sketches;
    QString m_sketch, m_region;
    QJsonObject m_face;
    std::optional<render::Item> m_shown; ///< The face in the view, when it was clicked.
    std::optional<RegionHit> m_lit;
    std::vector<render::Vec3> m_ends;
    std::vector<std::shared_ptr<const render::Body>> m_all;
    std::shared_ptr<const render::Body> m_picked, m_hovered;
};
