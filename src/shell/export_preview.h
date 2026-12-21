/**
 * @file
 * The picture of an export with its triangles, DLG-EXPORT-01 E6.
 */
#pragma once

#include "render_image.h"

#include <QImage>
#include <QSize>
#include <QWidget>

#include <memory>
#include <optional>
#include <vector>

/**
 * Draws the bodies as they go into the files, from the front, right and above, with the sides of their triangles, so that a coarse
 * quality is seen before it is printed. It draws once for each change, on a renderer of its own; without a graphics device it says so.
 */
class ExportPreview : public QWidget {
    Q_OBJECT
public:
    explicit ExportPreview(QWidget *parent = nullptr);

    /** Shows these bodies instead of those before. */
    void setBodies(std::vector<std::shared_ptr<const render::Body>> bodies);
    /** How many it shows. */
    std::size_t bodyCount() const { return m_bodies.size(); }

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void paintEvent(QPaintEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    QImage picture(double ratio);

    std::vector<std::shared_ptr<const render::Body>> m_bodies;
    render::Renderer m_renderer;
    std::optional<bool> m_canDraw; ///< Whether there is a graphics device, once that was asked.
    QImage m_picture;              ///< Null when it has to be drawn again.
};
