/**
 * @file
 * The small pictures of project types, templates and samples.
 */
#pragma once

#include <QSize>
#include <QString>
#include <QWidget>

class QPainter;
class QRectF;

/**
 * Draws a picture into a rectangle: as large as fits, on a light ground that fills it.
 * @param name such as `type-wood` or `part-box`; an unknown one draws only the ground
 */
void drawPicture(QPainter &painter, const QRectF &into, const QString &name);

/** Shows a picture. It says nothing to screen readers, because its name always stands beside it. */
class Picture : public QWidget {
public:
    /** Shows a picture of drawPicture() at a size, times the interface scale, of which the width may shrink when the window is narrow. */
    Picture(QString name, QSize size, QWidget *parent = nullptr);

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QString m_name;
    QSize m_size;
};
