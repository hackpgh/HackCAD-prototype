/**
 * @file
 * The blank of a machining job and its zero in the 3D view (R-CAM-002 C9, R-CAM-003 C4, SCR-CAM-01 E5, E6).
 */
#pragma once

#include "box_shape.h"
#include "cam_job.h"
#include "hold_shapes.h"
#include "view_layer.h"

#include <QColor>
#include <QJsonObject>
#include <QObject>
#include <QPointF>
#include <QString>

#include <array>
#include <memory>
#include <optional>
#include <utility>

class Viewport;
class WorkspaceSwitch;

/**
 * Draws the blank as a see-through box around the part, and at its zero the axes of the machine in three colours with their letters and
 * the word Zero, as large on the screen at every zoom. Dragging the zero moves it to another corner, the middle of a side or the centre.
 * Only on the CAM tab. The part stays selectable through the blank.
 */
class BlankLayer : public QObject, public ViewLayer {
    Q_OBJECT
public:
    /** Adds itself to the view. */
    BlankLayer(Viewport &viewport, WorkspaceSwitch &workspaces, QObject *parent);

    /** Shows a blank with its size in words, or none; `isTooLarge` gives it the colour of what is wrong. */
    void showBlank(const std::optional<BlankPlace> &place, bool isTooLarge = false, const QString &size = {});
    const std::optional<BlankPlace> &blank() const { return m_place; }
    /** Shows the clamps, or the jaws of the vise, with the blank. */
    void showHolds(const QList<SimulatedBox> &holds);

    /** What a click on the blank does while a job is set up (DLG-CAM-01 I2). */
    enum class Click { Nothing, Corners, AnyPoint };
    void setClick(Click click) { m_click = click; }

    /** Where the zero is in the view, and the tips of its axes X, Y and Z, in the units of the desktop; nothing while it is not drawn. */
    std::optional<std::array<QPointF, 4>> marker() const;
    /** Where one of the places is that the zero snaps to: -1, 0 or 1 along X and Y of the machine, and top or bottom. */
    std::optional<QPointF> placeAt(int x, int y, bool isTop) const;

    void draw(render::View &view, const ViewColours &colours) override;
    void hover(const std::optional<QPointF> &at) override;
    bool press(const QMouseEvent &event, bool twice) override;
    bool move(const QMouseEvent &event) override;
    bool release(const QMouseEvent &event) override;
    bool click(const QPointF &at) override;

signals:
    /** The zero was dragged or clicked to another place, as the argument `zero` of a job. */
    void zeroWanted(const QJsonObject &zero);

private:
    /** A place that the zero snaps to. */
    struct Place {
        render::Vec3 point;
        QJsonObject zero;
    };
    bool isDrawn() const;
    render::Vec3 pointAt(int x, int y, int z) const;
    std::optional<QPointF> seen(const render::Vec3 &point) const;
    /** The place nearest to the pointer, and how far that is. */
    std::pair<Place, double> nearest(const QPointF &at) const;
    /** Where the line under the pointer meets the blank first. */
    std::optional<render::Vec3> hit(const QPointF &at) const;
    void drawZero(render::View &view, const ViewColours &colours);

    Viewport &m_viewport;
    WorkspaceSwitch &m_workspaces;
    std::optional<BlankPlace> m_place;
    BoxShape m_box;
    HoldShapes m_holds;
    bool m_isTooLarge = false, m_isPointedAt = false;
    QString m_size;
    Click m_click = Click::Nothing;
    std::optional<Place> m_drag; ///< Where the zero would go while it is dragged.
    std::array<std::shared_ptr<const render::Body>, 3> m_axes;
    std::array<std::shared_ptr<const render::Image>, 3> m_letters;
    std::shared_ptr<const render::Image> m_word, m_sizeLabel;
    render::Vec3 m_madeAt; ///< What the axes were made for, with the next one.
    double m_pixel = 0;
    double m_scale = 0; ///< What the words were made for, with the next one.
    QColor m_ink;
};
