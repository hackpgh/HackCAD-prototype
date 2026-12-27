/**
 * @file
 * The tool Panel from boards: a wide part glued up from boards of the lumber (SCR-WOOD-05).
 */
#pragma once

#include "glue_up_panel.h"
#include "previewed_mode.h"

#include <QJsonObject>
#include <QList>
#include <QPointF>

#include <optional>

/**
 * The tool "glue_up" (R-WOOD-010). The ghost shows the boards for the sizes in the panel. A joint between two boards is dragged in the
 * view, which makes the one wider and the other narrower (I2); another number of boards starts with equal ones again.
 */
class GlueUpMode : public PreviewedMode {
    Q_OBJECT
public:
    explicit GlueUpMode(const ModeHost &host);
    GlueUpPanel &panel() const { return *m_panel; }
    /** How far each joint was moved from where equal boards have it, in mm; empty while none was. */
    const QList<double> &moved() const { return m_moved; }

    MODEL_OPERATION_PUBLIC_OVERRIDES
    void hover(const std::optional<QPointF> &at) override;
    bool press(const QMouseEvent &event, bool twice) override;
    bool move(const QMouseEvent &event) override;
    bool release(const QMouseEvent &event) override;

private:
    PREVIEWED_MODE_OVERRIDES
    QJsonObject arguments() const;
    /** The panel as it was answered last, in the view. */
    struct Shown {
        render::Vec3 low, high; ///< Its corners.
        QList<double> joints;   ///< Where they are across it, in mm from the origin.
        QList<double> widths;
    };
    std::optional<int> jointAt(const QPointF &at) const;
    std::optional<double> acrossAt(const QPointF &at) const;

    GlueUpPanel *m_panel;
    std::optional<Shown> m_shown;
    QList<double> m_moved;
    QJsonObject m_place; ///< Of a panel that is opened again.
    std::optional<int> m_near;
    /** A joint that follows the pointer. */
    struct Drag {
        int joint;
        double from;   ///< Where the pointer took it, across the panel.
        double was;    ///< What it had been moved before.
        double least, most;
    };
    std::optional<Drag> m_drag;
};
