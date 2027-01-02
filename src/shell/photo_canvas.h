/**
 * @file
 * The photo of a board with what somebody traces on it: the line along the ruler, the outline, the holes and the ports (DLG-ELEC-07 E6, E7).
 */
#pragma once

#include <QImage>
#include <QJsonObject>
#include <QList>
#include <QPointF>
#include <QPolygonF>
#include <QString>
#include <QWidget>

#include <optional>

class QPainter;

/**
 * Shows the photo and takes the trace, in pixels of the photo. What is traced stays where it can be dragged, whichever tool is on.
 * The mouse: a press places what the tool is for, a drag on a handle moves it, a drag anywhere else moves the photo, and the wheel zooms.
 * The keys: Space places in the middle of the view, the arrows move what is chosen by one pixel of the photo and with Shift by ten,
 * plus and minus make a hole or a port larger and smaller, Page Up and Page Down choose, and Delete takes away (A1).
 */
class PhotoCanvas : public QWidget {
    Q_OBJECT
public:
    enum class Tool { Ruler, Outline, Hole, Port };

    explicit PhotoCanvas(QWidget *parent = nullptr);

    /** Shows a photo without a trace. */
    void setPhoto(const QImage &photo);
    bool hasPhoto() const { return !m_photo.isNull(); }
    void setTool(Tool tool);
    /** What a click makes while nobody has drawn a hole: its diameter in pixels of the photo. */
    void setUsualHole(double diameter);

    /** The trace as `traced_board` of the schema has it, without the lengths that are typed. */
    QJsonObject trace() const;
    /** Shows a trace that was kept with the photo. */
    void setTrace(const QJsonObject &trace);
    /** Shows what the trace comes to: the words on the ruler, the outline with square corners, and the length on its upper edge. */
    void showMeasures(const QString &ruler, const QPolygonF &outline, const QString &length);

    bool hasRuler() const { return m_from && m_to; }
    int corners() const { return int(m_corners.size()); }
    int holes() const { return int(m_holes.size()); }
    int ports() const { return int(m_ports.size()); }

    /** Zooms about the middle of the view. */
    void zoom(double times) { zoomAt(QPointF(width(), height()) / 2, times); }
    /** Shows the whole photo. */
    void fit();
    /** Where a point of the photo is in the widget, and the other way. */
    QPointF toView(const QPointF &photo) const;
    QPointF toPhoto(const QPointF &view) const;

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    /** Somebody changed the trace. */
    void edited();

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;

private:
    struct Hole {
        QPointF at;
        double diameter = 0;
    };
    struct Port {
        QPointF from, to;
    };
    /** Something that can be moved: an end of the ruler line, a corner, the middle or the rim of a hole, or a whole port or a corner of it. */
    struct Handle {
        enum Kind { None, RulerFrom, RulerTo, Corner, HoleMiddle, HoleRim, WholePort, PortCorner } kind = None;
        int index = 0, corner = 0;
        bool operator==(const Handle &) const = default;
    };

    std::optional<Handle> handleAt(const QPointF &view) const;
    QPointF *pointOf(const Handle &handle);
    void moveTo(const Handle &handle, const QPointF &photo);
    void place(const QPointF &photo);
    void placeInMiddle();
    void choose(const Handle &handle);
    void chooseNext(int way);
    void resizeChosen(double times);
    void removeChosen();
    QList<Handle> all() const;
    QPointF clamped(const QPointF &photo) const;
    double pixelsPerPhotoPixel() const;
    void zoomAt(const QPointF &view, double times);
    bool pressKey(const QKeyEvent &event);
    static QString emptyWords(); ///< What is shown while there is no photo.
    void describe();
    void paintTrace(QPainter &painter) const;
    void paintWords(QPainter &painter, const QPointF &middle, const QString &words) const;

    QImage m_photo;
    Tool m_tool = Tool::Ruler;
    double m_zoom = 0;  ///< Pixels of the view for one of the photo; 0 shows the whole photo.
    QPointF m_middle;   ///< The point of the photo in the middle of the view.
    std::optional<QPointF> m_from, m_to; ///< The line along the ruler.
    QList<QPointF> m_corners;
    QList<Hole> m_holes;
    QList<Port> m_ports;
    double m_usualHole = 0;
    Handle m_chosen;
    std::optional<Handle> m_dragged;
    bool m_isNew = false, m_isMoved = false, m_pans = false; ///< Of the press that lasts.
    QPointF m_pressed, m_last, m_grip; ///< In the view; the grip is from the pointer to what it holds, in the photo.
    QString m_rulerWords, m_lengthWords;
    QPolygonF m_outline;
};
