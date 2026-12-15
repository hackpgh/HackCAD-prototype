/**
 * @file
 * The upper right corner of the 3D view: the view cube or the axis widget, and the row of buttons under it.
 */
#pragma once

#include "axis_widget.h"
#include "renderer.h"
#include "settings.h"
#include "view_cube.h"
#include "view_row.h"

#include <memory>
#include <optional>

/**
 * The frame around the view cube, SCR-SHELL-06.E1, and the axis widget, E7, of which one shows (R-VIEW-014), and the row of buttons
 * under them, E11 (R-VIEW-015). The view places it and passes the pointer on. All places are those of this frame.
 */
class ViewCorner : public QWidget {
    Q_OBJECT
public:
    /** Makes the frame and all in it in a view. The cube gets the actions of its faces. */
    ViewCorner(QWidget &view, const QList<QAction *> &faces);

    /** Which of the two shows. */
    CornerWidget shown() const { return m_shown; }
    /** Shows one of the two. */
    void show(CornerWidget widget);
    /** The buttons under it. */
    ViewRow &row() const { return *m_row; }
    /** The axis widget, shown or not. */
    const AxisWidget &axes() const { return *m_axes; }

    /** Turns both as a camera sees the model. */
    void setCamera(const render::Camera &camera);
    /** Marks what is under a place, or nothing. */
    void hover(const std::optional<QPointF> &at);
    /** Whether the pointer is on the widget or on the row. */
    bool isHovered() const;
    /** Whether a press at a place is for the one that shows, or for the row, where the gaps between the buttons count too. */
    bool contains(const QPointF &at) const;
    /** The direction of the part of the cube at a place, while the cube shows. */
    std::optional<render::Direction> directionAt(const QPointF &at) const;

    /** What it looks like, for the renderer. */
    std::shared_ptr<const render::Image> picture();
    /** Draws it anew, as after a change of colours. */
    void forgetPicture();

signals:
    /** It looks different. */
    void changed();
    /** The member pressed the button that swaps them. */
    void switched(CornerWidget shown);

private:
    CornerWidget m_shown = CornerWidget::Axes; // until the constructor has shown the cube
    ViewCube *m_cube;
    AxisWidget *m_axes;
    ViewRow *m_row;
    bool m_rowHovered = false;
    std::shared_ptr<const render::Image> m_picture; // empty when it has to be taken again
};
