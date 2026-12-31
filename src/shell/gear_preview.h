/**
 * @file
 * The picture of a pair of gears in its panel, with the place where the teeth meet enlarged (DLG-MOTION-01 E8).
 */
#pragma once

#include <QJsonArray>
#include <QPointF>
#include <QPolygonF>
#include <QString>
#include <QWidget>

#include <array>

/** Both gears as they will be made, the line between their centres lying flat, and the teeth in the middle of it as under a magnifier. */
class GearPreview : public QWidget {
    Q_OBJECT
public:
    explicit GearPreview(QWidget *parent = nullptr);

    /**
     * Shows two gears.
     * @param outlines those of the pinion and of the large gear, as the view `gear_plan` gives them
     * @param module the size of the teeth, which the enlarged part follows
     * @param fits whether the pair can be made, which a mark says
     * @param words what it shows, for people who do not see it
     */
    void show(const QJsonArray &outlines, double module, bool fits, const QString &words);
    /** Whether two gears are shown. */
    bool isEmpty() const { return m_gears[0].isEmpty() || m_gears[1].isEmpty(); }
    QSize sizeHint() const override;

    /** The points of an outline given as x, y, x, y and so on. */
    static QPolygonF outlineOf(const QJsonValue &numbers);
    /** The middle of a round outline. */
    static QPointF middleOf(const QPolygonF &outline);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    std::array<QPolygonF, 2> m_gears; ///< The pinion and the large gear, whose centres lie on the x axis.
    double m_module = 1, m_contact = 0;
    bool m_fits = false;
};
