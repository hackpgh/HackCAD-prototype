/**
 * @file
 * The picture of a display that is being measured (DLG-ELEC-08.E1, R-ELEC-038 C3).
 */
#pragma once

#include <QWidget>

#include <array>
#include <optional>

/**
 * Draws the display from the front with the part that lights up, and below it the display from the side, to scale. The seven distances have
 * their numbers, and the one to take next is filled. What is not measured yet has a usual size and dashes.
 */
class DisplayPicture : public QWidget {
    Q_OBJECT
public:
    /** The readings in the order in which they are taken (R-ELEC-038 C3). */
    enum Reading { Width, Height, Thickness, PictureWidth, PictureHeight, Left, Top, Count };
    /** What is known, in mm. */
    using Readings = std::array<std::optional<double>, Count>;

    explicit DisplayPicture(QWidget *parent = nullptr);

    /** @param next the reading to take next; Count when all are there */
    void showReadings(const Readings &readings, int next);
    int next() const { return m_next; }

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    Readings m_readings;
    int m_next = Width;
};
