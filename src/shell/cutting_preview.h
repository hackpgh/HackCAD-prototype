/**
 * @file
 * The preview of a cutting file, DLG-EXPORT-02 E4: the contours on a white sheet at scale, in the colours of their operations.
 */
#pragma once

#include "cutting_job.h"

#include <QJsonObject>
#include <QPixmap>
#include <QPoint>
#include <QPointF>
#include <QString>
#include <QTransform>
#include <QWidget>

#include <optional>

/** A short line as the preview draws an operation, for a row of the contour list (E5); `ratio` of the screen. */
QPixmap cutLineSample(const QJsonObject &layers, const QString &operation, qreal ratio);

/**
 * Cut lines are solid, score lines dashed and engraved lines dotted, each in the colour of its layer; a contour that is left out is
 * pale. The kerf's path is dashed grey beside a cut contour, a gap is red with its size (S1), and an outline that the kerf cannot cut
 * is red (S5). The wheel zooms around the pointer, dragging moves the sheet and a double-click fits it again (I2); a click on a
 * contour chooses it (E5).
 */
class CuttingPreview : public QWidget {
    Q_OBJECT
public:
    CuttingPreview();

    /** Shows a report with the layers of the profile; the view stays where it was unless it was fitted. */
    void showReport(const CutReport &report, const QJsonObject &layers);
    /** Draws this contour thicker; empty for none. */
    void setChosen(const QString &key);
    /** Shows the whole sheet again. */
    void fit();
    /** The contour at a place of the widget; nothing when none is near. */
    std::optional<QString> contourAt(const QPointF &at) const;

    QSize sizeHint() const override;

signals:
    /** A contour was clicked. */
    void clicked(const QString &key);

protected:
    void paintEvent(QPaintEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;

private:
    QTransform toScreen() const;

    CutReport m_report;
    QJsonObject m_layers;
    QString m_chosen;
    double m_zoom = 1;  ///< 1 is fitted.
    QPointF m_shift;    ///< Of the sheet from its fitted place, in pixels.
    QPoint m_pressed;   ///< Where the button went down.
    QPointF m_shiftAtPress;
    bool m_dragged = false;
};
