/**
 * @file
 * The picture of what goes into files or comes from one, with its triangles: DLG-EXPORT-01 E6, DLG-EXPORT-04 E4.
 */
#pragma once

#include "render_image.h"

#include <QImage>
#include <QSize>
#include <QWidget>

#include <memory>
#include <optional>
#include <vector>

class QPainter;

/**
 * Draws the bodies as they go into the files, from the front, right and above, with the sides of their triangles, so that a coarse
 * quality is seen before it is printed. It draws once for each change, on a renderer of its own; without a graphics device it says so.
 */
class ExportPreview : public QWidget {
    Q_OBJECT
public:
    /** @param least its size at the smallest letters, and at least */
    explicit ExportPreview(QSize least = {400, 220}, QWidget *parent = nullptr);

    /** Shows these bodies instead of those before. */
    void setBodies(std::vector<std::shared_ptr<const render::Body>> bodies);
    /**
     * Shows a bar of 100 mm in the foot of the picture, and the bodies above it.
     * @param millimetres in one number of the bodies; 0 for no bar
     */
    void setUnit(double millimetres);
    /** How many it shows. */
    std::size_t bodyCount() const { return m_bodies.size(); }

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void paintEvent(QPaintEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    QImage picture(double ratio);
    void drawBar(QPainter &painter) const;

    const QSize m_least;
    std::vector<std::shared_ptr<const render::Body>> m_bodies;
    render::Renderer m_renderer;
    double m_unit = 0;
    double m_barLength = 0;        ///< Of the bar in m_picture, in pixels of the window; 0 for none.
    std::optional<bool> m_canDraw; ///< Whether there is a graphics device, once that was asked.
    QImage m_picture;              ///< Null when it has to be drawn again.
};
