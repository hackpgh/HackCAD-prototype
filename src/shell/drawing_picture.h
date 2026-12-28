/**
 * @file
 * A small picture of the outlines of a drawing file that shows which of them are open (R-FEAT-027 C4).
 */
#pragma once

#include <QJsonArray>
#include <QPainterPath>
#include <QPointF>
#include <QList>
#include <QWidget>

/** The closed outlines in the colour of text; the open ones in amber, with a circle at both ends. */
class DrawingPicture : public QWidget {
    Q_OBJECT
public:
    explicit DrawingPicture(QWidget *parent = nullptr);
    /** Shows other outlines: `lines` of `drawing_report`. */
    void setLines(const QJsonArray &lines);
    /** The ends of the open outlines, two for each. */
    const QList<QPointF> &ends() const { return m_ends; }
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QPainterPath m_closed, m_open;
    QList<QPointF> m_ends;
};
