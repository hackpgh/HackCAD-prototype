/**
 * @file
 * The measured points of a height map on the outline of the blank (DLG-CAM-06 E1, E5, R-CAM-037).
 */
#pragma once

#include <QJsonObject>
#include <QWidget>

/** Draws the grid with the numbers of its points, each in a colour for its height and with the height beside it. */
class HeightGrid : public QWidget {
    Q_OBJECT
public:
    explicit HeightGrid(QWidget *parent = nullptr);

    /** Shows a view `height_map` of the core. */
    void showMap(const QJsonObject &map);
    /** Marks the point that is measured next, from 1 on; 0 for none. */
    void setPoint(int point);
    int point() const { return m_point; }
    /** Heights are written in inches instead of mm. */
    void setInches(bool isInches);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    /** Somebody clicked a point. */
    void chosen(int point);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private:
    QRectF extent() const;
    QPointF onScreen(double x, double y) const;

    QJsonObject m_map;
    int m_point = 0;
    bool m_isInches = false;
};
