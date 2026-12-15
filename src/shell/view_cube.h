/**
 * @file
 * The cube that shows from where the model is seen.
 */
#pragma once

#include "camera.h"

#include <QWidget>

#include <optional>

/** The view cube, SCR-SHELL-06.E1. It draws itself and knows its parts; the viewport passes it the pointer. */
class ViewCube : public QWidget {
    Q_OBJECT
public:
    explicit ViewCube(QWidget *parent = nullptr);

    QSize sizeHint() const override { return minimumSize(); } // which is fixed, and follows the interface scale

    /** Turns the cube as a camera sees it. */
    void setCamera(const render::Camera &camera);
    /** Marks the part under a place of the cube, or none. True when that is another part than before. */
    bool hover(const std::optional<QPointF> &at);
    /** Whether a part is marked. */
    bool isHovered() const { return m_hovered >= 0; }
    /** The direction that belongs to the face or corner at a place, from which the model is seen after a click. */
    std::optional<render::Direction> directionAt(const QPointF &at) const;
    /** The middle of a face, or of a corner, as it is on the cube now; nothing when it is on the far side. */
    std::optional<QPointF> placeOf(const render::Direction &direction) const;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QPointF place(const render::Vec3 &point) const;
    int partAt(const QPointF &at) const;

    render::Camera m_camera;
    int m_hovered = -1;
};
