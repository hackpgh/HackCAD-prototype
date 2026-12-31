/**
 * @file
 * The blank as it is turned over, in the 3D view (R-CAM-018 C1 to C3, DLG-CAM-02 E2).
 */
#pragma once

#include "renderer.h"
#include "turn_picture.h"
#include "view_layer.h"

#include <QColor>
#include <QHash>
#include <QObject>
#include <QString>
#include <QVariantAnimation>

#include <functional>
#include <memory>
#include <optional>
#include <utility>

class Viewport;
class WorkspaceSwitch;

/**
 * Turns the blank as somebody has to turn it: around its axis, with the front edge marked, over the pins, which stand still in the
 * board. It then stays as it lies in the new setup. When the system asks for less motion nothing moves, and the panel shows stills. The
 * part is drawn faintly where the model has it, as it does not turn.
 */
class TurnLayer : public QObject, public ViewLayer {
    Q_OBJECT
public:
    /** How long a turn takes, in ms. */
    static constexpr int TURN = 1500;

    /** Adds itself to the view. */
    TurnLayer(Viewport &viewport, WorkspaceSwitch &workspaces, QObject *parent);

    /** Shows a turn, and plays it when it is another one than before; nothing takes it away. */
    void showTurn(const std::optional<TurnPicture> &picture);
    const std::optional<TurnPicture> &picture() const { return m_picture; }
    /** Turns the blank once more from the start. */
    void replay();
    bool isTurning() const { return m_steps.state() == QAbstractAnimation::Running; }
    /** How far the blank is turned now, in degrees. */
    double degrees() const { return m_degrees; }

    /** Whether less motion is wanted. */
    bool wantsNoMotion() const { return m_wantsNoMotion(); }
    /** Asks this instead of the system; for tests. */
    void setWantsNoMotion(std::function<bool()> wants) { m_wantsNoMotion = std::move(wants); }

    void draw(render::View &view, const ViewColours &colours) override;

signals:
    /** The blank is drawn turned this far. */
    void moved(double degrees);

private:
    void turnTo(double degrees);
    bool isDrawn() const;

    Viewport &m_viewport;
    WorkspaceSwitch &m_workspaces;
    std::optional<TurnPicture> m_picture;
    double m_degrees = 0;
    QVariantAnimation m_steps;
    std::function<bool()> m_wantsNoMotion;
    QHash<QString, std::shared_ptr<const render::Image>> m_words; ///< The names of the marked edges.
    QColor m_ink; ///< What the words were made for, with the next one.
    double m_scale = 0;
};
