/**
 * @file
 * The tools Extrude and Push-pull: what they pick in the 3D view, their panel, and the step they add.
 */
#pragma once

#include "extrude_arrow.h"
#include "extrude_panel.h"
#include "matching_card.h"
#include "model_operation_mode.h"
#include "region_pick.h"
#include "sketch_canvas.h"

#include <QJsonObject>
#include <QPointF>
#include <QSet>
#include <QString>
#include <QStringList>

#include <memory>
#include <optional>
#include <vector>

namespace render {
class Body;
struct Hit;
} // namespace render

/**
 * SCR-MODEL-05: the tool "extrude", called Push-pull while flat faces are selected (ToolWords::onFlatFaces). While it is on, a click in
 * the view picks closed regions of a sketch, or faces of one body, and the panel in the properties holds the values; Enter or OK adds
 * one step, add_extrude for regions or add_push_pull for faces, and selects it; Esc or Cancel leaves the project as it was. A step that
 * the core takes but cannot build is taken back after the rebuild, and its reason stands under the distance (S3, S6).
 *
 * A ghost of the step follows every input (E9). On picked regions a small arrow stands at the end with the distance beside it (E8):
 * dragging it changes the distance in steps that fit the zoom, and on a sketch that lies on a body it turns Join into Cut when it goes
 * into the body and back when it comes out, unless the operation was chosen in the list (I3).
 *
 * A region that has others of the same shape in its sketch asks whether they are picked too (R-FEAT-004), once per region.
 */
class ExtrudeMode : public ModelOperationMode {
    Q_OBJECT
public:
    /** Joins the list of the host, and makes the tool "extrude" work. */
    explicit ExtrudeMode(const ModeHost &host);
    ~ExtrudeMode() override;

    /** The sketch whose regions are picked; empty when none or faces are. */
    const QString &sketch() const { return m_sketch; }
    /** The names of the picked regions, as the core names them. */
    const QStringList &regions() const { return m_regions; }
    ExtrudePanel &panel() const { return *m_panel; }
    MatchingCard &card() const { return *m_card; }
    /** The step in millimetres that a drag of the arrow takes at the zoom there is (R-FEAT-009 C4). */
    double dragStep() const;
    /** Where the tip of the arrow is in the view, to drag it; nothing while there is none. */
    std::optional<QPointF> arrowTip() const;

    std::optional<QString> hint() const override;
    bool hintIsNeeded() const override;
    void projectStarted() override;

    void draw(render::View &view, const ViewColours &colours) override;
    void hover(const std::optional<QPointF> &at) override;
    bool press(const QMouseEvent &event, bool twice) override;
    bool move(const QMouseEvent &event) override;
    bool release(const QMouseEvent &event) override;
    bool click(const QPointF &at) override;

private:
    void begin() override;
    bool load(const QJsonObject &step) override;
    void forget() override;
    void show() override;
    void readSketches() override;
    void refuse(const QString &reason) override;
    void notBuilt(const QString &reason) override;
    QString saying(const QString &name) const override;
    bool readFields() override;
    std::optional<Command> command(QString *why) const override;
    void pickSelectedSketch();
    void placeArrow();
    double arrowDistance() const;
    void drag(const QPointF &at);
    void followSide(double distance);
    void pickRegion(const RegionHit &hit, const QPointF &at);
    void pickFace(const render::Hit &hit);
    void clear();
    void ask(const QString &region, const QPointF &at);
    bool isWaitingForPick() const;
    void outline();

    ExtrudePanel *m_panel;
    MatchingCard *m_card;
    std::vector<SketchState> m_sketches; ///< Those of the project, while the tool is on.
    QString m_sketch, m_part;
    QString m_body; ///< The body that an extrude opened again joins or cuts, which it keeps.
    QStringList m_regions;
    QSet<QString> m_asked;              ///< The regions it asked about.
    std::optional<RegionHit> m_lit;     ///< The region under the pointer.
    std::vector<std::shared_ptr<const render::Body>> m_all; ///< The outlines of the regions, one body for each sketch.
    std::shared_ptr<const render::Body> m_picked, m_hovered;
    ExtrudeArrow m_arrow;
    bool m_onBody = false;                ///< Whether the sketch of the regions lies on a body, so that a drag may join or cut.
    std::optional<double> m_dragged;      ///< While the arrow is dragged: the distance it is at.
    double m_grab = 0;                    ///< While the arrow is dragged: how far beyond the distance it was grabbed.
};
