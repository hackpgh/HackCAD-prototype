/**
 * @file
 * A picture of a round bit in the corner of a pocket (SCR-WOOD-07 E4).
 */
#pragma once

#include <QString>
#include <QWidget>

/** The bit, and the corner it leaves with the circle of its radius: why a sharp corner comes out round. It stands over a panel. */
class BitPicture : public QWidget {
    Q_OBJECT
public:
    explicit BitPicture(QWidget *parent);
    /** Says how wide the bit is and how round the corner, as people read it: "1/8 in" and "1/16 in". */
    void setBit(const QString &width, const QString &radius);
    /** What it says in words, for screen readers. */
    QString words() const;
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QString m_width, m_radius;
};
