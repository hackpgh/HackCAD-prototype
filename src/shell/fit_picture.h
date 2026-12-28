/**
 * @file
 * A hole and a shaft in section with what is between them, much enlarged (SCR-MACH-02.E6).
 */
#pragma once

#include <QString>
#include <QWidget>

/**
 * The picture of a pair: the wall of the hole above, the shaft below, both ending between their smallest and their largest size. The band
 * in which each ends is hatched; where the shaft can reach into the wall, that part has the colour of what is wrong. Only the deviations
 * are to scale, all enlarged alike so that they fill the picture. The words under it say the same (A1).
 */
class FitPicture : public QWidget {
    Q_OBJECT
public:
    explicit FitPicture(QWidget *parent = nullptr);

    /** How far a side may be above and below the size, in mm; the shaft of an outside is negative. */
    struct Zone {
        double upper = 0, lower = 0;
        bool operator==(const Zone &) const = default;
    };
    /** Shows a pair. `words` say what is between the two. */
    void showPair(const Zone &hole, const Zone &shaft, const QString &words);
    /** What is under the picture. */
    const QString &words() const { return m_words; }

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    Zone m_hole, m_shaft;
    QString m_words;
};
