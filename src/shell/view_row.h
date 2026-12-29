/**
 * @file
 * The row of icon buttons under the view cube or the axis widget.
 */
#pragma once

#include "settings.h"

#include <QAbstractButton>

#include <cstdint>
#include <functional>
#include <optional>

class QPainter;
namespace render {
enum class Display : std::uint8_t;
}

/**
 * A button that is only a picture, without a frame and a background until it is pointed at, has the focus or is on (R-VIEW-015 C4).
 * Around its lines is a thin halo in the colour of the view, so that it is seen over the model too. Its name is what screen readers
 * say; text() stays empty.
 */
class ViewButton : public QAbstractButton {
    Q_OBJECT
public:
    /** Draws the picture in a square with a side of PICTURE_SIDE. */
    using Draw = std::function<void(QPainter &painter, const QPalette &palette)>;

    ViewButton(QLatin1StringView clause, QWidget *parent);

    /** What it shows, is called and says in its tooltip, and how far in px the halo of the view's colour goes around its lines. */
    void setLook(Draw draw, const QString &name, const QString &tip, double halo = 1.3);
    /** Whether the pointer is on it, which the view tells. */
    void setHovered(bool hovered);

signals:
    /** It looks different. */
    void changed();
    /** The focus came with a key. */
    void reached();

protected:
    void paintEvent(QPaintEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;

private:
    void refresh();
    QImage picture(const QPalette &palette) const;

    Draw m_draw;
    bool m_hovered = false;
    double m_halo = 1.3;
};

/**
 * The row SCR-SHELL-06.E11: the switch of the corner widget, E8, "Pan", E9, "Orbit", E10, the projection, E2, and how the bodies are drawn, E3 (R-VIEW-015). It
 * owns their place, look, names and tooltips; what a click does is connected by others. The view passes it the pointer, as to all in
 * its corner. All places are those of the row.
 */
class ViewRow : public QWidget {
    Q_OBJECT
public:
    /** Makes the row in the corner of a view, over which its tooltips show. */
    ViewRow(QWidget &view, QWidget *parent);

    /** The button that swaps the view cube and the axis widget. */
    ViewButton &swap() const { return *m_swap; }
    /** The button "Pan". */
    ViewButton &pan() const { return *m_pan; }
    /** The button "Orbit". */
    ViewButton &orbit() const { return *m_orbit; }
    /** The button for perspective and orthographic. */
    ViewButton &projection() const { return *m_projection; }

    /** The button for how the bodies are drawn (R-VIEW-007 C4). */
    ViewButton &display() const { return *m_display; }

    /** Says which widget a click on swap() brings. */
    void offerWidget(CornerWidget widget);
    /** Says which projection is on. */
    void showProjection(bool perspective);
    /** Says how the bodies are drawn. */
    void showDisplay(render::Display display);
    /** What a display is called. */
    static QString nameOf(render::Display display);
    /** Whether the key O changes the projection now; otherwise the tooltip does not name it (R-VIEW-015 C7). */
    void setProjectionKey(bool works);

    /** Marks the button under a place, or none. */
    void hover(const std::optional<QPointF> &at);
    /** The pointer was pressed at a place; false when that is not in the row. */
    bool press(const QPointF &at);
    /** The pointer moved while it was down. */
    void drag(const QPointF &at);
    /** The pointer was let go: a click, if it is still on the button of the press. */
    void release(const QPointF &at);
    /** The press counts for nothing. */
    void cancel();
    /** Shows the tooltip of the button at a place; false when there is none. */
    bool showToolTipAt(const QPointF &at);

signals:
    /** It looks different. */
    void changed();

protected:
    void hideEvent(QHideEvent *event) override;

private:
    ViewButton *add(QLatin1StringView clause);
    ViewButton *buttonAt(const QPointF &at) const;
    void place();
    void describeProjection();
    void showToolTip(const ViewButton &button);
    void hideToolTips();

    QWidget &m_view;
    QList<ViewButton *> m_buttons; // from left to right
    ViewButton *m_swap, *m_pan, *m_orbit, *m_projection, *m_display;
    ViewButton *m_pressed = nullptr;
    bool m_perspective = true, m_projectionKey = true;
};
