/**
 * @file
 * The tools Extrude and Push-pull: what they pick in the 3D view, their panel, and the step they add.
 */
#pragma once

#include "extrude_panel.h"
#include "matching_card.h"
#include "sketch_canvas.h"
#include "view_layer.h"
#include "workspace_mode.h"

#include <QJsonObject>
#include <QObject>
#include <QPointF>
#include <QSet>
#include <QString>
#include <QStringList>

#include <functional>
#include <memory>
#include <optional>
#include <vector>

class Project;
class Selection;
class ToolRegister;
class Viewport;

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
 * A region that has others of the same shape in its sketch asks whether they are picked too (R-FEAT-004), once per region.
 */
class ExtrudeMode : public QObject, public WorkspaceMode, public ViewLayer {
    Q_OBJECT
public:
    /** Joins the list of the host, and makes the tool "extrude" work. */
    explicit ExtrudeMode(const ModeHost &host);
    ~ExtrudeMode() override;

    /** Whether the tool is on. */
    bool isOn() const;
    /** The sketch whose regions are picked; empty when none or faces are. */
    const QString &sketch() const { return m_sketch; }
    /** The names of the picked regions, as the core names them. */
    const QStringList &regions() const { return m_regions; }
    /** What it said last to screen readers, as "Extrude 2 added, 12 mm" (A1). */
    const QString &said() const { return m_said; }
    ExtrudePanel &panel() const { return *m_panel; }
    MatchingCard &card() const { return *m_card; }

    std::optional<QString> hint() const override;
    bool hintIsNeeded() const override;
    std::optional<QString> properties() const override;
    void projectStarted() override;
    void workspaceLeft() override;

    void draw(render::View &view, const ViewColours &colours) override;
    void hover(const std::optional<QPointF> &at) override;
    bool press(const QMouseEvent &event, bool twice) override;
    bool click(const QPointF &at) override;

private:
    /** A region under the pointer. */
    struct RegionHit {
        QString sketch, region;
        double along = 0; ///< How far from the eye.
    };

    void start();
    void end();
    void commit();
    void finish(const QString &step);
    void readSketches();
    void pickRegion(const RegionHit &hit, const QPointF &at);
    void pickFace(const render::Hit &hit);
    void clear();
    void ask(const QString &region, const QPointF &at);
    void show();
    std::optional<RegionHit> regionAt(const QPointF &at) const;
    std::optional<render::Hit> faceAt(const QPointF &at) const;
    std::optional<RegionHit> visibleRegionAt(const QPointF &at) const;
    bool isWaitingForPick() const;
    std::optional<QJsonObject> faceName(const render::Item &face, QString *why) const;
    void outline();
    void rebuilt();

    Project &m_project;
    Selection &m_selection;
    ToolRegister &m_tools;
    Viewport &m_viewport;
    ExtrudePanel *m_panel;
    MatchingCard *m_card;
    bool m_on = false;
    std::vector<SketchState> m_sketches; ///< Those of the project, while the tool is on.
    QString m_sketch, m_part;
    QStringList m_regions;
    QSet<QString> m_asked;              ///< The regions it asked about.
    std::optional<RegionHit> m_lit;     ///< The region under the pointer.
    std::vector<std::shared_ptr<const render::Body>> m_all; ///< The outlines of the regions, one body for each sketch.
    std::shared_ptr<const render::Body> m_picked, m_hovered;
    QString m_waiting;                  ///< The step that was added, until the rebuild tells whether it could be built.
    QString m_said;
    std::function<bool(bool)> m_openProperties;
    bool m_opened = false; ///< Whether it opened the properties over the view, which it then closes again.
};
