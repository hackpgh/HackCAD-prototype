/**
 * @file
 * The blank of a simulated machining job while it is cut, with the bit and what holds it, in the 3D view (R-CAM-021, SCR-CAM-03).
 */
#pragma once

#include "fit_places.h"
#include "hold_shapes.h"
#include "scene.h"
#include "simulated_job.h"
#include "view_layer.h"

#include <QHash>
#include <QObject>
#include <QString>

#include <optional>
#include <vector>

class SimulationPlayer;
class Viewport;

/** Shows the blank of a player instead of the bodies of the project. Only the tiles that a move has cut are made again (R-CAM-021 C1). */
class SimulationLayer : public QObject, public ViewLayer {
    Q_OBJECT
public:
    /** Adds itself to the view. */
    SimulationLayer(Viewport &viewport, SimulationPlayer &player, QObject *parent);
    ~SimulationLayer() override;

    /** Lets it show what the player has, or only the project again. */
    void setOn(bool on);
    bool isOn() const { return m_on; }
    /** Shows it in grey, as something changed since it was worked out (SCR-CAM-03 S5). */
    void setFaded(bool faded);
    /** Marks a finding in red with hatching and its size, or none (SCR-CAM-03 I2). */
    void mark(const std::optional<SimulatedFinding> &finding);
    const QList<FitPlace> &marks() const { return m_marks.places(); }
    /** The bodies that are shown: the tiles that have material, and the pieces of the bit. */
    const render::Scene &scene() const { return m_scene; }

    void draw(render::View &view, const ViewColours &colours) override;
    bool coversModel() const override { return isStanding(); }
    /** Space plays and pauses. */
    bool key(QKeyEvent &event) override;

private:
    bool isStanding() const;
    void take();
    void putTool();
    void giveUp();

    Viewport &m_viewport;
    SimulationPlayer &m_player;
    bool m_on = false, m_isFaded = false;
    bool m_stands = false; ///< The view shows m_scene.
    render::Scene m_scene;
    QString m_operation;                 ///< Whose bit is in the scene.
    QList<SimulatedPiece> m_tool;
    QString m_setup;                     ///< Whose clamps m_holds has.
    HoldShapes m_holds;
    FitMarks m_marks;
};
