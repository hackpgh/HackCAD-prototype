/**
 * @file
 * The plates of a packing, to scale, under the view of the Print tab (R-PRT-008 C6 to C11, SCR-PRINT-01.E5, S4, I5).
 */
#pragma once

#include <QColor>
#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QPointF>
#include <QRectF>
#include <QSize>
#include <QSizeF>
#include <QString>
#include <QWidget>

#include <optional>

class QLabel;
class QPushButton;
class QToolButton;

/** One plate seen from above, to scale: the bed with the bodies on it in their colours; a body can be dragged to another place (I5). */
class PlateCanvas : public QWidget {
    Q_OBJECT
public:
    explicit PlateCanvas(QWidget *parent = nullptr);

    /** Shows a plate of the view `print_plates` on a bed of this size, with the colours of the bodies by ID. */
    void showPlate(const QJsonObject &plate, QSizeF bed, const QHash<QString, QColor> &colours, bool dimmed);
    /** Whether the plate is shown dimmed, as out of date (S4). */
    bool isDimmed() const { return m_dimmed; }
    /** Where a point of the bed is in the widget. */
    QPointF pointOf(QPointF onBed) const;
    /** Draws a plate into a rectangle of a painter's device; also for the thumbnails. */
    static void paintPlate(QPainter &painter, const QRectF &into, const QJsonObject &plate, QSizeF bed, const QHash<QString, QColor> &colours,
                           const QPalette &palette, const std::optional<QPointF> &moved = {}, const QString &movedKey = {});
    /** As high as a plate is easy to see; less where the window is short, so that the view keeps its room. */
    QSize sizeHint() const override;

signals:
    /** A copy of a body was dragged to x, y of the bed, the corner of its footprint. */
    void moved(const QString &body, int copy, double x, double y);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    QRectF bedRect() const;
    double scale() const;

    QJsonObject m_plate;
    QSizeF m_bed;
    QHash<QString, QColor> m_colours;
    bool m_dimmed = false;
    QString m_dragged;         ///< "body/copy" of what is dragged.
    QPointF m_grabbed;         ///< Where the footprint was grabbed, in mm from its corner.
    std::optional<QPointF> m_at; ///< The corner of the dragged footprint, in mm of the bed.
};

/**
 * The plates as the core packed them: the chosen one large, and a thumbnail of each, "Plate 1 · PETG". When the model changed since,
 * they are dimmed with "The model changed · Pack again" (S4). The bodies that fit on no plate are listed under them.
 */
class PlateStrip : public QWidget {
    Q_OBJECT
public:
    explicit PlateStrip(QWidget *parent = nullptr);

    /** Shows the view `print_plates`. */
    void showPlates(const QJsonObject &plates, QSizeF bed, const QHash<QString, QColor> &colours);
    /** Says something about the plates, such as why a body could not be moved; empty for nothing. */
    void say(const QString &text);
    int chosen() const { return m_chosen; }
    void choose(int plate);
    PlateCanvas &canvas() const { return *m_canvas; }
    const QList<QToolButton *> &thumbnails() const { return m_thumbnails; }
    /** What the line over the plates says. */
    QString state() const;

signals:
    void packWanted();
    void moved(const QString &body, int copy, double x, double y);

private:
    void showChosen();

    QJsonObject m_plates;
    QSizeF m_bed;
    QHash<QString, QColor> m_colours;
    int m_chosen = 0;
    PlateCanvas *m_canvas;
    QWidget *m_row;
    QList<QToolButton *> m_thumbnails;
    QLabel *m_state, *m_leftOff, *m_said;
    QPushButton *m_again;
};
