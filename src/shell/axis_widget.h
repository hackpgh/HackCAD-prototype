/**
 * @file
 * The widget in the corner of the 3D view that shows the model's axes and turns the model freely.
 */
#pragma once

#include "camera.h"

#include <QWidget>

#include <array>
#include <optional>

class QAbstractButton;

/**
 * The axis widget, SCR-SHELL-06.E7: a ring with a ball on both ends of each axis (R-VIEW-014). It draws itself and knows its parts;
 * the viewport passes it the pointer. Its balls are buttons for the keyboard and for screen readers.
 */
class AxisWidget : public QWidget {
    Q_OBJECT
public:
    explicit AxisWidget(QWidget *parent = nullptr);

    static constexpr int SIDE = 84;      ///< Of the square that it fills, at 100 % as all here.
    static constexpr double RADIUS = 38; ///< Of the ring. Its width turns the model by half a turn.

    QSize sizeHint() const override { return minimumSize(); } // which is fixed, and follows the interface scale

    /** Turns the axes as a camera sees them. */
    void setCamera(const render::Camera &camera);
    /** Marks the ring, and the ball under a place, or nothing. True when that is something else than before. */
    bool hover(const std::optional<QPointF> &at);
    /** Whether the pointer is on it. */
    bool isHovered() const { return m_hovered; }
    /** Whether a place is on the ring or inside it. */
    bool contains(const QPointF &at) const;
    /** A place as Camera::roll_ball() takes it, also outside the ring. */
    static render::Vec2 onBall(const QPointF &at);
    /** Whether a drag from a place holds the ring, and not a ball or the inside. */
    bool isRim(const QPointF &at) const;
    /** The view that the ball at a place stands for, the nearest to the viewer first. */
    std::optional<render::StandardView> ballAt(const QPointF &at) const;
    /** The middle of the ball of a view, hidden or not. */
    QPointF placeOf(render::StandardView view) const;

    /** Draws a small picture of it, in a square of 20 pixels. */
    static void drawPicture(QPainter &painter, const QPalette &palette);

signals:
    /** It looks different. */
    void changed();
    /** A ball was pressed with a key, or by a screen reader. */
    void chosen(render::StandardView view);

protected:
    bool eventFilter(QObject *object, QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    int endAt(const QPointF &at) const;
    QPointF place(int end) const;
    void placeBalls();
    std::array<int, 6> farFirst() const;

    render::Camera m_camera;
    bool m_hovered = false;
    int m_hoveredEnd = -1;
    std::array<QAbstractButton *, 6> m_balls{};
};
